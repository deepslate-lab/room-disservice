// The checks for everything that is new in version 5.  .\RunTests.ps1 -Part 4
#include "RDSelfTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RoomDisservice.h"
#include "RDController.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "RDStalker.h"
#include "RDTruck.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	ARDFixture* FindOne(const UObject* Near, ERDFixtureKind Kind, int32 Slot = -1)
	{
		for (TActorIterator<ARDFixture> It(Near->GetWorld()); It; ++It)
		{
			if (It->Kind == Kind && (Slot < 0 || It->Slot == Slot)) { return *It; }
		}
		return nullptr;
	}
	int32 CountOf(const UObject* Near, ERDPropKind Kind)
	{
		int32 Many = 0;
		for (TActorIterator<ARDProp> It(Near->GetWorld()); It; ++It) { Many += It->Kind == Kind && !It->IsActorBeingDestroyed(); }
		return Many;
	}
	bool Showing(const AActor* Who) { return Who && !Who->IsHidden(); }
}

void ARDSelfTest::BuildVersion5Steps()
{
	auto Hotel = [this] { return ARDHotel::Get(this); };
	auto Guest = [this](int32 Number) { return ARDHotel::Get(this)->GetGuests()[Number - 1].Get(); };
	// Puts something new straight into the host's hands.
	auto Give = [this](ERDPropKind Kind, const FRDDish& Dish = FRDDish())
	{
		if (URDGrabbable* Old = HostPlayer->GetCarried()) { Old->Release(FVector::ZeroVector); if (IsValid(Prop) && Prop->Grab == Old) { Prop->Destroy(); } }
		Prop = ARDProp::Make(GetWorld(), Kind, HostPlayer->GetActorLocation() + FVector(0, 0, 130), false);
		Prop->SetDish(Dish);
		Prop->Grab->Take(HostPlayer);
	};
	auto Held = [this] { return HostPlayer->GetCarried() ? Cast<ARDProp>(HostPlayer->GetCarried()->GetOwner()) : nullptr; };
	auto Stand = [this](const AActor* At, float Far, float Up)
	{
		const FVector Spot = At->GetActorLocation() + At->GetActorForwardVector() * Far;
		const float Floor = At->GetActorLocation().Z < -100.0 ? -260.0f : At->GetActorLocation().Z > 330.0 ? 432.0f : 92.0f;
		Place(HostPlayer, FVector(Spot.X, Spot.Y, Floor), At->GetActorLocation());
		LookAt(HostPlayer, At->GetActorLocation() + FVector(0, 0, Up));
	};

	// ---- Judging food, without a kitchen.
	Step(0.3f, [this]
	{
		FRDDish Order; Order.Food = FRDDish::Steak; Order.Salt = 2; Order.Pepper = 1;
		FRDDish Good = Order; Good.A = Good.B = FRDDish::Good;
		FRDDish Raw = Good; Raw.B = FRDDish::Raw;
		FRDDish Coal = Good; Coal.A = Coal.B = FRDDish::Burnt;
		FRDDish Salty = Good; Salty.Salt = 6;
		FRDDish Hot = Good; Hot.Pepper = 5;
		FRDDish Wrong = Good; Wrong.Food = FRDDish::Ham;
		FString Why;
		const float A = FRDDish::Judge(Order, Good, true, Why), B = FRDDish::Judge(Order, Raw, true, Why), C = FRDDish::Judge(Order, Coal, true, Why), D = FRDDish::Judge(Order, Salty, false, Why), E = FRDDish::Judge(Order, Hot, false, Why), F = FRDDish::Judge(Order, Wrong, false, Why);
		Check(A > 1.5f && B < A && C < B && D == 0.0f && E == 0.0f && F < 1.0f, FString::Printf(TEXT("good food pays more, raw and burnt less, salt mines get a slap (%.1f %.1f %.1f %.1f %.1f %.1f)"), A, B, C, D, E, F));
	});

	// ---- Lobby games.
	Step(0.3f, [this] { Place(HostPlayer, FVector(2075, 1060, 90), FVector(2075, 1730, 60)); Place(Friend, FVector(1500, 1250, 90), FVector(1600, 1790, 90)); Place(Dummy, FVector(1000, 1150, 90), FVector(1000, 1500, 90)); LookAt(HostPlayer, FVector(2075, 1730, 40)); });
	Step(0.6f, [this]
	{
		Shot(TEXT("n1_bowling"));
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { if (It->Kind == ERDPropKind::Ball) { Prop = *It; } }
		Prop->Grab->Take(HostPlayer);
	});
	Step(0.5f, [this] { Prop->Grab->Release(FVector::ZeroVector); Prop->SetActorLocation(FVector(2075, 1250, 40), false, nullptr, ETeleportType::TeleportPhysics); Prop->Mesh->SetPhysicsLinearVelocity(FVector(0, 1500, 0)); });
	Until(9.0f, [Hotel] { return !Hotel()->ScoreText().Contains(TEXT("Ghost bowling  nobody")); }, [this, Hotel] { Check(!Hotel()->ScoreText().Contains(TEXT("Ghost bowling  nobody")), FString::Printf(TEXT("a rolling head knocks over ghosts and sets a record (%s)"), *Hotel()->ScoreText())); });
	Step(2.5f, [this]
	{
		int32 Up = 0;
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { Up += It->Kind == ERDPropKind::Pin && It->GetActorUpVector().Z > 0.9; }
		Check(Up == 10, FString::Printf(TEXT("and the ghosts stand up again (%d)"), Up));
		Place(HostPlayer, FVector(1625, 1660, 90), FVector(1625, 1820, 90));
		LookAt(HostPlayer, FVector(1625, 1820, 90));
		FindOne(this, ERDFixtureKind::Whack)->UseBy(HostPlayer);
	});
	for (int32 i = 0; i < 12; ++i)
	{
		Step(0.5f, [this, i]
		{
			if (i == 3) { Shot(TEXT("n2_whack")); }
			for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { if (It->Kind == ERDFixtureKind::Whack && It->IsUp()) { It->UseBy(HostPlayer); } }
		});
	}
	Until(20.0f, [Hotel] { return !Hotel()->ScoreText().Contains(TEXT("Whack-a-ghost  nobody")); }, [this, Hotel] { Check(!Hotel()->ScoreText().Contains(TEXT("Whack-a-ghost  nobody")), FString::Printf(TEXT("whack-a-ghost counts hits (%s)"), *Hotel()->ScoreText())); });
	Step(0.4f, [this] { Place(HostPlayer, FVector(1080, 1350, 90), FVector(1080, 1896, 90)); LookAt(HostPlayer, FVector(1080, 1896, 160)); });
	Step(0.4f, [this, Give] { Shot(TEXT("n3_target")); Give(ERDPropKind::Pillow); });
	Step(0.5f, [this] { Prop->Grab->Release(FVector(0, 1500, 120)); });
	Step(1.5f, [this, Hotel] { Check(!Hotel()->ScoreText().Contains(TEXT("Long throw  nobody")), TEXT("hitting the target measures the throw")); if (IsValid(Prop)) { Prop->Destroy(); } });
	Step(0.4f, [this, Hotel]
	{
		const ARDFixture* Button = FindOne(this, ERDFixtureKind::RaceStart);
		Place(HostPlayer, FVector(1960, -420, 90), FVector(1250, -720, 90));
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { if (It->Kind == ERDPropKind::Cart) { Prop = *It; } }
		Prop->Grab->Take(HostPlayer);
		const_cast<ARDFixture*>(Button)->UseBy(HostPlayer);
		Check(Hotel()->IsRacing(), TEXT("the button starts a trolley race"));
	});
	for (int32 i = 0; i < ARDHotel::RacePosts; ++i)
	{
		if (i == 1) { Step(0.5f, [this] { Shot(TEXT("n4_race")); }); }
		Step(0.7f, [this, i] { const FVector At = ARDHotel::RacePost(i); HostPlayer->TeleportTo(FVector(At.X, At.Y, 92), HostPlayer->GetActorRotation(), false, true); });
	}
	Step(0.7f, [this, Hotel] { Check(!Hotel()->IsRacing() && !Hotel()->ScoreText().Contains(TEXT("Trolley race  nobody")), FString::Printf(TEXT("once round the posts finishes the race (%s)"), *Hotel()->ScoreText())); if (HostPlayer->GetCarried()) { HostPlayer->GetCarried()->Release(FVector::ZeroVector); } Tell(TEXT("NewScores"), FVector(Hotel()->ScoreText().Len(), 0, 0)); });

	// ---- The truck.
	Step(0.4f, [this, Hotel] { Hotel()->SetMoney(2000); Hotel()->Order(ERDGoods::Food, HostPlayer); Place(HostPlayer, FVector(2650, -250, 90), FVector(3650, 0, 90)); LookAt(HostPlayer, FVector(3650, -50, 120)); });
	Until(16.0f, [Hotel] { return Hotel()->TruckAge() > ARDTruck::DriveIn + 0.5f; }, [this, Hotel]
	{
		int32 Seen = 0;
		for (TActorIterator<ARDTruck> It(GetWorld()); It; ++It) { Seen += Showing(*It); }
		Check(Seen == 1, FString::Printf(TEXT("a delivery truck drives up (%d)"), Seen));
		Shot(TEXT("n5_truck"));
		Tell(TEXT("NewTruck"));
	});
	Until(12.0f, [Hotel] { return Hotel()->OnTheWay() == 0; }, [this] { Check(CountOf(this, ERDPropKind::Groceries) == 1, TEXT("and leaves a box of food")); });
	Step(0.4f, [this, Hotel] { Hotel()->SetStock(9, 0); Hotel()->StartPhase(ERDPhase::Prep); Hotel()->StartPhase(ERDPhase::Night); });

	// ---- Dealing wishes.
	Step(0.4f, [this, Hotel]
	{
		TArray<ERDWant> All;
		for (int32 i = 1; i < static_cast<int32>(ERDWant::Count); ++i) { All.Add(static_cast<ERDWant>(i)); }
		TMap<ERDWant, int32> Before, Drawn;
		for (ERDWant Each : All) { Before.Add(Each, Hotel()->TimesDealt(Each)); }
		bool bDinner = Before[ERDWant::Dinner] > 0;
		const ERDWant First = Hotel()->Deal(All, ERDWant::None);
		Drawn.FindOrAdd(First)++;
		for (int32 i = 1; i < 24; ++i) { Drawn.FindOrAdd(Hotel()->Deal(All, ERDWant::None))++; }
		int32 Most = 0;
		for (const auto& Each : Drawn) { Most = FMath::Max(Most, Each.Value); }
		const int32 Light = Hotel()->TimesDealt(ERDWant::Dark) + Hotel()->TimesDealt(ERDWant::Bright);
		const int32 Heat = Hotel()->TimesDealt(ERDWant::Cold) + Hotel()->TimesDealt(ERDWant::Warm);
		Check((bDinner || First == ERDWant::Dinner) && Most == 1 && Light <= 1 && Heat <= 1, FString::Printf(TEXT("24 wishes, none twice, dinner first, one about light and one about heat (%d different, light %d, heat %d)"), Drawn.Num(), Light, Heat));
	});

	// ---- Cooking, by hand.
	Step(0.4f, [this, Hotel, Stand]
	{
		Machine = FindOne(this, ERDFixtureKind::Cooker, 0);
		Place(HostPlayer, Machine->GetActorLocation() + FVector(0, 135, 92), Machine->GetActorLocation());
		LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 90));
		Place(Friend, FVector(-1000, 0, 90), FVector(0, 0, 90));
		Check(FindOne(this, ERDFixtureKind::Cooker, 1)->IsShutDown(), TEXT("the second stove waits for a bigger hotel"));
		Hotel()->SetUpgrade(ERDUpgrade::Rooms, 1);
		Check(!FindOne(this, ERDFixtureKind::Cooker, 1)->IsShutDown(), TEXT("and then it works"));
		Hotel()->SetUpgrade(ERDUpgrade::Rooms, 0);
		FindOne(this, ERDFixtureKind::Fridge, 1)->UseBy(HostPlayer);
	});
	Step(0.5f, [this, Held] { Check(Held() && Held()->Kind == ERDPropKind::RawFood && Held()->Dish.Food == FRDDish::Steak, TEXT("the first fridge has steak")); LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 90)); HostPlayer->PressUse(); });
	Step(0.6f, [this, Give, Held] { Check(Machine->IsCooking() && !Held(), TEXT("it goes in the pan with one press")); Shot(TEXT("n6_pan")); Tell(TEXT("NewPan"), FVector(FRDDish::Steak, 0, 0)); Give(ERDPropKind::Salt); });
	Step(0.5f, [this] { HostPlayer->PressUse(); });
	Step(0.25f, [this] { HostPlayer->PressUse(); Shot(TEXT("n7_salt")); });
	Step(0.4f, [this, Give] { Check(Machine->GetPan().Salt == 2, FString::Printf(TEXT("two shakes are two salt (%d)"), Machine->GetPan().Salt)); Give(ERDPropKind::Pepper); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.4f, [this] { Check(Machine->GetPan().Pepper == 1, TEXT("and one of pepper")); HostPlayer->GetCarried()->Release(FVector(200, 0, 0)); Prop->Destroy(); Machine->SkipCooking(7.5f); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.2f, [this] { Shot(TEXT("n8_flip")); });
	Step(0.4f, [this, Give] { Machine->SkipCooking(7.5f); Give(ERDPropKind::Plate); });
	Step(0.4f, [this] { Shot(TEXT("n9_done")); HostPlayer->PressUse(); });
	Step(0.5f, [this, Held, Guest]
	{
		ARDProp* Meal = Held();
		Check(Meal && Meal->Kind == ERDPropKind::Dinner && Meal->Dish.A == FRDDish::Good && Meal->Dish.B == FRDDish::Good && Meal->Dish.Salt == 2 && Meal->Dish.Pepper == 1 && !Machine->IsCooking(), FString::Printf(TEXT("a plate takes it out of the pan (%s)"), Meal ? *Meal->Dish.Look() : TEXT("nothing")));
		Shot(TEXT("n10_dinner"));
		FRDDish Order; Order.Food = FRDDish::Steak; Order.Salt = 2; Order.Pepper = 1;
		Guest(1)->ForceWant(ERDWant::Dinner, 60.0f);
		Guest(1)->SetOrder(Order);
		Coins = ARDHotel::Get(this)->GetMoney();
		if (Meal) { Meal->Grab->Release(FVector::ZeroVector); Meal->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(0, -100, 80), false, nullptr, ETeleportType::TeleportPhysics); }
	});
	Step(2.5f, [this, Hotel, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content && Hotel()->GetMoney() - Coins >= 40, FString::Printf(TEXT("a perfect dinner gets a big tip ($%d, \"%s\")"), Hotel()->GetMoney() - Coins, *Hotel()->GetNews())); });
	Step(0.4f, [this, Hotel, Guest, Give]
	{
		FRDDish Order; Order.Food = FRDDish::Steak; Order.Salt = 1;
		FRDDish Awful; Awful.Food = FRDDish::Steak; Awful.A = Awful.B = FRDDish::Good; Awful.Salt = 8;
		Guest(1)->ForceWant(ERDWant::Dinner, 60.0f);
		Guest(1)->SetOrder(Order);
		const FVector At = Guest(1)->GetRoom()->GetActorLocation();
		Place(HostPlayer, At + FVector(0, -120, 92), At + FVector(0, 110, 90));
		Give(ERDPropKind::Dinner, Awful);
		Coins = Hotel()->GetMoney();
	});
	Until(3.0f, [this] { return HostPlayer->IsTumbling(); }, [this, Hotel] { Check(HostPlayer->IsTumbling() && Hotel()->GetMoney() == Coins - 10, FString::Printf(TEXT("eight shakes of salt get you slapped ($%d)"), Hotel()->GetMoney() - Coins)); Shot(TEXT("n11_slap")); });
	Step(2.0f, [this] { FRDDish Raw; Raw.Food = FRDDish::Ham; ARDProp* Meat = ARDProp::Make(GetWorld(), ERDPropKind::RawFood, FVector(-600, -900, 100), false); Meat->SetDish(Raw); Machine->PutInPan(Meat, HostPlayer); Machine->SkipCooking(24.0f); });
	Step(0.8f, [this] { Check(Machine->IsBroken() && !Machine->IsCooking(), TEXT("forgotten food sets the kitchen on fire")); Place(HostPlayer, Machine->GetActorLocation() + FVector(0, 250, 92), Machine->GetActorLocation()); LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 90)); });
	Step(0.5f, [this] { Shot(TEXT("n12_fire")); Machine->Repair(); });

	// ---- Water, coffee and cocktails.
	Step(0.4f, [this, Hotel, Stand, Give] { Stand(FindOne(this, ERDFixtureKind::Dispenser, 0), 130, 20); Give(ERDPropKind::Cup); });
	Step(0.5f, [this] { LookAt(HostPlayer, FindOne(this, ERDFixtureKind::Dispenser, 0)->GetActorLocation() + FVector(0, 0, 20)); Shot(TEXT("n13_water")); });
	for (int32 i = 0; i < 4; ++i) { Step(0.3f, [this] { HostPlayer->PressUse(); }); }
	Step(0.4f, [this, Held] { Check(Held() && Held()->Dish.Food == FRDDish::Water && Held()->Dish.A == 4, FString::Printf(TEXT("four presses fill a cup (%d)"), Held() ? Held()->Dish.A : -1)); HostPlayer->PressJump(); });
	Step(0.15f, [this] { HostPlayer->StopJumping(); });
	Step(1.0f, [this, Held, Guest]
	{
		Check(Held() && Held()->Dish.A == 3, TEXT("jumping spills some"));
		Guest(1)->ForceWant(ERDWant::Water, 60.0f);
		ARDProp* Cup = Held();
		Cup->Grab->Release(FVector::ZeroVector);
		Cup->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(0, -100, 40), false, nullptr, ETeleportType::TeleportPhysics);
	});
	Step(2.5f, [this, Guest, Give] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("a glass of water is delivered")); Guest(1)->ForceWant(ERDWant::Cocktail, 60.0f); Give(ERDPropKind::Glass); });
	Step(0.4f, [this, Held, Guest]
	{
		const FRDDish Order = Guest(1)->GetOrder();
		for (int32 Tap = 0; Tap < 3; ++Tap) { for (int32 i = 0; i < (Tap == 0 ? Order.A : Tap == 1 ? Order.B : Order.Salt); ++i) { FindOne(this, ERDFixtureKind::BottleTap, Tap)->UseBy(HostPlayer); } }
		FString Why;
		Check(Held() && FRDDish::Judge(Order, Held()->Dish, true, Why) > 1.5f, FString::Printf(TEXT("a cocktail can be mixed to order (%s)"), *Order.Recipe()));
		Held()->Grab->Release(FVector::ZeroVector);
		Prop->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(0, -100, 40), false, nullptr, ETeleportType::TeleportPhysics);
	});
	Step(2.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("and drunk")); });

	// ---- Wishes that are done at the thing itself.
	struct FChore { ERDWant What; int32 Presses; float Between; const TCHAR* Name; };
	for (const FChore& Job : { FChore{ ERDWant::Toilet, 8, 0.12f, TEXT("unblocking the toilet") }, FChore{ ERDWant::BedMade, 4, 0.12f, TEXT("making the bed") }, FChore{ ERDWant::Aerial, 8, 0.12f, TEXT("turning the aerial") }, FChore{ ERDWant::Knocking, 3, 0.35f, TEXT("finding the knocking") } })
	{
		Step(0.4f, [this, Guest, Job]
		{
			Guest(1)->ForceWant(Job.What, 60.0f);
			Machine = ARDFixture::ChoreOf(Guest(1)->GetRoom());
			const FVector At = Machine->GetActorLocation(), Middle = Guest(1)->GetRoom()->GetActorLocation();
			const FVector Way = (FVector(Middle.X, Middle.Y, 0) - FVector(At.X, At.Y, 0)).GetSafeNormal();
			Place(HostPlayer, FVector(At.X, At.Y, Middle.Z + 92) + Way * 170, At);
			LookAt(HostPlayer, At);
			Check(!Machine->IsJobDone(), FString::Printf(TEXT("%s is needed"), Job.Name));
		});
		Step(0.6f, [this, Job] { Shot(*FString::Printf(TEXT("n14_%d"), static_cast<int32>(Job.What))); Check(Cast<ARDFixture>(HostPlayer->FindUsable()) == Machine, FString::Printf(TEXT("%s can be reached and pointed at"), Job.Name)); });
		for (int32 i = 0; i < Job.Presses; ++i) { Step(Job.Between, [this] { if (!Machine->IsJobDone()) { Machine->UseBy(HostPlayer); } }); }
		Step(1.8f, [this, Guest, Job] { Check(Guest(1)->GetState() == ERDGuestState::Content, FString::Printf(TEXT("%s makes a guest happy"), Job.Name)); });
	}
	Step(0.4f, [this, Guest] { Guest(1)->ForceWant(ERDWant::Bath, 60.0f); Machine = ARDFixture::ChoreOf(Guest(1)->GetRoom()); Machine->UseBy(HostPlayer); const FVector Middle = Guest(1)->GetRoom()->GetActorLocation(); Place(HostPlayer, Middle + FVector(40, -60, 92), Machine->GetActorLocation()); LookAt(HostPlayer, Machine->GetActorLocation()); });
	Until(12.0f, [this] { return Machine->GetAmount() > 0.86f; }, [this] { Shot(TEXT("n15_bath")); Machine->UseBy(HostPlayer); });
	Step(1.0f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("a bath turned off in time makes a guest happy")); });
	Step(0.4f, [this, Hotel, Guest] { Guest(1)->ForceWant(ERDWant::Bath, 60.0f); Coins = Hotel()->GetMoney(); Machine->UseBy(HostPlayer); });
	Until(16.0f, [this, Hotel] { return Hotel()->GetMoney() < Coins; }, [this, Hotel] { Check(Hotel()->GetMoney() == Coins - 15, TEXT("a forgotten bath overflows")); });
	Step(1.5f, [this, Guest] { Guest(1)->ForceWant(ERDWant::Plant, 60.0f); Machine = ARDFixture::ChoreOf(Guest(1)->GetRoom()); Place(HostPlayer, Guest(1)->GetRoom()->GetActorLocation() + FVector(0, -200, 92), Machine->GetActorLocation()); });
	Step(0.4f, [this, Give] { LookAt(HostPlayer, Machine->GetActorLocation()); FRDDish Raw; Raw.Food = FRDDish::Ham; Give(ERDPropKind::RawFood, Raw); });
	Step(0.4f, [this] { Shot(TEXT("n16_plant")); Machine->UseBy(HostPlayer); });
	Step(1.8f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("the plant eats meat, not staff")); });

	// ---- The other new wishes.
	Step(0.4f, [this, Guest] { Guest(1)->ForceWant(ERDWant::Bats, 60.0f); });
	Step(0.8f, [this, Guest] { Check(CountOf(this, ERDPropKind::Bat) == 3 && Guest(1)->GetState() == ERDGuestState::Waiting, TEXT("three bats move in")); Shot(TEXT("n17_bats")); });
	Step(1.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Waiting, TEXT("bats do not leave by themselves")); for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { if (It->Kind == ERDPropKind::Bat) { It->Grab->Take(HostPlayer); FindOne(this, ERDFixtureKind::Trash)->UseBy(HostPlayer); } } });
	Step(1.0f, [this, Guest, Give] { Check(CountOf(this, ERDPropKind::Bat) == 0 && Guest(1)->GetState() == ERDGuestState::Content, FString::Printf(TEXT("bats in the bin make a guest happy (%d left)"), CountOf(this, ERDPropKind::Bat))); Give(ERDPropKind::Duck); FindOne(this, ERDFixtureKind::WrapTable)->UseBy(HostPlayer); });
	Step(0.4f, [this, Held, Guest] { Check(Held() && Held()->Kind == ERDPropKind::Present, TEXT("anything can be wrapped as a present")); Guest(1)->ForceWant(ERDWant::Present, 60.0f); if (ARDProp* Gift = Held()) { Gift->Grab->Release(FVector::ZeroVector); Gift->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(0, -100, 40), false, nullptr, ETeleportType::TeleportPhysics); } });
	Step(2.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("and delivered")); Guest(1)->ForceWant(ERDWant::Photo, 60.0f); const FVector At = Guest(1)->GetRoom()->GetActorLocation(); Place(HostPlayer, At + FVector(-60, -130, 92), At + FVector(0, 110, 90)); });
	Step(4.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Waiting, TEXT("a family photo needs the family")); const FVector At = Guest(1)->GetRoom()->GetActorLocation(); Place(Friend, At + FVector(80, -130, 92), At + FVector(0, 110, 90)); });
	Until(8.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::Content; }, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("two people standing still make a photo")); Guest(1)->ForceWant(ERDWant::Seance, 60.0f); });
	Until(11.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::Content; }, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("a seance works with everybody there is")); Guest(1)->ForceWant(ERDWant::WakeUp, 60.0f); Coins = ARDHotel::Get(this)->GetMoney(); });
	Step(26.0f, [this] { HostPlayer->PressScream(); });
	Step(0.6f, [this, Hotel, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content && Hotel()->GetMoney() - Coins > 25, FString::Printf(TEXT("a wake-up scream at the right time pays well ($%d)"), Hotel()->GetMoney() - Coins)); Guest(1)->ForceWant(ERDWant::PillowFight, 60.0f); });
	Step(0.3f, [this, Guest] { const FVector At = Guest(1)->GetRoom()->GetActorLocation(); Place(HostPlayer, At + FVector(0, -100, 92), At + FVector(300, -100, 90)); });
	Step(0.3f, [this] { LookAt(HostPlayer, HostPlayer->GetActorLocation() + FVector(300, 0, 40)); });
	for (int32 i = 0; i < 8; ++i)
	{
		Step(0.3f, [this, Give, Guest] { if (Guest(1)->GetState() == ERDGuestState::Waiting) { Give(ERDPropKind::Pillow); } });
		Step(0.3f, [this, Guest] { if (Guest(1)->GetState() == ERDGuestState::Waiting && HostPlayer->GetCarried()) { Prop->Grab->Release(FVector(1000, 0, 60)); } });
		Step(0.6f, [this] { if (IsValid(Prop)) { Prop->Destroy(); } });
	}
	Step(0.4f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("a pillow fight makes a guest happy")); });

	// ---- Trash, the lift and the paddles.
	Step(0.4f, [this, Give] { Machine = FindOne(this, ERDFixtureKind::Trash); Give(ERDPropKind::Duck); Prop->Grab->Release(FVector::ZeroVector); Prop->SetActorLocation(Machine->GetActorLocation() + FVector(0, 0, 230), false, nullptr, ETeleportType::TeleportPhysics); OldHat = CountOf(this, ERDPropKind::Duck); });
	Step(1.6f, [this] { Check(CountOf(this, ERDPropKind::Duck) < OldHat, TEXT("a duck dropped in the bin is gone")); });
	Step(0.4f, [this] { Place(HostPlayer, FVector(-2260, -390, 92), FVector(-2120, -390, 90)); for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { if (It->Kind == ERDFixtureKind::LiftButton && It->Slot == 2 && It->GetActorLocation().Z > 0.0 && It->GetActorLocation().Z < 300.0) { Machine = *It; } } });
	Step(0.4f, [this] { LookAt(HostPlayer, Machine->GetActorLocation()); });
	Step(0.4f, [this] { Shot(TEXT("n18_lift")); HostPlayer->PressUse(); });
	Step(3.0f, [this] { Check(HostPlayer->GetActorLocation().Z > 400.0, FString::Printf(TEXT("the lift goes up (%.0f)"), HostPlayer->GetActorLocation().Z)); for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { if (It->Kind == ERDFixtureKind::LiftButton && It->Slot == 0 && It->GetActorLocation().Z > 330.0) { It->UseBy(HostPlayer); } } });
	Step(3.0f, [this] { Check(HostPlayer->GetActorLocation().Z < -200.0, FString::Printf(TEXT("and down to the basement (%.0f)"), HostPlayer->GetActorLocation().Z)); Tell(TEXT("NewSelf"), Friend->GetActorLocation()); });
	Step(0.4f, [this, Hotel] { Hotel()->SetMoney(500); Machine = FindOne(this, ERDFixtureKind::MedBed); Place(HostPlayer, FVector(Machine->GetActorLocation().X, 690, 92), Machine->GetActorLocation()); Friend->Die(); Machine->Admit(Friend, HostPlayer); });
	Step(1.25f, [this] { LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 60)); Shot(TEXT("n19_paddles")); const int32 Before = ARDHotel::Get(this)->GetMoney(); Machine->UseBy(HostPlayer); OldHat = ARDHotel::Get(this)->GetMoney() - Before; });
	Step(0.8f, [this, Hotel] { Check(!Friend->IsDead() && OldHat == Hotel()->ReviveFee() / 2, FString::Printf(TEXT("a well-timed shock is faster and half price ($%d back)"), OldHat)); });
	Step(3.0f, [this] { Friend->Die(); Machine->Admit(Friend, HostPlayer); });
	Step(0.5f, [this] { Machine->UseBy(HostPlayer); });
	Step(0.2f, [this] { Check(HostPlayer->IsTumbling() && Friend->IsDead(), TEXT("a badly timed one shocks the doctor")); });
	Step(4.5f, [this] { Check(!Friend->IsDead(), TEXT("and the patient still recovers")); });

	// ---- The dark: failing lights, torch, hiding and the second creature.
	Step(0.4f, [this, Hotel] { Place(HostPlayer, FVector(-900, 0, 92), FVector(-2000, 0, 90)); Place(Friend, FVector(-1000, 0, 92), FVector(-2000, 0, 90)); Hotel()->StartFailing(); });
	Step(2.5f, [this, Hotel] { Check(Hotel()->Failing() > 0.3f && Hotel()->Failing() < 0.9f, FString::Printf(TEXT("the lights go one after another (%.2f)"), Hotel()->Failing())); LookAt(HostPlayer, FVector(0, 0, 100)); });
	Step(0.4f, [this, Hotel] { Shot(TEXT("n20_failing")); Hotel()->SetPower(false, nullptr); });
	Step(0.6f, [this] { Check(HostPlayer->IsTorchLit(), TEXT("in the dark the torch is on")); Shot(TEXT("n21_torch")); HostPlayer->PressTorch(); });
	Step(0.4f, [this] { Check(!HostPlayer->IsTorchLit(), TEXT("it can be switched off")); HostPlayer->PressTorch(); HostPlayer->SetBattery(0.004f); });
	Step(2.5f, [this] { Check(!HostPlayer->IsTorchLit(), FString::Printf(TEXT("and its battery runs out (%.2f)"), HostPlayer->GetBattery())); HostPlayer->SetBattery(1.0f); });
	Step(0.3f, [this, Hotel] { Machine = FindOne(this, ERDFixtureKind::Hideout, 1); for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { if (It->Kind == ERDFixtureKind::Hideout && FVector::Dist(It->GetActorLocation(), FVector(-1310, -300, 0)) < 20.0) { Machine = *It; } } Place(HostPlayer, Machine->GetActorLocation() + Machine->GetActorForwardVector() * 130 + FVector(0, 0, 92), Machine->GetActorLocation()); Place(Friend, FVector(2000, 300, 92), FVector(0, 300, 90)); });
	Step(0.4f, [this] { LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 100)); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.7f, [this, Hotel] { Check(HostPlayer->IsHiding(), TEXT("a cupboard is a hiding place")); Shot(TEXT("n22_hiding")); Tell(TEXT("NewHide"), FVector(1, 0, 0)); Coins = Hotel()->GetStalker()->GetCatches(); });
	Step(5.0f, [this, Hotel] { Hotel()->GetStalker()->SetActorLocation(Machine->GetActorLocation() + Machine->GetActorForwardVector() * 200); });
	Step(2.5f, [this, Hotel] { Check(!HostPlayer->IsDead() && HostPlayer->IsHiding(), TEXT("it walks past somebody who is hiding")); HostPlayer->PressUse(); });
	Step(0.5f, [this, Hotel] { Check(!HostPlayer->IsHiding() && !HostPlayer->Grab->IsPinned(), TEXT("and out again")); Hotel()->SetPower(true, nullptr); Tell(TEXT("NewHide"), FVector(0, 0, 0)); });
	Step(1.0f, [this, Hotel]
	{
		HostPlayer->Revive(); Friend->Revive();
		Place(HostPlayer, FVector(-300, 0, 92), FVector(-2000, 0, 90));
		LookAt(HostPlayer, FVector(-2000, 0, 130));
		Check(Hotel()->GetStalker()->Glimpse(HostPlayer), TEXT("something can stand at the end of the corridor"));
	});
	Step(0.25f, [this] { Shot(TEXT("n23_glimpse")); });
	Step(4.0f, [this, Hotel] { Check(!Hotel()->GetStalker()->IsHunting() && !HostPlayer->IsDead(), TEXT("and be gone")); Hotel()->SetNight(4); Hotel()->SetPower(false, nullptr); });
	Until(20.0f, [Hotel] { return Hotel()->GetTwin() && Hotel()->GetTwin()->IsHunting(); }, [this, Hotel] { Check(Hotel()->GetTwin() && Hotel()->GetTwin()->IsHunting() && Hotel()->GetTwin()->IsTwin(), TEXT("from the fourth night there are two of them")); Hotel()->SetPower(true, nullptr); Hotel()->StartPhase(ERDPhase::Morning); });
	Step(1.0f, [this] { Tell(TEXT("Quit")); });
	Step(2.0f, [this] { UE_LOG(LogRoom, Display, TEXT("ROOMTEST DONE [host]")); FPlatformMisc::RequestExit(false); });
}

void ARDSelfTest::SeeVersion5(FName What)
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (What == TEXT("NewScores"))
	{
		Check(FMath::Abs(Hotel->ScoreText().Len() - TruthNow.X) < 1.0, TEXT("sees the same records"));
	}
	else if (What == TEXT("NewTruck"))
	{
		int32 Seen = 0;
		for (TActorIterator<ARDTruck> It(GetWorld()); It; ++It) { Seen += Showing(*It); }
		Check(Seen == 1, FString::Printf(TEXT("sees the truck too (%d)"), Seen));
	}
	else if (What == TEXT("NewPan"))
	{
		const ARDFixture* Pot = FindOne(this, ERDFixtureKind::Cooker, 0);
		Check(Pot && Pot->GetPan().Food == static_cast<uint8>(TruthNow.X), TEXT("sees what is in the pan"));
	}
	else if (What == TEXT("NewSelf"))
	{
		Check(FVector::Dist(Friend->GetActorLocation(), TruthNow) < 60.0, TEXT("did not get in the lift"));
	}
	else if (What == TEXT("NewHide"))
	{
		Check(HostPlayer->IsHiding() == (TruthNow.X > 0.5), FString::Printf(TEXT("sees whether a colleague hides (%d)"), HostPlayer->IsHiding()));
	}
}
