#include "RDGrabbable.h"
#include "RDPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

URDGrabbable::URDGrabbable()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(true);
}

void URDGrabbable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(URDGrabbable, Hold);
}

bool URDGrabbable::CanBeTaken() const
{
	return !Hold.bHeld && GetWorld()->GetTimeSeconds() >= NoGrabUntil;
}

void URDGrabbable::Take(ARDPlayer* By)
{
	Hold.bHeld = true;
	Hold.Holder = By;
	++Hold.Serial;
	LastHolder = By;
	By->SetCarried(this);
	Apply();
	GetOwner()->ForceNetUpdate();
	By->ForceNetUpdate();
}

void URDGrabbable::Pin(const FVector& Where)
{
	Hold.bHeld = true;
	Hold.bPinned = true;
	Hold.Holder = nullptr;
	Hold.Location = Where;
	++Hold.Serial;
	Apply();
	GetOwner()->ForceNetUpdate();
}

void URDGrabbable::Release(const FVector& Velocity)
{
	if (Hold.bHeld && IsValid(Hold.Holder))
	{
		Hold.Holder->SetCarried(nullptr);
		Hold.Holder->ForceNetUpdate();
	}
	Hold.bHeld = false;
	Hold.bPinned = false;
	Hold.Location = GetOwner()->GetActorLocation();
	Hold.Velocity = Velocity;
	++Hold.Serial;
	ReleasedAt = GetWorld()->GetTimeSeconds();
	Apply();
	GetOwner()->ForceNetUpdate();
}

void URDGrabbable::OnRep_Hold()
{
	Apply();
}

void URDGrabbable::Apply()
{
	SetComponentTickEnabled(Hold.bHeld);
	if (Hold.bHeld)
	{
		OnTaken.ExecuteIfBound();
	}
	else if (Hold.Serial > 0)
	{
		OnReleased.ExecuteIfBound(Hold.Location, Hold.Velocity);
	}
}

void URDGrabbable::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Hold.bHeld)
	{
		return;
	}
	if (Hold.bPinned)
	{
		GetOwner()->SetActorLocation(Hold.Location, false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	if (!IsValid(Hold.Holder))
	{
		// The holder left the game.
		if (GetOwner()->HasAuthority())
		{
			Release(FVector::ZeroVector);
		}
		return;
	}
	const FVector Target = Hold.Holder->HoldPoint(*this);
	const FVector Now = FMath::VInterpTo(GetOwner()->GetActorLocation(), Target, DeltaTime, FMath::Lerp(30.0f, 14.0f, Heft));
	GetOwner()->SetActorLocation(Now, false, nullptr, ETeleportType::TeleportPhysics);
	if (!GetOwner()->IsA<ARDPlayer>())
	{
		const FRotator Facing(0.0f, Hold.Holder->GetBaseAimRotation().Yaw, 0.0f);
		GetOwner()->SetActorRotation(FMath::RInterpTo(GetOwner()->GetActorRotation(), Facing, DeltaTime, 12.0f), ETeleportType::TeleportPhysics);
	}
}
