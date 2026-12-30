#include "RDTruck.h"
#include "RDArt.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ARDTruck::ARDTruck()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetCollisionProfileName(TEXT("BlockAll"));
}

void ARDTruck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Body->GetStaticMesh())
	{
		Body->SetStaticMesh(RDArt::Mesh(TEXT("V_delivery")));
	}
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const float Age = Hotel ? Hotel->TruckAge() : -1.0f;
	const bool bHere = Age >= 0.0f && Age < DriveIn + Stay + DriveIn;
	SetActorHiddenInGame(!bHere);
	SetActorEnableCollision(bHere);
	if (!bHere)
	{
		return;
	}
	// In from the dark, a hard stop by the porch, and away again much too fast.
	const float In = FMath::Clamp(Age / DriveIn, 0.0f, 1.0f);
	const float Out = FMath::Clamp((Age - DriveIn - Stay) / DriveIn, 0.0f, 1.0f);
	const FVector Stop = ARDHotel::Porch() + FVector(230, 330, -60);
	const double Y = Stop.Y - 2900.0 * FMath::Square(1.0f - In) + 2900.0 * FMath::Square(Out);
	const double Shudder = In >= 1.0f && Out <= 0.0f ? 0.6 * FMath::Sin(Age * 55.0f) : 0.0;
	SetActorLocationAndRotation(FVector(Stop.X, Y, Stop.Z + Shudder), FRotator(In < 1.0f && In > 0.8f ? 2.0f : 0.0f, 90.0f, 0.0f));
	const bool bMoving = (In < 0.97f) || Out > 0.02f;
	if (HasAuthority() && bMoving && GetWorld()->GetTimeSeconds() > NextBump)
	{
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			const FVector Local = GetActorTransform().InverseTransformPosition(It->GetActorLocation());
			if (FMath::Abs(Local.X) < 330.0 && FMath::Abs(Local.Y) < 165.0 && Local.Z < 250.0)
			{
				NextBump = GetWorld()->GetTimeSeconds() + 0.8;
				It->Knock(FVector(Local.Y > 0 ? -500 : 500, 650, 350));
				ARDHotel::Noise(this, ERDNoise::Honk, GetActorLocation());
			}
		}
	}
}
