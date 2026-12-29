#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RDController.h"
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
	/** In RDScreens.cpp. */
	void DrawPanel();
	void DrawReport(const class ARDHotel* Hotel, const ARDPlayer* Me);
	void DrawComputer(const ARDHotel* Hotel, int32 Page);
	void DrawMeeting(const ARDHotel* Hotel, const ARDPlayer* Me);
	void DrawStars(float Rating, float X, float Y, float Size);
	void Portrait(const ARDPlayer* Who, float X, float Y, float Size, bool bGood);
	void Button(const FString& Text, float X, float Y, float Wide, float Tall, int32 Id, const FLinearColor& Colour, bool bDull = false);
	float Print(const FString& Text, float X, float Y, const FLinearColor& Colour, float Size);
	float PrintWrapped(const FString& Text, float X, float Y, float Wide, const FLinearColor& Colour, float Size);
	TArray<FRDSpot> Spots;
	void Wrapped(const FString& Text, float Y, const FLinearColor& Colour, float Size);
	void DrawFps();
	void Line(const FString& Text, float Y, const FLinearColor& Colour, float Size = 1.0f);

	float SmoothFrame = 0.016f;
};
