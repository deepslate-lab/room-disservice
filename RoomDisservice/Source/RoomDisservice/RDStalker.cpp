#include "RDStalker.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float Pace = 210.0f;
	constexpr float Reach = 95.0f;
	const FVector Chest(0, 0, 150);
}

ARDStalker::ARDStalker()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.0f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghostly(TEXT("/Game/Materials/M_Ghost"));
	Solid = Basic.Object;
	Glow = Ghostly.Object;

	auto Add = [this](const TCHAR* Name, UStaticMesh* Shape, const FVector& At, const FVector& Size, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(RootComponent);
		Piece->SetStaticMesh(Shape);
		Piece->SetRelativeLocationAndRotation(At, Turn);
		Piece->SetRelativeScale3D(Size);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		Piece->SetVisibility(false);
		return Piece;
	};
	// Very tall and thin, with arms that are much too long.
	Parts.Add(Add(TEXT("Coat"), Cone.Object, FVector(0, 0, 110), FVector(0.6, 0.6, 2.3)));
	Parts.Add(Add(TEXT("Head"), Sphere.Object, FVector(0, 0, 238), FVector(0.30, 0.28, 0.42)));
	Parts.Add(Add(TEXT("Hat"), Cylinder.Object, FVector(0, 0, 262), FVector(0.36, 0.36, 0.18)));
	Parts.Add(Add(TEXT("LeftArm"), Cylinder.Object, FVector(22, -34, 135), FVector(0.06, 0.06, 1.5), FRotator(18, 0, -8)));
	Parts.Add(Add(TEXT("RightArm"), Cylinder.Object, FVector(22, 34, 135), FVector(0.06, 0.06, 1.5), FRotator(18, 0, 8)));
	Eyes.Add(Add(TEXT("LeftEye"), Sphere.Object, FVector(14, -6, 242), FVector(0.075, 0.075, 0.075)));
	Eyes.Add(Add(TEXT("RightEye"), Sphere.Object, FVector(14, 6, 242), FVector(0.075, 0.075, 0.075)));
}

void ARDStalker::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDStalker, bHunting);
	DOREPLIFETIME(ARDStalker, bTwin);
	DOREPLIFETIME(ARDStalker, bGlimpse);
}

void ARDStalker::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Piece : Parts)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Solid, this);
		Coat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.012f, 0.010f, 0.014f));
		Piece->SetMaterial(0, Coat);
	}
	for (UStaticMeshComponent* Eye : Eyes)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Glow, this);
		Coat->SetVectorParameterValue(TEXT("Color"), FLinearColor(6.0f, 5.5f, 4.0f));
		Eye->SetMaterial(0, Coat);
	}
}

bool ARDStalker::IsWatched(ARDPlayer** By) const
{
	const FVector Middle = GetActorLocation() + (bTwin ? Chest * 0.45 : Chest);
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		const FVector Eye = It->GetPawnViewLocation();
		const FVector Way = Middle - Eye;
		// Somebody being carried or knocked over is too busy to stare.
		if (!It->GetController() || It->IsStunned() || It->IsDead() || It->IsHiding() || Way.Size() > 2500.0)
		{
			continue;
		}
		if (FVector::DotProduct(It->GetControlRotation().Vector(), Way.GetSafeNormal()) < 0.68)
		{
			continue;
		}
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Middle, FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			if (By)
			{
				*By = *It;
			}
			return true;
		}
	}
	return false;
}

void ARDStalker::HideFarAway()
{
	FVector Best = GetActorLocation();
	double Farthest = -1.0;
	for (TActorIterator<ATargetPoint> Spot(GetWorld()); Spot; ++Spot)
	{
		double Nearest = 1.0e9;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController())
			{
				Nearest = FMath::Min(Nearest, FVector::Dist(It->GetActorLocation(), Spot->GetActorLocation()));
			}
		}
		if (Nearest > Farthest)
		{
			Farthest = Nearest;
			Best = Spot->GetActorLocation();
		}
	}
	SetActorLocation(FVector(Best.X, Best.Y, Best.Z < -100.0 ? -350.0 : Best.Z > 250.0 ? 340.0 : 0.0));
}

void ARDStalker::Catch(ARDPlayer* Who)
{
	++Catches;
	ARDHotel::Noise(this, ERDNoise::Angry, Who->GetActorLocation());
	ARDHotel::Noise(this, ERDNoise::Scream, Who->GetActorLocation());
	const FVector Away = (Who->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	Who->Knock(Away * 900.0 + FVector(0, 0, 250));
	if (ARDHotel* Hotel = ARDHotel::Get(this))
	{
		// Somebody on their own only gets a fright, and a possessed person already has a ghost in them.
		if (Hotel->StaffCount() > 1 && !Hotel->IsSecretOpen())
		{
			Who->Die();
		}
		Hotel->Say(Who->IsDead() ? FString::Printf(TEXT("%s got %s. Carry them to the medical bay."), bTwin ? TEXT("The Night Porter") : TEXT("The Previous Manager"), *Who->StaffName()) : Hotel->IsSecretOpen() ? FString::Printf(TEXT("The Previous Manager works for you now. He still gave %s a fright"), *Who->StaffName()) : FString::Printf(TEXT("The Previous Manager found %s"), *Who->StaffName()));
	}
	HideFarAway();
	WakeAt = GetWorld()->GetTimeSeconds() + 7.0;
}

void ARDStalker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bShow = bHunting || bGlimpse;
	for (UStaticMeshComponent* Piece : Parts) { Piece->SetVisibility(bShow); }
	for (UStaticMeshComponent* Eye : Eyes) { Eye->SetVisibility(bShow); }
	if (bTwin && GetActorScale3D().Z > 0.9)
	{
		SetActorScale3D(FVector(0.62, 0.62, 0.45));
		for (UStaticMeshComponent* Eye : Eyes)
		{
			Cast<UMaterialInstanceDynamic>(Eye->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"), FLinearColor(9.0f, 0.3f, 0.1f));
		}
	}
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (!HasAuthority() || !Hotel)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (bGlimpse && Now > GlimpseEnds)
	{
		bGlimpse = false;
		ForceNetUpdate();
	}
	const bool bDark = Hotel->GetPhase() == ERDPhase::Night && !Hotel->HasPower() && (!bTwin || Hotel->GetNight() >= 4);
	if (bDark != bHunting)
	{
		bHunting = bDark;
		ForceNetUpdate();
		if (bHunting)
		{
			HideFarAway();
			WakeAt = Now + (bTwin ? 14.0 : 6.0);
			WarnAt = WakeAt;
		}
	}
	if (!bHunting || Now < WakeAt)
	{
		return;
	}
	if (WarnAt > 0.0)
	{
		WarnAt = 0.0;
		ARDHotel::Noise(this, ERDNoise::Moan, GetActorLocation());
		Hotel->Say(bTwin ? TEXT("There is another one. Small, with red eyes. Do NOT look at that one.") : TEXT("Something is walking in the dark. If you see it, do not look away. Or hide in a wardrobe."));
	}
	ARDPlayer* Prey = nullptr;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (It->GetController() && !It->IsDead() && !It->IsHiding() && !It->IsStunned() && !It->IsTumbling() && !It->Grab->IsHeld()
			&& (!Prey || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FVector::DistSquared(Prey->GetActorLocation(), GetActorLocation())))
		{
			Prey = *It;
		}
	}
	ARDPlayer* Rude = nullptr;
	const bool bSeen = IsWatched(&Rude);
	if (bTwin)
	{
		// The other way round: it drifts about until somebody stares at it.
		Prey = bSeen && Rude ? Rude : Prey;
	}
	if (!Prey || (bSeen && !bTwin))
	{
		Anger = 0.0f;
		return;
	}
	const FVector Feet = Prey->GetActorLocation() - FVector(0, 0, 90);
	const double Far = FVector::Dist(GetActorLocation(), Feet);
	Anger = FMath::Min(1.0f, Anger + DeltaSeconds / 25.0f);
	// A person walks at about 520, so running always helps. For a while.
	const float Speed = bTwin ? (bSeen ? 400.0f : 60.0f) : Pace * (1.0f + 0.55f * Anger);
	SetActorLocationAndRotation(FMath::VInterpConstantTo(GetActorLocation(), Feet, DeltaSeconds, Speed), FRotator(0, (Feet - GetActorLocation()).Rotation().Yaw, 0));
	if (Now > NextStep && Speed > 100.0f)
	{
		NextStep = Now + 130.0 / Speed;
		ARDHotel::Noise(this, ERDNoise::Step, GetActorLocation());
	}
	if (Now > NextBreath && Far < 700.0)
	{
		NextBreath = Now + 3.2;
		ARDHotel::Noise(this, ERDNoise::Breath, GetActorLocation() + Chest);
	}
	if (Far < Reach)
	{
		Anger = 0.0f;
		Catch(Prey);
	}
}

bool ARDStalker::Glimpse(ARDPlayer* Who)
{
	if (bHunting || !Who)
	{
		return false;
	}
	const FVector Eye = Who->GetPawnViewLocation();
	const FVector Ahead = Who->GetControlRotation().Vector().GetSafeNormal2D();
	FHitResult Hit;
	const bool bWall = GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + Ahead * 1100.0, FCollisionObjectQueryParams(ECC_WorldStatic));
	const double Room = bWall ? Hit.Distance : 1100.0;
	if (Room < 450.0)
	{
		return false;
	}
	const FVector Feet = Who->GetActorLocation() - FVector(0, 0, 90) + Ahead * (Room - 110.0);
	SetActorLocationAndRotation(Feet, (-Ahead).Rotation());
	bGlimpse = true;
	GlimpseEnds = GetWorld()->GetTimeSeconds() + 0.9;
	ARDHotel::Noise(this, ERDNoise::Breath, Who->GetActorLocation() - Ahead * 120.0);
	ForceNetUpdate();
	return true;
}
