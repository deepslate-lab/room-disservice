#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDStalker.generated.h"

class ARDPlayer;

/** The Previous Manager. Only comes out when the power is off, and only moves while nobody is looking. */
UCLASS()
class ROOMDISSERVICE_API ARDStalker : public AActor
{
	GENERATED_BODY()

public:
	ARDStalker();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool IsHunting() const { return bHunting; }
	/** Host only. */
	bool IsWatched() const;
	int32 GetCatches() const { return Catches; }

private:
	void HideFarAway();
	void Catch(ARDPlayer* Who);

	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Eyes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Solid;
	UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
	UPROPERTY(Replicated) bool bHunting = false;
	double WakeAt = 0.0;
	double WarnAt = 0.0;
	int32 Catches = 0;
};
