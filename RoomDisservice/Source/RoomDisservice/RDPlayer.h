#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RDControls.h"
#include "RDPlayer.generated.h"

class URDGrabbable;
enum class ERDDeed : uint8;
class UStaticMeshComponent;

/** A member of hotel staff. Can carry and throw things and other staff. */
UCLASS()
class ROOMDISSERVICE_API ARDPlayer : public ACharacter
{
	GENERATED_BODY()

public:
	ARDPlayer();
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* Input) override;
	virtual void PawnClientRestart() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_ReplicatedMovement() override;
	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& Out) override;
	virtual void FellOutOfWorld(const class UDamageType& DamageType) override;
	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;

	// What the buttons do. The self-test calls these too.
	void PressGrab();
	void StartThrow();
	void FinishThrow();
	void PressJump();
	virtual void OnJumped_Implementation() override;
	void PressUse();
	void PressScream();
	/** The microphone heard us. */
	void Shout(bool bVeryLoud);
	/** A short smoke break. The smoke of a possessed person is sometimes purple. */
	void PressSmoke();
	bool IsSmoking() const;

	/** A switch, bell or guest in front of us that can be used. */
	AActor* FindUsable() const;
	FString StaffName() const;
	/** False for Gary. */
	bool IsStaff() const;
	/** Tick or untick our name on the staff list. */
	void PressReady();
	bool IsReady() const { return bReady; }
	int32 GetHoops() const { return Hoops; }
	const FRDLook& GetLook() const { return Look; }

	static constexpr int32 Uniforms = 12;
	static FLinearColor UniformColour(int32 Number);
	static FString UniformName(int32 Number);
	/** Whoever has this uniform, apart from Except. */
	static ARDPlayer* WhoWears(const UObject* Near, int32 Number, const ARDPlayer* Except);
	static FString LookText(int32 Slot, int32 Choice);

	// Host only.
	/** Somebody has just arrived and says who they are. */
	void Introduce(const FString& Wanted, uint8 Uniform, const FRDLook& Outfit);
	/** The uniform goes to whoever asks first. */
	bool PickUniform(uint8 Number);
	void ChangeLook(int32 Slot);
	void ScoreHoop(int32 Points) { Hoops += Points; }
	/** Clean, dry, alive, with empty hands. */
	void Freshen();
	void GoHome();

	bool IsPossessed() const { return bPossessed; }
	bool IsDead() const { return bDead; }
	float DeathLeft() const;
	/** What a possessed player is told to do. */
	FString SecretJobText() const;
	float PossessionLeft() const;

	// Host only.
	void BecomePossessed(class ARDGhost* Ghost);
	void StopBeingPossessed();
	ARDGhost* GetPossessor() const { return Possessor; }
	/** True if this was the secret job. Picks the next one. */
	bool TrySecretJob(ERDDeed What);
	ERDDeed GetSecretJob() const { return static_cast<ERDDeed>(SecretJob); }
	void Wash();
	/** Host only: caught in the dark. A useless ghost for a while, unless somebody washes them back to life. */
	void Die();
	void Revive();
	void GetPainted(uint8 Colour);

	/** What the player is pointing at and could pick up. */
	URDGrabbable* FindTarget() const;
	/** Where something this player carries should be right now, kept out of walls. */
	FVector HoldPoint(const URDGrabbable& Thing) const;

	/** Host only: sent flying. */
	void Knock(const FVector& Velocity);
	/** Host only. */
	void SetCarried(URDGrabbable* Thing);
	/** Host only. */
	void SetStaffNumber(uint8 Number);
	uint8 GetStaffNumber() const { return StaffNumber; }

	URDGrabbable* GetCarried() const { return Carried; }
	bool IsTumbling() const { return bTumbling; }
	bool IsStunned() const;
	float GetCharge() const;
	int32 GetStruggles() const { return Struggles; }

	static constexpr int32 StrugglesToEscape = 5;

	UPROPERTY() TObjectPtr<URDGrabbable> Grab;

private:
	void CreateInput();
	void Move(const struct FInputActionValue& Value);
	void LookMouse(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void ReleaseJump();

	UFUNCTION(Server, Reliable) void ServerGrab(AActor* Target);
	UFUNCTION(Server, Reliable) void ServerLetGo(FVector_NetQuantizeNormal Aim, float Power);
	UFUNCTION(Server, Reliable) void ServerStruggle();
	/** The thrown player's own computer has started the flight; the host follows from exactly there. */
	UFUNCTION(Server, Reliable) void ServerTakeOff(float ClientClock);
	void TakeOff();
	void ForgetOldSteps();
	UFUNCTION(Server, Reliable) void ServerUse(AActor* Target);
	UFUNCTION(Server, Reliable) void ServerScream(bool bVeryLoud);
	UFUNCTION(Server, Reliable) void ServerSmoke();
	UFUNCTION(Server, Reliable) void ServerReady();
	/** Our own computer keeps the outfit for next time. */
	UFUNCTION(Client, Reliable) void ClientKeep(uint8 Uniform, FRDLook Outfit);
	void WearLook();
	UFUNCTION(NetMulticast, Unreliable) void AllSmoke(bool bPurple);
	void UpdateSmoke();
	UFUNCTION(NetMulticast, Unreliable) void AllScream();
	UFUNCTION(NetMulticast, Unreliable) void AllShowEyes();
	UFUNCTION() void OnRep_StaffNumber();

	void Taken();
	void Released(const FVector& Location, const FVector& Velocity);
	void UpdateLook(float DeltaSeconds);
	UStaticMeshComponent* Part(const TCHAR* Name, class UStaticMesh* Shape, USceneComponent* Parent, const FVector& At, const FVector& Size, const FLinearColor& Colour);

	UPROPERTY(VisibleAnywhere, Category = "Room") TObjectPtr<class UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftHand;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RightHand;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MyLeftHand;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MyRightHand;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TArray<FLinearColor> PartColours;
	/** Parts painted in the player's own colour. */
	TArray<int32> UniformParts;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;

	UPROPERTY(Replicated) TObjectPtr<URDGrabbable> Carried;
	UPROPERTY(ReplicatedUsing = OnRep_StaffNumber) uint8 StaffNumber = 0;
	UPROPERTY(ReplicatedUsing = OnRep_StaffNumber) uint8 PaintedAs = 0;
	UPROPERTY(ReplicatedUsing = OnRep_StaffNumber) bool bSoaked = false;
	UPROPERTY(ReplicatedUsing = OnRep_StaffNumber) bool bDead = false;
	UPROPERTY(Replicated) float DeadUntil = 0.0f;
	UPROPERTY(ReplicatedUsing = OnRep_StaffNumber) FRDLook Look;
	UPROPERTY(Replicated) FString Nick;
	UPROPERTY(Replicated) bool bReady = false;
	UPROPERTY(Replicated) uint8 Hoops = 0;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hair;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LegParts;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Skirt;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HatTop;
	/** Which paint the body wears now, so it only changes when needed. */
	bool bWearingGhost = false;
	UPROPERTY() TObjectPtr<UMaterialInterface> GhostPaint;
	/** Only this player's own computer is told. */
	UPROPERTY(Replicated) bool bPossessed = false;
	UPROPERTY(Replicated) uint8 SecretJob = 0;
	UPROPERTY(Replicated) float PossessedUntil = 0.0f;
	UPROPERTY() TObjectPtr<ARDGhost> Possessor;
	double NextClue = 0.0;
	double DryAt = 0.0;
	double NextScream = 0.0;
	double SmokeFrom = -100.0;
	bool bPurpleSmoke = false;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Cigarette;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
	UPROPERTY() TObjectPtr<class UMaterialInterface> SmokePaint;
	double ScreamUntil = -1.0;
	double EyesUntil = -1.0;
	FVector FlightVelocity = FVector::ZeroVector;
	/** Host only: thrown, but waiting for that player's computer to say it has taken off. */
	bool bAwaitingTakeOff = false;
	double TakeOffDeadline = 0.0;
	FVector TakeOffVelocity = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<class USpotLightComponent> Torch;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mouth;

	bool bTumbling = false;
	float TumbleTime = 0.0f;
	double StunnedUntil = 0.0;
	double ChargeStarted = -1.0;
	int32 Struggles = 0;
	float Roll = 0.0f;
	TWeakObjectPtr<ARDPlayer> Thrower;
	FVector Home = FVector::ZeroVector;

	UPROPERTY() TObjectPtr<class UInputMappingContext> InputContext;
	UPROPERTY() TObjectPtr<class UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> MouseAction;
	UPROPERTY() TObjectPtr<UInputAction> StickAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> GrabAction;
	UPROPERTY() TObjectPtr<UInputAction> ThrowAction;
	UPROPERTY() TObjectPtr<UInputAction> UseAction;
	UPROPERTY() TObjectPtr<UInputAction> ScreamAction;
	UPROPERTY() TObjectPtr<UInputAction> SmokeAction;
	UPROPERTY() TObjectPtr<UInputAction> ReadyAction;
};
