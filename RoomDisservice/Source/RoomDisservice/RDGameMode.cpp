#include "RDGameMode.h"
#include "RDController.h"
#include "RDControls.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDMic.h"
#include "RDPad.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "RDVoice.h"
#include "RoomDisservice.h"
#include "RDSelfTest.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TriggerBox.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

ARDGameMode::ARDGameMode()
{
	DefaultPawnClass = ARDPlayer::StaticClass();
	HUDClass = ARDHUD::StaticClass();
	GameStateClass = ARDHotel::StaticClass();
	PlayerControllerClass = ARDController::StaticClass();
}

void ARDGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (FParse::Param(FCommandLine::Get(), TEXT("RoomSelfTest")))
	{
		GetWorld()->SpawnActor<ARDSelfTest>();
	}
	// For speed checks: seven colleagues and every guest in view. 1 = lights on, 2 = power cut with everybody's torch on.
	int32 Busy = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("RoomBusy="), Busy))
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, Busy]
		{
			ARDHotel* Hotel = GetGameState<ARDHotel>();
			if (Hotel->IsLobby())
			{
				Hotel->StartPhase(ERDPhase::Prep);
			}
			Hotel->StartPhase(ERDPhase::Night);
			for (int32 i = 0; i < 7; ++i)
			{
				if (ARDPlayer* Extra = GetWorld()->SpawnActor<ARDPlayer>(FVector(700 + 130 * (i % 4), -250 + 160 * (i / 4), 95), FRotator(0, 50 * i, 0)))
				{
					Extra->SetStaffNumber(static_cast<uint8>(i + 1));
				}
			}
			UE_LOG(LogRoom, Display, TEXT("Busy test with %d guests"), Hotel->GetGuests().Num());
			for (int32 i = 0; i < Hotel->GetGuests().Num(); ++i)
			{
				Hotel->GetGuests()[i]->ReturnFrom(FVector(800 + 180 * (i % 5), 250 + 170 * (i / 5), 5), true);
			}
			Hotel->SetPower(Busy != 2, nullptr);
			FTimerHandle Later;
			GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [Busy] { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Shots/busy%d.png"), Busy), true, false); }), 5.0f, false);
		}), 3.0f, false);
	}
}

AActor* ARDGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<AActor*> Starts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
	}
	Starts.Sort([](const AActor& A, const AActor& B) { return A.GetName() < B.GetName(); });
	return Starts.IsEmpty() ? Super::ChoosePlayerStart_Implementation(Player) : Starts[NextStart++ % Starts.Num()];
}

void ARDGameMode::RestartPlayer(AController* NewPlayer)
{
	Super::RestartPlayer(NewPlayer);
	if (ARDPlayer* Staff = NewPlayer ? Cast<ARDPlayer>(NewPlayer->GetPawn()) : nullptr)
	{
		// The first colour nobody is wearing, so somebody who drops out and comes back is still Blue.
		uint8 Number = 0;
		auto IsTaken = [this, Staff](uint8 Wanted)
		{
			for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
			{
				if (*It != Staff && It->GetController() && It->GetStaffNumber() == Wanted)
				{
					return true;
				}
			}
			return false;
		};
		while (IsTaken(Number))
		{
			++Number;
		}
		Staff->SetStaffNumber(Number);
		if (ARDController* Boss = Cast<ARDController>(NewPlayer))
		{
			Boss->IntroduceStaff();
		}
	}
}

void ARDHUD::Line(const FString& Text, float Y, const FLinearColor& Colour, float Size)
{
	UFont* Font = GEngine->GetMediumFont();
	const float Scale = Size * FMath::Max(0.8f, Canvas->ClipY / 720.0f);
	float Width = 0.0f;
	float Height = 0.0f;
	GetTextSize(Text, Width, Height, Font, Scale);
	const float X = (Canvas->ClipX - Width) * 0.5f;
	DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), X + 1.5f, Y + 1.5f, Font, Scale);
	DrawText(Text, Colour, X, Y, Font, Scale);
}

void ARDHUD::DrawHUD()
{
	Super::DrawHUD();
	if (Canvas)
	{
		DrawFps();
	}
	const ARDPlayer* Me = Cast<ARDPlayer>(GetOwningPawn());
	if (!Me || !Canvas)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);

	DrawFloating(Me);
	if (ARDHotel::IsWalk())
	{
		// The map builder leaves a labelled box in every room.
		const FVector Feet = Me->GetActorLocation();
		FString Place = TEXT("In between");
		for (TActorIterator<ATriggerBox> It(GetWorld()); It; ++It)
		{
			const FVector Away = (Feet - It->GetActorLocation()).GetAbs();
			const FVector Half = It->GetActorScale3D() * 100.0;
			if (It->Tags.Num() > 1 && Away.X < Half.X && Away.Y < Half.Y && Away.Z < Half.Z)
			{
				Place = It->Tags[1].ToString();
				// The gallery hangs inside the lobby, so take the first room that is not the lobby.
				if (!Place.StartsWith(TEXT("Lobby")))
				{
					break;
				}
			}
		}
		Line(Place, H * 0.04f, Yellow, 1.4f);
		Line(TEXT("Just looking round. Nothing is saved and nobody is coming. Esc for the menu."), H * 0.95f, Cream, 0.8f);
	}
	else
	{
		DrawHotel(Me);
	}
	if (Me->IsHiding())
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, 0.0f, W, H * 0.36f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), 0.0f, H * 0.54f, W, H * 0.46f);
		Line(FString::Printf(TEXT("You are hidden. Do not breathe.    %s: get out"), *URDControls::Name(ERDButton::Use)), H * 0.72f, Yellow, 1.2f);
	}
	else if (Me->Grab->IsPinned())
	{
		Line(TEXT("Hot wash, 1400 spin. Please hold."), H * 0.72f, Yellow, 1.3f);
	}
	else if (Me->Grab->IsHeld())
	{
		Line(FString::Printf(TEXT("You are being carried!  Mash %s to wriggle free"), *URDControls::Name(ERDButton::Jump)), H * 0.72f, Yellow, 1.3f);
	}
	else if (Me->GetCarried())
	{
		// Things in our hands can be used on things in front of us.
		const ARDProp* Held = Cast<ARDProp>(Me->GetCarried()->GetOwner());
		const ARDFixture* Near = Cast<ARDFixture>(Me->FindUsable());
		if (Held && Near)
		{
			Line(FString::Printf(TEXT("%s: %s"), *URDControls::Name(ERDButton::Use), *Near->Hint(Me)), H * 0.56f, Cream);
		}
		if (Held && !Held->Dish.IsEmpty())
		{
			Line(Held->Dish.Look(), H * 0.80f, FLinearColor(0.75f, 0.92f, 1.0f), 0.9f);
		}
		FVector Spot;
		const bool bFits = Me->FindPlace(Me->GetControlRotation().Vector(), Spot);
		Line(FString::Printf(TEXT("%s: %s      Hold %s: throw"), *URDControls::Name(ERDButton::Grab), bFits ? TEXT("place it here") : TEXT("put down"), *URDControls::Name(ERDButton::Throw)), H * 0.84f, bFits ? Yellow : Cream);
		if (bFits)
		{
			DrawRect(Yellow, W * 0.5f - 9.0f, H * 0.5f + 7.0f, 18.0f, 3.0f);
		}
		const float Charge = Me->GetCharge();
		if (Charge > 0.0f)
		{
			const float Long = W * 0.2f;
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), (W - Long) * 0.5f - 2.0f, H * 0.62f - 2.0f, Long + 4.0f, 14.0f);
			DrawRect(FMath::Lerp(Cream, FLinearColor(1.0f, 0.15f, 0.05f), Charge), (W - Long) * 0.5f, H * 0.62f, Long * Charge, 10.0f);
		}
	}
	else if (!Me->IsTumbling() && !Me->IsStunned())
	{
		const URDGrabbable* Target = Me->FindTarget();
		const FLinearColor Dot = Target ? Yellow : FLinearColor(1.0f, 1.0f, 1.0f, 0.6f);
		const float Size = Target ? 8.0f : 4.0f;
		DrawRect(Dot, (W - Size) * 0.5f, (H - Size) * 0.5f, Size, Size);
		if (const AActor* Usable = Me->FindUsable())
		{
			const ARDFixture* Fixture = Cast<ARDFixture>(Usable);
			DrawRect(Yellow, (W - 8.0f) * 0.5f, (H - 8.0f) * 0.5f, 8.0f, 8.0f);
			Line(FString::Printf(TEXT("%s: %s"), *URDControls::Name(ERDButton::Use), Fixture ? *Fixture->Hint(Me) : Usable->IsA<ARDPlayer>() ? TEXT("punch Gary (he says he is fine with it)") : TEXT("check in this guest")), H * 0.56f, Cream);
		}
		else if (Target)
		{
			Line(FString::Printf(TEXT("%s: %s"), *URDControls::Name(ERDButton::Grab), Target->GetOwner()->IsA<ARDPlayer>() ? TEXT("pick up your colleague") : TEXT("pick up")), H * 0.56f, Cream);
		}
	}
	if (GetWorld()->GetTimeSeconds() < 25.0)
	{
		Line(FString::Printf(TEXT("Move: %s     Jump: %s     Grab: %s     Throw: hold %s     Scream: %s     Smoke: %s     Settings: %s%s"), *URDControls::Name(ERDButton::Move), *URDControls::Name(ERDButton::Jump),
			*URDControls::Name(ERDButton::Grab), *URDControls::Name(ERDButton::Throw), *URDControls::Name(ERDButton::Scream), *URDControls::Name(ERDButton::Smoke), *URDControls::Name(ERDButton::Menu), URDControls::Me().Voice == 0 ? TEXT("") : *FString::Printf(TEXT("     Talk: %s     Radio: %s"), *URDControls::Name(ERDButton::Talk), *URDControls::Name(ERDButton::Radio))), H * 0.93f, Cream, 0.85f);
	}
	int32 OnAir = 0;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (It->Voice && It->Voice->IsOnRadio())
		{
			DrawText(FString::Printf(TEXT("[radio] %s"), *It->StaffName()), Yellow, 14.0f, H * (0.86f + 0.03f * OnAir++), GEngine->GetMediumFont(), FMath::Max(0.8f, H / 720.0f) * 0.9f);
		}
	}
	if (const ARDHotel* Hotel = ARDHotel::Get(this))
	{
		if (!Hotel->GameText().IsEmpty())
		{
			Line(Hotel->GameText(), H * 0.13f, Yellow, 1.2f);
		}
		if (!Hotel->IsLobby() && Hotel->IsOpen() && !Hotel->HasPower())
		{
			const float Long = W * 0.10f;
			const float Full = Me->GetBattery();
			DrawText(FString::Printf(TEXT("Torch (%s)"), *URDControls::Name(ERDButton::Torch)), Cream, W * 0.88f, H * 0.905f, GEngine->GetMediumFont(), FMath::Max(0.8f, H / 720.0f) * 0.8f);
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), W * 0.88f - 2.0f, H * 0.935f - 2.0f, Long + 4.0f, 14.0f);
			DrawRect(Full < 0.22f ? FLinearColor(1.0f, 0.15f, 0.05f) : FLinearColor(1.0f, 0.9f, 0.5f), W * 0.88f, H * 0.935f, Long * Full, 10.0f);
		}
	}
	DrawPanel();
	DrawMenu();
}

void ARDHUD::Wrapped(const FString& Text, float Y, const FLinearColor& Colour, float Size)
{
	// Break long reviews into lines of about 70 letters.
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "));
	FString Row;
	for (const FString& Word : Words)
	{
		if (Row.Len() + Word.Len() > 70)
		{
			Line(Row, Y, Colour, Size);
			Y += Canvas->ClipY * 0.035f;
			Row.Reset();
		}
		Row += (Row.IsEmpty() ? TEXT("") : TEXT(" ")) + Word;
	}
	Line(Row, Y, Colour, Size);
}

void ARDHUD::DrawHotel(const ARDPlayer* Me)
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (!Hotel || !Hotel->IsOpen())
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Scale = FMath::Max(0.8f, H / 720.0f);
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);
	const FLinearColor Red(1.0f, 0.2f, 0.12f);
	UFont* Font = GEngine->GetMediumFont();
	const int32 Left = FMath::CeilToInt(Hotel->TimeLeft());
	const ERDPhase Phase = Hotel->GetPhase();
	if (Phase == ERDPhase::Lobby)
	{
		DrawLobby(Me);
		return;
	}
	const FString Clock = Phase == ERDPhase::Morning ? FString(TEXT("Morning")) : FString::Printf(TEXT("%s   %d:%02d"), Phase == ERDPhase::Prep ? TEXT("Get ready") : TEXT("Night shift"), Left / 60, Left % 60);
	Line(FString::Printf(TEXT("Night %d   %s      $%d  (rent $%d)      %.1f stars"), Hotel->GetNight(), *Clock, Hotel->GetMoney(), Hotel->GetRent(), Hotel->GetRating()), 8.0f, Cream, 1.15f);
	if (Phase != ERDPhase::Morning && Hotel->GetGoal() != ERDGoal::None)
	{
		Line(FString::Printf(TEXT("Tonight's goal: %s ($%d)%s"), *Hotel->GoalText(), Hotel->GoalReward(), Hotel->GetContract() == ERDContract::None ? TEXT("") : *FString::Printf(TEXT("      Contract: %s, tips x%.1f"), *ARDHotel::ContractName(Hotel->GetContract()), ARDHotel::ContractPay(Hotel->GetContract()))), H * 0.060f, FLinearColor(0.75f, 0.92f, 1.0f), 0.85f);
	}
	if (Hotel->IsNewsFresh())
	{
		Line(Hotel->GetNews(), H * 0.09f, Yellow, 1.1f);
	}

	else if (Phase == ERDPhase::Morning)
	{
		Line(TEXT("No hurry. Shop on the reception computer, then ring the desk bell to end the shift"), H * 0.09f, Yellow, 0.95f);
	}
	else if (Hotel->GetTwist() != ERDTwist::None)
	{
		Line(ARDHotel::TwistText(Hotel->GetTwist()), H * 0.09f, FLinearColor(0.6f, 0.75f, 1.0f), 0.85f);
	}

	// The booking list, or tonight's orders.
	if (Phase != ERDPhase::Morning)
	{
		float Y = H * 0.16f;
		DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.88f), 6.0f, Y - 5.0f, (330.0f) * Scale, ((Phase == ERDPhase::Prep ? 56.0f : 38.0f) + 22.0f * Hotel->GetGuests().Num()) * Scale);
		DrawText(Phase == ERDPhase::Prep ? TEXT("TONIGHT'S BOOKINGS") : TEXT("GUESTS"), Yellow, 14.0f, Y, Font, Scale);
		Y += 24.0f * Scale;
		for (const ARDGhost* Guest : Hotel->GetGuests())
		{
			if (!Guest || !Guest->GetRoom())
			{
				continue;
			}
			const FString Place = Guest->Where()->Label();
			FString Text;
			FLinearColor Colour = Cream;
			if (Phase == ERDPhase::Prep)
			{
				const ERDWant Wish = Guest->FirstWish();
				const bool bReady = Guest->IsRoomReady();
				Text = FString::Printf(TEXT("%s  %s %s%s"), *Place, *Guest->GuestName(), *ARDGhost::WantText(Wish), bReady ? TEXT("  - done") : TEXT(""));
				Colour = bReady ? FLinearColor(0.4f, 1.0f, 0.4f) : Cream;
			}
			else
			{
				switch (Guest->GetState())
				{
				case ERDGuestState::Away: Text = FString::Printf(TEXT("%s  %s is on the way"), *Place, *Guest->GuestName()); Colour = FLinearColor(0.6f, 0.6f, 0.6f); break;
				case ERDGuestState::AtDesk: Text = FString::Printf(TEXT("Reception  %s wants to check in"), *Guest->GuestName()); Colour = Yellow; break;
				case ERDGuestState::Waiting:
				{
					const float Patience = Guest->PatienceLeft();
					Text = FString::Printf(TEXT("%s  %s %s  %d"), *Place, *Guest->GuestName(), *Guest->OrderText(), FMath::CeilToInt(Patience));
					Colour = Patience < 15.0f ? Red : Yellow;
					break;
				}
				case ERDGuestState::Possessing: Text = FString::Printf(TEXT("%s is inside one of you"), *Guest->GuestName()); Colour = Red; break;
				case ERDGuestState::Tantrum: Text = FString::Printf(TEXT("%s  %s is furious"), *Place, *Guest->GuestName()); Colour = Red; break;
				default: Text = FString::Printf(TEXT("%s  %s is happy"), *Place, *Guest->GuestName()); Colour = FLinearColor(0.4f, 1.0f, 0.4f); break;
				}
			}
			DrawText(Text, Colour, 14.0f, Y, Font, Scale * 0.9f);
			Y += 22.0f * Scale;
		}
		if (Phase == ERDPhase::Prep)
		{
			DrawText(TEXT("Throw paint buckets at walls. Ring the desk bell when ready."), FLinearColor(0.7f, 0.7f, 0.7f), 14.0f, Y, Font, Scale * 0.8f);
		}
	}

	// How to do what the guest in front of us wants.
	for (const ARDGhost* Guest : Hotel->GetGuests())
	{
		if (Guest && Guest->GetState() == ERDGuestState::Waiting && FVector::Dist(Guest->GetActorLocation(), Me->GetActorLocation()) < 430.0f)
		{
			const FString How = ARDGhost::WantHint(Guest->GetWant());
			if (!How.IsEmpty())
			{
				Line(How, H * 0.78f, FLinearColor(0.75f, 0.92f, 1.0f), 0.95f);
				if (Guest->GetProgress() > 0.01f)
				{
					DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), W * 0.4f, H * 0.755f, W * 0.2f, 10.0f);
					DrawRect(FLinearColor(0.4f, 1.0f, 0.5f), W * 0.4f, H * 0.755f, W * 0.2f * Guest->GetProgress(), 10.0f);
				}
			}
			break;
		}
	}
	if (Me->IsPossessed())
	{
		const float Pulse = 0.10f + 0.05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0);
		const float Edge = H * 0.07f;
		const FLinearColor Purple(0.35f, 0.0f, 0.45f, Pulse * 4.0f);
		DrawRect(Purple, 0.0f, 0.0f, Edge, H);
		DrawRect(Purple, W - Edge, 0.0f, Edge, H);
		Line(FString::Printf(TEXT("YOU ARE POSSESSED  (%d)   Tell nobody."), FMath::CeilToInt(Me->PossessionLeft())), H * 0.66f, FLinearColor(0.85f, 0.4f, 1.0f), 1.3f);
		Line(FString::Printf(TEXT("Secret job: %s"), *Me->SecretJobText()), H * 0.72f, FLinearColor(0.85f, 0.6f, 1.0f), 1.05f);
	}
	if (Me->IsDead())
	{
		Line(FString::Printf(TEXT("YOU ARE DEAD  (%d)"), FMath::CeilToInt(Me->DeathLeft())), H * 0.66f, FLinearColor(0.6f, 0.9f, 1.0f), 1.3f);
		Line(TEXT("You are now a ghost bellhop. A colleague can carry you to the medical bay."), H * 0.72f, FLinearColor(0.75f, 0.9f, 1.0f), 1.0f);
	}
	const URDGrabbable* InHand = Me->GetCarried();
	const ARDProp* Thing = InHand ? Cast<ARDProp>(InHand->GetOwner()) : nullptr;
	const ARDRoom* Room = Hotel->RoomAt(Me->GetActorLocation());
	if (Thing && Thing->Kind == ERDPropKind::Bulb && Room && Room->IsLampBroken())
	{
		Line(FString::Printf(TEXT("%s: fix the lamp"), *URDControls::Name(ERDButton::Use)), H * 0.56f, Yellow);
	}
}

void ARDHUD::DrawLobby(const ARDPlayer* Me)
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Scale = FMath::Max(0.8f, H / 720.0f);
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);
	const FLinearColor Green(0.4f, 1.0f, 0.4f);
	const FLinearColor Grey(0.7f, 0.7f, 0.7f);
	UFont* Font = GEngine->GetMediumFont();
	Line(FString::Printf(TEXT("The hotel is CLOSED      Next: night %d      $%d  (rent $%d)"), Hotel->ShownNight(), Hotel->GetMoney(), Hotel->GetRent()), 8.0f, Cream, 1.15f);
	if (Hotel->IsNewsFresh())
	{
		Line(Hotel->GetNews(), H * 0.09f, Yellow, 1.1f);
	}
	else
	{
		Line(TEXT("Uniforms are in the locker room, supplies and contracts on the reception computer. Turn the sign by the front door to start."), H * 0.09f, Yellow, 0.95f);
	}

	TArray<const ARDPlayer*> People;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (It->IsStaff())
		{
			People.Add(*It);
		}
	}
	People.Sort([](const ARDPlayer& A, const ARDPlayer& B) { return A.GetStaffNumber() < B.GetStaffNumber(); });
	int32 Ready = 0;
	const float Row = 25.0f * Scale;
	const float Wide = 300.0f * Scale;
	const float X = W - Wide - 8.0f;
	float Y = H * 0.16f;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.88f), X, Y - 5.0f, Wide, Row * (People.Num() + 2) + 14.0f);
	DrawText(TEXT("TONIGHT'S STAFF"), Yellow, X + 10.0f, Y, Font, Scale);
	Y += Row;
	for (const ARDPlayer* Each : People)
	{
		Ready += Each->IsReady();
		DrawRect(FLinearColor(0.6f, 0.6f, 0.6f), X + 10.0f, Y + 1.0f, 18.0f * Scale, 18.0f * Scale);
		DrawRect(ARDPlayer::UniformColour(Each->GetStaffNumber()), X + 11.0f, Y + 2.0f, 18.0f * Scale - 2.0f, 18.0f * Scale - 2.0f);
		DrawText(Each->StaffName(), Each == Me ? Yellow : Cream, X + 36.0f * Scale, Y, Font, Scale * 0.95f);
		DrawText(ARDPlayer::UniformName(Each->GetStaffNumber()), Grey, X + 160.0f * Scale, Y, Font, Scale * 0.8f);
		DrawText(Each->IsReady() ? TEXT("ready") : TEXT("..."), Each->IsReady() ? Green : Grey, X + 245.0f * Scale, Y, Font, Scale * 0.9f);
		Y += Row;
	}
	DrawText(FString::Printf(TEXT("%s: %s   (%d of %d ready)"), *URDControls::Name(ERDButton::Ready), Me->IsReady() ? TEXT("not ready") : TEXT("ready"), Ready, People.Num()), Ready == People.Num() ? Green : Cream, X + 10.0f, Y + 4.0f, Font, Scale * 0.85f);

	const float Count = Hotel->Countdown();
	if (Count >= 0.0f)
	{
		Line(TEXT("OPENING IN"), H * 0.24f, Yellow, 1.6f);
		Line(FString::FromInt(FMath::CeilToInt(Count)), H * 0.29f, FLinearColor(1.0f, 0.3f, 0.15f), 4.0f);
	}
}

void ARDHUD::DrawFloating(const ARDPlayer* Me)
{
	auto Label = [this, Me](const FVector& At, const FString& Text, const FLinearColor& Colour, float Range)
	{
		const FVector Eye = Me->GetPawnViewLocation();
		if (Text.IsEmpty() || FVector::Dist(At, Eye) > Range)
		{
			return;
		}
		const FVector Screen = Project(At);
		FHitResult Hit;
		FCollisionObjectQueryParams Solid(ECC_WorldStatic);
		if (Screen.Z <= 0.0 || GetWorld()->LineTraceSingleByObjectType(Hit, Eye, At, Solid))
		{
			return;
		}
		const float Scale = FMath::Max(0.75f, Canvas->ClipY / 720.0f);
		float Wide = 0.0f;
		float Tall = 0.0f;
		GetTextSize(Text, Wide, Tall, GEngine->GetMediumFont(), Scale);
		const float X = FMath::Clamp(static_cast<float>(Screen.X) - Wide * 0.5f, 5.0f, FMath::Max(5.0f, Canvas->ClipX - Wide - 5.0f));
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), X - 4.0f, Screen.Y - Tall - 2.0f, Wide + 8.0f, Tall + 4.0f);
		DrawText(Text, Colour, X, Screen.Y - Tall, GEngine->GetMediumFont(), Scale);
	};
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		// Once the sign says open, you have to remember who wears what.
		const ARDHotel* Hotel = ARDHotel::Get(this);
		if (*It != Me && (!It->IsStaff() || !Hotel || !Hotel->IsOpen() || Hotel->IsLobby()))
		{
			Label(It->GetActorLocation() + FVector(0, 0, 110), It->IsDead() ? It->StaffName() + TEXT(" (dead)") : It->StaffName(), FLinearColor(0.9f, 0.9f, 0.9f), 1200.0f);
		}
	}
	for (TActorIterator<ARDGhost> It(GetWorld()); It; ++It)
	{
		if (!It->IsHidden())
		{
			Label(It->GetActorLocation() + FVector(0, 0, 235), It->Speech(), FLinearColor(0.65f, 0.9f, 1.0f), 800.0f);
		}
	}
}

void ARDHUD::DrawFps()
{
	SmoothFrame = FMath::Lerp(SmoothFrame, FMath::Max(0.001f, static_cast<float>(FApp::GetDeltaTime())), 0.05f);
	if (!URDControls::Me().bShowFps)
	{
		return;
	}
	const int32 Fps = FMath::RoundToInt(1.0f / SmoothFrame);
	const FLinearColor Colour = Fps >= 50 ? FLinearColor(0.3f, 1.0f, 0.3f) : Fps >= 28 ? FLinearColor(1.0f, 0.8f, 0.1f) : FLinearColor(1.0f, 0.2f, 0.1f);
	DrawText(FString::Printf(TEXT("%d fps"), Fps), Colour, Canvas->ClipX - 75.0f * FMath::Max(0.8f, Canvas->ClipY / 720.0f), 8.0f, GEngine->GetMediumFont(), FMath::Max(0.8f, Canvas->ClipY / 720.0f));
}

void ARDHUD::DrawMenu()
{
	ARDController* Boss = Cast<ARDController>(GetOwningPlayerController());
	if (!Boss || !Boss->IsMenuOpen())
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);
	const float Scale = FMath::Max(0.8f, H / 720.0f);
	const float Left = W * 0.27f;
	const float Right = W * 0.73f;
	const float Top = H * 0.185f;
	const float Tall = H * 0.0355f;
	DrawRect(FLinearColor(0.02f, 0.01f, 0.03f, 0.9f), W * 0.24f, H * 0.11f, W * 0.52f, H * 0.77f);
	Line(TEXT("STAFF NOTICE BOARD"), H * 0.135f, Yellow, 1.4f);

	float MouseX = -1.0f;
	float MouseY = -1.0f;
	Boss->GetMousePosition(MouseX, MouseY);
	int32 Hover = -1;
	int32 Side = 0;
	const float ArrowL = W * 0.505f;
	const float ArrowR = W * 0.70f;
	const URDControls& Mine = URDControls::Me();
	int32 Place = 0;
	for (int32 i = 0; i < static_cast<int32>(ERDSetting::Count); ++i)
	{
		if (!Boss->ShowsRow(i))
		{
			continue;
		}
		const ERDSetting Which = static_cast<ERDSetting>(i);
		const float Y = Top + Tall * Place++;
		if (MouseX > Left && MouseX < Right && MouseY >= Y && MouseY < Y + Tall)
		{
			Hover = i;
			Side = MouseX < W * 0.5f ? 0 : MouseX < (ArrowL + ArrowR) * 0.5f ? -1 : 1;
		}
		const bool bChosen = i == Boss->GetRow();
		if (bChosen)
		{
			DrawRect(FLinearColor(0.35f, 0.05f, 0.06f, 0.9f), Left, Y, Right - Left, Tall);
		}
		DrawText(Mine.Title(Which), bChosen ? Yellow : Cream, Left + 12.0f, Y + Tall * 0.2f, GEngine->GetMediumFont(), Scale);
		const bool bInvite = Which == ERDSetting::Invite;
		const FString Value = bInvite ? FString(Boss->CanInvite() ? TEXT("opens Steam") : TEXT("needs \"Play with Steam\"")) : Mine.Value(Which);
		if (!Value.IsEmpty())
		{
			if (const URDMic* Mic = Which == ERDSetting::ShoutLevel && Mine.bMic ? URDMic::Get(GetWorld()) : nullptr)
			{
				// A live level bar, with a mark where a scream begins.
				const float BarX = W * 0.585f;
				const float BarW = W * 0.105f;
				const bool bLoud = Mic->Level() >= URDMic::Needed();
				DrawRect(FLinearColor(0.1f, 0.1f, 0.12f), BarX, Y + Tall * 0.3f, BarW, Tall * 0.4f);
				DrawRect(bLoud ? FLinearColor(1.0f, 0.2f, 0.1f) : FLinearColor(0.2f, 0.8f, 0.3f), BarX, Y + Tall * 0.3f, BarW * Mic->Level(), Tall * 0.4f);
				DrawRect(Yellow, BarX + BarW * URDMic::Needed(), Y + Tall * 0.15f, 2.0f, Tall * 0.7f);
			}
			DrawText(Value, bChosen ? Yellow : Cream, W * 0.53f, Y + Tall * 0.2f, GEngine->GetMediumFont(), Scale);
			if (!bInvite)
			{
				const FLinearColor Hot(1.0f, 0.35f, 0.15f);
				DrawText(TEXT("<"), Hover == i && Side < 0 ? Hot : bChosen ? Yellow : Cream, ArrowL, Y + Tall * 0.12f, GEngine->GetMediumFont(), Scale * 1.25f);
				DrawText(TEXT(">"), Hover == i && Side > 0 ? Hot : bChosen ? Yellow : Cream, ArrowR, Y + Tall * 0.12f, GEngine->GetMediumFont(), Scale * 1.25f);
			}
		}
	}
	Boss->SetHover(Hover, Side);
	Line(Mine.Pad == ERDPad::Keyboard ? TEXT("Arrows or mouse to choose. Click < to lower and > to raise.") : TEXT("D-pad to choose and change."), H * 0.835f, FLinearColor(0.7f, 0.7f, 0.7f), 0.8f);
	if (const URDPad* Hands = URDPad::Get(GetWorld()))
	{
		Line(Hands->Seen(), H * 0.858f, FLinearColor(0.7f, 0.7f, 0.7f), 0.8f);
	}
}
