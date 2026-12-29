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

	/** A place in this room, wherever it is and whichever way it faces. The door is at -Y. */
	FVector Inside(const FVector& Local) const { return GetActorTransform().TransformPosition(Local); }
	/** Not bought yet: the door is shut. */
	bool IsClosed() const { return bClosed; }
	/** Host only. Anybody still in there is put outside. */
	void SetClosed(bool bNew);
	bool Contains(const FVector& Point) const;
	/** The colour of the whole room, or plain if the walls do not match. */
	ERDPaint WallColour() const;
	ERDPaint WallPainted(int32 Index) const { return WallPaint[Index]; }
	/** Turned down by hand, or because the boiler is dead. */
	bool IsCold() const;
	bool IsLampBroken() const { return bLampBroken; }
	bool IsBright() const;
	int32 GetNumber() const { return Number; }
	static constexpr int32 GymNumber = 21;
	static constexpr int32 SpaNumber = 22;
	static constexpr int32 BarNumber = 23;
	/** The gym, the spa and the bar are rooms too, but nobody books them first. */
	bool IsAmenity() const { return Number >= GymNumber; }
	/** "Room 3" or "The spa". */
	FString Label() const;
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
	UFUNCTION() void OnRep_Closed();
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Shutter;
	UPROPERTY(ReplicatedUsing = OnRep_Closed) bool bClosed = false;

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
