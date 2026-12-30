#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDSelfTest.generated.h"

class ARDPlayer;
class ARDProp;

/**
 * Plays the game by itself with a host and one joined copy, and checks both see the same thing.
 * Add -RoomSelfTest to both. Results are ROOMTEST lines in each log. Add -RoomShots for pictures.
 */
UCLASS(NotPlaceable)
class ROOMDISSERVICE_API ARDSelfTest : public AActor
{
	GENERATED_BODY()

public:
	ARDSelfTest();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	struct FStep { float Wait; TFunction<void()> Run; TFunction<bool()> Early; };
	void BuildSteps();
	void BuildHotelSteps();
	void BuildLobbySteps();
	/** Everything new in version 4. -RoomPart=3 */
	void BuildVersion4Steps();
	/** Everything new in version 5, in RDSelfTest5.cpp. -RoomPart=4 */
	void BuildVersion5Steps();
	void SeeVersion5(FName What);
	int32 OldHat = 0;
	void Step(float Wait, TFunction<void()> Run) { Steps.Add({ Wait, MoveTemp(Run), nullptr }); }
	/** Runs as soon as Early is true, or when time is up. */
	void Until(float Longest, TFunction<bool()> Early, TFunction<void()> Run) { Steps.Add({ Longest, MoveTemp(Run), MoveTemp(Early) }); }
	/** Tells the joined copy to do or check something. */
	void Tell(FName What, const FVector& Truth = FVector::ZeroVector);
	void ClientDo(FName What);
	void Check(bool bOk, const FString& What) const;
	void Shot(const TCHAR* Name) const;
	void Place(ARDPlayer* Who, const FVector& Where, const FVector& Facing) const;
	static void LookAt(ARDPlayer* Who, const FVector& Point);
	ARDProp* NewProp(const FVector& Where) const;
	FString Side() const { return HasAuthority() ? TEXT("host") : TEXT("friend"); }

	UFUNCTION() void OnRep_Order();

	UPROPERTY(Replicated) TObjectPtr<ARDPlayer> HostPlayer;
	UPROPERTY(Replicated) TObjectPtr<ARDPlayer> Friend;
	UPROPERTY(Replicated) TObjectPtr<ARDPlayer> Dummy;
	UPROPERTY(Replicated) TObjectPtr<ARDProp> Prop;
	UPROPERTY() TObjectPtr<class ARDFixture> Machine;
	UPROPERTY(Replicated) FVector TruthNow = FVector::ZeroVector;
	UPROPERTY(Replicated) FName Order;
	UPROPERTY(ReplicatedUsing = OnRep_Order) int32 OrderCount = 0;

	TArray<FStep> Steps;
	int32 Current = 0;
	float Timer = 0.0f;
	float Waited = 0.0f;
	bool bStarted = false;
	FVector Mark = FVector::ZeroVector;
	int32 Coins = 0;
	FVector LastSeen = FVector::ZeroVector;
	float WorstJump = 0.0f;
	bool bWalking = false;
	bool bSawTumble = false;
};
