// The kitchen, the drinks, the chores in the bedrooms and the bins. Everything older is in RDFixture.cpp.
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace
{
	/** Seconds on the heat before one side is done, and before it is ruined. */
	constexpr float DoneAt = 7.0f;
	constexpr float BurntAt = 14.0f;
	constexpr float FireAt = 23.0f;
	constexpr float PanTop = 93.0f;

	uint8 Doneness(float Seconds) { return Seconds < DoneAt ? FRDDish::Raw : Seconds < BurntAt ? FRDDish::Good : FRDDish::Burnt; }

	ARDProp* InHand(const ARDPlayer* Who)
	{
		return Who && Who->GetCarried() ? Cast<ARDProp>(Who->GetCarried()->GetOwner()) : nullptr;
	}

	const TCHAR* FoodMesh(int32 Food, int32 Done)
	{
		static const TCHAR* const Names[3][3] =
		{
			{ TEXT("K_food_ingredient_steak"), TEXT("K_food_ingredient_steak"), TEXT("K_food_ingredient_steak") },
			{ TEXT("K_food_ingredient_burger_uncooked"), TEXT("K_food_ingredient_burger_cooked"), TEXT("K_food_ingredient_burger_trash") },
			{ TEXT("K_food_ingredient_ham"), TEXT("K_food_ingredient_ham_cooked"), TEXT("K_food_ingredient_ham_trash") },
		};
		return Names[FMath::Clamp(Food - 1, 0, 2)][FMath::Clamp(Done, 0, 2)];
	}
}

bool ARDFixture::IsMore() const
{
	return Kind == ERDFixtureKind::Cooker || Kind >= ERDFixtureKind::Fridge;
}

ARDFixture* ARDFixture::ChoreOf(const ARDRoom* Room)
{
	if (Room)
	{
		for (TActorIterator<ARDFixture> It(Room->GetWorld()); It; ++It)
		{
			if (It->Kind == ERDFixtureKind::Chore && It->Room == Room)
			{
				return *It;
			}
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- Looks

void ARDFixture::DressMore()
{
	if (Kind >= ERDFixtureKind::Fridge || Kind == ERDFixtureKind::Cooker || Kind == ERDFixtureKind::MedBed || Kind == ERDFixtureKind::Computer)
	{
		// The plain box stays as something to bump into and point at. The model is what people see.
		Main->SetVisibility(false);
	}
	if (Kind >= ERDFixtureKind::Fridge)
	{
		Knob->SetVisibility(false);
	}
	switch (Kind)
	{
	case ERDFixtureKind::Cooker:
		Knob->SetVisibility(false);
		RDArt::Fit(Art1, TEXT("K_stove_single"), FVector(92, 92, 95), FVector::ZeroVector);
		RDArt::Fit(Art2, TEXT("K_pan_A"), FVector(0, 44, 0), FVector(4, 0, PanTop), 90);
		Art2->SetVisibility(true);
		break;
	case ERDFixtureKind::Fridge:
		RDArt::Fit(Art1, Slot == 1 ? TEXT("K_fridge_A") : Slot == 2 ? TEXT("K_fridge_B") : TEXT("I_Fridge"), FVector(80, 90, 195), FVector::ZeroVector);
		break;
	case ERDFixtureKind::Dispenser:
		if (Slot == 1)
		{
			RDArt::Fit(Art1, TEXT("C_Cafe_Coffee_Machine_1"), FVector(0, 80, 0), FVector::ZeroVector);
		}
		else
		{
			// A white box with a big blue bottle upside down on top.
			Main->SetVisibility(true);
			Art2->SetStaticMesh(Shapes[2]);
			Art2->SetRelativeLocation(FVector(0, 0, 128));
			Art2->SetRelativeScale3D(FVector(0.32, 0.32, 0.46));
			RDArt::Tint(Art2, FLinearColor(0.12f, 0.42f, 0.80f));
			Knob->SetVisibility(true);
		}
		break;
	case ERDFixtureKind::BottleTap:
	{
		static const FLinearColor Mix[3] = { FLinearColor(0.75f, 0.03f, 0.03f), FLinearColor(0.05f, 0.55f, 0.08f), FLinearColor(0.05f, 0.12f, 0.80f) };
		RDArt::Fit(Art1, Slot == 1 ? TEXT("I_Bottle_2") : TEXT("I_Bottle_1"), FVector(0, 0, 46), FVector::ZeroVector);
		RDArt::Tint(Art1, Mix[Slot % 3] * 1.8f);
		break;
	}
	case ERDFixtureKind::WrapTable:
		RDArt::Fit(Art1, TEXT("F_Work_Table_06"), FVector(75, 140, 82), FVector::ZeroVector);
		RDArt::Fit(Art2, TEXT("H_pumpkin_orange_small"), FVector(0, 24, 0), FVector(0, 48, 82));
		break;
	case ERDFixtureKind::Trash:
		Main->SetVisibility(true);
		Knob->SetVisibility(true);
		break;
	case ERDFixtureKind::Hideout:
		RDArt::Fit(Art1, Slot % 2 ? TEXT("F_Closet_02") : TEXT("F_Closet_01"), FVector(75, 115, 205), FVector::ZeroVector);
		break;
	case ERDFixtureKind::Chore:
		Main->SetCollisionResponseToAllChannels(ECR_Ignore);
		Main->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Art1->SetStaticMesh(Shapes[2]);
		RDArt::Tint(Art1, FLinearColor(0.05f, 0.30f, 0.45f));
		Art2->SetStaticMesh(Shapes[1]);
		RDArt::Tint(Art2, FLinearColor(6.0f, 3.5f, 0.2f));
		break;
	case ERDFixtureKind::PriceBoard:
	case ERDFixtureKind::Scores:
	case ERDFixtureKind::Target:
		Main->SetVisibility(true);
		break;
	case ERDFixtureKind::Whack:
	case ERDFixtureKind::LiftButton:
	case ERDFixtureKind::RaceStart:
		Main->SetVisibility(true);
		Knob->SetVisibility(true);
		break;
	case ERDFixtureKind::MedBed:
		RDArt::Fit(Art1, TEXT("I_Bed"), FVector(215, 98, 62), FVector::ZeroVector);
		break;
	case ERDFixtureKind::Computer:
		Knob->SetVisibility(true);
		Main->SetVisibility(true);
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Hints

FString ARDFixture::HintMore(const ARDPlayer* Viewer) const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const ARDProp* Held = InHand(Viewer);
	const bool bEvil = Viewer && Viewer->IsPossessed();
	switch (Kind)
	{
	case ERDFixtureKind::Cooker:
	{
		if (IsShutDown())
		{
			return TEXT("this stove is not connected yet. A bigger hotel gets a second one");
		}
		if (Pan.IsEmpty())
		{
			return Held && Held->Kind == ERDPropKind::RawFood ? FString::Printf(TEXT("put the %s in the pan"), FRDDish::Name(Held->Dish.Food)) : FString(TEXT("an empty pan. Get meat from a fridge"));
		}
		const float Side = bFlipped ? CookB : CookA;
		const FString State = FString::Printf(TEXT("%s side %s"), bFlipped ? TEXT("second") : TEXT("first"), Side < DoneAt ? *FString::Printf(TEXT("cooking, %d s"), FMath::CeilToInt(DoneAt - Side)) : Side < BurntAt ? TEXT("DONE!") : TEXT("is BURNING"));
		const FString Seasoned = FString::Printf(TEXT("%s.  %d salt, %d pepper"), *State, Pan.Salt, Pan.Pepper);
		if (Held && (Held->Kind == ERDPropKind::Salt || Held->Kind == ERDPropKind::Pepper))
		{
			return FString::Printf(TEXT("one shake of %s   (%s)"), Held->Kind == ERDPropKind::Salt ? TEXT("salt") : TEXT("pepper"), *Seasoned);
		}
		if (Held && Held->Kind == ERDPropKind::Plate)
		{
			return FString::Printf(TEXT("put it on the plate   (%s)"), *Seasoned);
		}
		return Held ? Seasoned : FString::Printf(TEXT("flip it   (%s)"), *Seasoned);
	}
	case ERDFixtureKind::Fridge:
		if (Held)
		{
			return Held->Kind == ERDPropKind::Groceries ? FString(TEXT("put the food away")) : Held->Kind == ERDPropKind::RawFood ? FString(TEXT("put it back")) : FString(TEXT("your hands are full"));
		}
		return Hotel && Hotel->IsOpen() && Hotel->GetMeals() <= 0 ? FString(TEXT("empty. Order food on the reception computer")) : FString::Printf(TEXT("take a %s (%d meals left)"), Slot == FRDDish::Ham ? TEXT("piece of ham") : FRDDish::Name(Slot), Hotel ? Hotel->GetMeals() : 0);
	case ERDFixtureKind::Dispenser:
	{
		const TCHAR* What = Slot == 1 ? TEXT("coffee") : TEXT("water");
		if (Slot == 1 && Hotel && !Hotel->HasPower())
		{
			return TEXT("the coffee machine needs power");
		}
		return !Held || Held->Kind != ERDPropKind::Cup ? FString::Printf(TEXT("%s. Bring a cup"), What) : FString::Printf(TEXT("pour %s (%d of 4)"), What, Held->Dish.A);
	}
	case ERDFixtureKind::BottleTap:
	{
		static const TCHAR* const Names[] = { TEXT("Dragon Red"), TEXT("Swamp Green"), TEXT("Midnight Blue") };
		return !Held || Held->Kind != ERDPropKind::Glass ? FString::Printf(TEXT("%s. Bring a cocktail glass"), Names[Slot % 3]) : FString::Printf(TEXT("pour %s   (glass: %s)"), Names[Slot % 3], Held->Dish.IsEmpty() ? TEXT("empty") : *Held->Dish.Recipe());
	}
	case ERDFixtureKind::WrapTable: return !Held ? FString(TEXT("wrapping table. Bring something, anything, to wrap")) : Held->CanBeWrapped() ? FString(TEXT("wrap it up as a present")) : FString(TEXT("that will not fit in the paper"));
	case ERDFixtureKind::Trash: return !Held ? FString() : FString(TEXT("throw it away"));
	case ERDFixtureKind::Hideout: return Held ? FString(TEXT("no room in there for that as well")) : bWashing ? FString(TEXT("somebody is breathing in there")) : FString(TEXT("hide in the wardrobe"));
	case ERDFixtureKind::Chore:
		switch (static_cast<ERDWant>(Job))
		{
		case ERDWant::Bath: return !bRunning ? FString(TEXT("run the bath")) : Amount < 0.8f ? FString::Printf(TEXT("the bath is filling (%d%%). Turn it off when it is full"), FMath::RoundToInt(Amount * 100.0f)) : FString(TEXT("FULL! Turn it off!"));
		case ERDWant::Toilet: return FString::Printf(TEXT("plunge! (%d%%)"), FMath::RoundToInt(Amount * 100.0f));
		case ERDWant::BedMade: return FString::Printf(TEXT("%s"), Amount < 0.3f ? TEXT("pull the sheets straight") : Amount < 0.6f ? TEXT("tuck in the corners") : TEXT("plump the pillow"));
		case ERDWant::Aerial: return FString::Printf(TEXT("turn the aerial (picture: %d%%)"), FMath::RoundToInt(Amount * 100.0f));
		case ERDWant::Knocking: return TEXT("bang back on the wall");
		case ERDWant::Plant: return Held && Held->Kind == ERDPropKind::RawFood ? TEXT("feed it. Mind your fingers") : TEXT("it wants raw meat. It is looking at you");
		default: return FString();
		}
	case ERDFixtureKind::Whack: return !Hotel || !Hotel->IsLobby() ? FString() : bRunning ? FString(TEXT("WHACK IT")) : FString(TEXT("whack-a-ghost"));
	case ERDFixtureKind::RaceStart: return !Hotel || !Hotel->IsLobby() ? FString() : FString(TEXT("start the trolley race"));
	case ERDFixtureKind::LiftButton: return LiftHint();
	default: return FString();
	}
}

// ---------------------------------------------------------------- Using them

bool ARDFixture::IsShutDown() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return Kind == ERDFixtureKind::Cooker && Slot == 1 && Hotel && Hotel->IsOpen() && !Hotel->HasSecondStove();
}

void ARDFixture::PutInPan(ARDProp* Meat, ARDPlayer* By)
{
	if (!Meat || Meat->Kind != ERDPropKind::RawFood || !Pan.IsEmpty() || IsBroken() || IsShutDown())
	{
		return;
	}
	Pan = FRDDish();
	Pan.Food = Meat->Dish.Food;
	bCheapMeal = Meat->bCheap;
	CookA = CookB = 0.0f;
	bFlipped = false;
	Chef = By;
	Meat->UseUp();
	ARDHotel::Noise(this, ERDNoise::Sizzle, GetActorLocation());
	ForceNetUpdate();
}

void ARDFixture::UseMore(ARDPlayer* Who)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	ARDProp* Held = InHand(Who);
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Here = GetActorLocation();
	auto Give = [this, Who](ERDPropKind What, const FRDDish& Dish, bool bCheap) -> ARDProp*
	{
		ARDProp* Thing = ARDProp::Make(GetWorld(), What, GetActorLocation() + FVector(0, 0, 130), bCheap);
		if (Thing)
		{
			Thing->SetDish(Dish);
			if (Who && !Who->GetCarried())
			{
				Thing->Grab->Take(Who);
			}
		}
		return Thing;
	};
	switch (Kind)
	{
	case ERDFixtureKind::Cooker:
		if (IsShutDown())
		{
			ARDHotel::Noise(this, ERDNoise::Click, Here);
		}
		else if (Held && Held->Kind == ERDPropKind::RawFood)
		{
			PutInPan(Held, Who);
		}
		else if (Pan.IsEmpty())
		{
			ARDHotel::Noise(this, ERDNoise::Click, Here);
		}
		else if (Held && (Held->Kind == ERDPropKind::Salt || Held->Kind == ERDPropKind::Pepper))
		{
			uint8& Much = Held->Kind == ERDPropKind::Salt ? Pan.Salt : Pan.Pepper;
			Much = static_cast<uint8>(FMath::Min(9, Much + 1));
			ShookAt = static_cast<float>(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
			ARDHotel::Noise(this, ERDNoise::Shake, Here);
		}
		else if (Held && Held->Kind == ERDPropKind::Plate)
		{
			FRDDish Dish = Pan;
			Dish.A = Doneness(CookA);
			Dish.B = Doneness(CookB);
			Held->UseUp();
			if (ARDProp* Dinner = Give(ERDPropKind::Dinner, Dish, bCheapMeal))
			{
				Dinner->Cook = Who;
			}
			ARDHotel::Noise(this, ERDNoise::Ding, Here);
			if (Hotel)
			{
				Hotel->Deed(ERDDeed::Cooked, Who);
			}
			Pan = FRDDish();
			CookA = CookB = 0.0f;
			bFlipped = false;
			Chef = nullptr;
		}
		else if (!Held)
		{
			bFlipped = !bFlipped;
			FlippedAt = static_cast<float>(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
			ARDHotel::Noise(this, ERDNoise::Sizzle, Here);
		}
		break;
	case ERDFixtureKind::Fridge:
		if (Held && Held->Kind == ERDPropKind::Groceries && Hotel)
		{
			Hotel->StoreFood(Held, Who);
		}
		else if (Held && Held->Kind == ERDPropKind::RawFood && Hotel)
		{
			Hotel->ReturnMeal(Held->bCheap);
			Held->UseUp();
		}
		else if (!Held && Hotel)
		{
			bool bCheap = false;
			if (Hotel->IsOpen() && !Hotel->TakeMeal(bCheap))
			{
				Hotel->Say(TEXT("The fridges are empty. Order food on the reception computer, then bring the box here."));
				break;
			}
			FRDDish Raw;
			Raw.Food = FMath::Clamp<uint8>(Slot, 1, 3);
			Give(ERDPropKind::RawFood, Raw, bCheap);
			ARDHotel::Noise(this, ERDNoise::Click, Here);
		}
		break;
	case ERDFixtureKind::Dispenser:
		if (Held && Held->Kind == ERDPropKind::Cup && !(Slot == 1 && Hotel && !Hotel->HasPower()))
		{
			FRDDish Cup = Held->Dish;
			const uint8 What = Slot == 1 ? FRDDish::Coffee : FRDDish::Water;
			if (Cup.Food != What)
			{
				Cup = FRDDish();
				Cup.Food = What;
			}
			ARDHotel::Noise(this, ERDNoise::Pour, Here);
			if (++Cup.A > 4)
			{
				// Greedy.
				Cup = FRDDish();
				ARDHotel::Noise(this, ERDNoise::Splat, Here);
				if (Hotel)
				{
					Hotel->Say(FString::Printf(TEXT("%s poured it all over the floor"), Who ? *Who->StaffName() : TEXT("Somebody")));
				}
			}
			Held->SetDish(Cup);
		}
		break;
	case ERDFixtureKind::BottleTap:
		if (Held && Held->Kind == ERDPropKind::Glass)
		{
			FRDDish Glass = Held->Dish;
			Glass.Food = FRDDish::Cocktail;
			uint8& Much = Slot == 0 ? Glass.A : Slot == 1 ? Glass.B : Glass.Salt;
			Much = static_cast<uint8>(FMath::Min(4, Much + 1));
			if (Glass.A + Glass.B + Glass.Salt > 5)
			{
				// It foams, it hisses, it is gone. A fresh start.
				Glass = FRDDish();
				ARDHotel::Noise(this, ERDNoise::Splat, Here);
			}
			ARDHotel::Noise(this, ERDNoise::Pour, Here);
			Held->SetDish(Glass);
		}
		break;
	case ERDFixtureKind::WrapTable:
		if (Held && Held->CanBeWrapped())
		{
			Held->UseUp();
			Give(ERDPropKind::Present, FRDDish(), false);
			ARDHotel::Noise(this, ERDNoise::Shake, Here);
		}
		break;
	case ERDFixtureKind::Trash:
		if (Held)
		{
			ARDHotel::Noise(this, ERDNoise::Thud, Here);
			Held->UseUp();
		}
		break;
	case ERDFixtureKind::Hideout: if (Who && !Held) { Hide(Who); } break;
	case ERDFixtureKind::Chore: UseChore(Who, Held); break;
	case ERDFixtureKind::Whack: if (Hotel && Hotel->IsLobby()) { Hotel->WhackGhost(this, Who); } break;
	case ERDFixtureKind::RaceStart: if (Hotel && Hotel->IsLobby()) { Hotel->StartRace(Who); } break;
	case ERDFixtureKind::LiftButton: UseLift(Who); break;
	default: break;
	}
	LastUsed = Now;
	ForceNetUpdate();
}

// ---------------------------------------------------------------- Chores

void ARDFixture::SetJob(ERDWant What)
{
	Job = static_cast<uint8>(What);
	Amount = 0.0f;
	bRunning = false;
	bDone = false;
	Tries = 0;
	Doer = nullptr;
	switch (What)
	{
	case ERDWant::Aerial:
		Aim = static_cast<uint8>(FMath::RandRange(2, 6));
		Amount = 1.0f - FMath::Min<int32>(Aim, 8 - Aim) / 4.0f;
		break;
	case ERDWant::Plant: NextBite = GetWorld()->GetTimeSeconds() + 6.0; break;
	default: break;
	}
	MoveJob();
	ForceNetUpdate();
}

FVector ARDFixture::JobPlace(ERDWant What, int32 Try)
{
	// In real centimetres from the middle of a bedroom, with the door at -Y. The map builder puts the furniture in the same places.
	switch (What)
	{
	case ERDWant::Bath: return FVector(265, -190, 45);
	case ERDWant::Toilet: return FVector(300, -20, 45);
	case ERDWant::BedMade: return FVector(-240, 200, 55);
	case ERDWant::Aerial: return FVector(60, 310, 95);
	case ERDWant::Plant: return FVector(-290, 30, 60);
	default: return Try % 3 == 0 ? FVector(-20, 335, 130) : Try % 3 == 1 ? FVector(335, 240, 130) : FVector(-335, -270, 130);
	}
}

void ARDFixture::MoveJob()
{
	if (Room)
	{
		const FVector At = JobPlace(static_cast<ERDWant>(Job), Tries);
		Spot = Room->GetActorLocation() + Room->GetActorRotation().RotateVector(At);
		SetActorLocationAndRotation(FVector(Spot), Room->GetActorRotation());
	}
}

void ARDFixture::UseChore(ARDPlayer* Who, ARDProp* Held)
{
	const FVector Here = GetActorLocation();
	Doer = Who;
	auto Finish = [this]
	{
		Amount = 1.0f;
		bDone = true;
	};
	switch (static_cast<ERDWant>(Job))
	{
	case ERDWant::Bath:
		ARDHotel::Noise(this, bRunning ? ERDNoise::Click : ERDNoise::Pour, Here);
		if (!bRunning) { bRunning = true; }
		else if (Amount >= 0.8f) { bRunning = false; Finish(); }
		else { bRunning = false; }
		break;
	case ERDWant::Toilet:
		ARDHotel::Noise(this, ERDNoise::Squeak, Here);
		Amount += 0.125f;
		if (Amount > 0.99f)
		{
			// It always wins the last round.
			ARDHotel::Noise(this, ERDNoise::Flush, Here);
			if (Who)
			{
				Who->Knock((Who->GetActorLocation() - Here).GetSafeNormal2D() * 380.0);
			}
			Finish();
		}
		break;
	case ERDWant::BedMade:
		ARDHotel::Noise(this, ERDNoise::Grab, Here);
		Amount += 0.25f;
		if (Amount > 0.99f) { Finish(); }
		break;
	case ERDWant::Aerial:
		ARDHotel::Noise(this, ERDNoise::Creak, Here);
		Aim = static_cast<uint8>((Aim + 1) % 8);
		Amount = 1.0f - FMath::Min<int32>(Aim, 8 - Aim) / 4.0f;
		if (Aim == 0) { Finish(); }
		break;
	case ERDWant::Knocking:
		ARDHotel::Noise(this, ERDNoise::Hammer, Here);
		++Tries;
		Amount = Tries / 3.0f;
		if (Tries >= 3)
		{
			Finish();
		}
		else
		{
			MoveJob();
			NextBite = GetWorld()->GetTimeSeconds() + 1.0;
		}
		break;
	case ERDWant::Plant:
		if (Held && Held->Kind == ERDPropKind::RawFood)
		{
			ARDHotel::Noise(this, ERDNoise::Chew, Here);
			Held->UseUp();
			Finish();
		}
		else if (Who)
		{
			ARDHotel::Noise(this, ERDNoise::Chew, Here);
			Who->Knock((Who->GetActorLocation() - Here).GetSafeNormal2D() * 420.0);
		}
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Hiding

void ARDFixture::Hide(ARDPlayer* Who)
{
	if (bWashing || Who->Grab->IsHeld())
	{
		return;
	}
	bWashing = true;
	Laundry = Who;
	Who->Grab->NoGrabUntil = GetWorld()->GetTimeSeconds() + 0.5;
	Who->SetHiding(true);
	Who->Grab->Pin(GetActorTransform().TransformPosition(FVector(0, 0, 95)));
	ARDHotel::Noise(this, ERDNoise::Creak, GetActorLocation());
	ForceNetUpdate();
}

void ARDFixture::StopHiding()
{
	bWashing = false;
	if (ARDPlayer* Who = Laundry.Get())
	{
		Who->SetHiding(false);
		if (Who->Grab->IsPinned())
		{
			Who->Grab->Release(FVector::ZeroVector);
			Who->TeleportTo(GetActorTransform().TransformPosition(FVector(95, 0, 96)), GetActorRotation(), false, true);
		}
	}
	Laundry = nullptr;
	ARDHotel::Noise(this, ERDNoise::Creak, GetActorLocation());
	ForceNetUpdate();
}

// ---------------------------------------------------------------- Every frame

void ARDFixture::TickMore(float DeltaSeconds)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	const float Clock = Hotel ? static_cast<float>(Hotel->GetServerWorldTimeSeconds()) : 0.0f;
	switch (Kind)
	{
	case ERDFixtureKind::Cooker:
	{
		const bool bHot = !Pan.IsEmpty() && !IsBroken() && (!Hotel || Hotel->HasPower());
		if (HasAuthority() && bHot)
		{
			float& Side = bFlipped ? CookB : CookA;
			const float Before = Side;
			Side += DeltaSeconds;
			if (FMath::FloorToInt(Before / 3.0f) != FMath::FloorToInt(Side / 3.0f))
			{
				ARDHotel::Noise(this, ERDNoise::Sizzle, GetActorLocation());
			}
			if (Before < DoneAt && Side >= DoneAt)
			{
				ARDHotel::Noise(this, ERDNoise::Ding, GetActorLocation());
			}
			if (Side > FireAt)
			{
				Pan = FRDDish();
				CookA = CookB = 0.0f;
				bFlipped = false;
				Break(Chef.Get());
			}
		}
		// The food jumps when it is flipped and shivers while it fries.
		const float Since = Clock - FlippedAt;
		const float Hop = Since < 0.55f ? FMath::Sin(PI * Since / 0.55f) : 0.0f;
		Food->SetVisibility(!Pan.IsEmpty());
		if (!Pan.IsEmpty())
		{
			// Whatever has been face down so far is what you see now.
			const float Seen = bFlipped ? CookA : CookB;
			const int32 Done = Doneness(Seen);
			if (ShownFood != Pan.Food * 10 + Done)
			{
				ShownFood = Pan.Food * 10 + Done;
				Food->EmptyOverrideMaterials();
				RDArt::Fit(Food, FoodMesh(Pan.Food, Done), FVector(0, 26, 0), FVector::ZeroVector);
				if (Pan.Food == FRDDish::Steak)
				{
					RDArt::Tint(Food, Done == 0 ? FLinearColor(0.80f, 0.42f, 0.42f) : Done == 1 ? FLinearColor(0.42f, 0.22f, 0.12f) : FLinearColor(0.03f, 0.025f, 0.02f));
				}
			}
			const float Shiver = bHot ? 0.7f * FMath::Sin(Now * 60.0) : 0.0f;
			Food->SetRelativeLocation(FVector(4.0 + Shiver, 0.0, PanTop + 6.0 + 62.0 * Hop));
			Food->SetRelativeRotation(FRotator(180.0f * FMath::Clamp(Since / 0.55f, 0.0f, 1.0f) * (Since < 0.55f), 0.0f, 0.0f));
		}
		Art2->SetRelativeLocation(FVector(4.0, 0.0, PanTop + 10.0 * Hop + (bHot ? 0.4 * FMath::Sin(Now * 45.0) : 0.0)));
		// Steam while it is fine, black smoke when it is not. A cloud of specks for every shake.
		const float Side = bFlipped ? CookB : CookA;
		const bool bShake = Clock - ShookAt < 0.45f;
		if (!IsBroken())
		{
			for (int32 i = 0; i < Mess.Num(); ++i)
			{
				const float Beat = FMath::Frac(static_cast<float>(Now) * 0.8f + 0.21f * i);
				Mess[i]->SetVisibility(bHot || (bShake && !Pan.IsEmpty()));
				Mess[i]->SetRelativeLocation(bShake ? FVector(4.0 + 9.0 * (i % 3 - 1), 9.0 * (i % 2 ? 1 : -1), 150.0 - 105.0 * (Clock - ShookAt)) : FVector(4.0 + 8.0 * FMath::Sin(4.0 * Beat + i), 8.0 * (i - 2), 104.0 + 75.0 * Beat));
				Mess[i]->SetRelativeScale3D(FVector(bShake ? 0.025 : 0.05 + 0.13 * Beat));
				RDArt::Tint(Mess[i], bShake ? FLinearColor(0.9f, 0.9f, 0.85f) : Side > BurntAt ? FLinearColor(0.02f, 0.02f, 0.02f) : FLinearColor(0.65f, 0.65f, 0.65f));
			}
		}
		else
		{
			for (int32 i = 0; i < Mess.Num(); ++i)
			{
				RDArt::Tint(Mess[i], i % 2 ? FLinearColor(3.0f, 0.7f, 0.05f) : FLinearColor(3.0f, 0.25f, 0.02f));
			}
		}
		break;
	}
	case ERDFixtureKind::Chore:
	{
		const ERDWant What = static_cast<ERDWant>(Job);
		const bool bOn = What != ERDWant::None && !bDone;
		SetActorLocation(FVector(Spot));
		Main->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		Main->SetRelativeScale3D(What == ERDWant::Bath ? FVector(1.0, 2.2, 0.95) : What == ERDWant::BedMade ? FVector(2.0, 2.5, 0.8) : What == ERDWant::Knocking ? FVector(0.7, 0.7, 0.9) : FVector(0.95, 0.95, 1.1));
		// The rising water, and a bobbing light above whatever needs doing.
		Art1->SetVisibility(What == ERDWant::Bath && Amount > 0.02f);
		Art1->SetRelativeScale3D(FVector(0.62, 1.7, 0.02));
		Art1->SetRelativeLocation(FVector(0, 0, -28.0 + 48.0 * FMath::Min(Amount, 1.05f)));
		Art2->SetVisibility(bOn);
		Art2->SetRelativeScale3D(FVector(0.11, 0.11, 0.16));
		Art2->SetRelativeLocation(FVector(What == ERDWant::Knocking ? -24.0 : 0.0, 0.0, (What == ERDWant::Knocking ? 60.0 : 95.0) + 7.0 * FMath::Sin(Now * 4.0)));
		if (!HasAuthority() || !bOn)
		{
			break;
		}
		if (What == ERDWant::Bath && bRunning)
		{
			Amount += DeltaSeconds / 9.0f;
			if (Now > NextBite)
			{
				NextBite = Now + 1.0;
				ARDHotel::Noise(this, Amount > 0.8f ? ERDNoise::Splat : ERDNoise::Pour, GetActorLocation());
			}
			if (Amount > 1.35f)
			{
				bRunning = false;
				Amount = 0.0f;
				ARDHotel::Noise(this, ERDNoise::Burst, GetActorLocation());
				for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
				{
					if (Room && Room->Contains(It->GetActorLocation()))
					{
						It->Knock((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 420.0);
					}
				}
				if (Hotel)
				{
					Hotel->Earn(-15);
					Hotel->Say(FString::Printf(TEXT("The bath in %s has overflowed! Start again. Damage: $15"), Room ? *Room->Label() : TEXT("a room")));
				}
			}
		}
		else if (What == ERDWant::Knocking && Now > NextBite)
		{
			NextBite = Now + 2.2;
			ARDHotel::Noise(this, ERDNoise::Knock, GetActorLocation());
		}
		else if (What == ERDWant::Plant && Now > NextBite)
		{
			NextBite = Now + 2.5;
			for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
			{
				const ARDProp* Held = InHand(*It);
				if (It->IsStaff() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 115.0 && FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) < 150.0 && !(Held && Held->Kind == ERDPropKind::RawFood))
				{
					ARDHotel::Noise(this, ERDNoise::Chew, GetActorLocation());
					It->Knock((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 420.0);
				}
			}
		}
		break;
	}
	case ERDFixtureKind::Hideout:
		if (HasAuthority() && bWashing)
		{
			const ARDPlayer* Who = Laundry.Get();
			if (!Who || !Who->Grab->IsPinned() || !Who->IsHiding())
			{
				StopHiding();
			}
		}
		// It trembles a little when somebody is in it.
		Art1->SetRelativeRotation(FRotator(0.0, 0.0, bWashing ? 0.35 * FMath::Sin(Now * 23.0) : 0.0));
		break;
	case ERDFixtureKind::Dispenser:
		if (Slot != 1)
		{
			KnobCoat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.3f, 0.9f));
		}
		break;
	case ERDFixtureKind::Trash: KnobCoat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.02f, 0.02f, 0.02f)); break;
	case ERDFixtureKind::PriceBoard:
		Words->SetRelativeLocation(FVector(4, 0, 0));
		Write(FString::Printf(TEXT("MEDICAL BAY<br><br>Coming back to life  $%d<br>With shock paddles  $%d<br>Sympathy  sold out"), Hotel ? Hotel->ReviveFee() : 50, Hotel ? Hotel->ReviveFee() / 2 : 25), FColor(230, 255, 235), 9.5f);
		break;
	case ERDFixtureKind::Scores:
		Words->SetRelativeLocation(FVector(4, 0, 0));
		Write(Hotel ? Hotel->ScoreText() : FString(), FColor(255, 215, 90), 10.0f);
		break;
	case ERDFixtureKind::Target:
	{
		// Rings of red and white would be nicer. A number is easier to aim at.
		Words->SetRelativeLocation(FVector(4, 0, 0));
		Write(TEXT("(  O  )"), FColor(255, 60, 40), 34.0f);
		break;
	}
	case ERDFixtureKind::Whack:
	{
		const float Up = bRunning ? 1.0f : 0.0f;
		Rise = FMath::FInterpTo(Rise, Up, DeltaSeconds, 14.0f);
		Knob->SetRelativeLocation(FVector(0, 0, -12.0 + 46.0 * Rise));
		KnobCoat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.45f, 0.85f, 1.2f));
		break;
	}
	case ERDFixtureKind::RaceStart: KnobCoat->SetVectorParameterValue(TEXT("Color"), Hotel && Hotel->IsRacing() ? FLinearColor(0.1f, 1.0f, 0.1f) : FLinearColor(1.0f, 0.1f, 0.05f)); break;
	case ERDFixtureKind::LiftButton: TickLift(DeltaSeconds); break;
	default: break;
	}
}

// ---------------------------------------------------------------- The lift

namespace
{
	/** The inside of the cabin on every floor, and where the floors are. The map builder knows the same numbers. */
	const FVector2D LiftFrom(-2415, -545);
	const FVector2D LiftTo(-2115, -245);
	const float Floors[3] = { -350.0f, 0.0f, 340.0f };

	int32 FloorOf(double Z) { return Z < -60.0 ? 0 : Z < 330.0 ? 1 : 2; }
	bool InLift(const FVector& Where, int32 Floor)
	{
		return Where.X > LiftFrom.X && Where.X < LiftTo.X && Where.Y > LiftFrom.Y && Where.Y < LiftTo.Y && FloorOf(Where.Z) == Floor;
	}
}

FString ARDFixture::LiftHint() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	static const TCHAR* const Names[3] = { TEXT("the basement"), TEXT("the ground floor"), TEXT("upstairs") };
	return Hotel && !Hotel->HasPower() ? FString(TEXT("the lift needs power")) : bRunning ? FString(TEXT("the lift is thinking about it")) : FloorOf(GetActorLocation().Z) == Slot ? FString(TEXT("you are already here")) : FString::Printf(TEXT("lift to %s (usually)"), Names[Slot % 3]);
}

void ARDFixture::UseLift(ARDPlayer* Who)
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	ARDHotel::Noise(this, ERDNoise::Click, GetActorLocation());
	if (bRunning || (Hotel && (!Hotel->HasPower() || Hotel->IsLobby())) || FloorOf(GetActorLocation().Z) == Slot)
	{
		return;
	}
	bRunning = true;
	ARDHotel::Noise(this, ERDNoise::Hum, GetActorLocation());
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ARDFixture::MoveLift, 2.2f, false);
}

void ARDFixture::MoveLift()
{
	bRunning = false;
	ForceNetUpdate();
	const int32 From = FloorOf(GetActorLocation().Z);
	int32 To = Slot;
	ARDHotel* Hotel = ARDHotel::Get(this);
	static const bool bReliable = FParse::Param(FCommandLine::Get(), TEXT("RoomSelfTest"));
	if (!bReliable && FMath::FRand() < 0.2f)
	{
		// The third floor on the list, which nobody asked for.
		To = 3 - From - Slot;
		if (Hotel) { Hotel->Say(TEXT("The lift has taken you somewhere else. It does that.")); }
	}
	const FVector Move(0, 0, Floors[To] - Floors[From]);
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (InLift(It->GetActorLocation(), From) && !It->Grab->IsHeld())
		{
			It->TeleportTo(It->GetActorLocation() + Move + FVector(0, 0, 3), It->GetActorRotation(), false, true);
		}
	}
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (InLift(It->GetActorLocation(), From) && !It->Grab->IsHeld())
		{
			It->SetActorLocation(It->GetActorLocation() + Move + FVector(0, 0, 3), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	ARDHotel::Noise(this, ERDNoise::Ding, GetActorLocation() + Move);
}

void ARDFixture::TickLift(float DeltaSeconds)
{
	KnobCoat->SetVectorParameterValue(TEXT("Color"), bRunning ? FLinearColor(4.0f, 2.0f, 0.1f) : FLinearColor(0.9f, 0.85f, 0.6f));
	Words->SetRelativeLocation(FVector(4, 26, 0));
	Write(Slot == 0 ? TEXT("B") : Slot == 1 ? TEXT("G") : TEXT("1"), FColor(255, 215, 90), 16.0f);
}
