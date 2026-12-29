#include "RDGhost.h"
#include "RDControls.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ARDGhost::ARDGhost()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.0f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghostly(TEXT("/Game/Materials/M_Ghost"));
	SolidPaint = Basic.Object;
	GhostPaint = Ghostly.Object;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Look = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	Look->SetupAttachment(RootComponent);
	// Swings freely so other computers can smooth the movement.
	Look->SetUsingAbsoluteLocation(true);

	const FLinearColor Pale(0.45f, 0.75f, 0.95f);
	const FLinearColor Black(0.0f, 0.0f, 0.0f);
	UStaticMeshComponent* Gown = Part(TEXT("Gown"), Cone.Object, FVector(0, 0, 80), FVector(0.95, 0.95, 1.6), Pale);
	Gown->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Gown->SetCollisionResponseToAllChannels(ECR_Ignore);
	Gown->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Head = Part(TEXT("Head"), Sphere.Object, FVector(0, 0, 165), FVector(0.55, 0.55, 0.6), Pale);
	Face.Add(Part(TEXT("LeftEye"), Sphere.Object, FVector(23, -10, 172), FVector(0.12, 0.12, 0.2), Black, true));
	Face.Add(Part(TEXT("RightEye"), Sphere.Object, FVector(23, 10, 172), FVector(0.12, 0.12, 0.2), Black, true));
	Face.Add(Part(TEXT("Mouth"), Sphere.Object, FVector(25, 0, 150), FVector(0.10, 0.14, 0.12), Black, true));
	Part(TEXT("LeftHand"), Sphere.Object, FVector(25, -45, 105), FVector(0.18, 0.18, 0.18), Pale);
	Part(TEXT("RightHand"), Sphere.Object, FVector(25, 45, 105), FVector(0.18, 0.18, 0.18), Pale);

	BrideParts.Add(Part(TEXT("Veil"), Cone.Object, FVector(-14, 0, 165), FVector(0.85, 0.85, 1.0), FLinearColor(0.9f, 0.9f, 1.0f)));
	BrideParts.Add(Part(TEXT("Bouquet"), Sphere.Object, FVector(40, 0, 105), FVector(0.25, 0.25, 0.25), FLinearColor(0.7f, 0.05f, 0.15f), true));
	MinerParts.Add(Part(TEXT("Helmet"), Sphere.Object, FVector(0, 0, 185), FVector(0.62, 0.62, 0.42), FLinearColor(0.8f, 0.5f, 0.02f), true));
	MinerParts.Add(Part(TEXT("Beard"), Cone.Object, FVector(18, 0, 132), FVector(0.4, 0.4, 0.45), FLinearColor(0.35f, 0.33f, 0.3f), true));
	ColonelParts.Add(Part(TEXT("Collar"), Cylinder.Object, FVector(0, 0, 142), FVector(0.4, 0.4, 0.1), FLinearColor(0.5f, 0.03f, 0.03f), true));
	ColonelParts.Add(Part(TEXT("Medal1"), Sphere.Object, FVector(24, -12, 112), FVector(0.09, 0.09, 0.09), FLinearColor(0.8f, 0.55f, 0.05f), true));
	ColonelParts.Add(Part(TEXT("Medal2"), Sphere.Object, FVector(26, -2, 108), FVector(0.09, 0.09, 0.09), FLinearColor(0.8f, 0.55f, 0.05f), true));
	const FLinearColor Pink(0.75f, 0.06f, 0.35f);
	const FLinearColor Pearl(0.85f, 0.8f, 0.65f);
	DivaParts.Add(Part(TEXT("Hair"), Sphere.Object, FVector(-6, 0, 200), FVector(0.55, 0.62, 0.8), FLinearColor(0.35f, 0.05f, 0.03f), true));
	DivaParts.Add(Part(TEXT("Bun"), Sphere.Object, FVector(-6, 0, 245), FVector(0.32, 0.32, 0.32), FLinearColor(0.35f, 0.05f, 0.03f), true));
	DivaParts.Add(Part(TEXT("Boa1"), Sphere.Object, FVector(12, -26, 132), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("Boa2"), Sphere.Object, FVector(22, 0, 126), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("Boa3"), Sphere.Object, FVector(12, 26, 132), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("LeftPearl"), Sphere.Object, FVector(8, -29, 155), FVector(0.08, 0.08, 0.12), Pearl, true));
	DivaParts.Add(Part(TEXT("RightPearl"), Sphere.Object, FVector(8, 29, 155), FVector(0.08, 0.08, 0.12), Pearl, true));
	const FLinearColor White(0.85f, 0.85f, 0.85f);
	const FLinearColor Whiskers(0.04f, 0.03f, 0.02f);
	ChefParts.Add(Part(TEXT("HatBand"), Cylinder.Object, FVector(0, 0, 200), FVector(0.48, 0.48, 0.28), White, true));
	ChefParts.Add(Part(TEXT("HatTop"), Sphere.Object, FVector(0, 0, 226), FVector(0.72, 0.72, 0.42), White, true));
	ChefParts.Add(Part(TEXT("LeftWhisker"), Sphere.Object, FVector(27, -9, 158), FVector(0.08, 0.2, 0.07), Whiskers, true));
	ChefParts.Add(Part(TEXT("RightWhisker"), Sphere.Object, FVector(27, 9, 158), FVector(0.08, 0.2, 0.07), Whiskers, true));
	ChefParts.Add(Part(TEXT("Scarf"), Cylinder.Object, FVector(0, 0, 140), FVector(0.42, 0.42, 0.09), FLinearColor(0.6f, 0.04f, 0.03f), true));
}

UStaticMeshComponent* ARDGhost::Part(const TCHAR* Name, UStaticMesh* Shape, const FVector& At, const FVector& Size, const FLinearColor& Colour, bool bSolid)
{
	UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Piece->SetupAttachment(Look);
	Piece->SetStaticMesh(Shape);
	Piece->SetRelativeLocation(At);
	Piece->SetRelativeScale3D(Size);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetCastShadow(false);
	Parts.Add(Piece);
	Colours.Add(Colour);
	Solid.Add(bSolid);
	return Piece;
}

void ARDGhost::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDGhost, Kind);
	DOREPLIFETIME(ARDGhost, Room);
	DOREPLIFETIME(ARDGhost, State);
	DOREPLIFETIME(ARDGhost, Want);
	DOREPLIFETIME(ARDGhost, Booking);
	DOREPLIFETIME(ARDGhost, WantEnds);
}

void ARDGhost::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Solid[i] || !GhostPaint ? SolidPaint : GhostPaint, this);
		Coat->SetVectorParameterValue(TEXT("Color"), Colours[i]);
		Parts[i]->SetMaterial(0, Coat);
	}
	FirstKind = Kind;
	DressUp();
	Door = GetActorLocation();
	Target = Door;
	Look->SetWorldLocation(Door);
}

void ARDGhost::DressUp()
{
	ShownKind = Kind;
	for (UStaticMeshComponent* Piece : BrideParts) { Piece->SetVisibility(Kind == ERDGuestKind::Bride); }
	for (UStaticMeshComponent* Piece : MinerParts) { Piece->SetVisibility(Kind == ERDGuestKind::Miner); }
	for (UStaticMeshComponent* Piece : ColonelParts) { Piece->SetVisibility(Kind == ERDGuestKind::Colonel); }
	for (UStaticMeshComponent* Piece : DivaParts) { Piece->SetVisibility(Kind == ERDGuestKind::Diva); }
	for (UStaticMeshComponent* Piece : ChefParts) { Piece->SetVisibility(Kind == ERDGuestKind::Chef); }
}

FString ARDGhost::GuestName() const
{
	return Kind == ERDGuestKind::Bride ? TEXT("The Bride") : Kind == ERDGuestKind::Miner ? TEXT("The Miner") : Kind == ERDGuestKind::Diva ? TEXT("The Diva") : Kind == ERDGuestKind::Chef ? TEXT("The Chef") : TEXT("The Colonel");
}

bool ARDGhost::IsRoomReady() const
{
	if (!Room)
	{
		return false;
	}
	switch (FirstWish())
	{
	case ERDWant::RedWalls: return Room->WallColour() == ERDPaint::Red;
	case ERDWant::BlueWalls: return Room->WallColour() == ERDPaint::Blue;
	case ERDWant::GreenWalls: return Room->WallColour() == ERDPaint::Green;
	case ERDWant::Cold: return Room->IsCold();
	default: return !Room->IsBright();
	}
}

void ARDGhost::Book(ARDRoom* InRoom, ERDWant Wish)
{
	Room = InRoom;
	Booking = Wish;
	ForceNetUpdate();
}

ERDWant ARDGhost::FirstWish() const
{
	if (Booking != ERDWant::None)
	{
		return Booking;
	}
	return Kind == ERDGuestKind::Bride ? ERDWant::RedWalls : Kind == ERDGuestKind::Miner ? ERDWant::Dark : ERDWant::BlueWalls;
}

FString ARDGhost::WantText(ERDWant What)
{
	switch (What)
	{
	case ERDWant::RedWalls: return TEXT("wants red walls");
	case ERDWant::BlueWalls: return TEXT("wants blue walls");
	case ERDWant::GreenWalls: return TEXT("wants green walls");
	case ERDWant::Dark: return TEXT("wants it dark");
	case ERDWant::Bright: return TEXT("wants the light on");
	case ERDWant::Cold: return TEXT("wants it freezing");
	case ERDWant::Warm: return TEXT("wants it warm");
	case ERDWant::Scream: return TEXT("wants to be screamed at");
	case ERDWant::Head: return TEXT("wants a missing head");
	case ERDWant::Vase: return TEXT("wants a vase");
	case ERDWant::Luggage: return TEXT("wants a purple suitcase");
	case ERDWant::Dinner: return TEXT("wants a cooked dinner");
	default: return TEXT("is happy");
	}
}

FString ARDGhost::WantHint(ERDWant What)
{
	const FString Use = URDControls::Name(ERDButton::Use);
	switch (What)
	{
	case ERDWant::RedWalls:
	case ERDWant::BlueWalls:
	case ERDWant::GreenWalls: return TEXT("Throw a paint bucket at each wall. The buckets are in the lobby.");
	case ERDWant::Dark:
	case ERDWant::Bright: return FString::Printf(TEXT("%s on the light switch by the door, outside."), *Use);
	case ERDWant::Cold:
	case ERDWant::Warm: return FString::Printf(TEXT("%s on the thermostat by the door, outside."), *Use);
	case ERDWant::Scream: return FString::Printf(TEXT("Press %s to scream%s. Three times!"), *URDControls::Name(ERDButton::Scream), URDControls::Me().bMic ? TEXT(", or shout into your microphone") : TEXT(""));
	case ERDWant::Head: return TEXT("It has rolled off somewhere. Listen for the mumbling.");
	case ERDWant::Luggage: return TEXT("The purple cases by the front door. They will not come quietly.");
	case ERDWant::Dinner: return TEXT("Use the cooker in the kitchen, then bring the plate here.");
	default: return FString();
	}
}

FString ARDGhost::Speech() const
{
	switch (State)
	{
	case ERDGuestState::AtDesk: return TEXT("Hello? I have a booking. I have been dead for hours.");
	case ERDGuestState::Settling: return TEXT("I shall find my own way.");
	case ERDGuestState::Content: return TEXT("Mmm. Acceptable.");
	case ERDGuestState::Tantrum: return TEXT("THIS IS THE WORST HOTEL I HAVE EVER HAUNTED!");
	case ERDGuestState::Waiting: break;
	default: return FString();
	}
	switch (Want)
	{
	case ERDWant::RedWalls: return Kind == ERDGuestKind::Bride ? TEXT("I asked for a RED room. Red. Like my wedding.") : TEXT("I asked for a RED room. Do I look like I am joking?");
	case ERDWant::BlueWalls: return TEXT("These walls should be BLUE, soldier!");
	case ERDWant::GreenWalls: return TEXT("I would like it GREEN in here. Like mould.");
	case ERDWant::Dark: return TEXT("Too bright! Put that light out!");
	case ERDWant::Bright: return TEXT("I am scared of the dark. Light, please.");
	case ERDWant::Cold: return TEXT("Why is it warm? I want to see my breath. If I had any.");
	case ERDWant::Warm: return TEXT("It is freezing. I will catch my death.");
	case ERDWant::Scream: return Kind == ERDGuestKind::Diva ? TEXT("Where are my FANS? Scream for me, darling!") : TEXT("I am bored. Somebody SCREAM at me. Properly.");
	case ERDWant::Head: return Kind == ERDGuestKind::Colonel ? TEXT("I have lost my head. Fetch it, would you?") : Kind == ERDGuestKind::Chef ? TEXT("The soup needs a head in it. Do not ask whose.") : TEXT("Bring me a head. Any head.");
	case ERDWant::Vase: return TEXT("No flowers? Not even a vase? Bring me a vase.");
	case ERDWant::Luggage: return TEXT("My luggage has run off again. The purple one. It bites.");
	case ERDWant::Dinner: return Kind == ERDGuestKind::Chef ? TEXT("Cook me something. I WILL be judging it.") : TEXT("I am starving. I have been starving since 1893.");
	default: return FString();
	}
}

float ARDGhost::PatienceLeft() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return Hotel ? FMath::Max(0.0f, WantEnds - static_cast<float>(Hotel->GetServerWorldTimeSeconds())) : 0.0f;
}

void ARDGhost::SetState(ERDGuestState NewState)
{
	State = NewState;
	StateTime = 0.0f;
	ForceNetUpdate();
}

void ARDGhost::Arrive(float Delay)
{
	ArriveDelay = Delay;
	WantsDone = 0;
	Want = ERDWant::None;
	LastWant = ERDWant::None;
	SetActorLocation(Door);
	Target = Door;
	SetState(ERDGuestState::Away);
}

void ARDGhost::LeaveHotel()
{
	ArriveDelay = -1.0f;
	Want = ERDWant::None;
	Target = Door;
	SetState(ERDGuestState::Away);
}

void ARDGhost::CheckIn()
{
	if (State == ERDGuestState::AtDesk && Room)
	{
		Target = Room->GetActorLocation() + FVector(0, 110, 0);
		SetState(ERDGuestState::Settling);
	}
}

void ARDGhost::NextWant()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (WantsDone == 0)
	{
		Want = FirstWish();
	}
	else if (WantsDone == 1)
	{
		// They have only just arrived, after all.
		Want = ERDWant::Luggage;
	}
	else
	{
		TArray<ERDWant> Ideas = { ERDWant::Scream, ERDWant::Head, ERDWant::Vase, ERDWant::Luggage, ERDWant::Dinner, Room->IsCold() ? ERDWant::Warm : ERDWant::Cold, Room->IsBright() ? ERDWant::Dark : ERDWant::Bright, ERDWant::GreenWalls };
		Ideas.Remove(LastWant);
		if (Room->WallColour() == ERDPaint::Green)
		{
			Ideas.Remove(ERDWant::GreenWalls);
		}
		Want = Ideas[FMath::RandRange(0, Ideas.Num() - 1)];
		// These two have a favourite, so players learn what to expect of them.
		const ERDWant Favourite = Kind == ERDGuestKind::Diva ? ERDWant::Scream : Kind == ERDGuestKind::Chef ? ERDWant::Head : ERDWant::None;
		if (Ideas.Contains(Favourite) && FMath::FRand() < 0.4f)
		{
			Want = Favourite;
		}
	}
	LastWant = Want;
	Screams = 0;
	WantEnds = static_cast<float>(Hotel->GetServerWorldTimeSeconds()) + FMath::Max(45.0f, 98.0f - 6.0f * Hotel->GetNight()) * Hotel->PatienceFactor() * (Hotel->GetTwist() == ERDTwist::FullMoon ? 0.75f : 1.0f) + 7.0f * Hotel->Level(ERDUpgrade::Pillows);
	SetState(ERDGuestState::Waiting);
}

void ARDGhost::ForceWant(ERDWant What, float Seconds)
{
	Want = What;
	LastWant = What;
	Screams = 0;
	WantsDone = FMath::Max(1, WantsDone);
	WantEnds = static_cast<float>(ARDHotel::Get(this)->GetServerWorldTimeSeconds()) + Seconds;
	SetState(ERDGuestState::Waiting);
}

void ARDGhost::HearScream(ARDPlayer* By, int32 Worth)
{
	if (State == ERDGuestState::Waiting && Want == ERDWant::Scream && (Screams += Worth) >= 3)
	{
		Pleased(By);
	}
}

bool ARDGhost::IsSatisfied(ARDPlayer*& By)
{
	switch (Want)
	{
	case ERDWant::RedWalls: return Room->WallColour() == ERDPaint::Red;
	case ERDWant::BlueWalls: return Room->WallColour() == ERDPaint::Blue;
	case ERDWant::GreenWalls: return Room->WallColour() == ERDPaint::Green;
	case ERDWant::Dark: return !Room->IsBright();
	case ERDWant::Bright: return Room->IsBright();
	case ERDWant::Cold: return Room->IsCold();
	case ERDWant::Warm: return !Room->IsCold();
	case ERDWant::Head:
	case ERDWant::Vase:
	case ERDWant::Luggage:
	case ERDWant::Dinner:
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
		{
			const bool bRight = It->Kind == (Want == ERDWant::Head ? ERDPropKind::Head : Want == ERDWant::Vase ? ERDPropKind::Vase : Want == ERDWant::Dinner ? ERDPropKind::Dinner : ERDPropKind::Luggage);
			if (bRight && Room->Contains(It->GetActorLocation()))
			{
				By = It->Grab->IsHeld() ? It->Grab->GetHolder() : It->Grab->LastHolder.Get();
				It->SendHome();
				return true;
			}
		}
		return false;
	default: return false;
	}
}

void ARDGhost::Pleased(ARDPlayer* By)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	const int32 Tip = (20 + FMath::RoundToInt(PatienceLeft() * 0.6f)) * (Hotel->GetTwist() == ERDTwist::FullMoon ? 2 : 1);
	++WantsDone;
	Hotel->Earn(Tip);
	ARDHotel::Noise(this, ERDNoise::Cash, GetActorLocation());
	Hotel->Deed(ERDDeed::PleasedGuest, By);
	Hotel->Say(FString::Printf(TEXT("%s is pleased. Tip: $%d"), *GuestName(), Tip));
	Want = ERDWant::None;
	Rest = FMath::RandRange(9.0f, 16.0f) * Hotel->RestFactor();
	SetState(ERDGuestState::Content);
}

bool ARDGhost::ClimbIntoSomebody()
{
	if (State != ERDGuestState::Content || !ARDHotel::Get(this)->Possess(this))
	{
		return false;
	}
	Want = ERDWant::None;
	SetState(ERDGuestState::Possessing);
	return true;
}

void ARDGhost::RunOutOfPatience()
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	++WantsDone;
	Want = ERDWant::None;
	Hotel->Earn(-15);
	if (Hotel->Possess(this))
	{
		SetState(ERDGuestState::Possessing);
	}
	else
	{
		Hotel->Say(FString::Printf(TEXT("%s is throwing a tantrum in room %d!"), *GuestName(), Room->GetNumber()));
		ThrowTantrum();
		SetState(ERDGuestState::Tantrum);
	}
}

void ARDGhost::ThrowTantrum()
{
	ARDHotel::Noise(this, ERDNoise::Angry, GetActorLocation());
	Room->BreakLamp(nullptr);
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 700.0f && !It->Grab->IsHeld())
		{
			It->Grab->LastHolder = nullptr;
			It->Grab->Release(FVector(FMath::FRandRange(-600.0f, 600.0f), FMath::FRandRange(-900.0f, 100.0f), 500.0f));
		}
	}
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (Room->Contains(It->GetActorLocation()))
		{
			It->Knock(FVector(0.0f, -800.0f, 200.0f));
		}
	}
	SignatureTantrum();
}

void ARDGhost::SignatureTantrum()
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	switch (Kind)
	{
	case ERDGuestKind::Bride:
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 900.0f)
			{
				It->GetPainted(static_cast<uint8>(ERDPaint::Red));
			}
		}
		Hotel->Say(TEXT("The Bride throws a bouquet of red paint. Everybody nearby caught it."));
		break;
	case ERDGuestKind::Miner:
		Hotel->SetPower(false, nullptr);
		Hotel->Say(TEXT("The Miner has decided the WHOLE hotel is too bright."));
		break;
	case ERDGuestKind::Diva:
		for (ARDRoom* Each : Hotel->GetRooms())
		{
			Each->BreakLamp(nullptr);
		}
		ARDHotel::Noise(this, ERDNoise::Scream, GetActorLocation());
		Hotel->Say(TEXT("The Diva hits a very high note. Every bedroom bulb is gone."));
		break;
	case ERDGuestKind::Chef:
		for (int32 i = 0; i < 3; ++i)
		{
			const FTransform Where(GetActorLocation() + FVector(-45.0f + 45.0f * i, -70.0f, 130.0f));
			if (ARDProp* Plate = GetWorld()->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Plate->Kind = ERDPropKind::Dinner;
				Plate->FinishSpawning(Where);
				Plate->Mesh->SetPhysicsLinearVelocity(FVector(FMath::FRandRange(-250.0f, 250.0f), -900.0f, 250.0f));
			}
		}
		Hotel->Say(TEXT("The Chef is sending the food back. By air."));
		break;
	case ERDGuestKind::Colonel:
	{
		// An order from headquarters: one unlucky colleague, wherever they are.
		TArray<ARDPlayer*> Ranks;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController())
			{
				Ranks.Add(*It);
			}
		}
		if (!Ranks.IsEmpty())
		{
			ARDPlayer* Unlucky = Ranks[FMath::RandRange(0, Ranks.Num() - 1)];
			Unlucky->Knock(FVector(FMath::FRandRange(-500.0f, 500.0f), FMath::FRandRange(-500.0f, 500.0f), 450.0f));
			Hotel->Say(FString::Printf(TEXT("The Colonel orders artillery on %s."), *Unlucky->StaffName()));
		}
		break;
	}
	default: break;
	}
}

void ARDGhost::ReturnFrom(const FVector& Where, bool bCured)
{
	SetActorLocation(Where);
	Target = Room->GetActorLocation() + FVector(0, 110, 0);
	Rest = bCured ? 20.0f : 10.0f;
	SetState(ERDGuestState::Content);
}

void ARDGhost::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSeen = State != ERDGuestState::Possessing && !(State == ERDGuestState::Away && FVector::Dist(GetActorLocation(), Door) < 60.0f);
	Look->SetVisibility(bSeen, false);
	SetActorHiddenInGame(!bSeen);
	const float Shake = State == ERDGuestState::Tantrum ? 14.0f * FMath::Sin(Now * 50.0) : 0.0f;
	const FVector Bob(Shake, 0.0f, 12.0f * FMath::Sin(Now * 1.8 + GetUniqueID()) + 14.0f);
	const FVector Wanted = GetActorLocation() + Bob;
	Look->SetWorldLocation(FVector::Dist(Look->GetComponentLocation(), Wanted) > 1500.0f ? Wanted : FMath::VInterpTo(Look->GetComponentLocation(), Wanted, DeltaSeconds, 8.0f));

	if (ShownKind != Kind)
	{
		DressUp();
	}
	// The Colonel only has a head when somebody has just brought it back.
	const bool bHead = Kind != ERDGuestKind::Colonel || (State == ERDGuestState::Content && LastWant == ERDWant::Head);
	Head->SetVisibility(bHead);
	for (UStaticMeshComponent* Piece : Face) { Piece->SetVisibility(bHead); }

	// Look at the nearest member of staff.
	const ARDPlayer* Nearest = nullptr;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (!Nearest || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FVector::DistSquared(Nearest->GetActorLocation(), GetActorLocation()))
		{
			Nearest = *It;
		}
	}
	if (Nearest)
	{
		const FRotator Facing(0.0f, (Nearest->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.0f);
		Look->SetWorldRotation(FMath::RInterpTo(Look->GetComponentRotation(), Facing, DeltaSeconds, 3.0f));
	}

	if (!HasAuthority() || !Room)
	{
		return;
	}
	StateTime += DeltaSeconds;
	SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Target, DeltaSeconds, 260.0f));
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (!Hotel || Hotel->GetPhase() != ERDPhase::Night)
	{
		return;
	}
	switch (State)
	{
	case ERDGuestState::Away:
		if (ArriveDelay >= 0.0f && StateTime > ArriveDelay)
		{
			// The desk spots are just inside the front door, one per guest.
			Target = Door + FVector(-520.0f, 0.0f, 0.0f);
			SetState(ERDGuestState::AtDesk);
			ARDHotel::Noise(this, ERDNoise::Moan, Target);
			Hotel->Say(FString::Printf(TEXT("%s is at reception"), *GuestName()));
		}
		break;
	case ERDGuestState::AtDesk:
		if (StateTime > 30.0f)
		{
			Hotel->Earn(-10);
			Hotel->Say(FString::Printf(TEXT("Nobody checked in %s. They are not amused."), *GuestName()));
			CheckIn();
		}
		break;
	case ERDGuestState::Settling:
		if (FVector::Dist(GetActorLocation(), Target) < 5.0f)
		{
			NextWant();
		}
		break;
	case ERDGuestState::Waiting:
	{
		ARDPlayer* By = nullptr;
		if (StateTime > 1.5f && IsSatisfied(By))
		{
			Pleased(By);
		}
		else if (PatienceLeft() <= 0.0f)
		{
			RunOutOfPatience();
		}
		break;
	}
	case ERDGuestState::Content:
		if (StateTime > Rest && FVector::Dist(GetActorLocation(), Target) < 5.0f)
		{
			NextWant();
		}
		break;
	case ERDGuestState::Tantrum:
		if (StateTime > 4.0f)
		{
			Rest = 8.0f;
			SetState(ERDGuestState::Content);
		}
		break;
	default: break;
	}
}
