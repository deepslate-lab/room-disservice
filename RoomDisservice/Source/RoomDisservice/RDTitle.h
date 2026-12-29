#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameModeBase.h"
#include "RDController.h"
#include "RDGameMode.h"
#include "RDTitle.generated.h"

/** Passes typed letters on to our controller, so names can be typed on any keyboard. */
UCLASS()
class ROOMDISSERVICE_API URDViewport : public UGameViewportClient
{
	GENERATED_BODY()

public:
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
};

UENUM()
enum class ERDTitleRow : uint8 { Name, Host, Join, Settings, Quit, Count };

/** Steers the title screen. */
UCLASS()
class ROOMDISSERVICE_API ARDTitleController : public ARDController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	virtual void Typed(TCHAR Letter) override;
	virtual bool IsTitle() const override { return true; }

	enum class EBox : uint8 { None, Name, Address };
	EBox Editing() const { return Box; }
	const FString& Text() const { return Draft; }
	int32 GetTitleRow() const { return TitleRow; }
	void SetTitleHover(int32 Line);
	bool IsLeaving() const { return bLeaving; }
	void Pick(ERDTitleRow Which);
	void Finish(bool bKeep);

private:
	void Go(const FString& Where, const FString& Options);

	EBox Box = EBox::None;
	FString Draft;
	int32 TitleRow = 1;
	int32 TitleHover = -1;
	bool bLeaving = false;
};

/** The big picture with the buttons on top. */
UCLASS()
class ROOMDISSERVICE_API ARDTitleHUD : public ARDHUD
{
	GENERATED_BODY()

public:
	ARDTitleHUD();
	virtual void DrawHUD() override;

private:
	UPROPERTY() TObjectPtr<class UTexture2D> Picture;
};

UCLASS()
class ROOMDISSERVICE_API ARDTitleMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARDTitleMode();
	virtual void BeginPlay() override;
};
