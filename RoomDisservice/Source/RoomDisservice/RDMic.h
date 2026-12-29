#pragma once

#include "CoreMinimal.h"
#include "AudioCaptureCore.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include <atomic>
#include "RDMic.generated.h"

/**
 * Turns shouting into the microphone into a scream in the game.
 * For screams only the loudness is worked out, on this computer.
 * The sound itself leaves this class only while the player is talking with voice chat switched on. It is never recorded.
 */
UCLASS()
class ROOMDISSERVICE_API URDMic : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(URDMic, STATGROUP_Tickables); }

	static URDMic* Get(const UObject* Near);

	/** 0 is silence, 1 is as loud as the microphone goes. */
	float Level() const { return Shown; }
	/** How loud counts as a scream, on the same scale. */
	static float Needed();
	bool IsListening() const { return bOpen; }
	/** The names of the microphones Windows knows about. Does not listen to them. */
	TArray<FString> Names() const;
	/** The game's own screams come out of the speakers, and must not set off another one. */
	void IgnoreFor(float Seconds);
	/** For tests: pretend the microphone hears this. Below 0 goes back to the real one. */
	void Pretend(float NewLevel) { Pretended = NewLevel; }
	/** For tests: pretend somebody says "aaaah". */
	void PretendSpeech(bool bOn) { bPretendSpeech = bOn; }

	static constexpr int32 SpeechRate = 16000;
	/** Voice chat wants words, or no longer does. */
	void Listen(bool bOn);
	/** Adds what was said since last time, as 16 bit samples. */
	void TakeSpeech(TArray<uint8>& Out);

private:
	void Open();
	void Close();

	TUniquePtr<Audio::FAudioCapture> Capture;
	std::atomic<float> Heard { 0.0f };
	std::atomic<bool> bWords { false };
	FCriticalSection WordsLock;
	TArray<int16> Words;
	double WordsStep = 0.0;
	bool bPretendSpeech = false;
	double PretendAt = 0.0;
	double PretendTone = 0.0;
	FString OpenName;
	bool bAllowed = false;
	bool bOpen = false;
	bool bTried = false;
	bool bArmed = true;
	float Shown = 0.0f;
	float Pretended = -1.0f;
	double DeafUntil = 0.0;
};
