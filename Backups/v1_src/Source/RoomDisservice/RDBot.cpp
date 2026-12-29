#include "RDBot.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RoomDisservice.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

URDBot::URDBot()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URDBot::PickTarget()
{
	const APlayerController* Boss = Cast<APlayerController>(GetOwner());
	const AActor* Me = Boss->GetPawn();
	TArray<AActor*> Ideas;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const bool bFun = It->IsA<ARDProp>() || It->IsA<ARDFixture>() || It->IsA<ARDPlayer>() || (It->IsA<ARDGhost>() && !It->IsHidden());
		if (bFun && *It != Me && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 1200.0f)
		{
			Ideas.Add(*It);
		}
	}
	Target = Ideas.IsEmpty() ? nullptr : Ideas[FMath::RandRange(0, Ideas.Num() - 1)];
	Sideways = FMath::FRandRange(-0.8f, 0.8f);
}

void URDBot::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Boss = Cast<APlayerController>(GetOwner());
	ARDPlayer* Me = Boss ? Cast<ARDPlayer>(Boss->GetPawn()) : nullptr;
	if (!Me)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now > NextReport)
	{
		NextReport = Now + 20.0;
		const ARDHotel* Hotel = ARDHotel::Get(this);
		int32 Staff = 0;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			++Staff;
		}
		UE_LOG(LogRoom, Display, TEXT("BOT %s at %s: %d presses, %d grabs, %d throws, sees %d staff, night %d phase %d money %d possessed %d"), *Me->StaffName(), *Me->GetActorLocation().ToCompactString(), Presses, Grabs, Throws, Staff,
			Hotel ? Hotel->GetNight() : 0, Hotel ? static_cast<int32>(Hotel->GetPhase()) : 0, Hotel ? Hotel->GetMoney() : 0, Me->IsPossessed());
	}
	if (Now > NextIdea || !Target.IsValid())
	{
		NextIdea = Now + FMath::FRandRange(1.5, 5.0);
		PickTarget();
	}
	if (!Target.IsValid())
	{
		return;
	}
	const FVector To = Target->GetActorLocation() - Me->GetPawnViewLocation();
	Boss->SetControlRotation(To.Rotation());
	const FVector Flat = To.GetSafeNormal2D();
	Me->AddMovementInput(Flat + FVector(-Flat.Y, Flat.X, 0.0) * Sideways, To.Size2D() > 110.0 ? 1.0f : 0.0f);

	if (Now < NextPress)
	{
		return;
	}
	NextPress = Now + FMath::FRandRange(0.25, 0.9);
	++Presses;
	if (Me->Grab->IsHeld() || Me->GetVelocity().Size2D() < 20.0)
	{
		Me->PressJump();
	}
	if (bCharging)
	{
		Me->FinishThrow();
		bCharging = false;
		++Throws;
	}
	else if (Me->GetCarried())
	{
		if (FMath::FRand() < 0.4f)
		{
			Me->StartThrow();
			bCharging = true;
		}
	}
	else if (To.Size() < 260.0)
	{
		if (Target->IsA<ARDFixture>() || Target->IsA<ARDGhost>())
		{
			Me->PressUse();
			Me->PressScream();
		}
		else
		{
			Me->PressGrab();
			++Grabs;
		}
	}
	else if (FMath::FRand() < 0.1f)
	{
		Me->PressScream();
		Me->PressSmoke();
	}
}
