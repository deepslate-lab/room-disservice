#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDHotel.h"
#include "RDFixture.generated.h"

class ARDPlayer;
class ARDRoom;

UENUM(BlueprintType)
enum class ERDFixtureKind : uint8 { LightSwitch, Thermostat, FuseBox, Bell, Washer, Upgrade, Cooker };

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
	FString Hint() const;
	/** Host only. */
	void UseBy(ARDPlayer* Who);
	bool IsWashing() const { return bWashing; }
	bool IsCooking() const { return bCooking; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") ERDFixtureKind Kind = ERDFixtureKind::LightSwitch;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") TObjectPtr<ARDRoom> Room;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") ERDUpgrade Sells = ERDUpgrade::Coffee;

private:
	UFUNCTION() void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit);
	void FinishWash();
	void StartCooking();
	void ServeDinner();
	void Dress();

	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Main;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Knob;
	UPROPERTY() TObjectPtr<class UBoxComponent> Drum;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shell;
	UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Shapes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> KnobCoat;

	UPROPERTY(Replicated) bool bWashing = false;
	UPROPERTY(Replicated) bool bCooking = false;
	TWeakObjectPtr<ARDPlayer> Laundry;
	double NextWash = 0.0;
};
