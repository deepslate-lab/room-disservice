#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RDGameMode.generated.h"

UCLASS()
class ROOMDISSERVICE_API ARDGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARDGameMode();
	virtual void BeginPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

private:
	int32 NextStart = 0;
};

/** Crosshair, what the buttons do right now, and the throw power bar. */
UCLASS()
class ROOMDISSERVICE_API ARDHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	void DrawMenu();
	void DrawHotel(const class ARDPlayer* Me);
	void DrawFloating(const ARDPlayer* Me);
	void DrawLobby(const ARDPlayer* Me);
	void DrawReviews();
	void Wrapped(const FString& Text, float Y, const FLinearColor& Colour, float Size);
	void DrawFps();
	void Line(const FString& Text, float Y, const FLinearColor& Colour, float Size = 1.0f);

	float SmoothFrame = 0.016f;
};
