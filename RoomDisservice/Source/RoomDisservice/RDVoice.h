#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RDVoice.generated.h"

class ARDPlayer;

/**
 * Talking in the game. Off unless the player turns it on in the settings.
 * Nearby colleagues hear you, fainter with distance. The walkie-talkie reaches everybody, and crackles if you are possessed.
 * Your voice goes to the host, who passes it on to the others. Nothing is recorded.
 */
UCLASS()
class ROOMDISSERVICE_API URDVoice : public UActorComponent
{
	GENERATED_BODY()

public:
	URDVoice();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The talk and radio buttons, on the speaker's own computer. */
	void HoldTalk(bool bHeld) { bTalkHeld = bHeld; }
	void HoldRadio(bool bHeld) { bRadioHeld = bHeld; }
	/** This colleague is making noise right now, as far as this computer knows. */
	bool IsTalking() const;
	bool IsOnRadio() const { return bLastRadio && IsTalking(); }
	/** For tests. */
	int32 GetHeard() const { return Heard; }
	float GetLoudest() const { return Loudest; }
	bool HeardCrackle() const { return bCrackled; }
	void Forget() { Heard = 0; Loudest = 0.0f; bCrackled = false; }

	/** Nobody hears you further away than this. */
	static constexpr float Range = 1700.0f;

private:
	enum : uint8 { Radio = 1, Crackle = 2, Meeting = 4 };
	UFUNCTION(Server, Unreliable) void ServerSpeak(const TArray<uint8>& Sound, bool bRadio);
	/** Called on the listener's own component, so it goes to that player only. */
	UFUNCTION(Client, Unreliable) void ClientHear(ARDPlayer* Speaker, const TArray<uint8>& Sound, uint8 How);
	void Play(const TArray<uint8>& Sound, uint8 How);
	class UAudioComponent* Outlet(bool bFlat);

	bool bTalkHeld = false;
	bool bRadioHeld = false;
	bool bLastRadio = false;
	bool bCrackled = false;
	int32 Heard = 0;
	float Loudest = 0.0f;
	double HeardAt = -100.0;
	double BudgetFrom = 0.0;
	int32 Budget = 0;
	float Low = 0.0f;
	TArray<uint8> Unsent;
	TSharedPtr<class IVoiceEncoder> Encoder;
	TSharedPtr<class IVoiceDecoder> Decoder;
	UPROPERTY() TObjectPtr<UAudioComponent> Near;
	UPROPERTY() TObjectPtr<UAudioComponent> Flat;
};
