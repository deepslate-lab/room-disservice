#include "RDController.h"
#include "RoomDisservice.h"
#include "RDBot.h"
#include "RDControls.h"
#include "RDInvites.h"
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
			ServerIntroduce(Who, URDControls::IsTest() ? 255 : Mine.Uniform, bSelfTest ? FRDLook() : URDControls::IsTest() ? FRDLook::Random() : Mine.GetLook());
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

void ARDController::ServerIntroduce_Implementation(const FString& Wanted, uint8 Uniform, FRDLook Outfit)
{
	if (!bIntroduced)
	{
		bIntroduced = true;
		MyName = Wanted.Left(40);
		MyUniform = Uniform;
		MyLook = Outfit;
		IntroduceStaff();
	}
}

void ARDController::IntroduceStaff()
{
	if (ARDPlayer* Staff = bIntroduced ? Cast<ARDPlayer>(GetPawn()) : nullptr)
	{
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
	SetShowMouseCursor(bOpen || IsTitle());
	if (bOpen || IsTitle())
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

void ARDController::SetHover(int32 Line)
{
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
	else if (bPressed && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom || (Key == EKeys::LeftMouseButton && Hover >= 0)))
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
