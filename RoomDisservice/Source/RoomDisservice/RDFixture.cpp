#include "RDFixture.h"
#include "RDController.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARDFixture::ARDFixture()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Shapes = { Cube.Object, Sphere.Object, Cylinder.Object };
	Paint = Basic.Object;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Main = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Main"));
	Main->SetupAttachment(RootComponent);
	Main->SetCollisionProfileName(TEXT("BlockAll"));
	Knob = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Knob"));
	Knob->SetupAttachment(RootComponent);
	Knob->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// The washing machine is an open box, facing +X, big enough to throw a colleague into.
	const FVector At[5] = { FVector(-110, 0, 110), FVector(0, -105, 110), FVector(0, 105, 110), FVector(0, 0, 215), FVector(0, 0, 10) };
	const FVector Size[5] = { FVector(0.1, 2.2, 2.2), FVector(2.2, 0.1, 2.2), FVector(2.2, 0.1, 2.2), FVector(2.2, 2.2, 0.1), FVector(2.2, 2.2, 0.2) };
	for (int32 i = 0; i < 5; ++i)
	{
		UStaticMeshComponent* Side = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Side%d"), i));
		Side->SetupAttachment(RootComponent);
		Side->SetStaticMesh(Cube.Object);
		Side->SetRelativeLocation(At[i]);
		Side->SetRelativeScale3D(Size[i]);
		Side->SetCollisionProfileName(TEXT("BlockAll"));
		Shell.Add(Side);
	}
	Words = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Words"));
	Words->SetupAttachment(RootComponent);
	Words->SetUsingAbsoluteScale(true);
	Words->SetHorizontalAlignment(EHTA_Center);
	Words->SetVerticalAlignment(EVRTA_TextCenter);
	Words->SetVisibility(false);
	// Water, steam or flames, shown when it is broken.
	for (int32 i = 0; i < 5; ++i)
	{
		UStaticMeshComponent* Bit = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Mess%d"), i));
		Bit->SetupAttachment(RootComponent);
		Bit->SetStaticMesh(i == 0 ? Cylinder.Object : Sphere.Object);
		Bit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bit->SetCastShadow(false);
		Bit->SetVisibility(false);
		Mess.Add(Bit);
	}
	auto Extra = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(RootComponent);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Piece;
	};
	Art1 = Extra(TEXT("Art1"));
	Art2 = Extra(TEXT("Art2"));
	Food = Extra(TEXT("Food"));
	Drum = CreateDefaultSubobject<UBoxComponent>(TEXT("Drum"));
	Drum->SetupAttachment(RootComponent);
	Drum->SetRelativeLocation(FVector(-10, 0, 110));
	Drum->SetBoxExtent(FVector(70, 90, 85));
	Drum->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Drum->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
}

void ARDFixture::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDFixture, Kind);
	DOREPLIFETIME(ARDFixture, Room);
	DOREPLIFETIME(ARDFixture, Sells);
	DOREPLIFETIME(ARDFixture, Slot);
	DOREPLIFETIME(ARDFixture, bWashing);
	DOREPLIFETIME(ARDFixture, Pan);
	DOREPLIFETIME(ARDFixture, CookA);
	DOREPLIFETIME(ARDFixture, CookB);
	DOREPLIFETIME(ARDFixture, bFlipped);
	DOREPLIFETIME(ARDFixture, FlippedAt);
	DOREPLIFETIME(ARDFixture, ShookAt);
	DOREPLIFETIME(ARDFixture, Job);
	DOREPLIFETIME(ARDFixture, Amount);
	DOREPLIFETIME(ARDFixture, bRunning);
	DOREPLIFETIME(ARDFixture, bDone);
	DOREPLIFETIME(ARDFixture, Spot);
	DOREPLIFETIME(ARDFixture, TreatedAt);
	DOREPLIFETIME(ARDFixture, Damage);
	DOREPLIFETIME(ARDFixture, bLoose);
	DOREPLIFETIME(ARDFixture, Nails);
}

void ARDFixture::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Dress();
}

void ARDFixture::Dress()
{
	struct FLookInfo { int32 MainShape; FVector MainSize; FVector MainAt; FLinearColor MainColour; int32 KnobShape; FVector KnobSize; FVector KnobAt; };
	static const FLookInfo Looks[] =
	{
		{ 0, FVector(0.05, 0.16, 0.22), FVector(0, 0, 0), FLinearColor(0.7f, 0.7f, 0.65f), 0, FVector(0.05, 0.05, 0.09), FVector(5, 0, 0) },	// Light switch
		{ 0, FVector(0.08, 0.30, 0.30), FVector(0, 0, 0), FLinearColor(0.25f, 0.25f, 0.28f), 1, FVector(0.16, 0.16, 0.16), FVector(6, 0, 0) },	// Thermostat
		{ 0, FVector(0.20, 0.70, 0.95), FVector(0, 0, 0), FLinearColor(0.10f, 0.20f, 0.14f), 0, FVector(0.12, 0.12, 0.35), FVector(14, 0, 0) },	// Fuse box
		{ 2, FVector(0.26, 0.26, 0.05), FVector(0, 0, 0), FLinearColor(0.2f, 0.1f, 0.04f), 1, FVector(0.22, 0.22, 0.18), FVector(0, 0, 7) },	// Bell
		{ 2, FVector(0.01, 0.01, 0.01), FVector(-100, 0, 110), FLinearColor(0.1f, 0.1f, 0.1f), 1, FVector(0.18, 0.18, 0.18), FVector(108, 75, 235) },	// Washing machine
		{ 0, FVector(0.10, 1.10, 0.80), FVector(0, 0, 0), FLinearColor(0.16f, 0.07f, 0.03f), 1, FVector(0.18, 0.30, 0.30), FVector(8, 0, 0) },	// Upgrade board
		{ 0, FVector(0.90, 0.90, 0.90), FVector(0, 0, 45), FLinearColor(0.55f, 0.58f, 0.60f), 2, FVector(0.42, 0.42, 0.26), FVector(0, 0, 103) },	// Cooker, with a pot on top
		{ 2, FVector(0.16, 0.16, 1.90), FVector(0, 0, 0), FLinearColor(0.42f, 0.17f, 0.06f), 1, FVector(0.24, 0.24, 0.24), FVector(6, 0, 0) },	// Pipe
		{ 2, FVector(1.10, 1.10, 1.90), FVector(0, 0, 95), FLinearColor(0.30f, 0.10f, 0.05f), 1, FVector(0.30, 0.30, 0.30), FVector(58, 0, 110) },	// Boiler
		{ 0, FVector(0.05, 1.00, 0.46), FVector(0, 0, 0), FLinearColor(0.10f, 0.045f, 0.02f), 1, FVector(0.12, 0.12, 0.12), FVector(0, 0, 32) },	// The sign on the front door
		{ 0, FVector(1.00, 1.00, 1.00), FVector(0, 0, 0), FLinearColor(0.20f, 0.03f, 0.03f), 1, FVector(0.01, 0.01, 0.01), FVector(0, 0, 0) },	// Shutter to the hotel
		{ 0, FVector(1.00, 1.00, 1.00), FVector(0, 0, 0), FLinearColor(0.05f, 0.12f, 0.20f), 1, FVector(0.01, 0.01, 0.01), FVector(0, 0, 0) },	// Shutter to the locker room
		{ 0, FVector(0.42, 0.46, 1.90), FVector(0, 0, 95), FLinearColor(0.5f, 0.5f, 0.5f), 1, FVector(0.09, 0.09, 0.09), FVector(23, 15, 100) },	// Locker
		{ 0, FVector(0.06, 0.62, 0.34), FVector(0, 0, 0), FLinearColor(0.16f, 0.07f, 0.03f), 1, FVector(0.12, 0.12, 0.12), FVector(5, 0, 7) },	// Wardrobe
		{ 0, FVector(0.34, 0.52, 0.42), FVector(0, 0, 25), FLinearColor(0.50f, 0.46f, 0.36f), 0, FVector(0.02, 0.42, 0.30), FVector(17.5, 0, 27) },	// Reception computer
		{ 0, FVector(2.10, 0.95, 0.50), FVector(0, 0, 25), FLinearColor(0.75f, 0.78f, 0.80f), 1, FVector(0.16, 0.16, 0.16), FVector(-108, 0, 95) },	// Bed in the medical bay
		{ 0, FVector(1.30, 0.34, 0.03), FVector(0, 0, 1), FLinearColor(0.10f, 0.045f, 0.018f), 1, FVector(0.05, 0.05, 0.05), FVector(56, 0, 3) },	// Floor plank
		{ 2, FVector(0.70, 0.70, 0.06), FVector(6, 0, 0), FLinearColor(0.60f, 0.38f, 0.06f), 1, FVector(0.20, 0.20, 0.20), FVector(9, 0, 0) },	// The gong for staff meetings
		{ 0, FVector(0.34, 0.16, 0.16), FVector(0, 0, 0), FLinearColor(0.20f, 0.21f, 0.23f), 1, FVector(0.07, 0.07, 0.07), FVector(18, 0, 6) },	// Security camera
		{ 0, FVector(0.08, 1.60, 2.35), FVector(0, 0, 0), FLinearColor(0.09f, 0.02f, 0.02f), 1, FVector(0.12, 0.12, 0.12), FVector(7, 58, -12) },	// The door that says DO NOT ENTER
		{ 0, FVector(0.80, 0.90, 1.95), FVector(0, 0, 97.5), FLinearColor(0.7f, 0.7f, 0.7f), 1, FVector(0.1, 0.1, 0.1), FVector(40, 30, 100) },	// Fridge
		{ 0, FVector(0.40, 0.45, 1.05), FVector(0, 0, 52), FLinearColor(0.70f, 0.72f, 0.74f), 1, FVector(0.09, 0.09, 0.09), FVector(22, 0, 80) },	// Water or coffee
		{ 0, FVector(0.16, 0.16, 0.50), FVector(0, 0, 25), FLinearColor(0.3f, 0.3f, 0.3f), 1, FVector(0.1, 0.1, 0.1), FVector(0, 0, 50) },	// A bottle behind the bar
		{ 0, FVector(0.75, 1.40, 0.82), FVector(0, 0, 41), FLinearColor(0.3f, 0.2f, 0.1f), 1, FVector(0.1, 0.1, 0.1), FVector(0, 0, 85) },	// Wrapping table
		{ 2, FVector(0.50, 0.50, 0.75), FVector(0, 0, 37.5), FLinearColor(0.10f, 0.16f, 0.13f), 2, FVector(0.54, 0.54, 0.06), FVector(0, 0, 77) },	// Bin
		{ 0, FVector(0.75, 1.15, 2.05), FVector(0, 0, 102.5), FLinearColor(0.2f, 0.1f, 0.05f), 1, FVector(0.1, 0.1, 0.1), FVector(0, 0, 0) },	// A wardrobe to hide in
		{ 0, FVector(1, 1, 1), FVector(0, 0, 0), FLinearColor(0.5f, 0.5f, 0.5f), 1, FVector(0.1, 0.1, 0.1), FVector(0, 0, 0) },	// Something to do in a bedroom
		{ 0, FVector(0.05, 1.70, 1.10), FVector(0, 0, 0), FLinearColor(0.02f, 0.09f, 0.05f), 1, FVector(0.01, 0.01, 0.01), FVector(0, 0, 0) },	// Price board
		{ 0, FVector(0.05, 2.30, 1.50), FVector(0, 0, 0), FLinearColor(0.03f, 0.02f, 0.05f), 1, FVector(0.01, 0.01, 0.01), FVector(0, 0, 0) },	// High scores
		{ 0, FVector(0.06, 1.20, 1.20), FVector(0, 0, 0), FLinearColor(0.75f, 0.72f, 0.65f), 1, FVector(0.01, 0.01, 0.01), FVector(0, 0, 0) },	// Target
		{ 2, FVector(0.42, 0.42, 0.30), FVector(0, 0, 0), FLinearColor(0.05f, 0.03f, 0.02f), 1, FVector(0.28, 0.28, 0.34), FVector(0, 0, -12) },	// Whack-a-ghost hole
		{ 0, FVector(0.30, 0.30, 1.00), FVector(0, 0, 50), FLinearColor(0.12f, 0.10f, 0.02f), 1, FVector(0.25, 0.25, 0.25), FVector(0, 0, 112) },	// Race button
		{ 0, FVector(0.05, 0.16, 0.16), FVector(0, 0, 0), FLinearColor(0.35f, 0.33f, 0.25f), 1, FVector(0.08, 0.10, 0.10), FVector(4, 0, 0) },	// Lift button
	};
	const FLookInfo& Info = Looks[static_cast<int32>(Kind)];
	Main->SetStaticMesh(Shapes[Info.MainShape]);
	Main->SetRelativeScale3D(Info.MainSize);
	Main->SetRelativeLocation(Info.MainAt);
	Knob->SetStaticMesh(Shapes[Info.KnobShape]);
	Knob->SetRelativeScale3D(Info.KnobSize);
	Knob->SetRelativeLocation(Info.KnobAt);
	UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paint, this);
	Coat->SetVectorParameterValue(TEXT("Color"), Kind == ERDFixtureKind::Locker ? ARDPlayer::UniformColour(Slot) : Info.MainColour);
	Main->SetMaterial(0, Coat);
	KnobCoat = UMaterialInstanceDynamic::Create(Paint, this);
	Knob->SetMaterial(0, KnobCoat);

	const bool bWasher = Kind == ERDFixtureKind::Washer;
	UMaterialInstanceDynamic* Enamel = UMaterialInstanceDynamic::Create(Paint, this);
	Enamel->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.75f, 0.78f, 0.80f));
	for (UStaticMeshComponent* Side : Shell)
	{
		Side->SetVisibility(bWasher);
		Side->SetCollisionEnabled(bWasher ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Side->SetMaterial(0, Enamel);
	}
	for (int32 i = 0; i < Mess.Num(); ++i)
	{
		UMaterialInstanceDynamic* Stuff = UMaterialInstanceDynamic::Create(Paint, this);
		const bool bFire = Kind == ERDFixtureKind::Cooker;
		Stuff->SetVectorParameterValue(TEXT("Color"), bFire ? (i % 2 ? FLinearColor(3.0f, 0.7f, 0.05f) : FLinearColor(3.0f, 0.25f, 0.02f)) : Kind == ERDFixtureKind::Boiler ? FLinearColor(0.5f, 0.5f, 0.55f) : FLinearColor(0.08f, 0.25f, 0.55f));
		Mess[i]->SetMaterial(0, Stuff);
	}
	const bool bBed = Kind == ERDFixtureKind::MedBed;
	Drum->SetCollisionEnabled(bWasher || bBed ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	if (bBed)
	{
		Drum->SetRelativeLocation(FVector(0, 0, 110));
		Drum->SetBoxExtent(FVector(95, 45, 55));
	}
	if (Kind == ERDFixtureKind::MeetingBell)
	{
		Main->SetRelativeRotation(FRotator(90, 0, 0));
	}
	if (Kind == ERDFixtureKind::Plank)
	{
		// Something to point at, but nothing to stand on or bump into.
		Main->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Main->SetCollisionResponseToAllChannels(ECR_Ignore);
		Main->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	if (Kind == ERDFixtureKind::Dispenser && Slot == 1)
	{
		Main->SetRelativeScale3D(FVector(0.5, 0.8, 0.6));
		Main->SetRelativeLocation(FVector(0, 0, 30));
	}
	if (IsMore() || Kind == ERDFixtureKind::MedBed)
	{
		DressMore();
	}
}

void ARDFixture::BeginPlay()
{
	Super::BeginPlay();
	Dress();
	Spot = GetActorLocation();
	if (HasAuthority() && (Kind == ERDFixtureKind::Washer || Kind == ERDFixtureKind::MedBed))
	{
		Drum->OnComponentBeginOverlap.AddDynamic(this, &ARDFixture::OnEnter);
	}
}

void ARDFixture::Write(const FString& Text, const FColor& Colour, float Size)
{
	Words->SetVisibility(true);
	if (!Words->Text.ToString().Equals(Text))
	{
		Words->SetText(FText::FromString(Text));
	}
	Words->SetTextRenderColor(Colour);
	Words->SetWorldSize(Size);
}

void ARDFixture::UpdateGate()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const bool bLobby = Hotel && Hotel->IsLobby();
	const bool bNow = Hotel && Hotel->IsOpen() && bLobby == (Kind == ERDFixtureKind::HotelGate);
	if (bNow != bShut || Words->Text.ToString() == TEXT("Text"))
	{
		bShut = bNow;
		Main->SetVisibility(bShut);
		Knob->SetVisibility(false);
		Main->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Words->SetRelativeLocation(FVector(53, 0, 0));
		Write(Kind == ERDFixtureKind::HotelGate ? TEXT("CLOSED<br>until the sign<br>says OPEN") : TEXT("LOCKER ROOM<br>shut during<br>the shift"), FColor(255, 200, 60), 17.0f);
		Words->SetVisibility(bShut);
	}
}

void ARDFixture::Break(ARDPlayer* By)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (!HasAuthority() || !CanBreak() || IsBroken() || !Hotel)
	{
		return;
	}
	bLoose = false;
	Damage = 6;
	NextBill = GetWorld()->GetTimeSeconds() + 10.0;
	ForceNetUpdate();
	ARDHotel::Noise(this, Kind == ERDFixtureKind::Cooker ? ERDNoise::Angry : ERDNoise::Burst, GetActorLocation());
	Hotel->BreakdownsChanged();
	Hotel->Say(Kind == ERDFixtureKind::Pipe ? FString::Printf(TEXT("A pipe has burst %s!"), GetActorLocation().Z < -100.0 ? TEXT("in the basement") : GetActorLocation().Z > 300.0 ? TEXT("upstairs") : TEXT("on the ground floor"))
		: Kind == ERDFixtureKind::Boiler ? FString(TEXT("The boiler has died. Every room is freezing!")) : FString(TEXT("The kitchen is on fire! Hit the cooker until it stops.")));
	// The culprit is blamed now, when they are long gone.
	Hotel->Deed(Kind == ERDFixtureKind::Boiler ? ERDDeed::LoosenedBoiler : ERDDeed::LoosenedPipe, By);
}

void ARDFixture::Repair()
{
	Damage = 0;
	bLoose = false;
	Nails = 0;
	Saboteur = nullptr;
	ForceNetUpdate();
	if (ARDHotel* Hotel = ARDHotel::Get(this))
	{
		Hotel->BreakdownsChanged();
	}
}

void ARDFixture::Loosen(ARDPlayer* By)
{
	bLoose = true;
	Saboteur = By;
	BreakAt = GetWorld()->GetTimeSeconds() + FuseTime;
	ForceNetUpdate();
}

FString ARDFixture::Hint(const ARDPlayer* Viewer) const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (IsBroken())
	{
		return FString::Printf(TEXT("hit it until it works (%d more)"), Damage);
	}
	if (Kind == ERDFixtureKind::Pipe || Kind == ERDFixtureKind::Boiler)
	{
		if (Viewer && Viewer->IsPossessed())
		{
			return bLoose ? TEXT("nicely loose. Now walk away") : TEXT("loosen it. It breaks in 30 seconds");
		}
		return bLoose ? TEXT("it is rattling! Tighten it, quick") : Kind == ERDFixtureKind::Pipe ? TEXT("a pipe. It looks fine, for now") : TEXT("the boiler. It looks fine, for now");
	}
	if (IsMore())
	{
		return HintMore(Viewer);
	}
	const bool bEvil = Viewer && Viewer->IsPossessed();
	switch (Kind)
	{
	case ERDFixtureKind::Computer: return Hotel && Hotel->IsOpen() ? TEXT("use the reception computer") : FString();
	case ERDFixtureKind::MedBed:
	{
		const ARDPlayer* Patient = Viewer && Viewer->GetCarried() ? Cast<ARDPlayer>(Viewer->GetCarried()->GetOwner()) : nullptr;
		return bWashing ? FString(bShocked ? TEXT("CLEAR! Now wait") : TEXT("shock paddles! Press when the lamp flashes WHITE to pay half")) : Patient && Patient->IsDead() && Hotel ? FString::Printf(TEXT("revive %s for $%d"), *Patient->StaffName(), Hotel->ReviveFee()) : FString(TEXT("medical bay. Carry dead colleagues here"));
	}
	case ERDFixtureKind::Plank: return bLoose ? FString::Printf(TEXT("hammer this plank down (%d more)"), 3 - Nails) : bEvil ? FString(TEXT("loosen this plank. Somebody will trip")) : FString();
	case ERDFixtureKind::MeetingBell: return TEXT("call a staff meeting (once a night)");
	case ERDFixtureKind::Camera: return !Hotel || Hotel->Level(ERDUpgrade::Cameras) == 0 ? FString() : bLoose ? FString(TEXT("plug the camera back in")) : FString(TEXT("unplug this camera (suspicious)"));
	case ERDFixtureKind::SecretGate: return !Hotel || Hotel->IsSecretOpen() ? FString() : FString::Printf(TEXT("locked. It needs a very old key (%d of %d pieces)"), Hotel->GetKeyPieces(), ARDHotel::KeysNeeded);
	case ERDFixtureKind::LightSwitch: return Room && Room->IsLampBroken() ? TEXT("the bulb is broken, bring a new one") : TEXT("light switch");
	case ERDFixtureKind::Thermostat: return Room && Room->IsCold() ? TEXT("heating on") : TEXT("freeze the room");
	case ERDFixtureKind::FuseBox: return Hotel && Hotel->HasPower() ? TEXT("cut the power (why would you?)") : TEXT("turn the power back on");
	case ERDFixtureKind::Bell:
		return !Hotel ? FString() : Hotel->GetPhase() == ERDPhase::Prep ? TEXT("open the hotel now") : Hotel->GetPhase() == ERDPhase::Morning ? TEXT("clock off and go back to the lobby") : TEXT("ding");
	case ERDFixtureKind::Upgrade:
		if (!Hotel || !Hotel->IsOpen())
		{
			return FString();
		}
		return Hotel->Level(Sells) >= ARDHotel::Highest(Sells) ? FString(TEXT("you already have the best")) : FString::Printf(TEXT("$%d for %s (level %d of %d)"), Hotel->Price(Sells), *ARDHotel::UpgradeText(Sells), Hotel->Level(Sells) + 1, ARDHotel::Highest(Sells));
	case ERDFixtureKind::Sign:
		return !Hotel || !Hotel->IsLobby() ? FString() : Hotel->Countdown() >= 0.0f ? TEXT("turn it back to CLOSED") : TEXT("turn the sign to OPEN and start the shift");
	case ERDFixtureKind::Locker:
	{
		const ARDPlayer* Wearer = ARDPlayer::WhoWears(this, Slot, nullptr);
		return Wearer == Viewer && Viewer ? FString::Printf(TEXT("%s. You are wearing this one"), *ARDPlayer::UniformName(Slot)) : Wearer ? FString::Printf(TEXT("%s is taken by %s"), *ARDPlayer::UniformName(Slot), *Wearer->StaffName()) : Viewer && Viewer->GetShifts() < ARDPlayer::UniformNeeds(Slot) ? FString::Printf(TEXT("%s. Finish %d shifts to wear it (you have %d)"), *ARDPlayer::UniformName(Slot), ARDPlayer::UniformNeeds(Slot), Viewer->GetShifts()) : FString::Printf(TEXT("wear %s"), *ARDPlayer::UniformName(Slot));
	}
	case ERDFixtureKind::Wardrobe:
	{
		FRDLook Look = Viewer ? Viewer->GetLook() : FRDLook();
		return FString::Printf(TEXT("change %s"), *ARDPlayer::LookText(Slot, Look.Slot(Slot)));
	}
	default: return FString();
	}
}

void ARDFixture::UseBy(ARDPlayer* Who)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (IsBroken())
	{
		ARDHotel::Noise(this, ERDNoise::Thud, GetActorLocation());
		--Damage;
		ForceNetUpdate();
		if (Damage == 0 && Hotel)
		{
			Repair();
			Hotel->Earn(10);
			Hotel->Deed(ERDDeed::Repaired, Who);
			Hotel->Say(FString::Printf(TEXT("%s fixed the %s by hitting it. Bonus: $10"), Who ? *Who->StaffName() : TEXT("Someone"), Kind == ERDFixtureKind::Pipe ? TEXT("pipe") : Kind == ERDFixtureKind::Boiler ? TEXT("boiler") : TEXT("cooker")));
		}
		return;
	}
	if (Kind == ERDFixtureKind::Pipe || Kind == ERDFixtureKind::Boiler)
	{
		// Both look and sound the same from behind, which is the whole point.
		ARDHotel::Noise(this, ERDNoise::Click, GetActorLocation());
		if (Who && Who->IsPossessed() && !bLoose)
		{
			Loosen(Who);
		}
		else if (Who && !Who->IsPossessed() && bLoose)
		{
			Repair();
			Hotel->Say(FString::Printf(TEXT("%s noticed something loose and tightened it. Who was here?"), *Who->StaffName()));
		}
		return;
	}
	if (IsMore())
	{
		UseMore(Who);
		return;
	}
	if (Kind == ERDFixtureKind::MedBed && bWashing)
	{
		Shock(Who);
		return;
	}
	if (Kind == ERDFixtureKind::Plank)
	{
		if (bLoose)
		{
			ARDHotel::Noise(this, ERDNoise::Hammer, GetActorLocation());
			if (++Nails >= 3)
			{
				Repair();
				if (Hotel)
				{
					Hotel->Earn(5);
					Hotel->Deed(ERDDeed::Repaired, Who);
					Hotel->Say(TEXT("Plank fixed. Something creaks somewhere else."));
				}
			}
			ForceNetUpdate();
		}
		else if (Who && Who->IsPossessed() && Hotel)
		{
			ARDHotel::Noise(this, ERDNoise::Creak, GetActorLocation());
			Loosen(Who);
			Hotel->Deed(ERDDeed::LoosenedPlank, Who);
		}
		return;
	}
	if (Kind == ERDFixtureKind::MeetingBell || Kind == ERDFixtureKind::SecretGate || Kind == ERDFixtureKind::MedBed || Kind == ERDFixtureKind::Camera || Kind == ERDFixtureKind::Computer)
	{
		if (!Hotel || !Hotel->IsOpen())
		{
			return;
		}
		ARDPlayer* Patient = Who && Who->GetCarried() ? Cast<ARDPlayer>(Who->GetCarried()->GetOwner()) : nullptr;
		switch (Kind)
		{
		case ERDFixtureKind::MeetingBell: Hotel->CallMeeting(Who); break;
		case ERDFixtureKind::MedBed: if (Patient && Patient->IsDead()) { Patient->Grab->Release(FVector::ZeroVector); Admit(Patient, Who); } break;
		case ERDFixtureKind::Computer: ARDHotel::Noise(this, ERDNoise::Click, GetActorLocation()); if (ARDController* Boss = Who ? Cast<ARDController>(Who->GetController()) : nullptr) { Boss->ClientOpenComputer(); } break;
		case ERDFixtureKind::SecretGate: ARDHotel::Noise(this, ERDNoise::Moan, GetActorLocation()); break;
		default:
			if (Hotel->Level(ERDUpgrade::Cameras) > 0)
			{
				ARDHotel::Noise(this, ERDNoise::Click, GetActorLocation());
				bLoose = !bLoose;
				ForceNetUpdate();
				if (bLoose)
				{
					Hotel->Deed(ERDDeed::UnpluggedCamera, Who);
				}
			}
			break;
		}
		return;
	}
	if (Hotel && Room && (Kind == ERDFixtureKind::LightSwitch || Kind == ERDFixtureKind::Thermostat))
	{
		for (const ARDGhost* Guest : Hotel->GetGuests())
		{
			if (Guest->GetRoom() == Room && Guest->GetState() == ERDGuestState::Content)
			{
				Hotel->Deed(ERDDeed::FlippedSwitch, Who);
				break;
			}
		}
	}
	ARDHotel::Noise(this, Kind == ERDFixtureKind::Bell ? ERDNoise::Bell : ERDNoise::Click, GetActorLocation());
	switch (Kind)
	{
	case ERDFixtureKind::LightSwitch: if (Room) { Room->ToggleLamp(); } break;
	case ERDFixtureKind::Thermostat: if (Room) { Room->ToggleCold(); } break;
	case ERDFixtureKind::FuseBox: if (Hotel) { Hotel->SetPower(!Hotel->HasPower(), Who); } break;
	case ERDFixtureKind::Bell: if (Hotel) { Hotel->RingBell(Who); } break;
	case ERDFixtureKind::Upgrade: if (Hotel) { Hotel->Buy(Sells, Who); } break;
	case ERDFixtureKind::Sign: if (Hotel) { Hotel->FlipSign(Who); } break;
	case ERDFixtureKind::Locker:
		if (Hotel && Hotel->IsLobby() && Who && !Who->PickUniform(Slot))
		{
			const ARDPlayer* Wearer = ARDPlayer::WhoWears(this, Slot, Who);
			Hotel->Say(Wearer ? FString::Printf(TEXT("%s already wears %s"), *Wearer->StaffName(), *ARDPlayer::UniformName(Slot)) : FString::Printf(TEXT("%s has to be earned: %d finished shifts"), *ARDPlayer::UniformName(Slot), ARDPlayer::UniformNeeds(Slot)));
		}
		break;
	case ERDFixtureKind::Wardrobe: if (Hotel && Hotel->IsLobby() && Who) { Who->ChangeLook(Slot); } break;
	default: break;
	}
}

bool ARDFixture::Throw(ARDPlayer* Who)
{
	if (bWashing || Who->Grab->IsPinned())
	{
		return false;
	}
	bWashing = true;
	ARDHotel::Noise(this, ERDNoise::Wash, GetActorLocation());
	Laundry = Who;
	Who->Grab->Pin(GetActorTransform().TransformPosition(FVector(-10, 0, 115)));
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ARDFixture::FinishWash, 2.6f, false);
	return true;
}

void ARDFixture::Admit(ARDPlayer* Who, ARDPlayer* By)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (bWashing || !Hotel || !Who->IsDead())
	{
		return;
	}
	const int32 Fee = Hotel->ReviveFee();
	if (Hotel->GetMoney() < Fee)
	{
		Hotel->Say(FString::Printf(TEXT("Reviving %s costs $%d, and you do not have it. They will get over it by themselves."), *Who->StaffName(), Fee));
		return;
	}
	Hotel->Earn(-Fee);
	bWashing = true;
	ForceNetUpdate();
	Laundry = Who;
	ARDHotel::Noise(this, ERDNoise::PowerUp, GetActorLocation());
	Hotel->Say(FString::Printf(TEXT("%s is being put back together. $%d, and no questions."), *Who->StaffName(), Fee));
	Who->Grab->Pin(GetActorTransform().TransformPosition(FVector(0, 0, 118)));
	PaidFee = Fee;
	bShocked = false;
	TreatedAt = static_cast<float>(Hotel->GetServerWorldTimeSeconds());
	GetWorldTimerManager().SetTimer(Treatment, this, &ARDFixture::FinishTreatment, TreatTime, false);
}

bool ARDFixture::IsShockTime() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	// Two short flashes while somebody is being treated.
	const float Age = Hotel ? static_cast<float>(Hotel->GetServerWorldTimeSeconds()) - TreatedAt : -1.0f;
	return bWashing && ((Age > 1.0f && Age < 1.55f) || (Age > 2.4f && Age < 2.95f));
}

void ARDFixture::Shock(ARDPlayer* Who)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (bShocked || !Hotel)
	{
		return;
	}
	bShocked = true;
	ARDHotel::Noise(this, ERDNoise::Zap, GetActorLocation());
	if (IsShockTime())
	{
		Hotel->Earn(PaidFee / 2);
		Hotel->Say(FString::Printf(TEXT("CLEAR! Perfect timing, %s. Half the bill back: $%d"), Who ? *Who->StaffName() : TEXT("doctor"), PaidFee / 2));
		GetWorldTimerManager().SetTimer(Treatment, this, &ARDFixture::FinishTreatment, 0.3f, false);
	}
	else if (Who)
	{
		Hotel->Say(FString::Printf(TEXT("%s shocked themselves. The patient is fine, thank you."), *Who->StaffName()));
		Who->Knock((Who->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 450.0);
	}
	ForceNetUpdate();
}

void ARDFixture::FinishTreatment()
{
	bWashing = false;
	ForceNetUpdate();
	NextWash = GetWorld()->GetTimeSeconds() + 1.5;
	if (ARDPlayer* Who = Laundry.Get())
	{
		Who->Revive();
		Who->Grab->Release(GetActorRotation().RotateVector(FVector(0, 260, 200)));
		ARDHotel::Noise(this, ERDNoise::Bell, GetActorLocation());
	}
	Laundry = nullptr;
}

void ARDFixture::OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit)
{
	ARDPlayer* Who = Cast<ARDPlayer>(Other);
	if (!Who || bWashing || Who->Grab->IsHeld() || GetWorld()->GetTimeSeconds() < NextWash)
	{
		return;
	}
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (Kind == ERDFixtureKind::MedBed)
	{
		ARDPlayer* By = Who->Grab->LastHolder.Get();
		const bool bBrought = By && By != Who && GetWorld()->GetTimeSeconds() - Who->Grab->ReleasedAt < 5.0;
		if (Who->IsDead() && bBrought)
		{
			// Not from inside the bump that told us.
			GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Who, By] { if (IsValid(Who) && IsValid(By) && !Who->Grab->IsHeld()) { Admit(Who, By); } }));
		}
		else if (Who->IsDead() && Hotel)
		{
			NextWash = GetWorld()->GetTimeSeconds() + 3.0;
			Hotel->Say(TEXT("The dead cannot sign their own forms. Somebody has to carry you here."));
		}
		return;
	}
	if (Hotel && Hotel->IsWashingOff())
	{
		NextWash = GetWorld()->GetTimeSeconds() + 3.0;
		Hotel->Say(TEXT("Out of order tonight. It is in the contract."));
		return;
	}
	Throw(Who);
}

void ARDFixture::FinishWash()
{
	bWashing = false;
	NextWash = GetWorld()->GetTimeSeconds() + 1.5;
	if (ARDPlayer* Who = Laundry.Get())
	{
		Who->Wash();
		Who->Grab->Release(GetActorForwardVector() * 750.0f + FVector(0, 0, 330));
	}
	Laundry = nullptr;
}

void ARDFixture::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!KnobCoat)
	{
		return;
	}
	if (Kind == ERDFixtureKind::HotelGate || Kind == ERDFixtureKind::LockerGate)
	{
		UpdateGate();
		return;
	}
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (HasAuthority() && Hotel)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (bLoose && CanBreak() && Now > BreakAt)
		{
			Break(Saboteur.Get());
		}
		if (IsBroken() && Now > NextBill)
		{
			NextBill = Now + 10.0;
			ARDHotel* Bill = ARDHotel::Get(this);
			Bill->Earn(-5);
			ARDHotel::Noise(this, Kind == ERDFixtureKind::Cooker ? ERDNoise::Angry : ERDNoise::Burst, GetActorLocation());
		}
	}
	if (CanBreak())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		for (int32 i = 0; i < Mess.Num(); ++i)
		{
			Mess[i]->SetVisibility(IsBroken());
			const float Beat = FMath::Frac(static_cast<float>(Now) * 1.3f + 0.23f * i);
			if (Kind == ERDFixtureKind::Pipe && i == 0)
			{
				// A puddle on the floor below the pipe.
				Mess[i]->SetRelativeLocation(FVector(80, 0, -97));
				Mess[i]->SetRelativeScale3D(FVector(4.4 + 0.1 * FMath::Sin(Now * 3.0), 4.4, 0.02));
			}
			else if (Kind == ERDFixtureKind::Pipe)
			{
				Mess[i]->SetRelativeLocation(FVector(10.0 + 130.0 * Beat, (i - 2.5) * 22.0 * Beat, 10.0 + 60.0 * Beat - 170.0 * Beat * Beat));
				Mess[i]->SetRelativeScale3D(FVector(0.13));
			}
			else
			{
				// Flames or steam, rising.
				const float Base = Kind == ERDFixtureKind::Boiler ? 190.0f : 95.0f;
				Mess[i]->SetRelativeLocation(FVector((i % 3 - 1) * 24.0, (i % 2 ? 22.0 : -22.0), Base + 60.0 * Beat));
				Mess[i]->SetRelativeScale3D(FVector(0.42 * (1.0 - 0.75 * Beat)));
			}
		}
	}
	if (IsMore())
	{
		TickMore(DeltaSeconds);
		return;
	}
	const FLinearColor Green(0.05f, 0.8f, 0.1f);
	const FLinearColor Red(0.9f, 0.04f, 0.03f);
	FLinearColor Colour(0.8f, 0.55f, 0.05f);
	switch (Kind)
	{
	case ERDFixtureKind::LightSwitch: Colour = Room && Room->IsLampBroken() ? Red : FLinearColor(0.9f, 0.9f, 0.85f); break;
	case ERDFixtureKind::Thermostat: Colour = Room && Room->IsCold() ? FLinearColor(0.1f, 0.4f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.02f); break;
	case ERDFixtureKind::Sign:
	{
		const bool bOpen = Hotel && (!Hotel->IsLobby() || Hotel->Countdown() >= 0.0f);
		Colour = bOpen ? Green : Red;
		Words->SetRelativeLocation(FVector(4, 0, 0));
		Write(bOpen ? TEXT("OPEN") : TEXT("CLOSED"), bOpen ? FColor(90, 255, 110) : FColor(255, 70, 50), 27.0f);
		break;
	}
	case ERDFixtureKind::Locker:
	{
		const ARDPlayer* Wearer = ARDPlayer::WhoWears(this, Slot, nullptr);
		Colour = Wearer ? Red : Green;
		Words->SetRelativeLocation(FVector(22, 0, 150));
		Write(Wearer ? Wearer->StaffName().Left(9) : ARDPlayer::UniformNeeds(Slot) > 0 ? FString::Printf(TEXT("%d shifts"), ARDPlayer::UniformNeeds(Slot)) : FString(), Slot == 9 || Slot == 2 ? FColor(20, 20, 20) : FColor::White, 7.5f);
		break;
	}
	case ERDFixtureKind::Computer:
		// It hums, it glows, it was new in 1996.
		Colour = !Hotel || !Hotel->HasPower() ? FLinearColor(0.02f, 0.05f, 0.06f) : FMath::Frac(GetWorld()->GetTimeSeconds() * 0.7) < 0.5 ? FLinearColor(0.05f, 0.75f, 0.70f) : FLinearColor(0.04f, 0.60f, 0.62f);
		break;
	case ERDFixtureKind::MedBed: Colour = IsShockTime() ? FLinearColor(9.0f, 9.0f, 9.0f) : bWashing ? Red : Green; break;
	case ERDFixtureKind::Plank:
		Colour = FLinearColor(0.45f, 0.45f, 0.45f);
		Knob->SetVisibility(bLoose);
		Main->SetRelativeLocationAndRotation(FVector(0, 0, bLoose ? 7.0 : 1.0), bLoose ? FRotator(6.0, 0.0, 3.0) : FRotator::ZeroRotator);
		break;
	case ERDFixtureKind::MeetingBell: Colour = FLinearColor(0.75f, 0.5f, 0.1f); break;
	case ERDFixtureKind::Camera:
	{
		const bool bOwned = Hotel && Hotel->Level(ERDUpgrade::Cameras) > 0;
		Main->SetVisibility(bOwned);
		Knob->SetVisibility(bOwned && (bLoose || FMath::Frac(GetWorld()->GetTimeSeconds()) < 0.6));
		Colour = bLoose ? FLinearColor(0.03f, 0.03f, 0.03f) : Red;
		break;
	}
	case ERDFixtureKind::SecretGate:
	{
		const bool bShow = !Hotel || !Hotel->IsSecretOpen();
		Main->SetVisibility(bShow);
		Knob->SetVisibility(bShow);
		Main->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		break;
	}
	case ERDFixtureKind::Wardrobe: Colour = FLinearColor(0.8f, 0.55f, 0.05f); break;
	case ERDFixtureKind::FuseBox: Colour = Hotel && Hotel->HasPower() ? Green : Red; break;
	case ERDFixtureKind::Pipe:
	case ERDFixtureKind::Boiler:
		Colour = IsBroken() ? Red : FLinearColor(0.55f, 0.35f, 0.08f);
		// A loose one rattles, for anybody who looks.
		Main->SetRelativeRotation(bLoose || IsBroken() ? FRotator(1.4 * FMath::Sin(GetWorld()->GetTimeSeconds() * 47.0), 0.0, 1.4 * FMath::Sin(GetWorld()->GetTimeSeconds() * 39.0)) : FRotator::ZeroRotator);
		break;
	case ERDFixtureKind::Upgrade: Colour = !Hotel ? Red : Hotel->Level(Sells) >= ARDHotel::Highest(Sells) ? FLinearColor(0.8f, 0.55f, 0.05f) : Hotel->GetMoney() >= Hotel->Price(Sells) ? Green : Red; break;
	case ERDFixtureKind::Washer:
	{
		Colour = bWashing ? Red : Green;
		const double Now = GetWorld()->GetTimeSeconds();
		for (UStaticMeshComponent* Side : Shell)
		{
			Side->SetRelativeRotation(bWashing ? FRotator(0.6 * FMath::Sin(Now * 70.0), 0.0, 1.0 * FMath::Sin(Now * 55.0)) : FRotator::ZeroRotator);
		}
		break;
	}
	default: break;
	}
	KnobCoat->SetVectorParameterValue(TEXT("Color"), Colour);
}
