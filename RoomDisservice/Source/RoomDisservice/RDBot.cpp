#include "RDBot.h"
#include "RDController.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RoomDisservice.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

URDBot::URDBot()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URDBot::PickTarget()
{
	const APlayerController* Boss = Cast<APlayerController>(GetOwner());
	const AActor* Me = Boss->GetPawn();
	TArray<AActor*> Ideas;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const bool bFun = It->IsA<ARDProp>() || It->IsA<ARDFixture>() || It->IsA<ARDPlayer>() || (It->IsA<ARDGhost>() && !It->IsHidden());
		if (bFun && *It != Me && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 1200.0f)
		{
			Ideas.Add(*It);
		}
	}
	Target = Ideas.IsEmpty() ? nullptr : Ideas[FMath::RandRange(0, Ideas.Num() - 1)];
	Sideways = FMath::FRandRange(-0.8f, 0.8f);
}

void URDBot::Tour(APlayerController* Boss, ARDPlayer* Me)
{
	struct FStop { const TCHAR* Name; FVector Feet; };
	static const FStop Old[] =
	{
		{ TEXT("lobby"), FVector(700, 0, 0) }, { TEXT("corridor"), FVector(-350, 0, 0) }, { TEXT("kitchen"), FVector(-400, -300, 0) }, { TEXT("kitchen door"), FVector(-400, -640, 0) }, { TEXT("dining room"), FVector(-330, -900, 0) },
		{ TEXT("dining room east"), FVector(330, -900, 0) }, { TEXT("back landing"), FVector(605, -800, 0) }, { TEXT("lobby again"), FVector(605, -600, 0) }, { TEXT("bar door"), FVector(995, -600, 0) }, { TEXT("bar"), FVector(995, -950, 0) }, { TEXT("out of the bar"), FVector(995, -600, 0) },
		{ TEXT("gym door"), FVector(960, 600, 0) }, { TEXT("gym"), FVector(960, 900, 0) }, { TEXT("out of the gym"), FVector(960, 600, 0) }, { TEXT("front door"), FVector(1100, 0, 0) }, { TEXT("porch"), FVector(1400, 0, 0) }, { TEXT("back in"), FVector(1100, 0, 0) }, { TEXT("past the bar"), FVector(850, -560, 0) },
		{ TEXT("to back stairs"), FVector(605, -600, 0) }, { TEXT("back landing"), FVector(605, -790, 0) }, { TEXT("stairs up"), FVector(522, -850, 0) }, { TEXT("top of back stairs"), FVector(522, -1505, 340) }, { TEXT("round the rail"), FVector(690, -1505, 340) },
		{ TEXT("back hall"), FVector(690, -900, 340) }, { TEXT("upstairs corridor"), FVector(605, 0, 340) }, { TEXT("room 4"), FVector(230, 0, 340) }, { TEXT("in room 4"), FVector(230, 400, 340) }, { TEXT("out"), FVector(230, 0, 340) },
		{ TEXT("lounge door"), FVector(1000, 0, 340) }, { TEXT("lounge"), FVector(1000, -350, 340) }, { TEXT("out"), FVector(1000, 0, 340) }, { TEXT("linen door"), FVector(-100, 0, 340) }, { TEXT("linen"), FVector(-60, -350, 340) }, { TEXT("out"), FVector(-100, 0, 340) },
		{ TEXT("west door"), FVector(-1225, 0, 340) }, { TEXT("west hall"), FVector(-1225, -300, 340) }, { TEXT("west landing"), FVector(-1445, -440, 340) }, { TEXT("top of west stairs"), FVector(-1450, -615, 340) }, { TEXT("bottom of west stairs"), FVector(-860, -615, 0) },
		{ TEXT("west room"), FVector(-900, -250, 0) }, { TEXT("cellar stairs"), FVector(-1475, -250, 0) }, { TEXT("top step"), FVector(-1470, -430, 0) }, { TEXT("storage"), FVector(-910, -430, -350) }, { TEXT("laundry"), FVector(-700, -330, -350) }, { TEXT("past the washer"), FVector(-400, -330, -350) }, { TEXT("spa door"), FVector(-400, -600, -350) }, { TEXT("spa"), FVector(-400, -900, -350) }, { TEXT("out of the spa"), FVector(-400, -600, -350) }, { TEXT("laundry middle"), FVector(-350, -250, -350) }, { TEXT("laundry east"), FVector(-60, -60, -350) },
		{ TEXT("boiler room"), FVector(210, -60, -350) }, { TEXT("cellar door"), FVector(210, -640, -350) }, { TEXT("cellar"), FVector(330, -900, -350) }, { TEXT("cellar end"), FVector(340, -1490, -350) }, { TEXT("bottom of back stairs"), FVector(690, -1500, -350) },
		{ TEXT("up again"), FVector(690, -830, 0) }, { TEXT("lobby"), FVector(605, -500, 0) }, { TEXT("lobby west"), FVector(200, 0, 0) }, { TEXT("medical bay door"), FVector(-1210, 0, 0) }, { TEXT("medical bay"), FVector(-1210, 350, 0) }, { TEXT("out"), FVector(-1210, 0, 0) }, { TEXT("room 1 door"), FVector(-250, 0, 0) }, { TEXT("room 1"), FVector(-250, 400, 0) },
		// Back up the stairs, and down the laundry chute.
		{ TEXT("out"), FVector(-250, 0, 0) }, { TEXT("lobby"), FVector(200, 0, 0) }, { TEXT("past the desk"), FVector(560, -20, 0) }, { TEXT("to back stairs"), FVector(605, -600, 0) }, { TEXT("back landing"), FVector(605, -790, 0) }, { TEXT("stairs up"), FVector(522, -850, 0) },
		{ TEXT("top of back stairs"), FVector(522, -1505, 340) }, { TEXT("round the rail"), FVector(690, -1505, 340) }, { TEXT("back hall"), FVector(690, -900, 340) }, { TEXT("upstairs corridor"), FVector(605, 0, 340) }, { TEXT("linen door"), FVector(-100, 0, 340) },
		{ TEXT("by the chute"), FVector(-80, -480, 340) }, { TEXT("down the chute"), FVector(-80, -630, -322) }, { TEXT("laundry"), FVector(-300, -330, -350) },
	};
	static const FStop Bigger[] =
	{
		{ TEXT("lobby"), FVector(1300, 0, 0) }, { TEXT("front door"), FVector(2100, 0, 0) }, { TEXT("porch"), FVector(2500, 0, 0) }, { TEXT("drive"), FVector(3400, 0, 0) }, { TEXT("graves"), FVector(3400, 900, 0) }, { TEXT("path"), FVector(3400, 0, 0) }, { TEXT("porch again"), FVector(2500, 0, 0) }, { TEXT("back in"), FVector(1900, 0, 0) },
		{ TEXT("bar door"), FVector(1795, -780, 0) }, { TEXT("bar"), FVector(1795, -1300, 0) }, { TEXT("out"), FVector(1795, -780, 0) }, { TEXT("games door"), FVector(1550, 800, 0) }, { TEXT("games"), FVector(1550, 1300, 0) }, { TEXT("out"), FVector(1550, 700, 0) },
		{ TEXT("past the desk"), FVector(900, 60, 0) }, { TEXT("under the gallery"), FVector(175, 60, 0) }, { TEXT("locker door"), FVector(175, 780, 0) }, { TEXT("locker room"), FVector(175, 1150, 0) }, { TEXT("out"), FVector(175, 780, 0) }, { TEXT("gallery"), FVector(175, 0, 0) },
		{ TEXT("gym side"), FVector(375, -780, 0) }, { TEXT("gym"), FVector(375, -1200, 0) }, { TEXT("out"), FVector(375, -780, 0) }, { TEXT("corridor way"), FVector(250, 0, 0) },
		{ TEXT("room 1 door"), FVector(-360, 0, 0) }, { TEXT("room 1"), FVector(-360, 500, 0) }, { TEXT("out"), FVector(-360, 0, 0) }, { TEXT("kitchen door"), FVector(-625, 0, 0) }, { TEXT("kitchen"), FVector(-625, -500, 0) }, { TEXT("kitchen west"), FVector(-1050, -700, 0) },
		{ TEXT("dining"), FVector(-1450, -700, 0) }, { TEXT("dining west"), FVector(-1850, -800, 0) }, { TEXT("cold door"), FVector(-1960, -920, 0) }, { TEXT("cold store"), FVector(-2265, -920, 0) }, { TEXT("out"), FVector(-1850, -920, 0) }, { TEXT("dining mid"), FVector(-1660, -700, 0) }, { TEXT("corridor"), FVector(-1660, 0, 0) },
		{ TEXT("med door"), FVector(-1900, 0, 0) }, { TEXT("med bay"), FVector(-1900, 550, 0) }, { TEXT("out"), FVector(-1900, 0, 0) }, { TEXT("toilet door"), FVector(-2730, 0, 0) }, { TEXT("toilets"), FVector(-2730, 550, 0) }, { TEXT("out"), FVector(-2730, 0, 0) },
		{ TEXT("west stairs door"), FVector(-2780, -100, 0) }, { TEXT("west landing"), FVector(-2780, -360, 0) }, { TEXT("foot of west stairs"), FVector(-2940, -400, 0) }, { TEXT("top of west stairs"), FVector(-2940, -1165, 340) }, { TEXT("round"), FVector(-2625, -1165, 340) }, { TEXT("upstairs"), FVector(-2625, 0, 340) },
		{ TEXT("broom door"), FVector(-2990, 0, 340) }, { TEXT("brooms"), FVector(-2960, 450, 340) }, { TEXT("out"), FVector(-2990, 0, 340) }, { TEXT("room 8 door"), FVector(-2520, 0, 340) }, { TEXT("room 8"), FVector(-2520, 500, 340) }, { TEXT("out"), FVector(-2520, 0, 340) },
		{ TEXT("room 7 door"), FVector(-1700, 0, 340) }, { TEXT("room 7"), FVector(-1700, -500, 340) }, { TEXT("out"), FVector(-1700, 0, 340) }, { TEXT("linen door"), FVector(-315, 0, 340) }, { TEXT("linen"), FVector(-315, -500, 340) }, { TEXT("out"), FVector(-315, 0, 340) },
		{ TEXT("gallery up"), FVector(175, 0, 340) }, { TEXT("lounge door"), FVector(175, -780, 340) }, { TEXT("lounge"), FVector(300, -1030, 340) }, { TEXT("back stairs up"), FVector(1000, -1030, 340) }, { TEXT("manager"), FVector(1600, -1030, 340) }, { TEXT("out"), FVector(1220, -1030, 340) },
		{ TEXT("landing"), FVector(1220, -1856, 340) }, { TEXT("top of back stairs"), FVector(915, -1856, 340) }, { TEXT("foot of back stairs"), FVector(915, -1060, 0) }, { TEXT("back stairs"), FVector(1230, -1060, 0) }, { TEXT("bottom"), FVector(1230, -1856, -350) },
		{ TEXT("cellar"), FVector(960, -1856, -350) }, { TEXT("cellar north"), FVector(950, -1000, -350) }, { TEXT("cellar door"), FVector(530, -1000, -350) }, { TEXT("generator"), FVector(530, -300, -350) }, { TEXT("generator west"), FVector(150, 0, -350) }, { TEXT("passage"), FVector(-480, 0, -350) },
		{ TEXT("spa"), FVector(-480, 400, -350) }, { TEXT("out"), FVector(-480, 0, -350) }, { TEXT("laundry door"), FVector(-625, 0, -350) }, { TEXT("laundry"), FVector(-625, -600, -350) }, { TEXT("out"), FVector(-625, 0, -350) }, { TEXT("boiler door"), FVector(-1660, 0, -350) }, { TEXT("boiler"), FVector(-1660, -600, -350) }, { TEXT("out"), FVector(-1660, 0, -350) },
		{ TEXT("storage"), FVector(-2300, 0, -350) }, { TEXT("storage west"), FVector(-2930, -300, -350) }, { TEXT("behind the stairs"), FVector(-2930, -1165, -350) }, { TEXT("foot of cellar stairs"), FVector(-2620, -1165, -350) }, { TEXT("up"), FVector(-2620, -380, 0) }, { TEXT("door"), FVector(-2780, -300, 0) }, { TEXT("corridor"), FVector(-2780, 0, 0) },
		{ TEXT("lobby"), FVector(300, 0, 0) }, { TEXT("past the desk"), FVector(1100, 60, 0) }, { TEXT("grand stairs"), FVector(1060, 745, 0) }, { TEXT("top of grand stairs"), FVector(175, 745, 340) }, { TEXT("gallery"), FVector(175, 0, 340) }, { TEXT("linen door"), FVector(-315, 0, 340) }, { TEXT("by the chute"), FVector(-90, -700, 340) }, { TEXT("down the chute"), FVector(-90, -855, -322) }, { TEXT("laundry"), FVector(-400, -600, -350) },
	};
	const bool bBigger = GetWorld()->GetMapName().Contains(TEXT("Hotel5"));
	const TConstArrayView<FStop> Stops = bBigger ? TConstArrayView<FStop>(Bigger) : TConstArrayView<FStop>(Old);
	const double Now = GetWorld()->GetTimeSeconds();
	// Two robots can share the route: -RoomHalf=1 and -RoomHalf=2.
	static const int32 Half = [] { int32 Which = 0; FParse::Value(FCommandLine::Get(), TEXT("RoomHalf="), Which); return Which; }();
	const int32 End = Half == 1 ? Stops.Num() / 2 : Stops.Num();
	if (Half == 2 && Stop < Stops.Num() / 2)
	{
		Stop = Stops.Num() / 2;
		Me->TeleportTo(Stops[Stop].Feet + FVector(0, 0, 92), Me->GetActorRotation(), false, true);
	}
	if (Stop >= End)
	{
		return;
	}
	const FStop& Next = Stops[Stop];
	if (Me->IsTumbling() && Now > NextReport)
	{
		NextReport = Now + 3.0;
		UE_LOG(LogRoom, Display, TEXT("TOUR tripped on the way to %d %s, at %s"), Stop, Next.Name, *Me->GetActorLocation().ToCompactString());
	}
	const FVector To = Next.Feet + FVector(0, 0, 90) - Me->GetActorLocation();
	if (StopSince <= 0.0)
	{
		StopSince = Now;
	}
	const bool bThere = To.Size2D() < 45.0 && FMath::Abs(To.Z) < 70.0;
	const bool bGivenUp = Now - StopSince > 9.0;
	static const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("RoomShots"));
	if (bThere && bShots && !bPictured)
	{
		// Look towards the next place while the picture is taken.
		const FVector Ahead = Stops[FMath::Min(Stop + 1, Stops.Num() - 1)].Feet - Next.Feet;
		Boss->SetControlRotation(FRotator(-6.0, Ahead.Rotation().Yaw, 0.0));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Shots/tour_%02d_%s.png"), Stop, *FString(Next.Name).Replace(TEXT(" "), TEXT("_"))), true, false);
		bPictured = true;
		StopSince = Now;
		return;
	}
	if (bPictured && Now - StopSince < 0.5)
	{
		return;
	}
	if (bThere || bGivenUp)
	{
		if (bGivenUp)
		{
			++Stuck;
			UE_LOG(LogRoom, Display, TEXT("TOUR STUCK on the way to %d %s, at %s"), Stop, Next.Name, *Me->GetActorLocation().ToCompactString());
			Me->TeleportTo(Next.Feet + FVector(0, 0, 92), Me->GetActorRotation(), false, true);
		}
		++Stop;
		bPictured = false;
		StopSince = Now;
		if (Stop == End)
		{
			UE_LOG(LogRoom, Display, TEXT("TOUR DONE: %d stops, stuck %d times, %.0f s"), Stop, Stuck, Now);
			FPlatformMisc::RequestExit(false);
		}
		return;
	}
	Boss->SetControlRotation(FRotator(-4.0, To.Rotation().Yaw, 0.0));
	Me->AddMovementInput(To.GetSafeNormal2D(), To.Size2D() < 90.0 ? 0.5f : 1.0f);
}

void URDBot::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Boss = Cast<APlayerController>(GetOwner());
	ARDPlayer* Me = Boss ? Cast<ARDPlayer>(Boss->GetPawn()) : nullptr;
	if (!Me)
	{
		return;
	}
	static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("RoomTour"));
	if (bTour)
	{
		Tour(Boss, Me);
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now > NextReport)
	{
		NextReport = Now + 20.0;
		const ARDHotel* Hotel = ARDHotel::Get(this);
		int32 Staff = 0;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			++Staff;
		}
		UE_LOG(LogRoom, Display, TEXT("BOT %s at %s: %d presses, %d grabs, %d throws, sees %d staff, night %d phase %d money %d possessed %d"), *Me->StaffName(), *Me->GetActorLocation().ToCompactString(), Presses, Grabs, Throws, Staff,
			Hotel ? Hotel->GetNight() : 0, Hotel ? static_cast<int32>(Hotel->GetPhase()) : 0, Hotel ? Hotel->GetMoney() : 0, Me->IsPossessed());
	}
	if (Now > NextIdea || !Target.IsValid())
	{
		NextIdea = Now + FMath::FRandRange(1.5, 5.0);
		PickTarget();
	}
	if (!Target.IsValid())
	{
		return;
	}
	const FVector To = Target->GetActorLocation() - Me->GetPawnViewLocation();
	Boss->SetControlRotation(To.Rotation());
	const FVector Flat = To.GetSafeNormal2D();
	Me->AddMovementInput(Flat + FVector(-Flat.Y, Flat.X, 0.0) * Sideways, To.Size2D() > 110.0 ? 1.0f : 0.0f);

	if (Now < NextPress)
	{
		return;
	}
	NextPress = Now + FMath::FRandRange(0.25, 0.9);
	if (ARDController* Hands = Cast<ARDController>(Boss); Hands && Hands->GetPanel() != ERDPanel::None)
	{
		// Shopping, or voting for somebody at random.
		const bool bVote = Hands->GetPanel() == ERDPanel::Meeting;
		static const int32 Wares[] = { ERDClick::Goods, ERDClick::Goods + 1, ERDClick::Goods + 2, ERDClick::Goods + 3, ERDClick::Upgrade + 1, ERDClick::Upgrade + 5, ERDClick::Contract + 2 };
		Hands->Click(bVote ? ERDClick::Vote + FMath::RandRange(0, 7) : Wares[FMath::RandRange(0, UE_ARRAY_COUNT(Wares) - 1)]);
		if (!bVote)
		{
			Hands->ClosePanel();
		}
		return;
	}
	++Presses;
	if (Me->Grab->IsHeld() || Me->GetVelocity().Size2D() < 20.0)
	{
		Me->PressJump();
	}
	if (bCharging)
	{
		Me->FinishThrow();
		bCharging = false;
		++Throws;
	}
	else if (Me->GetCarried())
	{
		if (FMath::FRand() < 0.4f)
		{
			Me->StartThrow();
			bCharging = true;
		}
	}
	else if (To.Size() < 260.0)
	{
		if (Target->IsA<ARDFixture>() || Target->IsA<ARDGhost>())
		{
			Me->PressUse();
			Me->PressScream();
		}
		else
		{
			Me->PressGrab();
			++Grabs;
		}
	}
	else if (FMath::FRand() < 0.1f)
	{
		Me->PressScream();
		Me->PressSmoke();
	}
}
