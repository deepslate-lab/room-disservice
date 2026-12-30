#include "RDTitle.h"
#include "RoomDisservice.h"
#include "RDControls.h"
#include "RDHotel.h"
#include "RDInvites.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

bool URDViewport::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character)
{
	if (ARDController* Boss = GetWorld() ? Cast<ARDController>(GetWorld()->GetFirstPlayerController()) : nullptr)
	{
		Boss->Typed(Character);
	}
	return Super::InputChar(InViewport, ControllerId, Character);
}

ARDTitleMode::ARDTitleMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ARDTitleController::StaticClass();
	HUDClass = ARDTitleHUD::StaticClass();
	// Only for the music.
	GameStateClass = ARDHotel::StaticClass();
}

void ARDTitleMode::BeginPlay()
{
	Super::BeginPlay();
	if (!FParse::Param(FCommandLine::Get(), TEXT("RoomTitleTest")))
	{
		return;
	}
	// Presses the buttons by itself, takes pictures, and ends in the hotel.
	auto After = [this](float When, TFunction<void(ARDTitleController*)> What)
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, What]
		{
			if (ARDTitleController* Boss = Cast<ARDTitleController>(GetWorld()->GetFirstPlayerController()))
			{
				What(Boss);
			}
		}), When, false);
	};
	auto Shot = [](const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("RoomShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Shots/%s.png"), Name), true, false);
		}
	};
	auto Say = [](bool bGood, const TCHAR* What) { UE_LOG(LogRoom, Display, TEXT("ROOMTEST %s %s"), bGood ? TEXT("PASS") : TEXT("FAIL"), What); };
	After(2.0f, [Shot](ARDTitleController*) { Shot(TEXT("t1_title")); });
	After(3.0f, [Shot](ARDTitleController* Boss)
	{
		Boss->Pick(ERDTitleRow::Name);
		for (int32 i = 0; i < 20; ++i) { Boss->Typed(TEXT('\b')); }
		for (const TCHAR Letter : FString(TEXT("Mop<Queen>!"))) { Boss->Typed(Letter); }
		Shot(TEXT("t2_name"));
	});
	After(4.0f, [Say](ARDTitleController* Boss)
	{
		Boss->Finish(true);
		Say(URDControls::Me().PlayerName == TEXT("MopQueen"), TEXT("a typed name is kept, without odd characters"));
		Boss->Pick(ERDTitleRow::Name);
		for (int32 i = 0; i < 20; ++i) { Boss->Typed(TEXT('\b')); }
		Boss->Finish(true);
		Say(!URDControls::Me().PlayerName.IsEmpty(), TEXT("an empty name is refused"));
		Boss->Pick(ERDTitleRow::Settings);
		Say(Boss->IsMenuOpen(), TEXT("the settings open from the title screen"));
	});
	After(5.0f, [Shot](ARDTitleController*) { Shot(TEXT("t3_settings")); });
	After(6.0f, [](ARDTitleController* Boss) { Boss->SetMenuOpen(false); Boss->Pick(ERDTitleRow::Join); });
	After(7.0f, [Shot](ARDTitleController*) { Shot(TEXT("t4_join")); });
	After(8.0f, [Say](ARDTitleController* Boss)
	{
		Say(Boss->Editing() == ARDTitleController::EBox::Address, TEXT("join asks for an address"));
		Boss->Finish(false);
		Boss->Pick(ERDTitleRow::Host);
	});
}

void ARDTitleController::BeginPlay()
{
	Super::BeginPlay();
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
	SetShowMouseCursor(true);
	URDControls& Mine = URDControls::Me();
	if (Mine.PlayerName.IsEmpty())
	{
		// Everybody gets a silly name until they pick their own.
		Mine.PlayerName = URDControls::SillyName();
		Mine.Remember();
	}
}

void ARDTitleController::SetTitleHover(int32 Line)
{
	if (Line != TitleHover)
	{
		TitleHover = Line;
		if (Line >= 0)
		{
			TitleRow = Line;
		}
	}
}

void ARDTitleController::Go(const FString& Where, const FString& Options)
{
	bLeaving = true;
	// One frame later, so "Opening..." is on the screen while everything loads.
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, Where, Options]
	{
		if (Options.IsEmpty())
		{
			ClientTravel(Where, TRAVEL_Absolute);
			// The engine comes back here by itself when nobody answers.
			FTimerHandle Later;
			GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this] { bLeaving = false; }), 70.0f, false);
		}
		else
		{
			UGameplayStatics::OpenLevel(this, FName(*Where), true, Options);
		}
	}), 0.2f, false);
}

void ARDTitleController::Pick(ERDTitleRow Which)
{
	TitleRow = static_cast<int32>(Which);
	switch (Which)
	{
	case ERDTitleRow::Name: Box = EBox::Name; Draft = URDControls::Me().PlayerName; break;
	case ERDTitleRow::Host: Go(TEXT("/Game/Maps/Hotel5"), TEXT("listen")); break;
	case ERDTitleRow::Join: Box = EBox::Address; Draft = URDControls::Me().LastAddress; break;
	case ERDTitleRow::Settings: SetMenuOpen(true); break;
	case ERDTitleRow::Quit: UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); break;
	default: break;
	}
}

void ARDTitleController::Typed(TCHAR Letter)
{
	if (Box == EBox::None || bLeaving)
	{
		return;
	}
	if (Letter == TEXT('\b'))
	{
		Draft.LeftChopInline(1);
	}
	else if (Box == EBox::Name)
	{
		if ((FChar::IsAlnum(Letter) || Letter == TEXT(' ') || Letter == TEXT('-')) && Draft.Len() < 14)
		{
			Draft.AppendChar(Letter);
		}
	}
	else if ((FChar::IsAlnum(Letter) || Letter == TEXT('.') || Letter == TEXT(':') || Letter == TEXT('-')) && Draft.Len() < 60)
	{
		Draft.AppendChar(Letter);
	}
}

void ARDTitleController::Finish(bool bKeep)
{
	const EBox Was = Box;
	Box = EBox::None;
	URDControls& Mine = URDControls::Me();
	if (!bKeep)
	{
		return;
	}
	if (Was == EBox::Name)
	{
		const FString Clean = URDControls::CleanName(Draft);
		if (!Clean.IsEmpty())
		{
			Mine.PlayerName = Clean;
			Mine.Remember();
		}
	}
	else if (Was == EBox::Address && !Draft.IsEmpty())
	{
		Mine.LastAddress = Draft;
		Mine.Remember();
		Go(Draft, FString());
	}
}

bool ARDTitleController::InputKey(const FInputKeyEventArgs& Params)
{
	const FKey Key = Params.Key;
	const bool bPressed = Params.Event == IE_Pressed;
	const bool bAgain = bPressed || Params.Event == IE_Repeat;
	if (bLeaving)
	{
		return true;
	}
	if (IsMenuOpen())
	{
		return Super::InputKey(Params);
	}
	if (Box != EBox::None)
	{
		if (bPressed && (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom))
		{
			Finish(true);
		}
		else if (bPressed && (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right))
		{
			Finish(false);
		}
		else if (bPressed && Key == EKeys::Gamepad_FaceButton_Top && Box == EBox::Name)
		{
			// No keyboard at hand: roll another silly one.
			Draft = URDControls::SillyName();
		}
		else if (bPressed && Key == EKeys::LeftMouseButton)
		{
			// Clicking elsewhere keeps a name, but does not set off for an address.
			Finish(Box == EBox::Name);
		}
		else if (bPressed && Key == EKeys::V && (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl)))
		{
			FString Pasted;
			FPlatformApplicationMisc::ClipboardPaste(Pasted);
			for (const TCHAR Letter : Pasted.Left(80))
			{
				Typed(Letter);
			}
		}
		if (Key == EKeys::LeftControl || Key == EKeys::RightControl)
		{
			// Lets the engine remember that Ctrl is down.
			Super::InputKey(Params);
		}
		return true;
	}
	const int32 Rows = static_cast<int32>(ERDTitleRow::Count);
	if (bAgain && (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up))
	{
		TitleRow = (TitleRow + Rows - 1) % Rows;
	}
	else if (bAgain && (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down))
	{
		TitleRow = (TitleRow + 1) % Rows;
	}
	else if (bPressed && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_Special_Right || (Key == EKeys::LeftMouseButton && TitleHover >= 0)))
	{
		Pick(static_cast<ERDTitleRow>(TitleRow));
	}
	else if (bPressed && (Key == EKeys::Escape || Key == EKeys::F1))
	{
		SetMenuOpen(true);
	}
	return true;
}

ARDTitleHUD::ARDTitleHUD()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Found(TEXT("/Game/UI/Title"));
	Picture = Found.Object;
}

void ARDTitleHUD::DrawHUD()
{
	AHUD::DrawHUD();
	ARDTitleController* Boss = Cast<ARDTitleController>(GetOwningPlayerController());
	if (!Canvas || !Boss)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);
	DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, H);
	if (Picture)
	{
		// Fills the screen on any shape of monitor, cutting off a little where it must.
		const float Grow = FMath::Max(W / Picture->GetSizeX(), H / Picture->GetSizeY());
		const float Wide = Picture->GetSizeX() * Grow;
		const float High = Picture->GetSizeY() * Grow;
		DrawTexture(Picture, (W - Wide) * 0.5f, (H - High) * 0.5f, Wide, High, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Opaque);
	}
	DrawFps();
	const URDInvites* Invites = GetGameInstance()->GetSubsystem<URDInvites>();
	const FString Trouble = Invites ? Invites->Trouble() : FString();
	if (!Trouble.IsEmpty())
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), 0.0f, H * 0.02f, W, H * 0.06f);
		Line(Trouble, H * 0.032f, FLinearColor(1.0f, 0.4f, 0.3f), 1.2f);
	}
	if (Boss->IsLeaving())
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), 0.0f, H * 0.86f, W, H * 0.09f);
		Line(TEXT("Finding your uniform..."), H * 0.885f, Yellow, 1.5f);
		return;
	}
	if (Boss->IsMenuOpen())
	{
		DrawMenu();
		return;
	}
	// One strip along the bottom, where the picture has nothing important.
	float MouseX = -1.0f;
	float MouseY = -1.0f;
	Boss->GetMousePosition(MouseX, MouseY);
	const URDControls& Mine = URDControls::Me();
	UFont* Font = GEngine->GetMediumFont();
	const float Scale = FMath::Max(0.8f, H / 720.0f) * 1.15f;
	const FString Caret = FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 1.0) < 0.5 ? TEXT("_") : TEXT(" ");
	const bool bNaming = Boss->Editing() == ARDTitleController::EBox::Name;
	const FString Words[] = { FString::Printf(TEXT("Name: %s"), bNaming ? *(Boss->Text() + Caret) : *Mine.PlayerName), TEXT("Host"), TEXT("Join"), TEXT("Settings"), TEXT("Quit") };
	const float Share[] = { 0.32f, 0.15f, 0.15f, 0.15f, 0.12f };
	const float Gap = W * 0.012f;
	const float Tall = H * 0.075f;
	const float Y = H * 0.87f;
	DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 0.72f), 0.0f, Y - H * 0.025f, W, H);
	float X = (W - W * 0.89f - Gap * 4.0f) * 0.5f;
	int32 Hover = -1;
	for (int32 i = 0; i < 5; ++i)
	{
		const float Wide = W * Share[i];
		if (MouseX >= X && MouseX < X + Wide && MouseY >= Y && MouseY < Y + Tall)
		{
			Hover = i;
		}
		const bool bChosen = i == Boss->GetTitleRow();
		DrawRect(bChosen ? Yellow : FLinearColor(0.25f, 0.16f, 0.05f), X - 2.0f, Y - 2.0f, Wide + 4.0f, Tall + 4.0f);
		DrawRect(bChosen ? FLinearColor(0.42f, 0.04f, 0.05f) : FLinearColor(0.10f, 0.02f, 0.03f), X, Y, Wide, Tall);
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Words[i], TextW, TextH, Font, Scale);
		DrawText(Words[i], bChosen ? Yellow : Cream, i == 0 ? X + Gap : X + (Wide - TextW) * 0.5f, Y + (Tall - TextH) * 0.5f, Font, Scale);
		X += Wide + Gap;
	}
	Boss->SetTitleHover(Hover);
	const bool bPadUser = Mine.Pad != ERDPad::Keyboard;
	if (Boss->Editing() == ARDTitleController::EBox::Address)
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.03f, 0.94f), W * 0.2f, H * 0.34f, W * 0.6f, H * 0.32f);
		Line(TEXT("JOIN A FRIEND"), H * 0.37f, Yellow, 1.4f);
		Line(TEXT("Same Wi-Fi: type the host's address, then press Enter"), H * 0.44f, Cream);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f), W * 0.3f, H * 0.49f, W * 0.4f, H * 0.055f);
		Line(Boss->Text() + Caret, H * 0.502f, FLinearColor::White, 1.1f);
		Line(Boss->CanInvite() ? TEXT("Over the internet: accept your friend's Steam invite instead") : TEXT("Over the internet: start the game with \"Play with Steam\" and accept an invite"), H * 0.575f, FLinearColor(0.7f, 0.8f, 1.0f), 0.85f);
		Line(TEXT("Esc: back"), H * 0.615f, FLinearColor(0.6f, 0.6f, 0.6f), 0.85f);
	}
	else if (bNaming)
	{
		Line(bPadUser ? TEXT("Type your name.   Top button: another silly name   Bottom button: done") : TEXT("Type your name, then press Enter"), H * 0.955f, Cream, 0.85f);
	}
}
