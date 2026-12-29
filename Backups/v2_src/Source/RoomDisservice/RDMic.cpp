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
	Audio::FOnAudioCaptureFunction OnSound = [this](const void* Sound, int32 Frames, int32 Channels, int32, double, bool)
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
	};
	bOpen = Capture->OpenAudioCaptureStream(Params, MoveTemp(OnSound), 1024) && Capture->StartStream();
	if (!bOpen)
	{
		Capture.Reset();
	}
	UE_LOG(LogRoom, Display, TEXT("Microphone %s"), bOpen ? TEXT("on") : TEXT("could not be opened"));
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
		if (!Mine.bMic)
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
