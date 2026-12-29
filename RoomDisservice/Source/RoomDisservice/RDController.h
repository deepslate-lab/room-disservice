#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RDControls.h"
#include "RDController.generated.h"

/** Things that fill the screen and are clicked, besides the settings. */
enum class ERDPanel : uint8 { None, Report, Computer, Meeting };

/** What a click on a panel means. The number of the thing is added on top. */
namespace ERDClick
{
	enum Type : int32 { Close = 1, Tab = 100, Upgrade = 200, Goods = 300, Contract = 400, Vote = 500 };
}

struct FRDSpot
{
	float X = 0.0f, Y = 0.0f, Wide = 0.0f, Tall = 0.0f;
	int32 Id = 0;
	bool Has(float PX, float PY) const { return PX >= X && PX < X + Wide && PY >= Y && PY < Y + Tall; }
};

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
	/** The menu tells us which line the mouse is over, or -1, and whether it is on the lower (-1) or higher (1) arrow. */
	void SetHover(int32 Line, int32 Side = 0);

	ERDPanel GetPanel() const { return Panel; }
	int32 GetPage() const { return Page; }
	void OpenPanel(ERDPanel Which, int32 NewPage = 0);
	void ClosePanel();
	/** The panel being drawn says what can be clicked on it. */
	void SetSpots(const TArray<FRDSpot>& NewSpots);
	/** Which clickable thing is chosen, by mouse or by controller. */
	int32 GetChosen() const { return Spots.IsValidIndex(Spot) ? Spots[Spot].Id : 0; }
	void Click(int32 Id);
	virtual void PlayerTick(float DeltaTime) override;
	/** Opens the reception computer on the player's own screen. */
	UFUNCTION(Client, Reliable) void ClientOpenComputer();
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
	UFUNCTION(Server, Reliable) void ServerIntroduce(const FString& Wanted, uint8 Uniform, FRDLook Outfit, int32 Shifts, bool bCrown);
	/** Buying, ordering, signing and voting: the host decides whether it is allowed. */
	UFUNCTION(Server, Reliable) void ServerClick(int32 Id);
	bool bIntroduced = false;
	FString MyName;
	uint8 MyUniform = 255;
	FRDLook MyLook;
	int32 MyShifts = 0;
	bool bMyCrown = false;
	void Choose(int32 Direction);

	bool bMenuOpen = false;
	int32 Row = 0;
	int32 Hover = -1;
	int32 HoverSide = 0;

	bool PanelKey(const FInputKeyEventArgs& Params);
	void FreeMouse(bool bFree);
	ERDPanel Panel = ERDPanel::None;
	int32 Page = 0;
	int32 Spot = 0;
	TArray<FRDSpot> Spots;
	float OldMouseX = -1.0f;
	float OldMouseY = -1.0f;
	/** The last morning report and meeting we have been shown. -1 until we know the hotel. */
	int32 SeenReport = -1;
	int32 SeenMeeting = -1;
};
