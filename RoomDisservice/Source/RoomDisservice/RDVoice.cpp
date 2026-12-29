#include "RDVoice.h"
#include "RDControls.h"
#include "RDHotel.h"
#include "RDMic.h"
#include "RDPlayer.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "Interfaces/VoiceCodec.h"
#include "Sound/SoundWaveProcedural.h"
#include "VoiceModule.h"

namespace
{
	constexpr int32 Rate = URDMic::SpeechRate;
	/** Sixty thousandths of a second in every packet. */
	constexpr int32 PacketBytes = Rate * 60 / 1000 * 2;
	constexpr int32 LargestPacket = 900;
}

URDVoice::URDVoice()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

bool URDVoice::IsTalking() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - HeardAt < 0.25;
}

void URDVoice::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ARDPlayer* Me = Cast<ARDPlayer>(GetOwner());
	if (!Me || !Me->IsLocallyControlled() || !Me->IsPlayerControlled())
	{
		return;
	}
	URDMic* Mic = URDMic::Get(this);
	const int32 Mode = URDControls::Me().Voice;
	if (!Mic)
	{
		return;
	}
	const bool bSpeak = Mode != 0 && (bRadioHeld || bTalkHeld || (Mode == 2 && Mic->Level() > 0.28f));
	Mic->Listen(bSpeak);
	if (!bSpeak)
	{
		Unsent.Reset();
		return;
	}
	if (!Encoder)
	{
		Encoder = FVoiceModule::Get().CreateVoiceEncoder(Rate, 1, EAudioEncodeHint::VoiceEncode_Voice);
		if (!Encoder)
		{
			return;
		}
		Encoder->SetBitrate(24000);
	}
	Mic->TakeSpeech(Unsent);
	while (Unsent.Num() >= PacketBytes)
	{
		TArray<uint8> Packed;
		Packed.SetNumUninitialized(LargestPacket);
		uint32 Size = LargestPacket;
		Encoder->Encode(Unsent.GetData(), PacketBytes, Packed.GetData(), Size);
		Unsent.RemoveAt(0, PacketBytes);
		if (Size > 0)
		{
			Packed.SetNum(Size);
			HeardAt = GetWorld()->GetTimeSeconds();
			bLastRadio = bRadioHeld;
			ServerSpeak(Packed, bRadioHeld);
		}
	}
}

void URDVoice::ServerSpeak_Implementation(const TArray<uint8>& Sound, bool bRadio)
{
	ARDPlayer* Me = Cast<ARDPlayer>(GetOwner());
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - BudgetFrom > 1.0)
	{
		BudgetFrom = Now;
		Budget = 0;
	}
	// About seventeen packets a second is normal talking. Much more than that is somebody being clever.
	if (!Me || Sound.IsEmpty() || Sound.Num() > LargestPacket || ++Budget > 40)
	{
		return;
	}
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const bool bMeeting = Hotel && Hotel->IsMeeting();
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (*It == Me || !It->IsPlayerControlled())
		{
			continue;
		}
		const bool bClose = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < Range;
		if (bMeeting)
		{
			It->Voice->ClientHear(Me, Sound, Meeting);
		}
		else if (bRadio)
		{
			It->Voice->ClientHear(Me, Sound, static_cast<uint8>(Radio | (Me->IsPossessed() ? Crackle : 0)));
		}
		else if (bClose)
		{
			It->Voice->ClientHear(Me, Sound, 0);
		}
	}
}

void URDVoice::ClientHear_Implementation(ARDPlayer* Speaker, const TArray<uint8>& Sound, uint8 How)
{
	if (IsValid(Speaker) && Speaker->Voice)
	{
		Speaker->Voice->Play(Sound, How);
	}
}

UAudioComponent* URDVoice::Outlet(bool bFlat)
{
	TObjectPtr<UAudioComponent>& Box = bFlat ? Flat : Near;
	if (!Box && GetWorld()->GetAudioDeviceRaw())
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(Rate);
		Wave->NumChannels = 1;
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->SoundGroup = SOUNDGROUP_Voice;
		Wave->bLooping = false;
		Box = NewObject<UAudioComponent>(GetOwner());
		Box->SetupAttachment(GetOwner()->GetRootComponent());
		Box->bAutoActivate = false;
		Box->bAllowSpatialization = !bFlat;
		if (!bFlat)
		{
			Box->bOverrideAttenuation = true;
			Box->AttenuationOverrides.bAttenuate = true;
			Box->AttenuationOverrides.bSpatialize = true;
			Box->AttenuationOverrides.AttenuationShapeExtents = FVector(220.0f, 0.0f, 0.0f);
			Box->AttenuationOverrides.FalloffDistance = Range - 220.0f;
		}
		Box->SetSound(Wave);
		Box->RegisterComponent();
	}
	return Box;
}

void URDVoice::Play(const TArray<uint8>& Sound, uint8 How)
{
	if (Sound.Num() > LargestPacket)
	{
		return;
	}
	if (!Decoder)
	{
		Decoder = FVoiceModule::Get().CreateVoiceDecoder(Rate, 1);
		if (!Decoder)
		{
			return;
		}
	}
	TArray<uint8> Raw;
	Raw.SetNumUninitialized(Rate * 2);
	uint32 Size = Raw.Num();
	Decoder->Decode(Sound.GetData(), Sound.Num(), Raw.GetData(), Size);
	if (Size == 0)
	{
		return;
	}
	Raw.SetNum(Size);
	int16* Samples = reinterpret_cast<int16*>(Raw.GetData());
	const int32 Count = Raw.Num() / 2;
	const bool bRadio = (How & Radio) != 0;
	const bool bCrackle = (How & Crackle) != 0;
	double Sum = 0.0;
	for (int32 i = 0; i < Count; ++i)
	{
		float Value = Samples[i] / 32768.0f;
		Sum += Value * Value;
		if (bRadio)
		{
			// Thin and tinny, like a cheap walkie-talkie. Something else is on the line when the speaker is possessed.
			Low += (Value - Low) * 0.18f;
			Value = FMath::Clamp((Value - Low) * 3.0f, -0.5f, 0.5f) + FMath::FRandRange(-0.006f, 0.006f);
			if (bCrackle && FMath::Frac(i / 700.0f + HeardAt * 3.0) < 0.35f)
			{
				Value = Value * 0.5f + FMath::FRandRange(-0.22f, 0.22f);
			}
		}
		Samples[i] = static_cast<int16>(FMath::Clamp(Value, -1.0f, 1.0f) * 32000.0f);
	}
	++Heard;
	Loudest = FMath::Max(Loudest, static_cast<float>(FMath::Sqrt(Sum / FMath::Max(1, Count))));
	bCrackled |= bCrackle;
	bLastRadio = bRadio;
	HeardAt = GetWorld()->GetTimeSeconds();
	const bool bFlat = How != 0;
	if (UAudioComponent* Box = Outlet(bFlat))
	{
		USoundWaveProcedural* Wave = CastChecked<USoundWaveProcedural>(Box->Sound);
		// Never let a slow connection build up a queue of old words.
		if (Wave->GetAvailableAudioByteCount() > Rate)
		{
			Wave->ResetAudio();
		}
		Wave->QueueAudio(Raw.GetData(), Raw.Num());
		Box->SetVolumeMultiplier(1.4f * URDControls::Me().SoundVolume / 8.0f);
		if (!Box->IsPlaying())
		{
			Box->Play();
		}
	}
}
