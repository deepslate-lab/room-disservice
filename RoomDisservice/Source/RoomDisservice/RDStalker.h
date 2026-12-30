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
	/** The second one: small, red-eyed, and it only comes for people who look at it. Host only. */
	void BecomeTwin() { bTwin = true; ForceNetUpdate(); }
	bool IsTwin() const { return bTwin; }
	/** Host only: stands in front of somebody for a moment and is gone. False if there is no room. */
	bool Glimpse(ARDPlayer* Who);
	/** Host only. */
	bool IsWatched(ARDPlayer** By = nullptr) const;
	int32 GetCatches() const { return Catches; }

private:
	void HideFarAway();
	void Catch(ARDPlayer* Who);

	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Eyes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Solid;
	UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
	UPROPERTY(Replicated) bool bHunting = false;
	UPROPERTY(Replicated) bool bTwin = false;
	UPROPERTY(Replicated) bool bGlimpse = false;
	double GlimpseEnds = 0.0;
	double NextStep = 0.0;
	double NextBreath = 0.0;
	/** How long it has been after the same person. It gets faster. */
	float Anger = 0.0f;
	double WakeAt = 0.0;
	double WarnAt = 0.0;
	int32 Catches = 0;
};
