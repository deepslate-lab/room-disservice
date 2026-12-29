#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDRoom.generated.h"

class ARDPlayer;

UENUM()
enum class ERDPaint : uint8 { Plain, Red, Blue, Green };

/** A guest bedroom: three walls that can be painted, a lamp that can break, and heating. */
UCLASS()
class ROOMDISSERVICE_API ARDRoom : public AActor
{
	GENERATED_BODY()

public:
	ARDRoom();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool Contains(const FVector& Point) const;
	/** The colour of the whole room, or plain if the walls do not match. */
	ERDPaint WallColour() const;
	ERDPaint WallPainted(int32 Index) const { return WallPaint[Index]; }
	bool IsCold() const { return bCold; }
	bool IsLampBroken() const { return bLampBroken; }
	bool IsBright() const;
	int32 GetNumber() const { return Number; }
	bool HasWall(const UPrimitiveComponent* Part) const { return Walls.Contains(Part); }
	bool IsLamp(const UPrimitiveComponent* Part) const { return Part == LampShade; }

	// Host only.
	void Paint(const UPrimitiveComponent* Wall, ERDPaint Colour, ARDPlayer* By);
	void PaintAll(ERDPaint Colour);
	void ToggleLamp() { bLampOn = !bLampOn; }
	void ToggleCold() { bCold = !bCold; }
	void BreakLamp(ARDPlayer* By);
	void FixLamp() { bLampBroken = false; bLampOn = true; }
	void Tidy();

	/** Spooky flicker for a moment, on this computer only. */
	void Flicker(float Seconds) { FlickerFor = Seconds; }

	static FLinearColor PaintColour(ERDPaint Colour);
	static const TCHAR* PaintName(ERDPaint Colour);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") int32 Number = 1;
	static constexpr float HalfX = 230.0f;
	static constexpr float HalfY = 270.0f;

private:
	UFUNCTION() void OnRep_Walls();

	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Walls;
	UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Coats;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LampShade;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Lamp;
	UPROPERTY() TObjectPtr<class UMaterialInterface> PaintBase;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShadeCoat;

	UPROPERTY(ReplicatedUsing = OnRep_Walls) TArray<ERDPaint> WallPaint;
	UPROPERTY(Replicated) bool bLampOn = true;
	UPROPERTY(Replicated) bool bLampBroken = false;
	UPROPERTY(Replicated) bool bCold = false;
	float FlickerFor = 0.0f;
};
