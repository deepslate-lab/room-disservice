#include "RDFixture.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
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
	DOREPLIFETIME(ARDFixture, bWashing);
	DOREPLIFETIME(ARDFixture, bCooking);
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
	};
	const FLookInfo& Info = Looks[static_cast<int32>(Kind)];
	Main->SetStaticMesh(Shapes[Info.MainShape]);
	Main->SetRelativeScale3D(Info.MainSize);
	Main->SetRelativeLocation(Info.MainAt);
	Knob->SetStaticMesh(Shapes[Info.KnobShape]);
	Knob->SetRelativeScale3D(Info.KnobSize);
	Knob->SetRelativeLocation(Info.KnobAt);
	UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paint, this);
	Coat->SetVectorParameterValue(TEXT("Color"), Info.MainColour);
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

FString ARDFixture::Hint() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	switch (Kind)
	{
	case ERDFixtureKind::LightSwitch: return Room && Room->IsLampBroken() ? TEXT("the bulb is broken, bring a new one") : TEXT("light switch");
	case ERDFixtureKind::Thermostat: return Room && Room->IsCold() ? TEXT("heating on") : TEXT("freeze the room");
	case ERDFixtureKind::FuseBox: return Hotel && Hotel->HasPower() ? TEXT("cut the power (why would you?)") : TEXT("turn the power back on");
	case ERDFixtureKind::Bell:
		return !Hotel ? FString() : Hotel->GetPhase() == ERDPhase::Prep ? TEXT("open the hotel now") : Hotel->GetPhase() == ERDPhase::Morning ? TEXT("start the next night") : TEXT("ding");
	case ERDFixtureKind::Upgrade:
		if (!Hotel || !Hotel->IsOpen())
		{
			return FString();
		}
		return Hotel->Level(Sells) >= ARDHotel::TopLevel ? FString(TEXT("you already have the best")) : FString::Printf(TEXT("$%d for %s (level %d of %d)"), Hotel->Price(Sells), *ARDHotel::UpgradeText(Sells), Hotel->Level(Sells) + 1, ARDHotel::TopLevel);
	case ERDFixtureKind::Cooker: return bCooking ? TEXT("dinner is on its way. Stand by to catch it") : Hotel && !Hotel->HasPower() ? TEXT("the cooker needs power") : TEXT("cook a dinner");
	default: return FString();
	}
}

void ARDFixture::UseBy(ARDPlayer* Who)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	ARDHotel::Noise(this, Kind == ERDFixtureKind::Bell ? ERDNoise::Bell : ERDNoise::Click, GetActorLocation());
	switch (Kind)
	{
	case ERDFixtureKind::LightSwitch: if (Room) { Room->ToggleLamp(); } break;
	case ERDFixtureKind::Thermostat: if (Room) { Room->ToggleCold(); } break;
	case ERDFixtureKind::FuseBox: if (Hotel) { Hotel->SetPower(!Hotel->HasPower(), Who); } break;
	case ERDFixtureKind::Bell: if (Hotel) { Hotel->RingBell(Who); } break;
	case ERDFixtureKind::Upgrade: if (Hotel) { Hotel->Buy(Sells, Who); } break;
	case ERDFixtureKind::Cooker: StartCooking(); break;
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
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const FLinearColor Green(0.05f, 0.8f, 0.1f);
	const FLinearColor Red(0.9f, 0.04f, 0.03f);
	FLinearColor Colour(0.8f, 0.55f, 0.05f);
	switch (Kind)
	{
	case ERDFixtureKind::LightSwitch: Colour = Room && Room->IsLampBroken() ? Red : FLinearColor(0.9f, 0.9f, 0.85f); break;
	case ERDFixtureKind::Thermostat: Colour = Room && Room->IsCold() ? FLinearColor(0.1f, 0.4f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.02f); break;
	case ERDFixtureKind::FuseBox: Colour = Hotel && Hotel->HasPower() ? Green : Red; break;
	case ERDFixtureKind::Upgrade: Colour = !Hotel ? Red : Hotel->Level(Sells) >= ARDHotel::TopLevel ? FLinearColor(0.8f, 0.55f, 0.05f) : Hotel->GetMoney() >= Hotel->Price(Sells) ? Green : Red; break;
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
