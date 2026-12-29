#include "RDProp.h"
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

	Grab = CreateDefaultSubobject<URDGrabbable>(TEXT("Grab"));
}

void ARDProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDProp, Kind);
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
		if (Kind == ERDPropKind::Dinner && i < 2)
		{
			// Two meatballs. Probably meat.
			Face[i]->SetRelativeLocation(FVector(i == 0 ? -18.0 : 16.0, i == 0 ? -8.0 : 10.0, 110.0));
		}
	}
	Grab->Heft = Info.Heft;
	Grab->Radius = 50.0f * FMath::Max(Info.Size.X, Info.Size.Y);
	Grab->HalfHeight = FMath::Max(Grab->Radius, 50.0f * static_cast<float>(Info.Size.Z));
	Grab->HoldDistance = 75.0f + Grab->Radius;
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
	if ((Kind == ERDPropKind::Luggage || Kind == ERDPropKind::Cat) && HasAuthority())
	{
		Misbehave();
	}
	if ((Kind == ERDPropKind::Head || Kind == ERDPropKind::Cat) && HasAuthority())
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
	const bool bPaint = Kind == ERDPropKind::PaintRed || Kind == ERDPropKind::PaintBlue || Kind == ERDPropKind::PaintGreen;
	const ERDPaint Colour = Kind == ERDPropKind::PaintRed ? ERDPaint::Red : Kind == ERDPropKind::PaintBlue ? ERDPaint::Blue : ERDPaint::Green;
	ARDPlayer* Culprit = Grab->LastHolder.Get();
	const float Speed = LastVelocity.Size();
	if (Speed > 350.0f && GetWorld()->GetTimeSeconds() > NextThud)
	{
		NextThud = GetWorld()->GetTimeSeconds() + 0.25;
		ARDHotel::Noise(this, Kind == ERDPropKind::Vase || Kind == ERDPropKind::Wine ? ERDNoise::Glass : ERDNoise::Thud, GetActorLocation());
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
				Room->FixLamp();
				// Moving it straight away would upset the physics that is telling us about the hit.
				SendHomeSoon();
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

void ARDProp::SendHome()
{
	if (Grab->IsHeld())
	{
		Grab->Release(FVector::ZeroVector);
	}
	if (Kind == ERDPropKind::Dinner)
	{
		Destroy();
		return;
	}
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
	ForceNetUpdate();
}

void ARDProp::FellOutOfWorld(const UDamageType& DamageType)
{
	if (HasAuthority())
	{
		SendHome();
	}
}
