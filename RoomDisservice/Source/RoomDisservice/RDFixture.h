#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDHotel.h"
#include "RDFixture.generated.h"

class ARDPlayer;
class ARDRoom;

UENUM(BlueprintType)
enum class ERDFixtureKind : uint8 { LightSwitch, Thermostat, FuseBox, Bell, Washer, Upgrade, Cooker, Pipe, Boiler, Sign, HotelGate, LockerGate, Locker, Wardrobe, Computer, MedBed, Plank, MeetingBell, Camera, SecretGate };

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
	bool IsCooking() const { return bCooking; }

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
	UPROPERTY(Replicated) int32 Nails = 0;
	TWeakObjectPtr<ARDPlayer> Chef;
	bool bCheapMeal = false;
	void StartCooking();
	void ServeDinner();
	void Dress();
	void UpdateGate();
	bool bShut = false;
	UPROPERTY() TObjectPtr<class UTextRenderComponent> Words;
	void Write(const FString& Text, const FColor& Colour, float Size);

	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Main;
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
	UPROPERTY(Replicated) bool bCooking = false;
	TWeakObjectPtr<ARDPlayer> Laundry;
	double NextWash = 0.0;
};
