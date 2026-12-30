#include "RDProp.h"
#include "RoomDisservice.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDRoom.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FKindInfo { int32 Shape; FVector Size; FLinearColor Colour; float Kilos; float Heft; };
	const FKindInfo Kinds[] =
	{
		{ 0, FVector(0.70, 0.28, 0.50), FLinearColor(0.45f, 0.16f, 0.05f), 15.0f, 0.3f },	// Suitcase
		{ 0, FVector(1.10, 0.70, 0.65), FLinearColor(0.10f, 0.16f, 0.30f), 60.0f, 0.9f },	// Trunk
		{ 1, FVector(0.28, 0.28, 0.45), FLinearColor(0.10f, 0.45f, 0.42f), 4.0f, 0.0f },	// Vase
		{ 0, FVector(0.60, 0.60, 0.60), FLinearColor(0.50f, 0.34f, 0.12f), 12.0f, 0.3f },	// Crate
		{ 1, FVector(0.22, 0.22, 0.80), FLinearColor(0.80f, 0.78f, 0.70f), 5.0f, 0.1f },	// Pin
		{ 1, FVector(0.34, 0.34, 0.36), FLinearColor(0.60f, 0.03f, 0.04f), 8.0f, 0.1f },	// Red paint
		{ 1, FVector(0.34, 0.34, 0.36), FLinearColor(0.04f, 0.14f, 0.60f), 8.0f, 0.1f },	// Blue paint
		{ 1, FVector(0.34, 0.34, 0.36), FLinearColor(0.05f, 0.42f, 0.08f), 8.0f, 0.1f },	// Green paint
		{ 2, FVector(0.46, 0.46, 0.50), FLinearColor(0.45f, 0.75f, 0.95f), 6.0f, 0.1f },	// The Colonel's head
		{ 2, FVector(0.22, 0.22, 0.26), FLinearColor(1.00f, 0.90f, 0.45f), 2.0f, 0.0f },	// Light bulb
		{ 0, FVector(0.75, 0.40, 0.55), FLinearColor(0.22f, 0.04f, 0.32f), 14.0f, 0.3f },	// Cursed luggage
		{ 1, FVector(0.46, 0.46, 0.07), FLinearColor(0.85f, 0.85f, 0.80f), 3.0f, 0.0f },	// Dinner
		{ 0, FVector(0.50, 0.24, 0.26), FLinearColor(0.02f, 0.02f, 0.03f), 5.0f, 0.1f },	// The cat
		{ 0, FVector(0.90, 0.90, 0.44), FLinearColor(0.38f, 0.05f, 0.09f), 45.0f, 1.0f },	// Armchair
		{ 1, FVector(0.15, 0.15, 0.46), FLinearColor(0.05f, 0.16f, 0.07f), 3.0f, 0.0f },	// Wine
		{ 0, FVector(0.55, 0.42, 0.36), FLinearColor(0.42f, 0.26f, 0.12f), 9.0f, 0.2f },	// A box of food
		{ 2, FVector(0.24, 0.20, 0.20), FLinearColor(0.95f, 0.65f, 0.02f), 1.0f, 0.0f },	// Rubber duck
		{ 0, FVector(0.42, 0.30, 0.12), FLinearColor(0.80f, 0.82f, 0.88f), 2.0f, 0.0f },	// Towel
		{ 1, FVector(0.10, 0.10, 0.52), FLinearColor(0.06f, 0.06f, 0.07f), 40.0f, 0.7f },	// Dumbbell
		{ 1, FVector(0.30, 0.30, 0.05), FLinearColor(1.60f, 1.00f, 0.10f), 1.0f, 0.0f },	// A piece of an old key
		{ 0, FVector(0.30, 0.26, 0.10), FLinearColor(0.6f, 0.2f, 0.2f), 2.0f, 0.0f },	// Raw food
		{ 1, FVector(0.44, 0.44, 0.05), FLinearColor(0.85f, 0.85f, 0.80f), 2.0f, 0.0f },	// Plate
		{ 1, FVector(0.13, 0.13, 0.26), FLinearColor(0.90f, 0.90f, 0.88f), 1.0f, 0.0f },	// Salt
		{ 1, FVector(0.13, 0.13, 0.26), FLinearColor(0.10f, 0.06f, 0.04f), 1.0f, 0.0f },	// Pepper
		{ 1, FVector(0.20, 0.20, 0.22), FLinearColor(0.80f, 0.80f, 0.78f), 1.0f, 0.0f },	// Cup
		{ 1, FVector(0.14, 0.14, 0.30), FLinearColor(0.55f, 0.65f, 0.70f), 1.0f, 0.0f },	// Cocktail glass
		{ 0, FVector(0.40, 0.40, 0.34), FLinearColor(0.70f, 0.05f, 0.08f), 3.0f, 0.0f },	// Present
		{ 0, FVector(1.95, 0.80, 0.55), FLinearColor(0.16f, 0.08f, 0.04f), 70.0f, 0.9f },	// Coffin
		{ 0, FVector(0.55, 0.38, 0.16), FLinearColor(0.85f, 0.82f, 0.75f), 1.5f, 0.0f },	// Pillow
		{ 2, FVector(0.24, 0.22, 0.24), FLinearColor(0.05f, 0.03f, 0.07f), 1.0f, 0.0f },	// Bat
		{ 2, FVector(0.36, 0.36, 0.36), FLinearColor(0.04f, 0.03f, 0.10f), 9.0f, 0.2f },	// Bowling ball
		{ 0, FVector(0.95, 0.60, 0.70), FLinearColor(0.55f, 0.38f, 0.08f), 20.0f, 0.15f },	// Luggage trolley
	};
	constexpr float KnockSpeed = 450.0f;
}

ARDProp::ARDProp()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(60.0f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Shapes = { Cube.Object, Cylinder.Object, Sphere.Object };
	Paint = Basic.Object;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetSimulatePhysics(true);
	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->BodyInstance.bUseCCD = true;

	// Two eyes and a row of teeth on the front, only shown on cursed luggage.
	for (int32 i = 0; i < 7; ++i)
	{
		UStaticMeshComponent* Bit = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Face%d"), i));
		Bit->SetupAttachment(Mesh);
		Bit->SetUsingAbsoluteScale(true);
		Bit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bit->SetCastShadow(false);
		Bit->SetStaticMesh(i < 2 ? Sphere.Object : Cube.Object);
		Bit->SetWorldScale3D(i < 2 ? FVector(0.14) : FVector(0.05, 0.05, 0.09));
		Bit->SetRelativeLocation(i < 2 ? FVector(i == 0 ? -20.0 : 20.0, 50.0, 22.0) : FVector(-28.0 + 14.0 * (i - 2), 51.0, -12.0));
		Face.Add(Bit);
	}

	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* Coat = CreateDefaultSubobject<UStaticMeshComponent>(i == 0 ? TEXT("Skin") : TEXT("Topping"));
		Coat->SetupAttachment(Mesh);
		Coat->SetUsingAbsoluteScale(true);
		Coat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		(i == 0 ? Skin : Topping) = Coat;
	}
	Grab = CreateDefaultSubobject<URDGrabbable>(TEXT("Grab"));
}

void ARDProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDProp, Kind);
	DOREPLIFETIME(ARDProp, Dish);
}

void ARDProp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Dress();
}

void ARDProp::OnRep_Kind()
{
	Dress();
}

void ARDProp::Dress()
{
	const FKindInfo& Info = Kinds[static_cast<int32>(Kind)];
	Mesh->SetStaticMesh(Shapes[Info.Shape]);
	Mesh->SetWorldScale3D(Info.Size);
	Mesh->SetMassOverrideInKg(NAME_None, Info.Kilos, true);
	UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paint, this);
	Coat->SetVectorParameterValue(TEXT("Color"), Info.Colour);
	Mesh->SetMaterial(0, Coat);
	for (int32 i = 0; i < Face.Num(); ++i)
	{
		UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(Paint, this);
		Glow->SetVectorParameterValue(TEXT("Color"), Kind == ERDPropKind::Dinner ? FLinearColor(0.30f, 0.10f, 0.03f) : i < 2 ? FLinearColor(1.0f, 0.75f, 0.05f) : FLinearColor(0.9f, 0.9f, 0.85f));
		Face[i]->SetMaterial(0, Glow);
		Face[i]->SetVisibility(Kind == ERDPropKind::Luggage || ((Kind == ERDPropKind::Dinner || Kind == ERDPropKind::Cat) && i < 2));
		if (Kind == ERDPropKind::Armchair && i >= 2 && i < 5)
		{
			// A back and two arms.
			Glow->SetVectorParameterValue(TEXT("Color"), Info.Colour * 1.25f);
			Face[i]->SetVisibility(true);
			Face[i]->SetWorldScale3D(i == 2 ? FVector(0.20, 0.90, 0.95) : FVector(0.80, 0.16, 0.62));
			Face[i]->SetRelativeLocation(i == 2 ? FVector(-46.0, 0.0, 65.0) : FVector(4.0, i == 3 ? -46.0 : 46.0, 25.0));
		}
		if (Kind == ERDPropKind::Cat && i < 2)
		{
			// Two glowing eyes at the front end.
			Face[i]->SetRelativeLocation(FVector(52.0, i == 0 ? -26.0 : 26.0, 24.0));
			Face[i]->SetWorldScale3D(FVector(0.07));
		}
		if ((Kind == ERDPropKind::Duck && i < 3) || (Kind == ERDPropKind::Dumbbell && i < 2) || (Kind == ERDPropKind::Groceries && i < 2))
		{
			Face[i]->SetVisibility(true);
			if (Kind == ERDPropKind::Duck)
			{
				// A head, a beak and a disappointed look.
				Face[i]->SetRelativeLocation(i == 0 ? FVector(22, 0, 62) : i == 1 ? FVector(62, 0, 58) : FVector(46, 0, 78));
				Face[i]->SetWorldScale3D(i == 0 ? FVector(0.14) : i == 1 ? FVector(0.08, 0.07, 0.04) : FVector(0.025, 0.11, 0.025));
				Glow->SetVectorParameterValue(TEXT("Color"), i == 0 ? Info.Colour : i == 1 ? FLinearColor(0.9f, 0.18f, 0.01f) : FLinearColor(0.0f, 0.0f, 0.0f));
			}
			else if (Kind == ERDPropKind::Dumbbell)
			{
				Face[i]->SetRelativeLocation(FVector(0, 0, i == 0 ? -50 : 50));
				Face[i]->SetWorldScale3D(FVector(0.25));
				Glow->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.12f, 0.14f));
			}
			else
			{
				// Something green and something red on top.
				Face[i]->SetRelativeLocation(FVector(i == 0 ? -20 : 18, i == 0 ? 8 : -10, 52));
				Face[i]->SetWorldScale3D(FVector(i == 0 ? 0.18 : 0.14));
				Glow->SetVectorParameterValue(TEXT("Color"), i == 0 ? FLinearColor(0.08f, 0.40f, 0.06f) : FLinearColor(0.65f, 0.05f, 0.03f));
			}
		}
		if (Kind == ERDPropKind::Dinner && i < 2)
		{
			// Two meatballs. Probably meat.
			Face[i]->SetRelativeLocation(FVector(i == 0 ? -18.0 : 16.0, i == 0 ? -8.0 : 10.0, 110.0));
		}
	}
	DressMore();
	Grab->Heft = Info.Heft;
	Grab->Radius = 50.0f * FMath::Max(Info.Size.X, Info.Size.Y);
	Grab->HalfHeight = FMath::Max(Grab->Radius, 50.0f * static_cast<float>(Info.Size.Z));
	Grab->Under = 50.0f * static_cast<float>(Info.Size.Z);
	Grab->HoldDistance = 75.0f + Grab->Radius;
	Grab->bRolls = Kind == ERDPropKind::Cart;
	if (Grab->bRolls)
	{
		// Far enough ahead to be seen over the top of the hands.
		Grab->HoldDistance += 75.0f;
	}
}

void ARDProp::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Home = GetActorTransform();
	Grab->OnTaken.BindUObject(this, &ARDProp::Taken);
	Grab->OnReleased.BindUObject(this, &ARDProp::Released);
	Mesh->OnComponentHit.AddDynamic(this, &ARDProp::OnHit);
}

void ARDProp::Taken()
{
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARDProp::Released(const FVector& Location, const FVector& Velocity)
{
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetSimulatePhysics(true);
	Mesh->SetPhysicsLinearVelocity(Velocity);
	LastVelocity = Velocity;
}

void ARDProp::OnRep_ReplicatedMovement()
{
	// While carried, position comes from the holder instead.
	if (!Grab->IsHeld())
	{
		Super::OnRep_ReplicatedMovement();
	}
}

void ARDProp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	LastVelocity = Mesh->GetPhysicsLinearVelocity();
	if (Kind == ERDPropKind::Bat)
	{
		const double Beat = 55.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 26.0 + GetUniqueID());
		Face[2]->SetRelativeRotation(FRotator(0, 0, Beat));
		Face[3]->SetRelativeRotation(FRotator(0, 0, -Beat));
		if (HasAuthority())
		{
			Flutter();
		}
	}
	const bool bCrawls = bCheap && (Kind == ERDPropKind::Dinner || Kind == ERDPropKind::Groceries);
	if ((Kind == ERDPropKind::Luggage || Kind == ERDPropKind::Cat || bCrawls) && HasAuthority())
	{
		Misbehave();
	}
	if ((Kind == ERDPropKind::Head || Kind == ERDPropKind::Cat || Kind == ERDPropKind::KeyPiece) && HasAuthority())
	{
		Mumble();
	}
}

void ARDProp::Mumble()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Hotel || Now < NextMumble)
	{
		return;
	}
	NextMumble = Now + FMath::FRandRange(2.5, 4.0);
	if (Kind == ERDPropKind::KeyPiece)
	{
		ARDHotel::Noise(this, ERDNoise::Hum, GetActorLocation());
		return;
	}
	for (const ARDGhost* Guest : Hotel->GetGuests())
	{
		if (Guest->GetState() == ERDGuestState::Waiting && Guest->GetWant() == (Kind == ERDPropKind::Cat ? ERDWant::Cat : ERDWant::Head))
		{
			ARDHotel::Noise(this, Kind == ERDPropKind::Cat ? ERDNoise::Meow : ERDNoise::Mumble, GetActorLocation());
			return;
		}
	}
}

void ARDProp::Misbehave()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Hotel || Hotel->GetPhase() != ERDPhase::Night)
	{
		return;
	}
	if (Grab->IsHeld())
	{
		if (WriggleAt <= 0.0)
		{
			WriggleAt = Now + (Kind == ERDPropKind::Cat ? FMath::FRandRange(8.0, 14.0) : FMath::FRandRange(4.0, 9.0));
		}
		else if (Now > WriggleAt)
		{
			ARDHotel::Noise(this, Kind == ERDPropKind::Cat ? ERDNoise::Meow : ERDNoise::Laugh, GetActorLocation());
			Grab->NoGrabUntil = Now + 0.5;
			Grab->Release(FVector(FMath::FRandRange(-250.0, 250.0), FMath::FRandRange(-250.0, 250.0), 420.0));
		}
		return;
	}
	WriggleAt = 0.0;
	if (Now < NextHop || LastVelocity.Size() > 60.0)
	{
		return;
	}
	NextHop = Now + FMath::FRandRange(0.8, 2.0);
	const ARDPlayer* Scary = nullptr;
	double Nearest = 420.0;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		const double Far = FVector::Dist(It->GetActorLocation(), GetActorLocation());
		if (It->GetController() && Far < Nearest)
		{
			Nearest = Far;
			Scary = *It;
		}
	}
	if (Scary)
	{
		const FVector Away = (GetActorLocation() - Scary->GetActorLocation()).GetSafeNormal2D().RotateAngleAxis(FMath::FRandRange(-50.0, 50.0), FVector::UpVector);
		Mesh->SetPhysicsLinearVelocity(Away * 260.0 + FVector(0, 0, 260));
		ARDHotel::Noise(this, ERDNoise::Grab, GetActorLocation());
	}
}

void ARDProp::OnHit(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, FVector Impulse, const FHitResult& Hit)
{
	if (!HasAuthority() || Grab->IsHeld())
	{
		return;
	}
	const ARDFixture* Hob = Cast<ARDFixture>(Other);
	if (Kind == ERDPropKind::Groceries && Hob && (Hob->Kind == ERDFixtureKind::Cooker || Hob->Kind == ERDFixtureKind::Fridge) && !bUsedUp)
	{
		bUsedUp = true;
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]
		{
			if (ARDHotel* Hotel = ARDHotel::Get(this))
			{
				Hotel->StoreFood(this, Grab->LastHolder.Get());
			}
		}));
		return;
	}
	if (Hob && Hob->Kind == ERDFixtureKind::Trash && !bUsedUp && LastVelocity.Size() > 60.0)
	{
		// Nice shot.
		bUsedUp = true;
		ARDHotel::Noise(this, ERDNoise::Thud, GetActorLocation());
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this] { UseUp(); }));
		return;
	}
	if (ARDHotel* Hotel = ARDHotel::Get(this))
	{
		if (Hob && Hob->Kind == ERDFixtureKind::Target && LastVelocity.Size() > 200.0)
		{
			Hotel->HitTarget(this, Grab->LastHolder.Get());
		}
		if (Kind == ERDPropKind::Pillow && LastVelocity.Size() > 300.0 && GetWorld()->GetTimeSeconds() > NextHop && Grab->LastHolder.IsValid())
		{
			NextHop = GetWorld()->GetTimeSeconds() + 0.5;
			for (ARDGhost* Guest : Hotel->GetGuests())
			{
				Guest->FeelPillow(Grab->LastHolder.Get(), GetActorLocation(), Cast<ARDPlayer>(Other) && Other != Grab->LastHolder.Get());
			}
		}
		if (!Dish.IsEmpty() && (Kind == ERDPropKind::Cup || Kind == ERDPropKind::Glass) && LastVelocity.Size() > 260.0)
		{
			SetDish(FRDDish());
			ARDHotel::Noise(this, ERDNoise::Splat, GetActorLocation());
		}
	}
	const bool bPaint = Kind == ERDPropKind::PaintRed || Kind == ERDPropKind::PaintBlue || Kind == ERDPropKind::PaintGreen;
	const ERDPaint Colour = Kind == ERDPropKind::PaintRed ? ERDPaint::Red : Kind == ERDPropKind::PaintBlue ? ERDPaint::Blue : ERDPaint::Green;
	ARDPlayer* Culprit = Grab->LastHolder.Get();
	const float Speed = LastVelocity.Size();
	if (Speed > 350.0f && GetWorld()->GetTimeSeconds() > NextThud)
	{
		NextThud = GetWorld()->GetTimeSeconds() + 0.25;
		ARDHotel::Noise(this, Kind == ERDPropKind::Duck ? ERDNoise::Quack : Kind == ERDPropKind::Vase || Kind == ERDPropKind::Plate || Kind == ERDPropKind::Dinner || Kind == ERDPropKind::Cup || Kind == ERDPropKind::Glass || Kind == ERDPropKind::Wine || Kind == ERDPropKind::Bulb ? ERDNoise::Glass : ERDNoise::Thud, GetActorLocation());
	}
	if (Kind == ERDPropKind::Wine && Speed > 750.0f)
	{
		// There is another one in the cellar.
		SendHomeSoon();
	}
	if (ARDRoom* Room = Cast<ARDRoom>(Other))
	{
		if (Room->IsLamp(OtherComp))
		{
			if (Kind == ERDPropKind::Bulb && Room->IsLampBroken())
			{
				ScrewIn(Room, Culprit);
			}
			else if (Speed > 250.0f)
			{
				Room->BreakLamp(Culprit);
			}
		}
		else if (bPaint && Speed > 200.0f)
		{
			Room->Paint(OtherComp, Colour, Culprit);
		}
		return;
	}
	if (Kind == ERDPropKind::Bulb && Speed > 800.0f && ARDHotel::Get(this) && ARDHotel::Get(this)->IsOpen())
	{
		// Those cost money.
		VanishSoon();
	}
	ARDPlayer* Victim = Cast<ARDPlayer>(Other);
	if (!Victim || Speed < KnockSpeed)
	{
		return;
	}
	// You cannot knock yourself over with the thing you just threw.
	if (Victim == Grab->LastHolder && GetWorld()->GetTimeSeconds() - Grab->ReleasedAt < 0.5)
	{
		return;
	}
	if (bPaint)
	{
		Victim->GetPainted(static_cast<uint8>(Colour));
		if (ARDHotel* Hotel = ARDHotel::Get(this))
		{
			Hotel->Deed(ERDDeed::PaintedColleague, Culprit);
		}
	}
	Victim->Knock(LastVelocity * FMath::Lerp(0.45f, 0.9f, Grab->Heft));
}

void ARDProp::SendHomeSoon()
{
	GetWorldTimerManager().SetTimerForNextTick(this, &ARDProp::SendHome);
}

void ARDProp::VanishSoon()
{
	// Removing it straight away would upset the physics that is telling us about the hit.
	bUsedUp = true;
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this] { Destroy(); }));
}

void ARDProp::ScrewIn(ARDRoom* Room, ARDPlayer* By)
{
	if (bUsedUp)
	{
		return;
	}
	if (Grab->IsHeld())
	{
		Grab->Release(FVector::ZeroVector);
	}
	VanishSoon();
	if (!bCheap || FMath::FRand() > 0.4f)
	{
		Room->FixLamp();
		return;
	}
	ARDHotel::Noise(this, ERDNoise::Boom, GetActorLocation());
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 420.0)
		{
			It->Knock((It->GetActorLocation() - Room->GetActorLocation()).GetSafeNormal2D() * 520.0);
		}
	}
	if (ARDHotel* Hotel = ARDHotel::Get(this))
	{
		Hotel->Say(TEXT("That BARGAIN bulb just exploded. The lamp is still broken."));
	}
}

void ARDProp::TidyAway()
{
	if (IsConsumable() && Kind != ERDPropKind::Bulb && Kind != ERDPropKind::Groceries && Kind != ERDPropKind::KeyPiece)
	{
		Destroy();
	}
	else if (Kind == ERDPropKind::Bulb || Kind == ERDPropKind::Groceries || Kind == ERDPropKind::KeyPiece)
	{
		if (Grab->IsHeld())
		{
			Grab->Release(FVector::ZeroVector);
		}
	}
	else
	{
		SendHome();
	}
}

void ARDProp::SendHome()
{
	if (Grab->IsHeld())
	{
		Grab->Release(FVector::ZeroVector);
	}
	if (IsConsumable() && Kind != ERDPropKind::Bulb && Kind != ERDPropKind::Groceries && Kind != ERDPropKind::KeyPiece)
	{
		Destroy();
		return;
	}
	SetDish(FRDDish());
	bUsedUp = false;
	FVector Where = Home.GetLocation();
	if (Kind == ERDPropKind::Head || Kind == ERDPropKind::Cat)
	{
		TArray<ATargetPoint*> Spots;
		for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
		{
			Spots.Add(*It);
		}
		if (!Spots.IsEmpty())
		{
			Where = Spots[FMath::RandRange(0, Spots.Num() - 1)]->GetActorLocation();
		}
	}
	Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	SetActorLocationAndRotation(Where, Home.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Kind == ERDPropKind::Pin)
	{
		Mesh->PutRigidBodyToSleep();
	}
	ForceNetUpdate();
}

void ARDProp::FellOutOfWorld(const UDamageType& DamageType)
{
	if (HasAuthority())
	{
		SendHome();
	}
}

// ---------------------------------------------------------------- Version 5

ARDProp* ARDProp::Make(UWorld* World, ERDPropKind What, const FVector& Where, bool bCheap)
{
	const FTransform At(FRotator(0, FMath::FRandRange(0.0f, 360.0f), 0), Where);
	ARDProp* Thing = World->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Thing)
	{
		Thing->Kind = What;
		Thing->bCheap = bCheap;
		Thing->FinishSpawning(At);
	}
	return Thing;
}

bool ARDProp::IsConsumable() const
{
	switch (Kind)
	{
	case ERDPropKind::Dinner:
	case ERDPropKind::Duck:
	case ERDPropKind::RawFood:
	case ERDPropKind::Present:
	case ERDPropKind::Bat:
	case ERDPropKind::Bulb:
	case ERDPropKind::Groceries:
	case ERDPropKind::KeyPiece: return true;
	default: return false;
	}
}

bool ARDProp::CanBeWrapped() const
{
	return Grab->Heft < 0.5f && Kind != ERDPropKind::Present && Kind != ERDPropKind::Bat && Kind != ERDPropKind::KeyPiece && Kind != ERDPropKind::Cart;
}

void ARDProp::SetDish(const FRDDish& New)
{
	Dish = New;
	Dress();
	ForceNetUpdate();
}

void ARDProp::UseUp()
{
	if (Grab->IsHeld())
	{
		Grab->Release(FVector::ZeroVector);
	}
	if (IsConsumable())
	{
		bUsedUp = true;
		Destroy();
	}
	else
	{
		SendHome();
	}
}

void ARDProp::Flutter()
{
	const double Now = GetWorld()->GetTimeSeconds();
	Mesh->SetEnableGravity(false);
	const ARDRoom* Cave = Nest.Get();
	if (Grab->IsHeld())
	{
		return;
	}
	if (Cave && !Cave->Contains(GetActorLocation()) && Grab->LastHolder.IsValid())
	{
		// Out of the room and out of our lives.
		ARDHotel::Noise(this, ERDNoise::Squeak, GetActorLocation());
		Destroy();
		return;
	}
	if (Cave && Now > NextHop)
	{
		NextHop = Now + FMath::FRandRange(0.5, 1.1);
		const FVector Goal = Cave->Inside(FVector(FMath::FRandRange(-150.0, 150.0), FMath::FRandRange(-170.0, 170.0), 0.0)) + FVector(0, 0, FMath::FRandRange(90.0, 190.0));
		Mesh->SetPhysicsLinearVelocity((Goal - GetActorLocation()).GetSafeNormal() * 230.0);
		if (FMath::FRand() < 0.3f)
		{
			ARDHotel::Noise(this, ERDNoise::Squeak, GetActorLocation());
		}
	}
}

void ARDProp::DressMore()
{
	const FVector Size = Kinds[static_cast<int32>(Kind)].Size * 100.0;
	const FVector Under(0, 0, -50);
	const TCHAR* Name = nullptr;
	FVector Fit(Size.X, Size.Y, Size.Z);
	float Yaw = 0.0f;
	switch (Kind)
	{
	case ERDPropKind::Vase: Name = TEXT("I_Flower"); Fit = FVector(0, 0, 55); break;
	case ERDPropKind::Crate: Name = TEXT("K_crate"); break;
	case ERDPropKind::Armchair: Name = TEXT("F_Armchair_02"); Fit = FVector(95, 95, 95); break;
	case ERDPropKind::Wine: Name = TEXT("I_Bottle_1"); Fit = FVector(0, 0, 46); break;
	case ERDPropKind::Groceries: Name = TEXT("K_crate_ham"); break;
	case ERDPropKind::Dinner: Name = TEXT("K_plate"); Fit = FVector(46, 46, 0); break;
	case ERDPropKind::Plate: Name = TEXT("K_plate"); Fit = FVector(44, 44, 0); break;
	case ERDPropKind::Cup: Name = TEXT("I_Cup"); Fit = FVector(0, 0, 20); break;
	case ERDPropKind::Coffin: Name = TEXT("H_coffin"); Yaw = 90.0f; Fit = FVector(80, 195, 55); break;
	case ERDPropKind::Pillow: Name = TEXT("I_Pillow_1"); Yaw = 90.0f; Fit = FVector(38, 55, 18); break;
	case ERDPropKind::RawFood: Name = Dish.Food == FRDDish::Burger ? TEXT("K_food_ingredient_burger_uncooked") : Dish.Food == FRDDish::Ham ? TEXT("K_food_ingredient_ham") : TEXT("K_food_ingredient_steak"); Fit = FVector(0, 28, 0); break;
	default: break;
	}
	const bool bArt = Name != nullptr;
	Skin->SetVisibility(bArt);
	Mesh->SetVisibility(!bArt, false);
	if (bArt)
	{
		RDArt::Fit(Skin, Name, Fit, Under, Yaw);
		for (UStaticMeshComponent* Bit : Face)
		{
			Bit->SetVisibility(false);
		}
	}
	Topping->SetVisibility(false);
	auto Colour = [this](int32 i, const FLinearColor& Which)
	{
		Cast<UMaterialInstanceDynamic>(Face[i]->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"), Which);
		Face[i]->SetVisibility(true);
	};
	switch (Kind)
	{
	case ERDPropKind::Dinner:
	{
		static const TCHAR* const Food[3][3] =
		{
			{ TEXT("K_food_ingredient_steak"), TEXT("K_food_ingredient_steak"), TEXT("K_food_ingredient_steak") },
			{ TEXT("K_food_ingredient_burger_uncooked"), TEXT("K_food_ingredient_burger_cooked"), TEXT("K_food_ingredient_burger_trash") },
			{ TEXT("K_food_ingredient_ham"), TEXT("K_food_ingredient_ham_cooked"), TEXT("K_food_ingredient_ham_trash") },
		};
		Topping->SetVisibility(true);
		Topping->EmptyOverrideMaterials();
		RDArt::Fit(Topping, Food[FMath::Clamp(Dish.Food - 1, 0, 2)][FMath::Min<int32>(Dish.IsEmpty() ? 1 : FMath::Max(Dish.A, Dish.B), 2)], FVector(0, 24, 0), FVector(0, 0, 10));
		if (Dish.Food <= FRDDish::Steak)
		{
			RDArt::Tint(Topping, Dish.A == FRDDish::Raw && Dish.Food ? FLinearColor(0.80f, 0.42f, 0.42f) : Dish.A == FRDDish::Burnt ? FLinearColor(0.03f, 0.025f, 0.02f) : FLinearColor(0.42f, 0.22f, 0.12f));
		}
		break;
	}
	case ERDPropKind::Cup:
	case ERDPropKind::Glass:
		Topping->SetVisibility(!Dish.IsEmpty());
		Topping->SetStaticMesh(Shapes[1]);
		{
			const bool bCup = Kind == ERDPropKind::Cup;
			const float Full = bCup ? Dish.A / 4.0f : (Dish.A + Dish.B + Dish.Salt) / 5.0f;
			Topping->SetWorldScale3D(bCup ? FVector(0.12, 0.12, 0.02) : FVector(0.145, 0.145, 0.28 * Full));
			Topping->SetRelativeLocation(FVector(0, 0, bCup ? -20.0 + 60.0 * Full : -50.0 + 47.0 * Full));
			const float All = FMath::Max(1, Dish.A + Dish.B + Dish.Salt);
			RDArt::Tint(Topping, bCup ? (Dish.Food == FRDDish::Coffee ? FLinearColor(0.10f, 0.04f, 0.015f) : FLinearColor(0.10f, 0.45f, 0.85f)) : FLinearColor(1.3f * Dish.A / All, 1.1f * Dish.B / All, 1.5f * Dish.Salt / All));
		}
		break;
	case ERDPropKind::Salt:
	case ERDPropKind::Pepper:
		Colour(0, FLinearColor(0.45f, 0.45f, 0.48f));
		Face[0]->SetRelativeLocation(FVector(0, 0, 50));
		Face[0]->SetWorldScale3D(FVector(0.13, 0.13, 0.09));
		break;
	case ERDPropKind::Present:
		for (int32 i = 2; i < 4; ++i)
		{
			Colour(i, FLinearColor(0.95f, 0.75f, 0.12f));
			Face[i]->SetRelativeLocation(FVector::ZeroVector);
			Face[i]->SetWorldScale3D(i == 2 ? FVector(0.41, 0.07, 0.35) : FVector(0.07, 0.41, 0.35));
		}
		Colour(0, FLinearColor(0.95f, 0.75f, 0.12f));
		Face[0]->SetRelativeLocation(FVector(0, 0, 55));
		Face[0]->SetWorldScale3D(FVector(0.13, 0.20, 0.10));
		break;
	case ERDPropKind::Bat:
		for (int32 i = 0; i < 4; ++i)
		{
			Colour(i, i < 2 ? FLinearColor(4.0f, 0.2f, 0.1f) : FLinearColor(0.05f, 0.03f, 0.07f));
			Face[i]->SetRelativeLocation(i < 2 ? FVector(42, i ? 18 : -18, 14) : FVector(0, i == 2 ? -80 : 80, 10));
			Face[i]->SetWorldScale3D(i < 2 ? FVector(0.045) : FVector(0.16, 0.26, 0.015));
		}
		break;
	case ERDPropKind::Pin:
		// Little ghosts, politely waiting to be knocked over.
		for (int32 i = 0; i < 2; ++i)
		{
			Colour(i, FLinearColor(0.0f, 0.0f, 0.0f));
			Face[i]->SetRelativeLocation(FVector(48, i ? 18 : -18, 28));
			Face[i]->SetWorldScale3D(FVector(0.045));
		}
		break;
	case ERDPropKind::Cart:
		for (int32 i = 2; i < 5; ++i)
		{
			Colour(i, FLinearColor(0.75f, 0.55f, 0.12f));
			Face[i]->SetRelativeLocation(i == 2 ? FVector(-48, 0, 110) : FVector(0, i == 3 ? -46 : 46, 60));
			Face[i]->SetWorldScale3D(i == 2 ? FVector(0.05, 0.62, 0.05) : FVector(0.05, 0.05, 0.6));
		}
		break;
	default: break;
	}
}
