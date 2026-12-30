#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDArt.h"
#include "RDProp.generated.h"

UENUM(BlueprintType)
enum class ERDPropKind : uint8 { Suitcase, Trunk, Vase, Crate, Pin, PaintRed, PaintBlue, PaintGreen, Head, Bulb, Luggage, Dinner, Cat, Armchair, Wine, Groceries, Duck, Towel, Dumbbell, KeyPiece, RawFood, Plate, Salt, Pepper, Cup, Glass, Present, Coffin, Pillow, Bat, Ball, Cart };

/** Something that can be carried and thrown. Hitting a player hard enough knocks them over. */
UCLASS()
class ROOMDISSERVICE_API ARDProp : public AActor
{
	GENERATED_BODY()

public:
	ARDProp();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void FellOutOfWorld(const class UDamageType& DamageType) override;
	virtual void OnRep_ReplicatedMovement() override;
	/** Host only: back to where it belongs. The head hides somewhere new each time, and dinners are thrown away. */
	void SendHome();
	/** Host only: between shifts. Deliveries stay where they are, ducks do not. */
	void TidyAway();
	/** Host only: puts this bulb in that lamp. The bulb is used up, one way or another. */
	void ScrewIn(class ARDRoom* Room, class ARDPlayer* By);
	/** Host only: bought at a suspicious price. Looks exactly the same. */
	bool bCheap = false;
	/** Host only. */
	static ARDProp* Make(UWorld* World, ERDPropKind What, const FVector& Where, bool bCheap);
	/** What is on it or in it. */
	UPROPERTY(ReplicatedUsing = OnRep_Kind) FRDDish Dish;
	void SetDish(const FRDDish& New);
	/** Host only: eaten, worn out or thrown away. Things the hotel owns turn up in their usual place again. */
	void UseUp();
	bool CanBeWrapped() const;
	/** Host only: the room these bats came with. */
	TWeakObjectPtr<class ARDRoom> Nest;
	/** Where it was put on the map. */
	const FTransform& GetHome() const { return Home; }
	/** Who cooked this. */
	TWeakObjectPtr<class ARDPlayer> Cook;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_Kind, Category = "Room") ERDPropKind Kind = ERDPropKind::Suitcase;
	UPROPERTY(VisibleAnywhere, Category = "Room") TObjectPtr<class UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<class URDGrabbable> Grab;

private:
	UFUNCTION() void OnRep_Kind();
	UFUNCTION() void OnHit(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, FVector Impulse, const FHitResult& Hit);
	void Dress();
	void SendHomeSoon();
	void VanishSoon();
	void Flutter();
	void DressMore();
	bool IsConsumable() const;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Skin;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Topping;
	bool bUsedUp = false;
	/** Cursed luggage hops away from people and wriggles out of their hands. Host only. */
	void Misbehave();
	/** A head that somebody is asking for can be found by ear. Host only. */
	void Mumble();
	void Taken();
	void Released(const FVector& Location, const FVector& Velocity);

	UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Shapes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
	FVector LastVelocity = FVector::ZeroVector;
	FTransform Home;
	double NextThud = 0.0;
	double NextHop = 0.0;
	double NextMumble = 0.0;
	double WriggleAt = 0.0;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Face;
};
