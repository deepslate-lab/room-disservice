// The hotel's shop, orders, contracts, meetings, planks and secrets. The night itself is in RDHotel.cpp.
#include "RDHotel.h"
#include "RoomDisservice.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	/** Just outside the front door. */
	const FVector Porch(1420, 0, 60);

	ARDProp* MakeProp(UWorld* World, ERDPropKind Kind, const FVector& Where, bool bCheap)
	{
		const FTransform At(FRotator(0, FMath::FRandRange(0.0f, 360.0f), 0), Where);
		ARDProp* Thing = World->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Thing)
		{
			Thing->Kind = Kind;
			Thing->bCheap = bCheap;
			Thing->FinishSpawning(At);
		}
		return Thing;
	}
}

// ---------------------------------------------------------------- The shop

FString ARDHotel::UpgradeName(ERDUpgrade What)
{
	static const TCHAR* const Names[] = { TEXT("Strong coffee"), TEXT("Nicer pillows"), TEXT("Generator"), TEXT("Gym"), TEXT("Ghost glasses"), TEXT("More bedrooms"), TEXT("Spa"), TEXT("Bar"), TEXT("Security cameras") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ERDUpgrade::Count));
	return Names[static_cast<int32>(What)];
}

FString ARDHotel::GoodsText(ERDGoods What)
{
	static const TCHAR* const Names[] = { TEXT("3 light bulbs"), TEXT("3 BARGAIN bulbs"), TEXT("Food for 3 dinners"), TEXT("MYSTERY MEAT for 3 dinners"), TEXT("20 rubber ducks") };
	return Names[static_cast<int32>(What)];
}

FString ARDHotel::GoodsNote(ERDGoods What)
{
	static const TCHAR* const Notes[] = { TEXT("They light up. That is all they do."), TEXT("Only some of them explode."), TEXT("Fresh this week."), TEXT("Do not let it out of your sight."), TEXT("Why? No refunds.") };
	return Notes[static_cast<int32>(What)];
}

int32 ARDHotel::GoodsPrice(ERDGoods What)
{
	static const int32 Prices[] = { 45, 15, 60, 20, 30 };
	return Prices[static_cast<int32>(What)];
}

void ARDHotel::Order(ERDGoods What, ARDPlayer* Who)
{
	const int32 Cost = GoodsPrice(What);
	if (Deliveries.Num() >= 6)
	{
		Say(TEXT("The van is full. Wait for it to arrive."));
		return;
	}
	if (Money < Cost)
	{
		Say(FString::Printf(TEXT("That costs $%d. You have $%d."), Cost, Money));
		return;
	}
	Money -= Cost;
	Deliveries.Add({ What, GetWorld()->GetTimeSeconds() + 12.0 });
	Expected = Deliveries.Num();
	Noise(this, ERDNoise::Cash, Who ? Who->GetActorLocation() : Porch);
	// It never says who, which is the fun of it.
	Say(FString::Printf(TEXT("Somebody ordered: %s. The van is on its way."), *GoodsText(What)));
	if (What == ERDGoods::Ducks)
	{
		Deed(ERDDeed::OrderedRubbish, Who);
	}
	ForceNetUpdate();
}

void ARDHotel::Deliver(ERDGoods What)
{
	Noise(this, ERDNoise::Honk, Porch);
	const bool bCheap = What == ERDGoods::CheapBulbs || What == ERDGoods::CheapFood;
	if (What == ERDGoods::Ducks)
	{
		// Never more than two orders of ducks, however funny it is.
		int32 Ducks = 0;
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { Ducks += It->Kind == ERDPropKind::Duck; }
		for (int32 i = 0; i < 20 && Ducks < 40; ++i, ++Ducks)
		{
			MakeProp(GetWorld(), ERDPropKind::Duck, Porch + FVector(-110.0 + 45.0 * (i % 5), -80.0 + 45.0 * (i / 5), 60.0 + 12.0 * (i % 3)), false);
		}
		Noise(this, ERDNoise::Quack, Porch);
	}
	else if (What == ERDGoods::Bulbs || What == ERDGoods::CheapBulbs)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			MakeProp(GetWorld(), ERDPropKind::Bulb, Porch + FVector(FMath::FRandRange(-60.0, 60.0), -50.0 + 50.0 * i, 10.0), bCheap);
		}
	}
	else
	{
		MakeProp(GetWorld(), ERDPropKind::Groceries, Porch + FVector(FMath::FRandRange(-80.0, 80.0), FMath::FRandRange(-90.0, 90.0), 30.0), bCheap);
	}
	Say(FString::Printf(TEXT("Delivery! %s, outside the front door."), *GoodsText(What)));
}

int32 ARDHotel::CountBulbs() const
{
	int32 Bulbs = 0;
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		Bulbs += It->Kind == ERDPropKind::Bulb && !It->IsActorBeingDestroyed();
	}
	return Bulbs;
}

void ARDHotel::BeginPlayStock()
{
	// The map shows where bulbs belong. How many there are is up to the hotel.
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Bulb)
		{
			BulbSpots.Add(It->GetActorTransform());
		}
	}
	PutBulbs(4, 0);
}

void ARDHotel::PutBulbs(int32 Good, int32 Cheap)
{
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Bulb)
		{
			It->Destroy();
		}
	}
	for (int32 i = 0; i < Good + Cheap && !BulbSpots.IsEmpty(); ++i)
	{
		const FVector Row(0, 0, 32.0 * (i / BulbSpots.Num()));
		MakeProp(GetWorld(), ERDPropKind::Bulb, BulbSpots[i % BulbSpots.Num()].GetLocation() + Row, i >= Good);
	}
}

void ARDHotel::ShelveBulbs()
{
	// The ones still in the porch stay there until somebody carries them in.
	if (BulbSpots.IsEmpty())
	{
		return;
	}
	int32 Place = 0;
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Bulb && !It->IsActorBeingDestroyed() && It->GetActorLocation().X < 1215.0)
		{
			It->Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
			It->SetActorLocation(BulbSpots[Place % BulbSpots.Num()].GetLocation() + FVector(0, 0, 32.0 * (Place / BulbSpots.Num())), false, nullptr, ETeleportType::TeleportPhysics);
			It->ForceNetUpdate();
			++Place;
		}
	}
}

bool ARDHotel::TakeMeal(bool& bCheap)
{
	if (GetMeals() <= 0)
	{
		return false;
	}
	bCheap = CheapMeals > 0 && (Meals == 0 || FMath::RandBool());
	--(bCheap ? CheapMeals : Meals);
	return true;
}

void ARDHotel::StoreFood(ARDProp* Box, ARDPlayer* Who)
{
	(Box->bCheap ? CheapMeals : Meals) += 3;
	if (Box->Grab->IsHeld())
	{
		Box->Grab->Release(FVector::ZeroVector);
	}
	Noise(this, ERDNoise::Thud, Box->GetActorLocation());
	Say(FString::Printf(TEXT("%s filled the larder. %d dinners left."), Who ? *Who->StaffName() : TEXT("Somebody"), GetMeals()));
	Box->Destroy();
}

TArray<ARDRoom*> ARDHotel::OpenAmenities() const
{
	TArray<ARDRoom*> Open;
	for (ARDRoom* Each : Amenities)
	{
		const int32 Which = Each ? Each->GetNumber() : 0;
		if ((Which == ARDRoom::GymNumber && Level(ERDUpgrade::Gym) > 0) || (Which == ARDRoom::SpaNumber && Level(ERDUpgrade::Spa) > 0) || (Which == ARDRoom::BarNumber && Level(ERDUpgrade::Bar) > 0))
		{
			Open.Add(Each);
		}
	}
	return Open;
}

// ---------------------------------------------------------------- Contracts, goals and stars

FString ARDHotel::ContractName(ERDContract What)
{
	static const TCHAR* const Names[] = { TEXT("A normal night"), TEXT("Lights out"), TEXT("Full house"), TEXT("Cursed floors"), TEXT("Dry house"), TEXT("No coffee") };
	return Names[static_cast<int32>(What)];
}

FString ARDHotel::ContractText(ERDContract What)
{
	static const TCHAR* const Lines[] = { TEXT("Nothing special. As if."), TEXT("No power at all, all night. Something will be walking around."), TEXT("Two more guests than you have time for."), TEXT("Loose planks everywhere."), TEXT("The washing machine is broken. Nobody can be cured."), TEXT("Everybody is slow and grumpy.") };
	return Lines[static_cast<int32>(What)];
}

float ARDHotel::ContractPay(ERDContract What)
{
	static const float Pay[] = { 1.0f, 2.0f, 1.3f, 1.4f, 1.4f, 1.3f };
	static_assert(UE_ARRAY_COUNT(Pay) == static_cast<int32>(ERDContract::Count));
	return Pay[static_cast<int32>(What)];
}

void ARDHotel::Sign(ERDContract What, ARDPlayer* Who)
{
	if (!IsLobby())
	{
		Say(TEXT("Contracts are signed before the hotel opens."));
		return;
	}
	Contract = What;
	Noise(this, ERDNoise::Click, Who ? Who->GetActorLocation() : FVector::ZeroVector);
	Say(What == ERDContract::None ? TEXT("Contract torn up. A normal night, then.") : FString::Printf(TEXT("%s signed for tonight: %s. Tips x%.1f"), Who ? *Who->StaffName() : TEXT("Somebody"), *ContractName(What), ContractPay(What)));
	ForceNetUpdate();
}

float ARDHotel::TipFactor() const
{
	return (Twist == ERDTwist::FullMoon ? 2.0f : 1.0f) * ContractPay(Contract) * (0.7f + 0.12f * Rating);
}

FString ARDHotel::GoalText() const
{
	switch (Goal)
	{
	case ERDGoal::NobodyDies: return TEXT("nobody dies");
	case ERDGoal::NoBrokenLamps: return TEXT("no broken lamps");
	case ERDGoal::NoTantrums: return TEXT("no tantrums");
	case ERDGoal::FewTrips: return TEXT("trip over twice at most");
	case ERDGoal::NoThrowing: return TEXT("do not throw any staff");
	case ERDGoal::BigTips: return FString::Printf(TEXT("make $%d in one night"), GetRent() * 2);
	default: return FString();
	}
}

bool ARDHotel::IsGoalMet() const
{
	switch (Goal)
	{
	case ERDGoal::NobodyDies: return Deaths == 0;
	case ERDGoal::NoBrokenLamps: return LampsBroken == 0;
	case ERDGoal::NoTantrums: return Tantrums == 0;
	case ERDGoal::FewTrips: return Trips <= 2;
	case ERDGoal::NoThrowing: return Throws == 0;
	case ERDGoal::BigTips: return Money - MoneyAtDusk >= GetRent() * 2;
	default: return false;
	}
}

void ARDHotel::PrepareNight()
{
	Goal = static_cast<ERDGoal>(FMath::RandRange(1, static_cast<int32>(ERDGoal::Count) - 1));
	if (Goal == ERDGoal::NobodyDies && StaffCount() < 2)
	{
		// One person on their own never dies here.
		Goal = ERDGoal::NoTantrums;
	}
	BigNight = Night % 10 == 5 ? ERDBigNight::Wedding : Night % 10 == 0 ? ERDBigNight::Vip : ERDBigNight::None;
	bMeetingHeld = false;
	bGroomFound = false;
	bMarried = false;
	WeddingJoy = 0;
	Tantrums = LampsBroken = Deaths = Trips = Throws = 0;
	InspectorStage = Night >= 3 && FMath::FRand() < (Rating < 2.2f ? 0.8f : 0.15f) ? 1 : 0;
	NextPlank = 0.0;
	// Never leave a poor hotel with nothing at all.
	if (GetMeals() == 0)
	{
		Meals = 1;
	}
	if (CountBulbs() == 0 && !BulbSpots.IsEmpty())
	{
		MakeProp(GetWorld(), ERDPropKind::Bulb, BulbSpots[0].GetLocation(), false);
	}
	// Every other night a piece of the old key turns up somewhere.
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::KeyPiece)
		{
			It->Destroy();
		}
	}
	if (!bSecretOpen && KeyPieces < KeysNeeded && Night >= 2 && Night % 2 == 0)
	{
		TArray<FVector> Spots;
		for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
		{
			Spots.Add(It->GetActorLocation());
		}
		if (!Spots.IsEmpty())
		{
			MakeProp(GetWorld(), ERDPropKind::KeyPiece, Spots[FMath::RandRange(0, Spots.Num() - 1)] + FVector(0, 0, 15), false);
		}
	}
}

void ARDHotel::FoundKey(ARDProp* Piece, ARDPlayer* Who)
{
	Piece->Destroy();
	++KeyPieces;
	Noise(this, ERDNoise::Gong, Who ? Who->GetActorLocation() : FVector::ZeroVector);
	const FString Name = Who ? Who->StaffName() : FString(TEXT("Somebody"));
	if (KeyPieces < KeysNeeded)
	{
		Say(FString::Printf(TEXT("%s found a piece of an old key! %d of %d. What does it open?"), *Name, KeyPieces, KeysNeeded));
		return;
	}
	bSecretOpen = true;
	Money += 1500;
	for (ARDPlayer* Each : Staff())
	{
		Each->WinCrown();
	}
	Say(TEXT("The key is whole. Upstairs, the DO NOT ENTER door swings open... The hotel gains $1500."));
	ForceNetUpdate();
}

void ARDHotel::WeddingNews(ARDGhost* Guest, bool bWasHiding)
{
	if (BigNight != ERDBigNight::Wedding || bMarried)
	{
		return;
	}
	if (Guest->GetKind() == ERDGuestKind::Groom && bWasHiding)
	{
		bGroomFound = true;
		Say(TEXT("The groom has been found! He says he was \"just checking the plumbing\"."));
	}
	WeddingJoy += Guest->GetKind() == ERDGuestKind::Bride;
	if (bGroomFound && WeddingJoy >= 3)
	{
		bMarried = true;
		const int32 Gift = 250 + 30 * Night;
		Earn(Gift);
		Noise(this, ERDNoise::Gong, Guest->GetActorLocation());
		Say(FString::Printf(TEXT("They are MARRIED! Till un-death do them part. A gift for the hotel: $%d"), Gift));
	}
}

void ARDHotel::InspectNow()
{
	int32 Faults = CountBroken() + CountLoosePlanks();
	for (int32 i = 0; i < RoomsOpen() && i < Rooms.Num(); ++i)
	{
		Faults += Rooms[i]->IsLampBroken();
	}
	for (const ARDPlayer* Each : Staff())
	{
		Faults += Each->IsDead();
	}
	if (Faults == 0)
	{
		Earn(150);
		Rating = FMath::Min(5.0f, Rating + 0.4f);
		Say(TEXT("The health inspector found NOTHING wrong. He is crying. Bonus: $150"));
	}
	else
	{
		const int32 Fine = FMath::Min(200, 25 * Faults);
		Earn(-Fine);
		Say(FString::Printf(TEXT("The health inspector found %d %s. Fine: $%d"), Faults, Faults == 1 ? TEXT("problem") : TEXT("problems"), Fine));
	}
	Noise(this, ERDNoise::Bell, FVector(700, 0, 150));
}

void ARDHotel::GiveAwards()
{
	Awards.Reset();
	Best = nullptr;
	Worst = nullptr;
	auto Count = [this](const ARDPlayer* Who, ERDDeed What)
	{
		const FTally* Mine = Tallies.Find(const_cast<ARDPlayer*>(Who));
		return Mine ? Mine->Count[static_cast<int32>(What)] : 0;
	};
	auto Winner = [this](TFunctionRef<int32(const ARDPlayer*)> Score, int32 AtLeast, int32& Most)
	{
		ARDPlayer* Top = nullptr;
		Most = AtLeast - 1;
		for (ARDPlayer* Who : Staff())
		{
			const int32 Points = Score(Who);
			if (Points > Most)
			{
				Most = Points;
				Top = Who;
			}
		}
		return Top;
	};
	int32 Most = 0;
	Best = Winner([&](const ARDPlayer* Who) { return 3 * Count(Who, ERDDeed::PleasedGuest) + 2 * Count(Who, ERDDeed::Repaired) + 3 * Count(Who, ERDDeed::CuredColleague); }, 1, Most);
	int32 Shame = 0;
	Worst = StaffCount() > 1 ? Winner([&](const ARDPlayer* Who) { return Who == Best ? 0 : 3 * Count(Who, ERDDeed::Sabotage) + 2 * Count(Who, ERDDeed::Tripped) + 2 * Count(Who, ERDDeed::WashedInnocent) + 2 * Count(Who, ERDDeed::Died) + Count(Who, ERDDeed::ThrewColleague) + Count(Who, ERDDeed::BrokeLight); }, 1, Shame) : nullptr;
	if (ARDPlayer* Clumsy = Winner([&](const ARDPlayer* Who) { return Count(Who, ERDDeed::Tripped); }, 1, Most))
	{
		Awards.Add(FString::Printf(TEXT("MOST TRIPS: %s (%d)"), *Clumsy->StaffName(), Most));
	}
	if (ARDPlayer* Cook = Winner([&](const ARDPlayer* Who) { return Count(Who, ERDDeed::Cooked) - Count(Who, ERDDeed::Served); }, 1, Most))
	{
		Awards.Add(FString::Printf(TEXT("WORST COOK: %s (%d dinners nobody ate)"), *Cook->StaffName(), Most));
	}
	if (ARDPlayer* Shady = Winner([&](const ARDPlayer* Who) { return 2 * Count(Who, ERDDeed::Accused) + 2 * Count(Who, ERDDeed::Sabotage) + Count(Who, ERDDeed::CutPower); }, 2, Most))
	{
		Awards.Add(FString::Printf(TEXT("MOST SUSPICIOUS: %s"), *Shady->StaffName()));
	}
	for (ARDPlayer* Who : Staff())
	{
		Who->FinishShift();
	}
}

// ---------------------------------------------------------------- The staff meeting

void ARDHotel::CallMeeting(ARDPlayer* Who)
{
	if (IsMeeting())
	{
		return;
	}
	if (Phase != ERDPhase::Night || StaffCount() < 2)
	{
		Say(StaffCount() < 2 ? TEXT("A meeting of one. You agree with yourself.") : TEXT("Staff meetings are for the night shift."));
		return;
	}
	if (bMeetingHeld)
	{
		Say(TEXT("One staff meeting a night. There is work to do."));
		return;
	}
	bMeetingHeld = true;
	MeetingEnds = GetServerWorldTimeSeconds() + MeetingTime;
	++MeetingNumber;
	for (ARDPlayer* Each : Staff())
	{
		Each->SetVote(255);
	}
	Noise(this, ERDNoise::Gong, FVector(700, -600, 150));
	Say(FString::Printf(TEXT("%s calls a STAFF MEETING. Who is possessed?"), Who ? *Who->StaffName() : TEXT("Somebody")));
	ForceNetUpdate();
}

void ARDHotel::Vote(ARDPlayer* Who, uint8 Number)
{
	if (!IsMeeting() || !Who || Who->IsDead())
	{
		return;
	}
	const bool bReal = Number == 99 || Staff().ContainsByPredicate([Number](const ARDPlayer* Each) { return Each->GetStaffNumber() == Number && !Each->IsDead(); });
	if (bReal)
	{
		Who->SetVote(Number);
		Noise(this, ERDNoise::Click, Who->GetActorLocation());
	}
}

void ARDHotel::Judge()
{
	MeetingEnds = 0.0f;
	ForceNetUpdate();
	ARDPlayer* Loser = nullptr;
	int32 Most = 0;
	bool bTie = false;
	int32 Nobody = 0;
	for (const ARDPlayer* Voter : Staff())
	{
		Nobody += Voter->GetVote() == 99;
	}
	for (ARDPlayer* Each : Staff())
	{
		int32 Against = 0;
		for (const ARDPlayer* Voter : Staff())
		{
			Against += Voter->GetVote() == Each->GetStaffNumber();
		}
		for (int32 i = 0; i < Against; ++i)
		{
			Deed(ERDDeed::Accused, Each);
		}
		bTie = Against == Most && Against > 0 ? true : Against > Most ? false : bTie;
		if (Against > Most)
		{
			Most = Against;
			Loser = Each;
		}
	}
	if (!Loser || bTie || Nobody >= Most)
	{
		Say(TEXT("The meeting could not agree on anything. Back to work."));
		return;
	}
	const bool bRight = Loser->IsPossessed();
	if (!bRight)
	{
		Earn(-60);
	}
	const FString Verdict = bRight ? FString::Printf(TEXT("The meeting was RIGHT about %s! Into the wash."), *Loser->StaffName()) : FString::Printf(TEXT("%s was innocent. The union wants $60. Into the wash anyway."), *Loser->StaffName());
	if (Loser->GetCarried())
	{
		Loser->GetCarried()->Release(FVector::ZeroVector);
	}
	ARDFixture* Machine = nullptr;
	for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDFixtureKind::Washer)
		{
			Machine = *It;
		}
	}
	if (Machine && !IsWashingOff() && Machine->Throw(Loser))
	{
		Say(Verdict);
		return;
	}
	// No machine to be had: a bucket of cold water does it.
	Loser->Wash();
	Loser->Knock(FVector(0, 0, 300));
	Say(Verdict);
}

// ---------------------------------------------------------------- Loose planks

int32 ARDHotel::CountLoosePlanks() const
{
	// Only the host keeps a list, so look for them.
	int32 Many = 0;
	for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
	{
		Many += It->Kind == ERDFixtureKind::Plank && It->IsLoose();
	}
	return Many;
}

int32 ARDHotel::PlanksWanted() const
{
	return FMath::Min(Planks.Num(), (Contract == ERDContract::CursedFloors ? 9 : 2) + StaffCount() / 2);
}

ARDFixture* ARDHotel::LoosenPlank(ARDPlayer* By)
{
	TArray<ARDFixture*> Fine;
	for (ARDFixture* Plank : Planks)
	{
		// Never right in front of somebody.
		const bool bSeen = Staff().ContainsByPredicate([Plank](const ARDPlayer* Who) { return FVector::Dist(Who->GetActorLocation(), Plank->GetActorLocation()) < 500.0; });
		if (!Plank->IsLoose() && !bSeen)
		{
			Fine.Add(Plank);
		}
	}
	if (Fine.IsEmpty())
	{
		return nullptr;
	}
	ARDFixture* Pick = Fine[FMath::RandRange(0, Fine.Num() - 1)];
	Pick->Loosen(By);
	return Pick;
}

void ARDHotel::TickPlanks()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (CountLoosePlanks() >= PlanksWanted())
	{
		NextPlank = Now + FMath::FRandRange(15.0, 35.0);
	}
	else if (Now > NextPlank)
	{
		LoosenPlank(nullptr);
		NextPlank = Now + (Phase == ERDPhase::Prep ? 0.3 : FMath::FRandRange(15.0, 35.0));
	}
	for (ARDPlayer* Who : Staff())
	{
		const UCharacterMovementComponent* Legs = Who->GetCharacterMovement();
		if (Who->IsDead() || Who->IsTumbling() || Who->IsStunned() || Who->Grab->IsHeld() || !Legs->IsMovingOnGround())
		{
			continue;
		}
		const FVector Feet = Who->GetActorLocation() - FVector(0, 0, 90);
		for (const ARDFixture* Plank : Planks)
		{
			const FVector Local = Plank->GetActorTransform().InverseTransformPosition(Feet);
			if (!Plank->IsLoose() || FMath::Abs(Local.Z) > 60.0)
			{
				continue;
			}
			if (Local.Size2D() < 170.0 && Now > NextCreak)
			{
				NextCreak = Now + 1.1;
				Noise(this, ERDNoise::Creak, Plank->GetActorLocation());
			}
			double* Again = TripAgain.Find(Who);
			// On a slow frame somebody can run right past a plank, so look at the whole step.
			const double Reach = Who->GetVelocity().Size2D() * GetWorld()->GetDeltaSeconds() * 0.5;
			if (FMath::Abs(Local.X) < 62.0 + Reach && FMath::Abs(Local.Y) < 26.0 + Reach && Who->GetVelocity().Size2D() > 190.0 && (!Again || Now > *Again))
			{
				TripAgain.Add(Who, Now + 3.5);
				++Trips;
				const bool bLoaded = Who->GetCarried() != nullptr;
				const FVector Way = Who->GetVelocity().GetSafeNormal2D();
				if (bLoaded)
				{
					Who->GetCarried()->Release(Way * 420.0 + FVector(0, 0, 220));
				}
				Who->Knock(Way * 260.0);
				Noise(this, ERDNoise::Creak, Plank->GetActorLocation());
				Deed(ERDDeed::Tripped, Who);
				Say(FString::Printf(TEXT("%s tripped over a loose plank%s"), *Who->StaffName(), bLoaded ? TEXT(" and dropped everything") : TEXT("")));
				break;
			}
		}
	}
}

// ---------------------------------------------------------------- Every moment

void ARDHotel::TickExtras()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 i = Deliveries.Num() - 1; i >= 0; --i)
	{
		if (Now > Deliveries[i].At)
		{
			const ERDGoods What = Deliveries[i].What;
			Deliveries.RemoveAt(i);
			Expected = Deliveries.Num();
			Deliver(What);
		}
	}
	if (Phase == ERDPhase::Prep || Phase == ERDPhase::Night)
	{
		TickPlanks();
	}
	if (IsMeeting())
	{
		const bool bAllIn = !Staff().ContainsByPredicate([](const ARDPlayer* Who) { return !Who->IsDead() && Who->GetVote() == 255; });
		if (bAllIn || MeetingLeft() <= 0.0f)
		{
			Judge();
		}
	}
	if (Phase == ERDPhase::Night && InspectorStage == 1 && TimeLeft() < NightTime * 0.45f)
	{
		InspectorStage = 2;
		Noise(this, ERDNoise::Honk, Porch);
		Say(TEXT("The HEALTH INSPECTOR comes in 40 seconds! Fix lamps, planks and pipes. Hide the dead."));
	}
	else if (Phase == ERDPhase::Night && InspectorStage == 2 && TimeLeft() < NightTime * 0.45f - 40.0f)
	{
		InspectorStage = 0;
		InspectNow();
	}
}
