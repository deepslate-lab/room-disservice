// Version 5: dealing wishes, the lobby games, failing lights and small frights.
#include "RDHotel.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "RDStalker.h"
#include "Components/LightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

const FVector& ARDHotel::Porch() { static const FVector At(3420, -330, 60); return At; }
const FVector& ARDHotel::Desk() { static const FVector At(700, 360, 150); return At; }
const FVector& ARDHotel::FrontDoor() { static const FVector At(2180, -210, 150); return At; }

FVector ARDHotel::RacePost(int32 Index)
{
	// Once round the lobby, starting and finishing at the button by the front door.
	static const FVector Posts[RacePosts] = { FVector(1250, -720, 0), FVector(300, -700, 0), FVector(280, 0, 0), FVector(1250, 330, 0), FVector(1960, -420, 0) };
	return Posts[FMath::Clamp(Index, 0, RacePosts - 1)];
}

// ---------------------------------------------------------------- Wishes

void ARDHotel::HearDealt(ERDWant What)
{
	++Dealt.FindOrAdd(static_cast<uint8>(What));
}

ERDWant ARDHotel::Deal(const TArray<ERDWant>& Ideas, ERDWant Favourite)
{
	auto Times = [this](std::initializer_list<ERDWant> Group)
	{
		int32 Sum = 0;
		for (ERDWant Each : Group) { Sum += TimesDealt(Each); }
		return Sum;
	};
	const bool bLight = Times({ ERDWant::Dark, ERDWant::Bright }) == 0;
	const bool bHeat = Times({ ERDWant::Cold, ERDWant::Warm }) == 0;
	const bool bWalls = Times({ ERDWant::RedWalls, ERDWant::BlueWalls, ERDWant::GreenWalls }) < 4;
	ERDWant Pick = ERDWant::None;
	// Every night has something to cook, and it comes early.
	if (Ideas.Contains(ERDWant::Dinner) && TimesDealt(ERDWant::Dinner) == 0)
	{
		Pick = ERDWant::Dinner;
	}
	// The first night shows a bit of everything, in the same order every time.
	static const ERDWant Lessons[] = { ERDWant::Water, ERDWant::Luggage, ERDWant::Toilet, ERDWant::Scream, ERDWant::Cocktail, ERDWant::Bath, ERDWant::Towel, ERDWant::Photo };
	for (int32 i = 0; Pick == ERDWant::None && Night == 1 && i < UE_ARRAY_COUNT(Lessons); ++i)
	{
		if (Ideas.Contains(Lessons[i]) && TimesDealt(Lessons[i]) == 0)
		{
			Pick = Lessons[i];
		}
	}
	if (Pick == ERDWant::None)
	{
		TArray<ERDWant> Rarest;
		int32 Fewest = MAX_int32;
		for (ERDWant Each : Ideas)
		{
			const bool bAllowed = !((Each == ERDWant::Dark || Each == ERDWant::Bright) && !bLight) && !((Each == ERDWant::Cold || Each == ERDWant::Warm) && !bHeat) && !(Each == ERDWant::GreenWalls && !bWalls);
			const int32 Count = TimesDealt(Each);
			if (!bAllowed || Count > Fewest)
			{
				continue;
			}
			if (Count < Fewest)
			{
				Fewest = Count;
				Rarest.Reset();
			}
			Rarest.Add(Each);
		}
		Pick = Rarest.IsEmpty() ? (Ideas.IsEmpty() ? ERDWant::Scream : Ideas[0]) : Rarest.Contains(Favourite) && FMath::FRand() < 0.4f ? Favourite : Rarest[FMath::RandRange(0, Rarest.Num() - 1)];
	}
	HearDealt(Pick);
	return Pick;
}

// ---------------------------------------------------------------- Records

void ARDHotel::SetRecord(int32 Game, int32 Score, const FString& Who, bool bLowWins)
{
	Records.SetNumZeroed(Records_);
	Holders.SetNum(Records_);
	if (Score > 0 && (Records[Game] == 0 || (bLowWins ? Score < Records[Game] : Score > Records[Game])))
	{
		Records[Game] = Score;
		Holders[Game] = Who;
		Say(FString::Printf(TEXT("NEW HOTEL RECORD by %s!"), *Who));
		Noise(this, ERDNoise::Gong, FVector(1550, 1400, 150));
	}
	ForceNetUpdate();
}

FString ARDHotel::ScoreText() const
{
	auto Row = [this](int32 Game, const TCHAR* Name, const FString& Score)
	{
		return Records.IsValidIndex(Game) && Records[Game] > 0 ? FString::Printf(TEXT("<br>%s  %s  %s"), Name, *Score, *Holders[Game]) : FString::Printf(TEXT("<br>%s  nobody yet"), Name);
	};
	auto Value = [this](int32 Game) { return Records.IsValidIndex(Game) ? Records[Game] : 0; };
	return FString(TEXT("HOTEL RECORDS<br>")) + Row(Bowling, TEXT("Ghost bowling"), FString::Printf(TEXT("%d pins"), Value(Bowling)))
		+ Row(Whacking, TEXT("Whack-a-ghost"), FString::Printf(TEXT("%d hits"), Value(Whacking)))
		+ Row(Racing, TEXT("Trolley race"), FString::Printf(TEXT("%.1f s"), Value(Racing) / 10.0f))
		+ Row(Painting, TEXT("Long throw"), FString::Printf(TEXT("%.1f m"), Value(Painting) / 10.0f));
}

FString ARDHotel::GameText() const
{
	if (IsLobby() && RaceFrom > 0.0f)
	{
		return FString::Printf(TEXT("TROLLEY RACE   %.1f s   post %d of %d   (keep hold of the trolley)"), FMath::Max(0.0f, static_cast<float>(GetServerWorldTimeSeconds()) - RaceFrom), RaceNext + 1, RacePosts);
	}
	return IsLobby() ? GameNow : FString();
}

// ---------------------------------------------------------------- The games

void ARDHotel::WhackGhost(ARDFixture* Hole, ARDPlayer* Who)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now > WhackUntil)
	{
		Holes.Reset();
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
		{
			if (It->Kind == ERDFixtureKind::Whack)
			{
				Holes.Add(*It);
			}
		}
		Whacks = 0;
		Whacker = Who;
		WhackUntil = Now + 20.0;
		NextGhost = Now + 0.7;
		Noise(this, ERDNoise::Bell, Hole->GetActorLocation());
	}
	else if (Hole->IsUp())
	{
		Hole->PopUp(false);
		++Whacks;
		NextGhost = FMath::Min(NextGhost, Now + 0.15);
		Noise(this, ERDNoise::Slap, Hole->GetActorLocation());
	}
	else
	{
		Noise(this, ERDNoise::Thud, Hole->GetActorLocation());
	}
}

void ARDHotel::StartRace(ARDPlayer* Who)
{
	const ARDProp* Cart = Who && Who->GetCarried() ? Cast<ARDProp>(Who->GetCarried()->GetOwner()) : nullptr;
	if (!Cart || Cart->Kind != ERDPropKind::Cart)
	{
		Say(TEXT("Trolley race: grab a luggage trolley first, then press the button."));
		return;
	}
	Racer = Who;
	RaceNext = 0;
	RaceFrom = static_cast<float>(GetServerWorldTimeSeconds());
	Noise(this, ERDNoise::Honk, Who->GetActorLocation());
	ForceNetUpdate();
}

void ARDHotel::HitTarget(ARDProp* With, ARDPlayer* Who)
{
	if (!IsLobby() || !Who || GetWorld()->GetTimeSeconds() - With->Grab->ReleasedAt > 4.0)
	{
		return;
	}
	const float Metres = FVector::Dist2D(Who->GetActorLocation(), With->GetActorLocation()) / 100.0f;
	With->Grab->ReleasedAt = -100.0;
	Noise(this, ERDNoise::Ding, With->GetActorLocation());
	Say(FString::Printf(TEXT("%s hits the target from %.1f metres"), *Who->StaffName(), Metres));
	SetRecord(Painting, FMath::RoundToInt(Metres * 10.0f), Who->StaffName(), false);
}

void ARDHotel::TickGames()
{
	const double Now = GetWorld()->GetTimeSeconds();
	FString Text;
	if (WhackUntil > 0.0)
	{
		Text = FString::Printf(TEXT("WHACK-A-GHOST   %d hits   %d s left"), Whacks, FMath::CeilToInt32(FMath::Max(0.0, WhackUntil - Now)));
		if (Now > WhackUntil)
		{
			WhackUntil = 0.0;
			for (ARDFixture* Hole : Holes) { Hole->PopUp(false); }
			Say(FString::Printf(TEXT("Whack-a-ghost: %d hits for %s"), Whacks, Whacker.IsValid() ? *Whacker->StaffName() : TEXT("somebody")));
			SetRecord(Whacking, Whacks, Whacker.IsValid() ? Whacker->StaffName() : FString(TEXT("somebody")), false);
		}
		else if (Now > NextGhost && !Holes.IsEmpty())
		{
			// Faster and faster.
			NextGhost = Now + FMath::Lerp(0.55, 1.1, (WhackUntil - Now) / 20.0);
			for (ARDFixture* Hole : Holes) { Hole->PopUp(false); }
			Holes[FMath::RandRange(0, Holes.Num() - 1)]->PopUp(true);
		}
	}
	if (GameNow != Text)
	{
		GameNow = Text;
	}
	if (RaceFrom > 0.0f)
	{
		const ARDPlayer* Who = Racer.Get();
		const ARDProp* Cart = Who && Who->GetCarried() ? Cast<ARDProp>(Who->GetCarried()->GetOwner()) : nullptr;
		const float Time = static_cast<float>(GetServerWorldTimeSeconds()) - RaceFrom;
		if (!Cart || Cart->Kind != ERDPropKind::Cart || Time > 60.0f)
		{
			RaceFrom = 0.0f;
			Say(TEXT("The race is off. You have to keep hold of the trolley."));
		}
		else if (FVector::Dist2D(Who->GetActorLocation(), RacePost(RaceNext)) < 190.0)
		{
			Noise(this, ERDNoise::Ding, RacePost(RaceNext));
			if (++RaceNext >= RacePosts)
			{
				RaceFrom = 0.0f;
				Say(FString::Printf(TEXT("%s finished the trolley race in %.1f seconds"), *Who->StaffName(), Time));
				SetRecord(Racing, FMath::RoundToInt(Time * 10.0f), Who->StaffName(), true);
			}
		}
	}
	// Skittles: a few seconds after the first one falls, count them and set them up again.
	int32 Down = 0;
	ARDPlayer* Bowler = nullptr;
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Pin && !It->Grab->IsHeld())
		{
			Down += It->GetActorUpVector().Z < 0.7 || FVector::Dist(It->GetActorLocation(), It->GetHome().GetLocation()) > 60.0;
		}
		if (It->Kind == ERDPropKind::Ball && (!Bowler || It->Grab->ReleasedAt > Now - 9.0))
		{
			Bowler = It->Grab->LastHolder.Get();
		}
	}
	if (Now - PinsSetAt < 2.0)
	{
		if (Down > 0 && Now > PinsFixAt)
		{
			PinsFixAt = Now + 0.3;
			for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
			{
				if (It->Kind == ERDPropKind::Pin && !It->Grab->IsHeld())
				{
					It->SendHome();
				}
			}
		}
	}
	else if (Down > 0 && PinsFellAt <= 0.0)
	{
		PinsFellAt = Now;
	}
	else if (PinsFellAt > 0.0 && Now - PinsFellAt > 3.5)
	{
		PinsFellAt = 0.0;
		PinsSetAt = Now;
		PinsFixAt = Now + 0.3;
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
		{
			if ((It->Kind == ERDPropKind::Pin || It->Kind == ERDPropKind::Ball) && !It->Grab->IsHeld())
			{
				It->SendHome();
			}
		}
		if (Bowler && Down > 0)
		{
			Say(FString::Printf(TEXT("%s knocked over %d %s%s"), *Bowler->StaffName(), Down, Down == 1 ? TEXT("ghost") : TEXT("ghosts"), Down >= 10 ? TEXT(". STRIKE!") : TEXT("")));
			SetRecord(Bowling, Down, Bowler->StaffName(), false);
		}
	}
}

// ---------------------------------------------------------------- Lights and frights

float ARDHotel::Failing() const
{
	return FailFrom > 0.0f && bPower ? FMath::Clamp((static_cast<float>(GetServerWorldTimeSeconds()) - FailFrom) / 5.0f, 0.0f, 1.0f) : 0.0f;
}

void ARDHotel::ShowLights()
{
	// Before a power cut the hotel's own lamps go out one after another, starting far from reception. Bedrooms look after themselves.
	const float Gone = Failing();
	bLightsHidden = Gone > 0.0f;
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
	{
		const float Order = 1.0f - FMath::Clamp(FVector::Dist(It->GetActorLocation(), Desk()) / 4200.0f, 0.0f, 0.95f);
		const bool bFlicker = Gone > Order - 0.12f && FMath::FRand() < 0.5f;
		const bool bLit = bPower && Gone < Order && !bFlicker;
		if (It->GetLightComponent()->IsVisible() != bLit)
		{
			It->GetLightComponent()->SetVisibility(bLit);
		}
	}
	// The windows, seen from outside.
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Glow")) && It->IsHidden() == bPower)
		{
			It->SetActorHiddenInGame(!bPower);
		}
	}
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetIntensity(bPower ? FMath::Lerp(0.55f, 0.12f, Gone) : 0.06f);
	}
}

void ARDHotel::TickScares()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextScare || !bPower || Failing() > 0.0f)
	{
		return;
	}
	NextScare = Now + FMath::FRandRange(35.0, 65.0);
	// Only somebody on their own.
	TArray<ARDPlayer*> Lonely;
	const TArray<ARDPlayer*> People = Staff();
	for (ARDPlayer* Who : People)
	{
		const bool bAlone = !People.ContainsByPredicate([Who](const ARDPlayer* Other) { return Other != Who && FVector::Dist(Other->GetActorLocation(), Who->GetActorLocation()) < 900.0; });
		if (bAlone && !Who->IsDead() && !Who->IsHiding() && Who->GetActorLocation().X < 0.0)
		{
			Lonely.Add(Who);
		}
	}
	if (Lonely.IsEmpty())
	{
		return;
	}
	ARDPlayer* Who = Lonely[FMath::RandRange(0, Lonely.Num() - 1)];
	const FVector Behind = Who->GetActorLocation() - Who->GetControlRotation().Vector().GetSafeNormal2D() * 160.0;
	if (Scares < 2 && Night >= 2 && FMath::FRand() < 0.4f && Stalker && Stalker->Glimpse(Who))
	{
		++Scares;
		return;
	}
	static const ERDNoise Kinds[] = { ERDNoise::Breath, ERDNoise::Knock, ERDNoise::Step, ERDNoise::Creak };
	Noise(this, Kinds[FMath::RandRange(0, 3)], Behind);
	if (ARDRoom* Room = RoomAt(Who->GetActorLocation()))
	{
		Room->Flicker(0.8f);
	}
}

void ARDHotel::TickMore()
{
	if (IsLobby())
	{
		TickGames();
	}
	else if (RaceFrom > 0.0f || WhackUntil > 0.0)
	{
		RaceFrom = 0.0f;
		WhackUntil = 0.0;
		GameNow.Reset();
	}
	if (Phase != ERDPhase::Night)
	{
		return;
	}
	TickScares();
	if (!bMidnightDone && bPower && FailFrom <= 0.0f && TimeLeft() < NightTime * 0.5f + 5.0f)
	{
		StartFailing();
		Say(TEXT("The lights are failing. Get your torch out."));
	}
}
