#include "RDController.h"
#include "RoomDisservice.h"
#include "RDBot.h"
#include "RDControls.h"
#include "RDInvites.h"
#include "RDFixture.h"
#include "RDHotel.h"
#include "EngineUtils.h"
#include "RDPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ARDController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		if (FParse::Param(FCommandLine::Get(), TEXT("RoomBot")))
		{
			NewObject<URDBot>(this)->RegisterComponent();
		}
		if (!FParse::Param(FCommandLine::Get(), TEXT("windowed")))
		{
			URDControls::Me().ApplyWindow();
		}
		if (!IsTitle())
		{
			URDControls& Mine = URDControls::Me();
			FString Who;
			FParse::Value(FCommandLine::Get(), TEXT("RoomName="), Who);
			const bool bSelfTest = FParse::Param(FCommandLine::Get(), TEXT("RoomSelfTest"));
			if (Who.IsEmpty() && !URDControls::IsTest())
			{
				if (Mine.PlayerName.IsEmpty())
				{
					Mine.PlayerName = URDControls::SillyName();
					Mine.Remember();
				}
				Who = Mine.PlayerName;
			}
			ServerIntroduce(Who, URDControls::IsTest() ? 255 : Mine.Uniform, bSelfTest ? FRDLook() : URDControls::IsTest() ? FRDLook::Random() : Mine.GetLook(), URDControls::IsTest() ? 0 : Mine.Shifts, !URDControls::IsTest() && Mine.bCrown);
		}
		// Tests choose their own quality.
		if (!FParse::Param(FCommandLine::Get(), TEXT("RoomSelfTest")))
		{
			URDControls::Me().ApplyGraphics();
			// For SettingsTest.ps1: 1 changes and saves two settings, 2 only reports them.
			int32 Settings = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("RoomSettings="), Settings))
			{
				if (Settings == 1)
				{
					URDControls::Me().Change(ERDSetting::MouseSpeed, 1);
					URDControls::Me().Change(ERDSetting::Pad, 1);
				}
				UE_LOG(LogRoom, Display, TEXT("SETTINGS %d: mouse %s, buttons %s"), Settings, *URDControls::Me().Value(ERDSetting::MouseSpeed), *URDControls::Me().Value(ERDSetting::Pad));
			}
		}
	}
}

void ARDController::ServerIntroduce_Implementation(const FString& Wanted, uint8 Uniform, FRDLook Outfit, int32 Shifts, bool bCrown)
{
	if (!bIntroduced)
	{
		bIntroduced = true;
		MyName = Wanted.Left(40);
		MyUniform = Uniform;
		MyLook = Outfit;
		MyShifts = FMath::Clamp(Shifts, 0, 100000);
		bMyCrown = bCrown;
		IntroduceStaff();
	}
}

void ARDController::IntroduceStaff()
{
	if (ARDPlayer* Staff = bIntroduced ? Cast<ARDPlayer>(GetPawn()) : nullptr)
	{
		Staff->SetCareer(MyShifts, bMyCrown);
		Staff->Introduce(MyName, MyUniform, MyLook);
	}
}

bool ARDController::ShowsRow(int32 Line) const
{
	const ERDSetting Which = static_cast<ERDSetting>(Line);
	return !IsTitle() || (Which != ERDSetting::Invite && Which != ERDSetting::Leave && Which != ERDSetting::Quit);
}

void ARDController::SetMenuOpen(bool bOpen)
{
	bMenuOpen = bOpen;
	Row = 0;
	Hover = -1;
	FlushPressedKeys();
	FreeMouse(bOpen || IsTitle() || Panel != ERDPanel::None);
}

void ARDController::FreeMouse(bool bFree)
{
	SetShowMouseCursor(bFree);
	if (bFree)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void ARDController::SetHover(int32 Line, int32 Side)
{
	HoverSide = Side;
	// Only follow the mouse when it moves to another line, so it does not fight the arrow keys.
	if (Line != Hover)
	{
		Hover = Line;
		if (Line >= 0)
		{
			Row = Line;
		}
	}
}

bool ARDController::CanInvite() const
{
	const URDInvites* Invites = GetGameInstance()->GetSubsystem<URDInvites>();
	return Invites && Invites->IsReady();
}

void ARDController::Choose(int32 Direction)
{
	const ERDSetting Which = static_cast<ERDSetting>(Row);
	if (Which == ERDSetting::Resume)
	{
		SetMenuOpen(false);
	}
	else if (Which == ERDSetting::Invite)
	{
		if (URDInvites* Invites = GetGameInstance()->GetSubsystem<URDInvites>())
		{
			Invites->Invite();
		}
	}
	else if (Which == ERDSetting::Leave)
	{
		SetMenuOpen(false);
		if (URDInvites* Invites = GetGameInstance()->GetSubsystem<URDInvites>())
		{
			Invites->Leave();
		}
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/Title")));
	}
	else if (Which == ERDSetting::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
	else
	{
		URDControls::Me().Change(Which, Direction);
	}
}

bool ARDController::InputKey(const FInputKeyEventArgs& Params)
{
	const FKey Key = Params.Key;
	const bool bPressed = Params.Event == IE_Pressed;
	const bool bAgain = bPressed || Params.Event == IE_Repeat;
	if (!bMenuOpen && Panel != ERDPanel::None)
	{
		return PanelKey(Params);
	}
	if (bPressed && (Key == EKeys::Escape || Key == EKeys::F1 || Key == EKeys::Gamepad_Special_Right))
	{
		SetMenuOpen(!bMenuOpen);
		return true;
	}
	if (!bMenuOpen)
	{
		return Super::InputKey(Params);
	}
	const int32 Rows = static_cast<int32>(ERDSetting::Count);
	const bool bButtonRow = Row == static_cast<int32>(ERDSetting::Resume) || Row == static_cast<int32>(ERDSetting::Invite) || Row == static_cast<int32>(ERDSetting::Leave) || Row == static_cast<int32>(ERDSetting::Quit);
	if (bAgain && (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up))
	{
		do { Row = (Row + Rows - 1) % Rows; } while (!ShowsRow(Row));
	}
	else if (bAgain && (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down))
	{
		do { Row = (Row + 1) % Rows; } while (!ShowsRow(Row));
	}
	else if (bAgain && !bButtonRow && (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left || Key == EKeys::RightMouseButton))
	{
		Choose(-1);
	}
	else if (bAgain && !bButtonRow && (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right))
	{
		Choose(1);
	}
	else if (bPressed && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom))
	{
		Choose(1);
	}
	else if (bPressed && Key == EKeys::LeftMouseButton && Hover >= 0 && !bButtonRow)
	{
		// The left arrow lowers, the right arrow raises, and the words only choose the line.
		if (HoverSide != 0)
		{
			Choose(HoverSide);
		}
	}
	else if (bPressed && Key == EKeys::LeftMouseButton && Hover >= 0)
	{
		Choose(1);
	}
	else if (bPressed && Key == EKeys::Gamepad_FaceButton_Right)
	{
		SetMenuOpen(false);
	}
	// While the menu is open nothing reaches the game.
	return true;
}

// ---------------------------------------------------------------- Panels: the report, the computer and the staff meeting

void ARDController::OpenPanel(ERDPanel Which, int32 NewPage)
{
	Panel = Which;
	Page = NewPage;
	Spot = 0;
	Spots.Reset();
	FlushPressedKeys();
	FreeMouse(Which != ERDPanel::None || bMenuOpen || IsTitle());
}

void ARDController::ClosePanel()
{
	OpenPanel(ERDPanel::None);
}

void ARDController::ClientOpenComputer_Implementation()
{
	OpenPanel(ERDPanel::Computer);
}

void ARDController::SetSpots(const TArray<FRDSpot>& NewSpots)
{
	const int32 Was = GetChosen();
	Spots = NewSpots;
	const int32 Still = Spots.IndexOfByPredicate([Was](const FRDSpot& Each) { return Each.Id == Was; });
	Spot = Still != INDEX_NONE ? Still : FMath::Clamp(Spot, 0, FMath::Max(0, Spots.Num() - 1));
	float X = -1.0f;
	float Y = -1.0f;
	if (GetMousePosition(X, Y) && (X != OldMouseX || Y != OldMouseY))
	{
		OldMouseX = X;
		OldMouseY = Y;
		const int32 Under = Spots.IndexOfByPredicate([X, Y](const FRDSpot& Each) { return Each.Has(X, Y); });
		if (Under != INDEX_NONE)
		{
			Spot = Under;
		}
	}
}

void ARDController::Click(int32 Id)
{
	if (Id == ERDClick::Close)
	{
		ClosePanel();
	}
	else if (Id >= ERDClick::Tab && Id < ERDClick::Upgrade)
	{
		Page = Id - ERDClick::Tab;
	}
	else if (Id > 0)
	{
		ServerClick(Id);
	}
}

void ARDController::ServerClick_Implementation(int32 Id)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	ARDPlayer* Me = Cast<ARDPlayer>(GetPawn());
	if (!Hotel || !Me || !Hotel->IsOpen())
	{
		return;
	}
	const int32 Which = Id % 100;
	if (Id < ERDClick::Vote)
	{
		bool bNear = false;
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
		{
			bNear |= It->Kind == ERDFixtureKind::Computer && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 600.0;
		}
		if (!bNear)
		{
			return;
		}
	}
	switch (Id / 100 * 100)
	{
	case ERDClick::Upgrade: if (Which < static_cast<int32>(ERDUpgrade::Count)) { Hotel->Buy(static_cast<ERDUpgrade>(Which), Me); } break;
	case ERDClick::Goods: if (Which < static_cast<int32>(ERDGoods::Count)) { Hotel->Order(static_cast<ERDGoods>(Which), Me); } break;
	case ERDClick::Contract: if (Which < static_cast<int32>(ERDContract::Count)) { Hotel->Sign(static_cast<ERDContract>(Which), Me); } break;
	case ERDClick::Vote: Hotel->Vote(Me, static_cast<uint8>(Which)); break;
	default: break;
	}
}

bool ARDController::PanelKey(const FInputKeyEventArgs& Params)
{
	const FKey Key = Params.Key;
	const bool bPressed = Params.Event == IE_Pressed;
	const bool bAgain = bPressed || Params.Event == IE_Repeat;
	const int32 Many = FMath::Max(1, Spots.Num());
	if (bPressed && (Key == EKeys::Escape || Key == EKeys::F1 || Key == EKeys::Gamepad_Special_Right || Key == EKeys::Gamepad_FaceButton_Right))
	{
		ClosePanel();
	}
	else if (bAgain && (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Up || Key == EKeys::Gamepad_LeftStick_Left))
	{
		Spot = (Spot + Many - 1) % Many;
	}
	else if (bAgain && (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Down || Key == EKeys::Gamepad_LeftStick_Right))
	{
		Spot = (Spot + 1) % Many;
	}
	else if (bPressed && Key == EKeys::LeftMouseButton)
	{
		float X = -1.0f;
		float Y = -1.0f;
		GetMousePosition(X, Y);
		if (const FRDSpot* Under = Spots.FindByPredicate([X, Y](const FRDSpot& Each) { return Each.Has(X, Y); }))
		{
			Click(Under->Id);
		}
	}
	else if (bPressed && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::E || Key == EKeys::Gamepad_FaceButton_Bottom))
	{
		Click(GetChosen());
	}
	return true;
}

void ARDController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (!IsLocalController() || IsTitle() || !Hotel || !Hotel->HasActorBegunPlay())
	{
		return;
	}
	if (SeenReport < 0)
	{
		// Somebody who has just walked in does not need yesterday's news.
		SeenReport = Hotel->GetReportNumber();
		SeenMeeting = Hotel->GetMeetingNumber();
	}
	static const bool bRobot = FParse::Param(FCommandLine::Get(), TEXT("RoomBot")) || FString(FCommandLine::Get()).Contains(TEXT("RoomSpeed="));
	if (Hotel->GetReportNumber() != SeenReport)
	{
		SeenReport = Hotel->GetReportNumber();
		if (!bRobot)
		{
			OpenPanel(ERDPanel::Report);
		}
	}
	if (Hotel->IsMeeting() && Hotel->GetMeetingNumber() != SeenMeeting)
	{
		SeenMeeting = Hotel->GetMeetingNumber();
		OpenPanel(ERDPanel::Meeting);
	}
	else if (Panel == ERDPanel::Meeting && !Hotel->IsMeeting())
	{
		ClosePanel();
	}
}
