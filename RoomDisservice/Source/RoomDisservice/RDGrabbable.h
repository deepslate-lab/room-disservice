#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "RDGrabbable.generated.h"

class ARDPlayer;

/** Everything other computers need to know about being held or let go. */
USTRUCT()
struct FRDHold
{
	GENERATED_BODY()

	UPROPERTY() bool bHeld = false;
	/** Stuck at Location with nobody holding it. */
	UPROPERTY() bool bPinned = false;
	UPROPERTY() TObjectPtr<ARDPlayer> Holder;
	/** Where and how fast it was let go. */
	UPROPERTY() FVector_NetQuantize10 Location = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 Velocity = FVector::ZeroVector;
	/** Goes up on every change, so two identical throws still count as two. */
	UPROPERTY() uint8 Serial = 0;
};

/**
 * Lets a player pick something up, carry it and throw it. Used by both props and players.
 * The host decides who holds what. While held, every computer works out the position by itself
 * from where the holder is looking, so carrying feels instant even on a slow connection.
 */
UCLASS()
class ROOMDISSERVICE_API URDGrabbable : public UActorComponent
{
	GENERATED_BODY()

public:
	URDGrabbable();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool IsHeld() const { return Hold.bHeld; }
	bool IsPinned() const { return Hold.bHeld && Hold.bPinned; }
	ARDPlayer* GetHolder() const { return Hold.Holder; }

	/** Host only. */
	bool CanBeTaken() const;
	void Take(ARDPlayer* By);
	/** Host only. Holds it in one place until Release. */
	void Pin(const FVector& Where);
	/** Host only. Lets go with this speed; also used to knock over something nobody holds. */
	void Release(const FVector& Velocity);

	/** 0 is a feather, 1 is as heavy as a person can carry. */
	float Heft = 0.3f;
	float Radius = 30.0f;
	float HalfHeight = 30.0f;
	float HoldDistance = 120.0f;
	/** Pushed along the floor instead of carried. */
	bool bRolls = false;
	/** From the middle to the bottom, standing upright. */
	float Under = 30.0f;

	/** Called on every computer. */
	TDelegate<void()> OnTaken;
	TDelegate<void(const FVector& /*Location*/, const FVector& /*Velocity*/)> OnReleased;

	/** Host only: who threw it last and when. */
	TWeakObjectPtr<ARDPlayer> LastHolder;
	double ReleasedAt = -100.0;
	double NoGrabUntil = 0.0;

private:
	UFUNCTION() void OnRep_Hold();
	void Apply();

	UPROPERTY(ReplicatedUsing = OnRep_Hold) FRDHold Hold;
};
