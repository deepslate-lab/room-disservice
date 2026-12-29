#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RDBot.generated.h"

/** Plays badly on purpose, through the same buttons as a person. For testing: start the game with -RoomBot. */
UCLASS()
class ROOMDISSERVICE_API URDBot : public UActorComponent
{
	GENERATED_BODY()

public:
	URDBot();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void PickTarget();
	/** With -RoomTour: walks a fixed route through every part of the hotel and reports where it gets stuck. */
	void Tour(class APlayerController* Boss, class ARDPlayer* Me);
	int32 Stop = 0;
	int32 Stuck = 0;
	double StopSince = 0.0;
	bool bPictured = false;

	TWeakObjectPtr<AActor> Target;
	double NextIdea = 0.0;
	double NextPress = 0.0;
	double NextReport = 0.0;
	bool bCharging = false;
	int32 Presses = 0;
	int32 Grabs = 0;
	int32 Throws = 0;
	float Sideways = 0.0f;
};
