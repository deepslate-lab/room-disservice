#include "RDFixture.h"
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
	DOREPLIFETIME(ARDFixture, bCooking);
	DOREPLIFETIME(ARDFixture, Damage);
	DOREPLIFETIME(ARDFixture, bLoose);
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
	Drum->SetCollisionEnabled(bWasher ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ARDFixture::BeginPlay()
{
	Super::BeginPlay();
	Dress();
	if (HasAuthority() && Kind == ERDFixtureKind::Washer)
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
	switch (Kind)
	{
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
		return Wearer == Viewer && Viewer ? FString::Printf(TEXT("%s. You are wearing this one"), *ARDPlayer::UniformName(Slot)) : Wearer ? FString::Printf(TEXT("%s is taken by %s"), *ARDPlayer::UniformName(Slot), *Wearer->StaffName()) : FString::Printf(TEXT("wear %s"), *ARDPlayer::UniformName(Slot));
	}
	case ERDFixtureKind::Wardrobe:
	{
		FRDLook Look = Viewer ? Viewer->GetLook() : FRDLook();
		return FString::Printf(TEXT("change %s"), *ARDPlayer::LookText(Slot, Look.Slot(Slot)));
	}
	case ERDFixtureKind::Cooker: return bCooking ? TEXT("dinner is on its way. Stand by to catch it") : Hotel && !Hotel->HasPower() ? TEXT("the cooker needs power") : TEXT("cook a dinner");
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
	case ERDFixtureKind::Cooker: StartCooking(); break;
	case ERDFixtureKind::Sign: if (Hotel) { Hotel->FlipSign(Who); } break;
	case ERDFixtureKind::Locker:
		if (Hotel && Hotel->IsLobby() && Who && !Who->PickUniform(Slot))
		{
			const ARDPlayer* Wearer = ARDPlayer::WhoWears(this, Slot, Who);
			Hotel->Say(FString::Printf(TEXT("%s already wears %s"), Wearer ? *Wearer->StaffName() : TEXT("Somebody"), *ARDPlayer::UniformName(Slot)));
		}
		break;
	case ERDFixtureKind::Wardrobe: if (Hotel && Hotel->IsLobby() && Who) { Who->ChangeLook(Slot); } break;
	default: break;
	}
}

void ARDFixture::StartCooking()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (bCooking || !Hotel || !Hotel->HasPower())
	{
		return;
	}
	bCooking = true;
	ForceNetUpdate();
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ARDFixture::ServeDinner, 8.0f, false);
}

void ARDFixture::ServeDinner()
{
	bCooking = false;
	ForceNetUpdate();
	// Nobody wants a floor covered in old dinners: the first one is thrown away when there are too many.
	ARDProp* Oldest = nullptr;
	int32 Dinners = 0;
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Dinner)
		{
			++Dinners;
			if (!It->Grab->IsHeld() && (!Oldest || It->CreationTime < Oldest->CreationTime))
			{
				Oldest = *It;
			}
		}
	}
	if (Dinners >= 4 && Oldest)
	{
		Oldest->SendHome();
	}
	// Served the way a toaster would.
	const FTransform Where(GetActorRotation(), GetActorTransform().TransformPosition(FVector(20, 0, 135)));
	if (ARDProp* Dinner = GetWorld()->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Dinner->Kind = ERDPropKind::Dinner;
		Dinner->FinishSpawning(Where);
		Dinner->Mesh->SetPhysicsLinearVelocity(GetActorForwardVector().RotateAngleAxis(FMath::FRandRange(-30.0f, 30.0f), FVector::UpVector) * 190.0f + FVector(0, 0, 420));
	}
	ARDHotel::Noise(this, ERDNoise::Bell, GetActorLocation());
}

void ARDFixture::OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit)
{
	ARDPlayer* Who = Cast<ARDPlayer>(Other);
	if (!Who || bWashing || Who->Grab->IsHeld() || GetWorld()->GetTimeSeconds() < NextWash)
	{
		return;
	}
	bWashing = true;
	ARDHotel::Noise(this, ERDNoise::Wash, GetActorLocation());
	Laundry = Who;
	Who->Grab->Pin(GetActorTransform().TransformPosition(FVector(-10, 0, 115)));
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ARDFixture::FinishWash, 2.6f, false);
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
		if (bLoose && Now > BreakAt)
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
		Write(Wearer ? Wearer->StaffName().Left(9) : FString(), Slot == 9 || Slot == 2 ? FColor(20, 20, 20) : FColor::White, 7.5f);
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
	case ERDFixtureKind::Cooker:
	{
		// The pot glows and rattles while it cooks.
		const double Now = GetWorld()->GetTimeSeconds();
		Colour = bCooking ? FLinearColor(0.9f, 0.25f, 0.03f) : FLinearColor(0.12f, 0.12f, 0.13f);
		Knob->SetRelativeRotation(bCooking ? FRotator(4.0 * FMath::Sin(Now * 31.0), 0.0, 4.0 * FMath::Sin(Now * 23.0)) : FRotator::ZeroRotator);
		break;
	}
	default: break;
	}
	KnobCoat->SetVectorParameterValue(TEXT("Color"), Colour);
}
