#include "RDHotel.h"
#include "RoomDisservice.h"
#include "RDControls.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDMic.h"
#include "RDGrabbable.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "RDStalker.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/WorldSettings.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

ARDHotel::ARDHotel()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ARDHotel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDHotel, Phase);
	DOREPLIFETIME(ARDHotel, PhaseEnds);
	DOREPLIFETIME(ARDHotel, OpensAt);
	DOREPLIFETIME(ARDHotel, Money);
	DOREPLIFETIME(ARDHotel, Night);
	DOREPLIFETIME(ARDHotel, Levels);
	DOREPLIFETIME(ARDHotel, Twist);
	DOREPLIFETIME(ARDHotel, bBankrupt);
	DOREPLIFETIME(ARDHotel, bPower);
	DOREPLIFETIME(ARDHotel, Reviews);
	DOREPLIFETIME(ARDHotel, News);
	DOREPLIFETIME(ARDHotel, NewsUntil);
	DOREPLIFETIME(ARDHotel, Guests);
	DOREPLIFETIME(ARDHotel, Rooms);
	DOREPLIFETIME(ARDHotel, bBoilerDead);
	DOREPLIFETIME(ARDHotel, Puddles);
}

ARDHotel* ARDHotel::Get(const UObject* Near)
{
	const UWorld* World = Near ? Near->GetWorld() : nullptr;
	return World ? World->GetGameState<ARDHotel>() : nullptr;
}

USoundBase* ARDHotel::Find(ERDNoise What)
{
	static const TCHAR* const Names[] = { TEXT("Scream"), TEXT("Throw"), TEXT("Grab"), TEXT("Thud"), TEXT("Glass"), TEXT("Bell"), TEXT("Splat"), TEXT("Cash"), TEXT("PowerDown"), TEXT("PowerUp"), TEXT("Click"), TEXT("Laugh"), TEXT("Moan"), TEXT("Wash"), TEXT("Angry"), TEXT("Drone"), TEXT("Mumble"), TEXT("Meow"), TEXT("Burst") };
	FString Name = Names[static_cast<int32>(What)];
	if (What == ERDNoise::Scream)
	{
		Name += FString::FromInt(FMath::RandRange(1, 3));
	}
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sounds/%s.%s"), *Name, *Name));
	Sounds.AddUnique(Sound);
	return Sound;
}

void ARDHotel::Noise(const UObject* Near, ERDNoise What, const FVector& Where)
{
	ARDHotel* Hotel = Get(Near);
	if (Hotel && Hotel->HasAuthority())
	{
		Hotel->AllHear(What, Where);
	}
}

void ARDHotel::AllHear_Implementation(ERDNoise What, FVector_NetQuantize Where)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!Fade)
	{
		Fade = NewObject<USoundAttenuation>(this);
		Fade->Attenuation.bAttenuate = true;
		Fade->Attenuation.bSpatialize = true;
		Fade->Attenuation.AttenuationShapeExtents = FVector(250.0f);
		Fade->Attenuation.FalloffDistance = 1800.0f;
	}
	if (What == ERDNoise::Scream)
	{
		// Loudspeakers would feed this straight back into the microphone.
		if (URDMic* Mic = URDMic::Get(this))
		{
			Mic->IgnoreFor(1.1f);
		}
	}
	if (USoundBase* Sound = Find(What))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, FVector(Where), FRotator::ZeroRotator, 0.1f * URDControls::Me().SoundVolume, FMath::FRandRange(0.94f, 1.06f), 0.0f, Fade);
	}
}

void ARDHotel::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer && (GetWorld()->GetMapName().Contains(TEXT("Hotel")) || GetWorld()->GetMapName().Contains(TEXT("Title"))))
	{
		for (const TCHAR* Name : { TEXT("Lobby"), TEXT("Sneak"), TEXT("Drone") })
		{
			USoundBase* Tune = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name));
			Tunes.Add(Tune ? UGameplayStatics::SpawnSound2D(this, Tune, 0.001f, 1.0f, 0.0f, nullptr, false, false) : nullptr);
			TuneLoudness.Add(0.0f);
		}
	}
	if (!HasAuthority())
	{
		return;
	}
	Levels.SetNumZeroed(static_cast<int32>(ERDUpgrade::Count));
	for (TActorIterator<ARDRoom> It(GetWorld()); It; ++It)
	{
		Rooms.Add(*It);
	}
	for (TActorIterator<ARDGhost> It(GetWorld()); It; ++It)
	{
		Everybody.Add(*It);
	}
	for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
	{
		if (It->CanBreak())
		{
			Breakable.Add(*It);
		}
	}
	Rooms.Sort([](const ARDRoom& A, const ARDRoom& B) { return A.GetNumber() < B.GetNumber(); });
	Everybody.Sort([](const ARDGhost& A, const ARDGhost& B) { return static_cast<uint8>(A.Kind) < static_cast<uint8>(B.Kind); });
	if (Everybody.Num() > 0)
	{
		LoadHotel();
		Stalker = GetWorld()->SpawnActor<ARDStalker>();
		FParse::Value(FCommandLine::Get(), TEXT("RoomMoney="), Money);
		float Speed = 1.0f;
		if (FParse::Value(FCommandLine::Get(), TEXT("RoomSpeed="), Speed))
		{
			// Long test runs, squeezed into minutes.
			GetWorld()->GetWorldSettings()->SetTimeDilation(Speed);
		}
		const bool bSkip = FParse::Param(FCommandLine::Get(), TEXT("RoomTour")) || FParse::Param(FCommandLine::Get(), TEXT("RoomSkipLobby"));
		StartPhase(bSkip ? ERDPhase::Prep : ERDPhase::Lobby);
	}
}

bool ARDHotel::IsOffLimits(const FVector& Where) const
{
	const bool bLobbyFloor = Where.Z > -60.0 && Where.Z < 330.0;
	const bool bLocker = bLobbyFloor && Where.Y > 712.0;
	if (!IsLobby())
	{
		return bLocker;
	}
	return !bLobbyFloor || (!bLocker && (Where.X < 5.0 || Where.Y < -705.0));
}

void ARDHotel::ShooStragglers()
{
	NextShoo = GetWorld()->GetTimeSeconds() + 0.4;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		// Somebody in the air lands first.
		if (IsOffLimits(It->GetActorLocation()) && !It->Grab->IsHeld() && !It->IsTumbling())
		{
			It->GoHome();
		}
	}
}

void ARDHotel::FlipSign(ARDPlayer* By)
{
	if (!IsLobby())
	{
		return;
	}
	const FString Who = By ? By->StaffName() : FString(TEXT("The wind"));
	Noise(this, ERDNoise::Bell, FVector(1190, -80, 150));
	if (OpensAt > 0.0f)
	{
		OpensAt = 0.0f;
		Say(FString::Printf(TEXT("%s turned the sign back to CLOSED"), *Who));
	}
	else
	{
		OpensAt = GetServerWorldTimeSeconds() + SignTime;
		LastBeep = 0;
		Say(FString::Printf(TEXT("%s turned the sign to OPEN! Turn it back to cancel."), *Who));
	}
	ForceNetUpdate();
}

void ARDHotel::PunchedGary()
{
	++Punches;
	static const TCHAR* const Moans[] = { TEXT("Ow. Sorry."), TEXT("Is this part of the training?"), TEXT("My mum said this job would be good for me."), TEXT("Thank you for the feedback."), TEXT("I would like to speak to a union.") };
	Say(FString::Printf(TEXT("Gary: \"%s\"   (punched %d %s)"), Moans[FMath::RandRange(0, UE_ARRAY_COUNT(Moans) - 1)], Punches, Punches == 1 ? TEXT("time") : TEXT("times")));
}

void ARDHotel::NewOwners()
{
	if (bBankrupt)
	{
		// New owners, new debts.
		bBankrupt = false;
		Night = 0;
		Money = 0;
		Levels.Init(0, static_cast<int32>(ERDUpgrade::Count));
	}
}

ARDRoom* ARDHotel::RoomAt(const FVector& Point) const
{
	for (ARDRoom* Room : Rooms)
	{
		if (Room && Room->Contains(Point))
		{
			return Room;
		}
	}
	return nullptr;
}

TArray<ARDPlayer*> ARDHotel::Staff() const
{
	TArray<ARDPlayer*> People;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (It->GetController())
		{
			People.Add(*It);
		}
	}
	return People;
}

void ARDHotel::StartPhase(ERDPhase NewPhase)
{
	Phase = NewPhase;
	UE_LOG(LogRoom, Display, TEXT("Phase %d, night %d, $%d, twist %d, bankrupt %d"), static_cast<int32>(Phase), Night, Money, static_cast<int32>(Twist), bBankrupt);
	const float Now = GetServerWorldTimeSeconds();
	OpensAt = 0.0f;
	PhaseBegan = GetWorld()->GetTimeSeconds();
	switch (Phase)
	{
	case ERDPhase::Lobby:
		NewOwners();
		PhaseEnds = 0.0f;
		for (ARDGhost* Guest : Guests)
		{
			Guest->LeaveHotel();
		}
		Guests.Reset();
		for (int32 i = 0; i < Rooms.Num(); ++i)
		{
			Rooms[i]->SetClosed(i >= RoomsOpen());
		}
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			It->Freshen();
		}
		ResetHotel();
		SaveHotel(Night + 1);
		Say(TEXT("The hotel is closed. Turn the sign on the front door when everybody is ready."));
		break;
	case ERDPhase::Prep:
		NewOwners();
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			// Whatever happened in the lobby never happened.
			It->Freshen();
			if (!It->IsStaff())
			{
				It->GoHome();
			}
		}
		++Night;
		Twist = Night < 2 ? ERDTwist::None : static_cast<ERDTwist>(FMath::RandRange(1, static_cast<int32>(ERDTwist::Count) - 1));
		SaveHotel(Night);
		TakeBookings();
		ResetHotel();
		PhaseEnds = Now + PrepTime;
		Say(Twist == ERDTwist::None ? FString::Printf(TEXT("Night %d. Get the rooms ready!"), Night) : FString::Printf(TEXT("Night %d. %s"), Night, *TwistText(Twist)));
		break;
	case ERDPhase::Night:
		PhaseEnds = Now + NightTime;
		MoneyAtDusk = Money;
		bMidnightDone = false;
		bSecondCutDone = false;
		NextBreakdown = GetWorld()->GetTimeSeconds() + (Night == 1 ? 95.0 : 55.0);
		bPossessionSeen = false;
		Tallies.Reset();
		// Friends who joined while we were painting bring more guests with them.
		FillBookings();
		for (int32 i = 0; i < Guests.Num(); ++i)
		{
			Guests[i]->Arrive(2.0f + 14.0f * i);
		}
		Say(TEXT("The doors are open. Good luck."));
		break;
	case ERDPhase::Morning:
		PhaseEnds = Now + MorningTime;
		for (ARDPlayer* Who : Staff())
		{
			EndPossession(Who, false);
			Who->Revive();
		}
		for (ARDGhost* Guest : Guests)
		{
			Guest->LeaveHotel();
		}
		WriteReviews();
		break;
	default: break;
	}
	ForceNetUpdate();
}

namespace
{
	const TCHAR* const SaveSlot = TEXT("Hotel");

	/** Test runs must never touch the real hotel. */
	bool MaySave()
	{
		return !FParse::Param(FCommandLine::Get(), TEXT("RoomSelfTest")) && !FParse::Param(FCommandLine::Get(), TEXT("RoomNoSave"));
	}
}

void ARDHotel::SaveHotel(int32 NextNight) const
{
	if (!MaySave())
	{
		return;
	}
	URDSavedHotel* Saved = NewObject<URDSavedHotel>();
	Saved->Night = NextNight;
	Saved->Money = Money;
	Saved->Levels = Levels;
	if (!UGameplayStatics::SaveGameToSlot(Saved, SaveSlot, 0))
	{
		UE_LOG(LogRoom, Warning, TEXT("Could not save the hotel"));
	}
}

void ARDHotel::LoadHotel()
{
	const URDSavedHotel* Saved = MaySave() && UGameplayStatics::DoesSaveGameExist(SaveSlot, 0) ? Cast<URDSavedHotel>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0)) : nullptr;
	if (!Saved)
	{
		return;
	}
	// Starting the preparations adds the night back on.
	Night = FMath::Max(0, Saved->Night - 1);
	Money = FMath::Max(0, Saved->Money);
	for (int32 i = 0; i < Levels.Num() && i < Saved->Levels.Num(); ++i)
	{
		Levels[i] = FMath::Min<uint8>(Saved->Levels[i], Highest(static_cast<ERDUpgrade>(i)));
	}
	UE_LOG(LogRoom, Display, TEXT("Loaded hotel: night %d, $%d"), Saved->Night, Money);
}

int32 ARDHotel::GuestsTonight() const
{
	return FMath::Min(Everybody.Num(), 3 + (StaffCount() >= 4) + (StaffCount() >= 6) + Level(ERDUpgrade::Rooms));
}

int32 ARDHotel::RoomsOpen() const
{
	return FMath::Clamp(4 + 2 * Level(ERDUpgrade::Rooms), GuestsTonight() + 1, Rooms.Num());
}

void ARDHotel::TakeBookings()
{
	Guests.Reset();
	FillBookings();
}

void ARDHotel::FillBookings()
{
	const int32 Open = RoomsOpen();
	TArray<ARDRoom*> Free;
	for (int32 i = 0; i < Rooms.Num(); ++i)
	{
		Rooms[i]->SetClosed(i >= Open);
		if (i < Open)
		{
			Free.Add(Rooms[i]);
		}
	}
	// The first night is always the same, so it can be learned. After that, anything goes.
	TArray<ERDWant> Wishes = { ERDWant::RedWalls, ERDWant::BlueWalls, ERDWant::GreenWalls, ERDWant::Dark, ERDWant::Cold };
	TArray<ERDGuestKind> Kinds = { ERDGuestKind::Bride, ERDGuestKind::Miner, ERDGuestKind::Colonel, ERDGuestKind::Diva, ERDGuestKind::Chef };
	for (const ARDGhost* Guest : Guests)
	{
		Free.Remove(Guest->GetRoom());
		Wishes.Remove(Guest->FirstWish());
		Kinds.Remove(Guest->GetKind());
	}
	while (Guests.Num() < GuestsTonight() && !Free.IsEmpty() && !Wishes.IsEmpty())
	{
		ARDGhost* Guest = Everybody[Guests.Num()];
		const int32 RoomPick = Night == 1 ? 0 : FMath::RandRange(0, Free.Num() - 1);
		const int32 WishPick = FMath::RandRange(0, Wishes.Num() - 1);
		const int32 KindPick = FMath::RandRange(0, Kinds.Num() - 1);
		Guest->BecomeKind(Night == 1 ? Guest->UsualKind() : Kinds[KindPick]);
		Guest->Book(Free[RoomPick], Night == 1 ? ERDWant::None : Wishes[WishPick]);
		Free.RemoveAt(RoomPick);
		Wishes.Remove(Guest->FirstWish());
		Kinds.Remove(Guest->GetKind());
		Guests.Add(Guest);
	}
}

void ARDHotel::ResetHotel()
{
	SetPower(true, nullptr);
	for (ARDFixture* Each : Breakable)
	{
		Each->Repair();
	}
	for (ARDRoom* Room : Rooms)
	{
		Room->Tidy();
	}
	// There is always something wrong with this place.
	if (Rooms.Num() > 0)
	{
		ARDRoom* Unlucky = Rooms[FMath::RandRange(0, RoomsOpen() - 1)];
		// A guest who likes the dark would call a broken lamp a finished job.
		const bool bLikesDark = Guests.ContainsByPredicate([Unlucky](const ARDGhost* Guest) { return Guest->GetRoom() == Unlucky && Guest->FirstWish() == ERDWant::Dark; });
		if (!bLikesDark)
		{
			Unlucky->BreakLamp(nullptr);
		}
	}
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		It->SendHome();
	}
}

void ARDHotel::RingBell(ARDPlayer* By)
{
	if (Phase == ERDPhase::Prep)
	{
		StartPhase(ERDPhase::Night);
	}
	else if (Phase == ERDPhase::Morning)
	{
		StartPhase(ERDPhase::Lobby);
	}
	else if (IsLobby())
	{
		Say(TEXT("Ding. The hotel is closed. The sign on the front door opens it."));
	}
	else if (By)
	{
		Say(FString::Printf(TEXT("%s is ringing the bell for no reason"), *By->StaffName()));
	}
}

void ARDHotel::Earn(int32 Amount)
{
	Money += Amount;
}

FString ARDHotel::TwistText(ERDTwist What)
{
	switch (What)
	{
	case ERDTwist::FullMoon: return TEXT("Full moon: impatient guests, double tips");
	case ERDTwist::LowGravity: return TEXT("Something is wrong with the gravity tonight");
	case ERDTwist::WaxedFloors: return TEXT("Somebody waxed the floors. All of them.");
	case ERDTwist::BadWiring: return TEXT("Bad wiring: the power will not last");
	default: return FString();
	}
}

FString ARDHotel::UpgradeText(ERDUpgrade What)
{
	switch (What)
	{
	case ERDUpgrade::Coffee: return TEXT("strong coffee, everybody runs faster");
	case ERDUpgrade::Pillows: return TEXT("nicer pillows, guests wait longer");
	case ERDUpgrade::Generator: return TEXT("generator, the power comes back by itself");
	case ERDUpgrade::Gym: return TEXT("gym pass, everybody throws harder");
	case ERDUpgrade::Rooms: return TEXT("two more rooms, one more guest");
	default: return TEXT("ghost glasses, possessed eyes glow more often");
	}
}

int32 ARDHotel::GetRent() const
{
	const float Crowd = 0.5f + 0.17f * (FMath::Min(StaffCount(), 8) - 1);
	const int32 When = FMath::Max(1, ShownNight());
	return FMath::RoundToInt((40 + 40 * When + 8 * When * When) * Crowd / 5.0f) * 5;
}

int32 ARDHotel::Price(ERDUpgrade What) const
{
	static const int32 Base[] = { 80, 80, 120, 60, 70, 150 };
	return Base[static_cast<int32>(What)] * (Level(What) + 1);
}

void ARDHotel::Buy(ERDUpgrade What, ARDPlayer* Who)
{
	const int32 Cost = Price(What);
	if (Level(What) >= Highest(What))
	{
		Say(TEXT("That is as good as it gets here"));
	}
	else if (Money < Cost)
	{
		Say(FString::Printf(TEXT("That costs $%d. You have $%d."), Cost, Money));
	}
	else
	{
		Money -= Cost;
		++Levels[static_cast<int32>(What)];
		Noise(this, ERDNoise::Cash, Who ? Who->GetActorLocation() : FVector::ZeroVector);
		Say(FString::Printf(TEXT("%s bought: %s"), Who ? *Who->StaffName() : TEXT("Someone"), *UpgradeText(What)));
		if (IsLobby())
		{
			// People may stop playing right after shopping.
			SaveHotel(Night + 1);
		}
		ForceNetUpdate();
	}
}

void ARDHotel::Say(const FString& Text)
{
	News = Text;
	NewsUntil = GetServerWorldTimeSeconds() + 5.0f;
}

void ARDHotel::Deed(ERDDeed What, ARDPlayer* Who)
{
	if (!Who)
	{
		return;
	}
	++Tallies.FindOrAdd(Who).Count[static_cast<int32>(What)];
	if (Who->TrySecretJob(What))
	{
		Money -= 30;
		Noise(this, ERDNoise::Laugh, Who->GetActorLocation());
		++Tallies.FindOrAdd(Who).Count[static_cast<int32>(ERDDeed::Sabotage)];
		Say(TEXT("Something laughs in the walls. The hotel loses $30."));
	}
}

void ARDHotel::SetPower(bool bOn, ARDPlayer* Who)
{
	if (bPower == bOn)
	{
		return;
	}
	bPower = bOn;
	PowerOutAt = GetWorld()->GetTimeSeconds();
	OnRep_Power();
	Noise(this, bOn ? ERDNoise::PowerUp : ERDNoise::PowerDown, FVector(-300, 0, 100));
	Say(bOn ? TEXT("The power is back") : TEXT("The power is out! The fuse box is in the basement."));
	if (!bOn)
	{
		Deed(ERDDeed::CutPower, Who);
	}
}

int32 ARDHotel::CountBroken() const
{
	int32 Broken = 0;
	for (const ARDFixture* Each : Breakable)
	{
		Broken += Each->IsBroken();
	}
	return Broken;
}

void ARDHotel::BreakSomething()
{
	TArray<ARDFixture*> Fine;
	for (ARDFixture* Each : Breakable)
	{
		if (!Each->IsBroken() && !Each->IsLoose())
		{
			Fine.Add(Each);
		}
	}
	if (!Fine.IsEmpty() && CountBroken() < 1 + StaffCount() / 3)
	{
		Fine[FMath::RandRange(0, Fine.Num() - 1)]->Break(nullptr);
	}
}

void ARDHotel::BreakdownsChanged()
{
	bBoilerDead = false;
	Puddles.Reset();
	for (const ARDFixture* Each : Breakable)
	{
		if (Each->IsBroken() && Each->Kind == ERDFixtureKind::Boiler)
		{
			bBoilerDead = true;
		}
		else if (Each->IsBroken() && Each->Kind == ERDFixtureKind::Pipe)
		{
			Puddles.Add(Each->GetActorTransform().TransformPosition(FVector(80, 0, -97)));
		}
	}
	ForceNetUpdate();
}

bool ARDHotel::IsWet(const FVector& Where) const
{
	for (const FVector& Puddle : Puddles)
	{
		if (FVector::Dist2D(Puddle, Where) < 230.0 && FMath::Abs(Where.Z - Puddle.Z) < 200.0)
		{
			return true;
		}
	}
	return false;
}

void ARDHotel::OnRep_Power()
{
	// The hotel's own lamps are placed in the map; bedrooms look after themselves.
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetVisibility(bPower);
	}
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetIntensity(bPower ? 0.55f : 0.06f);
	}
}

bool ARDHotel::Possess(ARDGhost* Ghost)
{
	TArray<ARDPlayer*> Free = Staff();
	Free.RemoveAll([](const ARDPlayer* Who) { return Who->IsPossessed(); });
	// Only one at a time while the staff is small.
	if (Free.IsEmpty() || Staff().Num() - Free.Num() >= FMath::Max(1, Staff().Num() / 3))
	{
		return false;
	}
	Free.RemoveAll([](const ARDPlayer* Who) { return Who->IsDead(); });
	if (Free.IsEmpty())
	{
		return false;
	}
	Free[FMath::RandRange(0, Free.Num() - 1)]->BecomePossessed(Ghost);
	bPossessionSeen = true;
	UE_LOG(LogRoom, Display, TEXT("%s possessed somebody with %.0f s left"), *Ghost->GuestName(), TimeLeft());
	Noise(this, ERDNoise::Laugh, Ghost->GetActorLocation());
	Say(FString::Printf(TEXT("%s has got inside one of you. The washing machine might help."), *Ghost->GuestName()));
	return true;
}

void ARDHotel::EndPossession(ARDPlayer* Who, bool bCured)
{
	if (!Who || !Who->IsPossessed())
	{
		return;
	}
	ARDGhost* Ghost = Who->GetPossessor();
	Who->StopBeingPossessed();
	if (Ghost)
	{
		Ghost->ReturnFrom(Who->GetActorLocation(), bCured);
	}
	if (bCured)
	{
		Money += 60;
		Say(FString::Printf(TEXT("%s was possessed! Washed clean. Reward: $60"), *Who->StaffName()));
	}
	else if (Phase == ERDPhase::Night)
	{
		Money -= 40;
		Say(FString::Printf(TEXT("It was %s all along. The hotel loses $40."), *Who->StaffName()));
	}
}

void ARDHotel::WriteReviews()
{
	Reviews.Reset();
	const int32 Made = Money - MoneyAtDusk;
	const int32 Stars = FMath::Clamp(1 + Made / 90, 1, 5);
	const int32 Rent = GetRent();
	Money -= Rent;
	bBankrupt = Money < 0;
	Reviews.Add(bBankrupt
		? FString::Printf(TEXT("You could not pay the $%d rent. BANKRUPT after %d %s! New owners start again tomorrow."), Rent, Night, Night == 1 ? TEXT("night") : TEXT("nights"))
		: FString::Printf(TEXT("Night %d: %d out of 5 stars. You made $%d and paid $%d rent. Spend the rest in the lobby!"), Night, Stars, Made, Rent));

	struct FLine { ERDDeed What; int32 AtLeast; const TCHAR* Text; };
	static const FLine Lines[] =
	{
		{ ERDDeed::Sabotage, 1, TEXT("\"%s smiled at me while wrecking the place. Unsettling. Would haunt again.\"") },
		{ ERDDeed::ThrewColleague, 3, TEXT("\"%s kept throwing the other staff. I came here to rest in peace.\"") },
		{ ERDDeed::WashedInnocent, 1, TEXT("\"I watched %s put a perfectly normal person in the washing machine.\"") },
		{ ERDDeed::CuredColleague, 1, TEXT("\"%s got the ghost out of a colleague on a hot wash. Impressive.\"") },
		{ ERDDeed::BrokeLight, 1, TEXT("\"%s broke the lamp. With what? I would rather not say.\"") },
		{ ERDDeed::PaintedColleague, 1, TEXT("\"%s painted a co-worker. The co-worker looked better.\"") },
		{ ERDDeed::CutPower, 1, TEXT("\"%s turned off the power and said it was 'atmosphere'.\"") },
		{ ERDDeed::Repaired, 2, TEXT("\"%s hit the plumbing until it stopped crying. Then so did I.\"") },
		{ ERDDeed::PleasedGuest, 2, TEXT("\"%s was almost helpful. Please pass on my condolences.\"") },
	};
	for (const FLine& Each : Lines)
	{
		ARDPlayer* Worst = nullptr;
		int32 Most = Each.AtLeast - 1;
		for (const auto& Pair : Tallies)
		{
			const int32 Count = Pair.Value.Count[static_cast<int32>(Each.What)];
			if (Pair.Key.IsValid() && Count > Most)
			{
				Most = Count;
				Worst = Pair.Key.Get();
			}
		}
		if (Worst && Reviews.Num() < 5)
		{
			Reviews.Add(FString::Printf(TEXT("%s"), *FString(Each.Text).Replace(TEXT("%s"), *Worst->StaffName())));
		}
	}
	if (Reviews.Num() == 1)
	{
		Reviews.Add(TEXT("\"Nothing happened. I have had livelier nights in my own grave.\""));
	}
}

void ARDHotel::PlayMusic(float DeltaSeconds)
{
	// Jolly while getting ready, sneaky at night, and only the drone when the lights are out.
	const int32 Now = !bPower && Phase == ERDPhase::Night ? 2 : Phase == ERDPhase::Night ? 1 : 0;
	for (int32 i = 0; i < Tunes.Num(); ++i)
	{
		if (Tunes[i])
		{
			TuneLoudness[i] = FMath::FInterpConstantTo(TuneLoudness[i], i == Now ? 1.0f : 0.0f, DeltaSeconds, 0.7f);
			Tunes[i]->SetVolumeMultiplier(FMath::Max(0.001f, 0.1f * TuneLoudness[i] * URDControls::Me().MusicVolume));
		}
	}
}

void ARDHotel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PlayMusic(DeltaSeconds);
	if (!HasAuthority() || Phase == ERDPhase::None)
	{
		return;
	}
	if (GetWorld()->GetTimeSeconds() > NextShoo)
	{
		ShooStragglers();
	}
	if (IsLobby())
	{
		// Robots and speed tests never think of the sign.
		static const bool bAuto = FParse::Param(FCommandLine::Get(), TEXT("RoomBot")) || FString(FCommandLine::Get()).Contains(TEXT("RoomSpeed="));
		if (bAuto && OpensAt <= 0.0f && GetWorld()->GetTimeSeconds() - PhaseBegan > 10.0)
		{
			FlipSign(nullptr);
		}
		if (OpensAt > 0.0f)
		{
			const int32 Left = FMath::CeilToInt(Countdown());
			if (Left != LastBeep)
			{
				LastBeep = Left;
				Noise(this, ERDNoise::Click, FVector(700, 0, 150));
			}
			if (Countdown() <= 0.0f)
			{
				StartPhase(ERDPhase::Prep);
			}
		}
		return;
	}
	if (Phase == ERDPhase::Night && !bMidnightDone && TimeLeft() < NightTime * 0.5f)
	{
		bMidnightDone = true;
		SetPower(false, nullptr);
	}
	if (Phase == ERDPhase::Night && GetWorld()->GetTimeSeconds() > NextBreakdown)
	{
		NextBreakdown = GetWorld()->GetTimeSeconds() + FMath::FRandRange(55.0, 85.0) * FMath::Clamp(RestFactor(), 0.6f, 1.6f);
		BreakSomething();
	}
	// A good team hardly ever upsets a guest, so make sure every night has its possession.
	if (Phase == ERDPhase::Night && !bPossessionSeen && StaffCount() > 1 && TimeLeft() < NightTime * 0.5f - 25.0f && TimeLeft() > 60.0f)
	{
		for (ARDGhost* Guest : Guests)
		{
			if (Guest->ClimbIntoSomebody())
			{
				break;
			}
		}
	}
	if (Phase == ERDPhase::Night && Twist == ERDTwist::BadWiring && !bSecondCutDone && TimeLeft() < NightTime * 0.25f)
	{
		bSecondCutDone = true;
		SetPower(false, nullptr);
	}
	if (!bPower && Level(ERDUpgrade::Generator) > 0 && GetWorld()->GetTimeSeconds() - PowerOutAt > 50.0 - 13.0 * Level(ERDUpgrade::Generator))
	{
		SetPower(true, nullptr);
	}
	if (TimeLeft() <= 0.0f)
	{
		StartPhase(Phase == ERDPhase::Prep ? ERDPhase::Night : Phase == ERDPhase::Night ? ERDPhase::Morning : ERDPhase::Lobby);
	}
}
