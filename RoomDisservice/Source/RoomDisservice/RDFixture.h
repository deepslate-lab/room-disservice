#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDArt.h"
#include "RDHotel.h"
#include "RDFixture.generated.h"

class ARDPlayer;
class ARDRoom;
class ARDProp;
enum class ERDWant : uint8;

UENUM(BlueprintType)
enum class ERDFixtureKind : uint8 { LightSwitch, Thermostat, FuseBox, Bell, Washer, Upgrade, Cooker, Pipe, Boiler, Sign, HotelGate, LockerGate, Locker, Wardrobe, Computer, MedBed, Plank, MeetingBell, Camera, SecretGate, Fridge, Dispenser, BottleTap, WrapTable, Trash, Hideout, Chore, PriceBoard, Scores, Target, Whack, RaceStart, LiftButton };

/** Something fixed in place that you use, or in the washing machine's case, get thrown into. */
UCLASS()
class ROOMDISSERVICE_API ARDFixture : public AActor
{
	GENERATED_BODY()

public:
	ARDFixture();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What the hint says, or empty if it does nothing. */
	FString Hint(const ARDPlayer* Viewer) const;
	bool CanBreak() const { return Kind == ERDFixtureKind::Pipe || Kind == ERDFixtureKind::Boiler || Kind == ERDFixtureKind::Cooker; }
	bool IsBroken() const { return Damage > 0; }
	bool IsLoose() const { return bLoose; }
	/** Host only: a burst pipe, a dead boiler or a cooker on fire. */
	void Break(ARDPlayer* By);
	void Repair();
	/** Host only: it will break by itself in a while, unless somebody notices. */
	void Loosen(ARDPlayer* By);
	static constexpr float FuseTime = 30.0f;
	/** Host only. */
	void UseBy(ARDPlayer* Who);
	bool IsWashing() const { return bWashing; }
	/** Host only: the staff meeting has spoken. */
	bool Throw(ARDPlayer* Who);
	/** Host only: a dead colleague gets treated here, for money. */
	void Admit(ARDPlayer* Who, ARDPlayer* By);
	static constexpr float TreatTime = 3.5f;
	bool IsCooking() const { return !Pan.IsEmpty(); }
	const FRDDish& GetPan() const { return Pan; }
	/** The second stove, before the hotel is big enough. */
	bool IsShutDown() const;
	/** Host only. */
	void PutInPan(ARDProp* Meat, ARDPlayer* By);
	/** The one thing in this bedroom that can need doing. */
	static ARDFixture* ChoreOf(const ARDRoom* Room);
	/** Host only. */
	void SetJob(ERDWant What);
	ERDWant GetJob() const { return static_cast<ERDWant>(Job); }
	bool IsJobDone() const { return bDone; }
	float GetAmount() const { return Amount; }
	ARDPlayer* GetDoer() const { return Doer.Get(); }
	static FVector JobPlace(ERDWant What, int32 Try);
	/** Host only: a ghost pops up out of this hole, or goes back down. */
	void PopUp(bool bUp) { bRunning = bUp; ForceNetUpdate(); }
	bool IsUp() const { return bRunning; }
	/** For tests: as if it had been on the heat this long. */
	void SkipCooking(float Seconds) { (bFlipped ? CookB : CookA) += Seconds; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") ERDFixtureKind Kind = ERDFixtureKind::LightSwitch;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") TObjectPtr<ARDRoom> Room;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") ERDUpgrade Sells = ERDUpgrade::Coffee;
	/** Which uniform is in this locker, or what this wardrobe changes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") uint8 Slot = 0;
	bool IsShut() const { return bShut; }

private:
	UFUNCTION() void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit);
	void FinishWash();
	void FinishTreatment();
	bool IsShockTime() const;
	void Shock(ARDPlayer* Who);
	UPROPERTY(Replicated) int32 Nails = 0;
	TWeakObjectPtr<ARDPlayer> Chef;
	bool bCheapMeal = false;
	// Version 5, in RDFixtureMore.cpp.
	bool IsMore() const;
	void DressMore();
	FString HintMore(const ARDPlayer* Viewer) const;
	void UseMore(ARDPlayer* Who);
	void TickMore(float DeltaSeconds);
	void UseChore(ARDPlayer* Who, ARDProp* Held);
	void MoveJob();
	void Hide(ARDPlayer* Who);
	void StopHiding();
	FString LiftHint() const;
	void UseLift(ARDPlayer* Who);
	void MoveLift();
	void TickLift(float DeltaSeconds);
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Art1;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Art2;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Food;
	UPROPERTY(Replicated) FRDDish Pan;
	UPROPERTY(Replicated) float CookA = 0.0f;
	UPROPERTY(Replicated) float CookB = 0.0f;
	UPROPERTY(Replicated) bool bFlipped = false;
	UPROPERTY(Replicated) float FlippedAt = -100.0f;
	UPROPERTY(Replicated) float ShookAt = -100.0f;
	UPROPERTY(Replicated) uint8 Job = 0;
	UPROPERTY(Replicated) float Amount = 0.0f;
	UPROPERTY(Replicated) bool bRunning = false;
	UPROPERTY(Replicated) bool bDone = false;
	UPROPERTY(Replicated) FVector_NetQuantize10 Spot = FVector::ZeroVector;
	/** When the patient arrived, for the shock paddles. */
	UPROPERTY(Replicated) float TreatedAt = -100.0f;
	bool bShocked = false;
	int32 PaidFee = 0;
	FTimerHandle Treatment;
	int32 ShownFood = -1;
	int32 Tries = 0;
	uint8 Aim = 0;
	double NextBite = 0.0;
	double LastUsed = -100.0;
	float Rise = 0.0f;
	TWeakObjectPtr<ARDPlayer> Doer;
	void Dress();
	void UpdateGate();
	bool bShut = false;
	UPROPERTY() TObjectPtr<class UTextRenderComponent> Words;
	void Write(const FString& Text, const FColor& Colour, float Size);

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Main;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Knob;
	UPROPERTY() TObjectPtr<class UBoxComponent> Drum;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shell;
	UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Shapes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> KnobCoat;

	/** How many more whacks it needs. */
	UPROPERTY(Replicated) uint8 Damage = 0;
	UPROPERTY(Replicated) bool bLoose = false;
	TWeakObjectPtr<ARDPlayer> Saboteur;
	double BreakAt = 0.0;
	double NextBill = 0.0;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Mess;
	UPROPERTY(Replicated) bool bWashing = false;
	TWeakObjectPtr<ARDPlayer> Laundry;
	double NextWash = 0.0;
};
