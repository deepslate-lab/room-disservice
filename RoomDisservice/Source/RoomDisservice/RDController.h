#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RDControls.h"
#include "RDController.generated.h"

/** Opens the settings menu and steers it with keyboard, mouse or controller. */
UCLASS()
class ROOMDISSERVICE_API ARDController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	bool IsMenuOpen() const { return bMenuOpen; }
	void SetMenuOpen(bool bOpen);
	int32 GetRow() const { return Row; }
	/** The menu tells us which line the mouse is over, or -1. */
	void SetHover(int32 Line);
	/** False when the game was started without Steam. */
	bool CanInvite() const;
	/** A letter from the keyboard. */
	virtual void Typed(TCHAR Letter) {}
	virtual bool IsTitle() const { return false; }
	/** Some lines make no sense on the title screen. */
	bool ShowsRow(int32 Line) const;
	/** Host only: tells our player who we are, once we have both a player and a name. */
	void IntroduceStaff();

private:
	UFUNCTION(Server, Reliable) void ServerIntroduce(const FString& Wanted, uint8 Uniform, FRDLook Outfit);
	bool bIntroduced = false;
	FString MyName;
	uint8 MyUniform = 255;
	FRDLook MyLook;
	void Choose(int32 Direction);

	bool bMenuOpen = false;
	int32 Row = 0;
	int32 Hover = -1;
};
