#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "RDPad.generated.h"

/** What a controller is doing at one moment. */
struct FRDPadState
{
	/** Left and right stick, -1 to 1, up and right are positive. Triggers 0 to 1. */
	float Axes[6] = {};
	/** One bit per entry of the Buttons list in the .cpp file. */
	uint32 Buttons = 0;
};

/**
 * PlayStation controllers, read straight from Windows so that players need not install anything.
 * Xbox controllers come in through Unreal's own XInput plugin. This only keeps an eye on whether one is there.
 */
UCLASS()
class ROOMDISSERVICE_API URDPad : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(URDPad, STATGROUP_Tickables); }

	static const URDPad* Get(const UObject* Near);
	/** For the settings menu: which controller the game can see. */
	FString Seen() const;

	/** Turns the bytes a PlayStation controller sends into buttons and sticks. False if they are something else. */
	static bool Read(const uint8* Bytes, int32 Count, bool bDualSense, FRDPadState& Out);
	/** Sends the differences to the game as button presses. */
	void Feed(const FRDPadState& Now);

private:
	TSharedPtr<class FRDPadReader> Reader;
	FRDPadState Last;
	double NextRepeat[32] = {};
	double NextLook = 0.0;
	bool bXbox = false;
	bool bSony = false;
};
