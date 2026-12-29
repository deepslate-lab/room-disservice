#include "RDMic.h"
#include "RoomDisservice.h"
#include "RDControls.h"
#include "RDPlayer.h"
#include "AudioCaptureCore.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"

void URDMic::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Automatic tests never listen to a real microphone.
	const TCHAR* Line = FCommandLine::Get();
	bAllowed = !FParse::Param(Line, TEXT("RoomSelfTest")) && !FParse::Param(Line, TEXT("RoomBot")) && !FParse::Param(Line, TEXT("RoomNoMic")) && !IsRunningCommandlet();
	if (!IsRunningCommandlet())
	{
		// Make sure the microphone system is started. Note: -nosound makes Unreal report 0 microphones.
		FModuleManager::Get().LoadModule(TEXT("AudioCapture"));
#if PLATFORM_WINDOWS
		FModuleManager::Get().LoadModule(TEXT("AudioCaptureWasapi"));
#endif
		UE_LOG(LogRoom, Display, TEXT("Microphones found: %d"), Names().Num());
	}
}

void URDMic::Deinitialize()
{
	Close();
	Super::Deinitialize();
}

URDMic* URDMic::Get(const UObject* Near)
{
	const UWorld* World = Near ? Near->GetWorld() : nullptr;
	return World && World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<URDMic>() : nullptr;
}

float URDMic::Needed()
{
	return 0.45f + 0.05f * URDControls::Me().ShoutLevel;
}

TArray<FString> URDMic::Names() const
{
	TArray<FString> Out;
	Audio::FAudioCapture Asker;
	TArray<Audio::FCaptureDeviceInfo> Devices;
	Asker.GetCaptureDevicesAvailable(Devices);
	for (const Audio::FCaptureDeviceInfo& Device : Devices)
	{
		Out.Add(Device.DeviceName);
	}
	return Out;
}

void URDMic::Open()
{
	Close();
	bTried = true;
	OpenName = URDControls::Me().MicName;
	Capture = MakeUnique<Audio::FAudioCapture>();
	Audio::FAudioCaptureDeviceParams Params;
	if (!OpenName.IsEmpty())
	{
		// A microphone that has been unplugged leaves the Windows default.
		Params.DeviceIndex = Names().Find(OpenName);
	}
	Audio::FOnAudioCaptureFunction OnSound = [this](const void* Sound, int32 Frames, int32 Channels, int32 MicRate, double, bool)
	{
		const float* Samples = static_cast<const float*>(Sound);
		const int32 Count = Frames * Channels;
		if (!Samples || Count <= 0)
		{
			return;
		}
		double Sum = 0.0;
		for (int32 i = 0; i < Count; ++i)
		{
			Sum += static_cast<double>(Samples[i]) * Samples[i];
		}
		// Decibels, with -60 as silence.
		const float Loud = static_cast<float>(FMath::Clamp((10.0 * FMath::LogX(10.0, Sum / Count + 1.0e-9) + 60.0) / 60.0, 0.0, 1.0));
		Heard.store(Loud);
		if (bWords.load() && MicRate > 0 && Channels > 0)
		{
			// Down to one channel at the rate voice chat uses, averaging so it does not whistle.
			FScopeLock Lock(&WordsLock);
			const double Step = static_cast<double>(MicRate) / SpeechRate;
			while (WordsStep < Frames)
			{
				const int32 From = static_cast<int32>(WordsStep);
				const int32 To = FMath::Clamp(static_cast<int32>(WordsStep + Step), From + 1, Frames);
				float Mix = 0.0f;
				for (int32 Frame = From; Frame < To; ++Frame)
				{
					for (int32 Channel = 0; Channel < Channels; ++Channel)
					{
						Mix += Samples[Frame * Channels + Channel];
					}
				}
				if (Words.Num() < SpeechRate)
				{
					Words.Add(static_cast<int16>(FMath::Clamp(Mix / ((To - From) * Channels), -1.0f, 1.0f) * 32000.0f));
				}
				WordsStep += Step;
			}
			WordsStep -= Frames;
		}
	};
	bOpen = Capture->OpenAudioCaptureStream(Params, MoveTemp(OnSound), 1024) && Capture->StartStream();
	if (!bOpen)
	{
		Capture.Reset();
	}
	UE_LOG(LogRoom, Display, TEXT("Microphone %s"), bOpen ? TEXT("on") : TEXT("could not be opened"));
}

void URDMic::Listen(bool bOn)
{
	if (bWords.exchange(bOn) != bOn)
	{
		FScopeLock Lock(&WordsLock);
		Words.Reset();
		WordsStep = 0.0;
		PretendAt = FPlatformTime::Seconds();
	}
}

void URDMic::TakeSpeech(TArray<uint8>& Out)
{
	if (bPretendSpeech)
	{
		const double Now = FPlatformTime::Seconds();
		const int32 Count = FMath::Min(SpeechRate / 4, static_cast<int32>((Now - PretendAt) * SpeechRate));
		PretendAt = Now;
		for (int32 i = 0; i < Count; ++i)
		{
			PretendTone += 2.0 * UE_PI * 180.0 / SpeechRate;
			const int16 Value = static_cast<int16>(9000.0 * (FMath::Sin(PretendTone) + 0.5 * FMath::Sin(PretendTone * 3.0) + 0.3 * FMath::Sin(PretendTone * 6.0)));
			Out.Append(reinterpret_cast<const uint8*>(&Value), 2);
		}
		return;
	}
	FScopeLock Lock(&WordsLock);
	Out.Append(reinterpret_cast<const uint8*>(Words.GetData()), Words.Num() * 2);
	Words.Reset();
}

void URDMic::Close()
{
	if (Capture)
	{
		Capture->AbortStream();
		Capture.Reset();
	}
	bOpen = false;
	Heard.store(0.0f);
}

void URDMic::IgnoreFor(float Seconds)
{
	DeafUntil = FMath::Max(DeafUntil, FPlatformTime::Seconds() + Seconds);
}

void URDMic::Tick(float DeltaTime)
{
	const URDControls& Mine = URDControls::Me();
	if (bAllowed)
	{
		if (!Mine.bMic && Mine.Voice == 0)
		{
			if (bOpen || bTried)
			{
				Close();
				bTried = false;
			}
		}
		else if (!bTried || OpenName != Mine.MicName)
		{
			Open();
		}
	}
	const float Now = Pretended >= 0.0f ? Pretended : Heard.load();
	// Quick to rise, slower to fall, so the bar is easy to read.
	Shown = Now > Shown ? Now : FMath::Max(Now, Shown - DeltaTime * 1.5f);
	if (!Mine.bMic || Now < Needed() - 0.05f)
	{
		bArmed = true;
		return;
	}
	if (Now < Needed() || !bArmed || FPlatformTime::Seconds() < DeafUntil)
	{
		return;
	}
	const APlayerController* Boss = GetGameInstance()->GetFirstLocalPlayerController();
	if (ARDPlayer* Me = Boss ? Cast<ARDPlayer>(Boss->GetPawn()) : nullptr)
	{
		// One shout is one scream. Shout again for another.
		bArmed = false;
		Me->Shout(Now > Needed() + 0.12f);
	}
}
