#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDLobby.generated.h"

class UStaticMeshComponent;

/** A basketball hoop for luggage, and for colleagues. Sits on a wall, facing +X. */
UCLASS()
class ROOMDISSERVICE_API ARDHoop : public AActor
{
	GENERATED_BODY()

public:
	ARDHoop();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	FVector Middle() const;

	static constexpr float Radius = 48.0f;

private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
	/** Where everything was a moment ago, to see what drops through. */
	TMap<TWeakObjectPtr<AActor>, FVector> Before;
};

/** A mirror that really works, but only while somebody on this computer stands near it. Faces +X. */
UCLASS()
class ROOMDISSERVICE_API ARDMirror : public AActor
{
	GENERATED_BODY()

public:
	ARDMirror();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Glass;
	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> Eye;
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> Picture;
	UPROPERTY() TObjectPtr<UMaterialInterface> Silver;
	UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
	double NextLook = 0.0;
};

/** The screen at reception. Shows one camera after another, but only while somebody on this computer looks at it. Faces +X. */
UCLASS()
class ROOMDISSERVICE_API ARDMonitor : public AActor
{
	GENERATED_BODY()

public:
	ARDMonitor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** How many pictures it has taken, for tests. */
	int32 GetShots() const { return Shots; }

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Box;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Glass;
	UPROPERTY() TObjectPtr<class UTextRenderComponent> Words;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Eye;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Picture;
	UPROPERTY() TObjectPtr<UMaterialInterface> Silver;
	UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
	double NextLook = 0.0;
	int32 Shots = 0;
};
