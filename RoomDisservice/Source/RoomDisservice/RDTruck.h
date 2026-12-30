#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTruck.generated.h"

/** The delivery truck. Every computer works out where it is from the hotel's clock. */
UCLASS()
class ROOMDISSERVICE_API ARDTruck : public AActor
{
	GENERATED_BODY()

public:
	ARDTruck();
	virtual void Tick(float DeltaSeconds) override;
	static constexpr float DriveIn = 4.0f;
	static constexpr float Stay = 9.0f;

private:
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Body;
	double NextBump = 0.0;
	bool bWasMoving = false;
};
