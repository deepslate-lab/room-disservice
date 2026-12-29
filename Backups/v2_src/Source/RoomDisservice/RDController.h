#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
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

private:
	void Choose(int32 Direction);

	bool bMenuOpen = false;
	int32 Row = 0;
	int32 Hover = -1;
};
