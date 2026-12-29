#include "RDPlayer.h"
#include "RDControls.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float WalkSpeed = 520.0f;
	constexpr float Reach = 260.0f;
	constexpr float FullChargeTime = 0.8f;
	constexpr float StunTime = 0.8f;
	constexpr float EyeHeight = 62.0f;

	const FLinearColor StaffColours[] =
	{
		FLinearColor(0.65f, 0.04f, 0.05f), FLinearColor(0.04f, 0.20f, 0.65f), FLinearColor(0.75f, 0.45f, 0.02f), FLinearColor(0.05f, 0.40f, 0.10f),
		FLinearColor(0.35f, 0.06f, 0.50f), FLinearColor(0.80f, 0.18f, 0.35f), FLinearColor(0.03f, 0.45f, 0.50f), FLinearColor(0.12f, 0.12f, 0.14f),
	};
	const TCHAR* const StaffNames[] = { TEXT("Red"), TEXT("Blue"), TEXT("Yellow"), TEXT("Green"), TEXT("Purple"), TEXT("Pink"), TEXT("Teal"), TEXT("Black") };
	const ERDDeed SecretJobs[] = { ERDDeed::BrokeLight, ERDDeed::CutPower, ERDDeed::ThrewColleague, ERDDeed::PaintedColleague, ERDDeed::PaintedRoom, ERDDeed::LoosenedPipe, ERDDeed::LoosenedPipe, ERDDeed::LoosenedBoiler, ERDDeed::FlippedSwitch };
	constexpr float PossessionTime = 110.0f;
	constexpr float DeathTime = 30.0f;
	constexpr int32 LeftPupilIndex = 5;
	constexpr int32 RightPupilIndex = 6;
}

ARDPlayer::ARDPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = true;
	// Nobody steers the practice dummy.
	AutoPossessAI = EAutoPossessAI::Disabled;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghostly(TEXT("/Game/Materials/M_Ghost"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	GhostPaint = Ghostly.Object;
	Paint = Basic.Object;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	UCharacterMovementComponent* Legs = GetCharacterMovement();
	Legs->MaxWalkSpeed = WalkSpeed;
	Legs->JumpZVelocity = 480.0f;
	Legs->AirControl = 0.35f;
	Legs->GravityScale = 1.3f;
	// Lets the practice dummy, which nobody controls, still fall and land.
	Legs->bRunPhysicsWithNoController = true;

	BaseEyeHeight = EyeHeight;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, EyeHeight));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(95.0f);

	// The empty skeletal mesh is what Unreal smooths for other players, so the body hangs from it.
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(GetMesh());
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 88.0f));

	const FLinearColor Skin(0.75f, 0.45f, 0.28f);
	const FLinearColor White(0.85f, 0.85f, 0.85f);
	const FLinearColor Black(0.01f, 0.01f, 0.01f);
	const FLinearColor Gold(0.70f, 0.45f, 0.05f);
	auto Uniform = [this](UStaticMeshComponent*) { UniformParts.Add(Parts.Num() - 1); };
	Uniform(Part(TEXT("Torso"), Cylinder.Object, Body, FVector(0, 0, -12), FVector(0.62, 0.62, 0.85), White));
	Uniform(Part(TEXT("Bottom"), Sphere.Object, Body, FVector(0, 0, -54), FVector(0.62, 0.62, 0.62), White));
	Part(TEXT("Head"), Sphere.Object, Body, FVector(0, 0, 36), FVector(0.64, 0.64, 0.64), Skin);
	Part(TEXT("LeftEye"), Sphere.Object, Body, FVector(26, -11, 46), FVector(0.17, 0.17, 0.21), White);
	Part(TEXT("RightEye"), Sphere.Object, Body, FVector(26, 11, 46), FVector(0.17, 0.17, 0.21), White);
	Part(TEXT("LeftPupil"), Sphere.Object, Body, FVector(33, -10, 45), FVector(0.07, 0.07, 0.09), Black);
	Part(TEXT("RightPupil"), Sphere.Object, Body, FVector(33, 10, 47), FVector(0.07, 0.07, 0.09), Black);
	Part(TEXT("Button1"), Sphere.Object, Body, FVector(31, 0, 8), FVector(0.07, 0.07, 0.07), Gold);
	Part(TEXT("Button2"), Sphere.Object, Body, FVector(31, 0, -12), FVector(0.07, 0.07, 0.07), Gold);
	Uniform(Part(TEXT("Hat"), Cylinder.Object, Body, FVector(0, 0, 72), FVector(0.40, 0.40, 0.20), White));
	Part(TEXT("HatBand"), Cylinder.Object, Body, FVector(0, 0, 64), FVector(0.42, 0.42, 0.05), Gold);
	LeftHand = Part(TEXT("LeftHand"), Sphere.Object, Body, FVector(5, -42, -15), FVector(0.20, 0.20, 0.20), White);
	RightHand = Part(TEXT("RightHand"), Sphere.Object, Body, FVector(5, 42, -15), FVector(0.20, 0.20, 0.20), White);
	Mouth = Part(TEXT("Mouth"), Sphere.Object, Body, FVector(30, 0, 28), FVector(0.05, 0.14, 0.04), Black);
	Cigarette = Part(TEXT("Cigarette"), Cylinder.Object, Body, FVector(38, 5, 28), FVector(0.025, 0.025, 0.14), White);
	Cigarette->SetRelativeRotation(FRotator(80, 0, 0));
	Cigarette->SetVisibility(false);
	SmokePaint = Ghostly.Object;
	for (int32 i = 0; i < 5; ++i)
	{
		UStaticMeshComponent* Puff = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Puff%d"), i));
		Puff->SetupAttachment(GetCapsuleComponent());
		Puff->SetStaticMesh(Sphere.Object);
		Puff->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Puff->SetCastShadow(false);
		Puff->SetVisibility(false);
		Puffs.Add(Puff);
	}
	for (UStaticMeshComponent* Piece : Parts)
	{
		Piece->SetOwnerNoSee(true);
	}
	MyLeftHand = Part(TEXT("MyLeftHand"), Sphere.Object, Camera, FVector(45, -28, -28), FVector(0.13, 0.13, 0.13), White);
	MyRightHand = Part(TEXT("MyRightHand"), Sphere.Object, Camera, FVector(45, 28, -28), FVector(0.13, 0.13, 0.13), White);
	MyLeftHand->SetOnlyOwnerSee(true);
	MyRightHand->SetOnlyOwnerSee(true);
	MyLeftHand->SetCastShadow(false);
	MyRightHand->SetCastShadow(false);

	Torch = CreateDefaultSubobject<USpotLightComponent>(TEXT("Torch"));
	Torch->SetupAttachment(Camera);
	Torch->SetRelativeLocation(FVector(20, 0, -10));
	Torch->SetIntensityUnits(ELightUnits::Unitless);
	Torch->SetIntensity(9000.0f);
	Torch->SetAttenuationRadius(1400.0f);
	Torch->SetInnerConeAngle(12.0f);
	Torch->SetOuterConeAngle(30.0f);
	Torch->SetLightColor(FLinearColor(1.0f, 0.93f, 0.75f));
	Torch->SetCastShadows(false);
	Torch->SetVisibility(false);

	Grab = CreateDefaultSubobject<URDGrabbable>(TEXT("Grab"));
	Grab->Heft = 0.6f;
	Grab->Radius = 34.0f;
	Grab->HalfHeight = 88.0f;
	Grab->HoldDistance = 135.0f;
}

UStaticMeshComponent* ARDPlayer::Part(const TCHAR* Name, UStaticMesh* Shape, USceneComponent* Parent, const FVector& At, const FVector& Size, const FLinearColor& Colour)
{
	UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Piece->SetupAttachment(Parent);
	Piece->SetStaticMesh(Shape);
	Piece->SetRelativeLocation(At);
	Piece->SetRelativeScale3D(Size);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetMaterial(0, Paint);
	Parts.Add(Piece);
	PartColours.Add(Colour);
	return Piece;
}

void ARDPlayer::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Home = GetActorLocation();
	Grab->OnTaken.BindUObject(this, &ARDPlayer::Taken);
	Grab->OnReleased.BindUObject(this, &ARDPlayer::Released);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paint, this);
		Coat->SetVectorParameterValue(TEXT("Color"), PartColours[i]);
		Parts[i]->SetMaterial(0, Coat);
	}
	OnRep_StaffNumber();
}

void ARDPlayer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDPlayer, Carried);
	DOREPLIFETIME(ARDPlayer, StaffNumber);
	DOREPLIFETIME(ARDPlayer, PaintedAs);
	DOREPLIFETIME(ARDPlayer, bSoaked);
	DOREPLIFETIME(ARDPlayer, bDead);
	DOREPLIFETIME(ARDPlayer, DeadUntil);
	DOREPLIFETIME_CONDITION(ARDPlayer, bPossessed, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ARDPlayer, SecretJob, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ARDPlayer, PossessedUntil, COND_OwnerOnly);
}

void ARDPlayer::SetStaffNumber(uint8 Number)
{
	StaffNumber = Number;
	OnRep_StaffNumber();
}

void ARDPlayer::OnRep_StaffNumber()
{
	if (bDead != bWearingGhost && GhostPaint)
	{
		bWearingGhost = bDead;
		for (int32 i = 0; i < Parts.Num(); ++i)
		{
			UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(bDead ? GhostPaint : Paint, this);
			Coat->SetVectorParameterValue(TEXT("Color"), bDead ? FMath::Lerp(PartColours[i], FLinearColor(0.45f, 0.75f, 0.95f), 0.6f) : PartColours[i]);
			Parts[i]->SetMaterial(0, Coat);
		}
	}
	FLinearColor Uniform = PaintedAs ? ARDRoom::PaintColour(static_cast<ERDPaint>(PaintedAs)) : StaffColours[StaffNumber % UE_ARRAY_COUNT(StaffColours)];
	if (bSoaked)
	{
		// Washed out.
		Uniform = FMath::Lerp(Uniform, FLinearColor(0.7f, 0.8f, 0.9f), 0.65f);
	}
	if (bDead)
	{
		Uniform = FMath::Lerp(Uniform, FLinearColor(0.45f, 0.75f, 0.95f), 0.5f);
	}
	for (int32 Index : UniformParts)
	{
		if (UMaterialInstanceDynamic* Coat = Cast<UMaterialInstanceDynamic>(Parts[Index]->GetMaterial(0)))
		{
			Coat->SetVectorParameterValue(TEXT("Color"), Uniform);
		}
	}
}

// ---------------------------------------------------------------- Input

void ARDPlayer::CreateInput()
{
	auto NewAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = NewAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	MouseAction = NewAction(TEXT("IA_Mouse"), EInputActionValueType::Axis2D);
	StickAction = NewAction(TEXT("IA_Stick"), EInputActionValueType::Axis2D);
	JumpAction = NewAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	GrabAction = NewAction(TEXT("IA_Grab"), EInputActionValueType::Boolean);
	ThrowAction = NewAction(TEXT("IA_Throw"), EInputActionValueType::Boolean);
	UseAction = NewAction(TEXT("IA_Use"), EInputActionValueType::Boolean);
	ScreamAction = NewAction(TEXT("IA_Scream"), EInputActionValueType::Boolean);
	SmokeAction = NewAction(TEXT("IA_Smoke"), EInputActionValueType::Boolean);

	InputContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Room"));
	auto MapMove = [this](FKey Key, bool bForward, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = InputContext->MapKey(MoveAction, Key);
		if (bForward)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputContext));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputContext));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	InputContext->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(InputContext));
	InputContext->MapKey(StickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(InputContext));
	InputContext->MapKey(MouseAction, EKeys::Mouse2D);
	InputContext->MapKey(JumpAction, EKeys::SpaceBar);
	InputContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	InputContext->MapKey(GrabAction, EKeys::LeftMouseButton);
	InputContext->MapKey(GrabAction, EKeys::Gamepad_LeftTrigger);
	InputContext->MapKey(ThrowAction, EKeys::RightMouseButton);
	InputContext->MapKey(ThrowAction, EKeys::Gamepad_RightTrigger);
	InputContext->MapKey(UseAction, EKeys::E);
	InputContext->MapKey(UseAction, EKeys::Gamepad_FaceButton_Left);
	InputContext->MapKey(ScreamAction, EKeys::Q);
	InputContext->MapKey(ScreamAction, EKeys::Gamepad_FaceButton_Top);
	InputContext->MapKey(SmokeAction, EKeys::F);
	InputContext->MapKey(SmokeAction, EKeys::Gamepad_DPad_Down);
}

void ARDPlayer::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (!InputContext)
			{
				CreateInput();
			}
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(InputContext, 0);
		}
	}
}

void ARDPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	if (!InputContext)
	{
		CreateInput();
	}
	UEnhancedInputComponent* Enhanced = CastChecked<UEnhancedInputComponent>(Input);
	Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARDPlayer::Move);
	Enhanced->BindAction(MouseAction, ETriggerEvent::Triggered, this, &ARDPlayer::LookMouse);
	Enhanced->BindAction(StickAction, ETriggerEvent::Triggered, this, &ARDPlayer::LookStick);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this, &ARDPlayer::PressJump);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &ARDPlayer::ReleaseJump);
	Enhanced->BindAction(GrabAction, ETriggerEvent::Started, this, &ARDPlayer::PressGrab);
	Enhanced->BindAction(ThrowAction, ETriggerEvent::Started, this, &ARDPlayer::StartThrow);
	Enhanced->BindAction(ThrowAction, ETriggerEvent::Completed, this, &ARDPlayer::FinishThrow);
	Enhanced->BindAction(UseAction, ETriggerEvent::Started, this, &ARDPlayer::PressUse);
	Enhanced->BindAction(ScreamAction, ETriggerEvent::Started, this, &ARDPlayer::PressScream);
	Enhanced->BindAction(SmokeAction, ETriggerEvent::Started, this, &ARDPlayer::PressSmoke);
}

void ARDPlayer::Move(const FInputActionValue& Value)
{
	if (IsStunned() || bTumbling)
	{
		return;
	}
	const FVector2D Stick = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0.0f, GetControlRotation().Yaw, 0.0f));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Stick.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Stick.X);
}

void ARDPlayer::LookMouse(const FInputActionValue& Value)
{
	const FVector2D Delta = Value.Get<FVector2D>();
	const URDControls& Mine = URDControls::Me();
	AddControllerYawInput(Delta.X * 0.6f * Mine.MouseSpeed);
	AddControllerPitchInput((Mine.bInvertLook ? 0.6f : -0.6f) * Delta.Y * Mine.MouseSpeed);
}

void ARDPlayer::LookStick(const FInputActionValue& Value)
{
	const FVector2D Stick = Value.Get<FVector2D>();
	const URDControls& Mine = URDControls::Me();
	const float Step = GetWorld()->GetDeltaSeconds() / 2.5f * Mine.StickSpeed;
	AddControllerYawInput(Stick.X * 190.0f * Step);
	AddControllerPitchInput((Mine.bInvertLook ? 130.0f : -130.0f) * Stick.Y * Step);
}

void ARDPlayer::PressJump()
{
	if (Grab->IsHeld())
	{
		ServerStruggle();
	}
	else if (!IsStunned() && !bTumbling)
	{
		Jump();
	}
}

void ARDPlayer::ReleaseJump()
{
	StopJumping();
}

// ---------------------------------------------------------------- Using and screaming

AActor* ARDPlayer::FindUsable() const
{
	if (bDead)
	{
		return nullptr;
	}
	const FVector From = GetPawnViewLocation();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(RoomUse), false, this);
	FHitResult Hit;
	if (!GetWorld()->SweepSingleByChannel(Hit, From, From + GetControlRotation().Vector() * Reach, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(8.0f), Query))
	{
		return nullptr;
	}
	if (const ARDFixture* Fixture = Cast<ARDFixture>(Hit.GetActor()))
	{
		return Fixture->Hint(this).IsEmpty() ? nullptr : Hit.GetActor();
	}
	const ARDGhost* Guest = Cast<ARDGhost>(Hit.GetActor());
	return Guest && Guest->GetState() == ERDGuestState::AtDesk ? Hit.GetActor() : nullptr;
}

void ARDPlayer::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (!HasAuthority() || !Hotel)
	{
		return;
	}
	for (ARDGhost* Guest : Hotel->GetGuests())
	{
		if (Guest)
		{
			Guest->SeeJump(this);
		}
	}
}

void ARDPlayer::PressUse()
{
	if (!Grab->IsHeld() && !IsStunned() && !bTumbling)
	{
		ServerUse(FindUsable());
	}
}

void ARDPlayer::ServerUse_Implementation(AActor* Target)
{
	if (Grab->IsHeld() || bDead)
	{
		return;
	}
	const ARDHotel* Hotel = ARDHotel::Get(this);
	ARDRoom* Room = Hotel ? Hotel->RoomAt(GetActorLocation()) : nullptr;
	ARDProp* InHand = Carried ? Cast<ARDProp>(Carried->GetOwner()) : nullptr;
	if (InHand && InHand->Kind == ERDPropKind::Bulb && Room && Room->IsLampBroken())
	{
		Room->FixLamp();
		InHand->SendHome();
		return;
	}
	if (!IsValid(Target) || FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > Reach + 250.0f)
	{
		return;
	}
	if (ARDFixture* Fixture = Cast<ARDFixture>(Target))
	{
		Fixture->UseBy(this);
	}
	else if (ARDGhost* Guest = Cast<ARDGhost>(Target))
	{
		Guest->CheckIn();
	}
}

void ARDPlayer::PressScream()
{
	Shout(false);
}

void ARDPlayer::Shout(bool bVeryLoud)
{
	if (GetWorld()->GetTimeSeconds() >= NextScream)
	{
		NextScream = GetWorld()->GetTimeSeconds() + 0.6;
		ServerScream(bVeryLoud);
	}
}

namespace
{
	constexpr double SmokeTime = 5.0;
}

bool ARDPlayer::IsSmoking() const
{
	return GetWorld()->GetTimeSeconds() - SmokeFrom < SmokeTime;
}

void ARDPlayer::PressSmoke()
{
	if (!IsSmoking() && !bTumbling && !Grab->IsHeld())
	{
		ServerSmoke();
	}
}

void ARDPlayer::ServerSmoke_Implementation()
{
	if (!IsSmoking())
	{
		// Not every time, so white smoke never quite proves you are innocent.
		AllSmoke(bPossessed && FMath::FRand() < 0.6f);
	}
}

void ARDPlayer::AllSmoke_Implementation(bool bPurple)
{
	SmokeFrom = GetWorld()->GetTimeSeconds();
	bPurpleSmoke = bPurple;
	for (UStaticMeshComponent* Puff : Puffs)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(SmokePaint, this);
		Coat->SetVectorParameterValue(TEXT("Color"), bPurple ? FLinearColor(0.55f, 0.05f, 0.85f) : FLinearColor(0.55f, 0.55f, 0.55f));
		Puff->SetMaterial(0, Coat);
	}
}

void ARDPlayer::UpdateSmoke()
{
	const bool bSmoking = IsSmoking();
	Cigarette->SetVisibility(bSmoking);
	const double Age = GetWorld()->GetTimeSeconds() - SmokeFrom;
	for (int32 i = 0; i < Puffs.Num(); ++i)
	{
		// Each puff drifts up and out, swelling, then starts again.
		const double Part = FMath::Fmod(FMath::Max(0.0, Age - 0.36 * i), 1.8) / 1.8;
		const bool bShow = bSmoking && Age > 0.36 * i;
		Puffs[i]->SetVisibility(bShow);
		if (bShow)
		{
			Puffs[i]->SetRelativeLocation(FVector(55.0 + 45.0 * Part, 8.0 * FMath::Sin(4.0 * Part + i), 48.0 + 75.0 * Part));
			Puffs[i]->SetRelativeScale3D(FVector(0.05 + 0.22 * FMath::Sin(PI * Part)));
		}
	}
}

void ARDPlayer::ServerScream_Implementation(bool bVeryLoud)
{
	AllScream();
	ARDHotel::Noise(this, ERDNoise::Scream, GetActorLocation());
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (!Hotel)
	{
		return;
	}
	for (ARDGhost* Guest : Hotel->GetGuests())
	{
		if (Guest && FVector::Dist(Guest->GetActorLocation(), GetActorLocation()) < (bVeryLoud ? 700.0f : 450.0f))
		{
			Guest->HearScream(this, bVeryLoud ? 2 : 1);
		}
	}
}

void ARDPlayer::AllScream_Implementation()
{
	ScreamUntil = GetWorld()->GetTimeSeconds() + 0.6;
}

void ARDPlayer::AllShowEyes_Implementation()
{
	EyesUntil = GetWorld()->GetTimeSeconds() + 1.0;
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (ARDRoom* Room = Hotel ? Hotel->RoomAt(GetActorLocation()) : nullptr)
	{
		Room->Flicker(1.2f);
	}
}

// ---------------------------------------------------------------- Possession, paint and laundry

FString ARDPlayer::StaffName() const
{
	return GetController() || GetPlayerState() ? StaffNames[StaffNumber % UE_ARRAY_COUNT(StaffNames)] : TEXT("Gary the trainee");
}

FString ARDPlayer::SecretJobText() const
{
	switch (static_cast<ERDDeed>(SecretJob))
	{
	case ERDDeed::BrokeLight: return TEXT("break a bedroom lamp (throw something at it)");
	case ERDDeed::CutPower: return TEXT("switch off the power in the basement");
	case ERDDeed::ThrewColleague: return TEXT("throw a colleague");
	case ERDDeed::PaintedColleague: return TEXT("hit a colleague with a paint bucket");
	case ERDDeed::LoosenedPipe: return TEXT("loosen any pipe, then be somewhere else when it bursts");
	case ERDDeed::LoosenedBoiler: return TEXT("loosen the boiler in the basement, then walk away");
	case ERDDeed::FlippedSwitch: return TEXT("use the light switch or heating of a guest who is happy");
	default: return TEXT("paint any bedroom wall a different colour");
	}
}

float ARDPlayer::PossessionLeft() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return Hotel ? FMath::Max(0.0f, PossessedUntil - static_cast<float>(Hotel->GetServerWorldTimeSeconds())) : 0.0f;
}

void ARDPlayer::BecomePossessed(ARDGhost* Ghost)
{
	bPossessed = true;
	Possessor = Ghost;
	SecretJob = static_cast<uint8>(SecretJobs[FMath::RandRange(0, UE_ARRAY_COUNT(SecretJobs) - 1)]);
	PossessedUntil = ARDHotel::Get(this)->GetServerWorldTimeSeconds() + PossessionTime;
	NextClue = GetWorld()->GetTimeSeconds() + 5.0;
	ForceNetUpdate();
}

void ARDPlayer::StopBeingPossessed()
{
	bPossessed = false;
	Possessor = nullptr;
	ForceNetUpdate();
}

bool ARDPlayer::TrySecretJob(ERDDeed What)
{
	if (!bPossessed || static_cast<ERDDeed>(SecretJob) != What)
	{
		return false;
	}
	do
	{
		SecretJob = static_cast<uint8>(SecretJobs[FMath::RandRange(0, UE_ARRAY_COUNT(SecretJobs) - 1)]);
	}
	while (static_cast<ERDDeed>(SecretJob) == What);
	return true;
}

void ARDPlayer::GetPainted(uint8 Colour)
{
	PaintedAs = Colour;
	OnRep_StaffNumber();
}

float ARDPlayer::DeathLeft() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return bDead && Hotel ? FMath::Max(0.0f, DeadUntil - static_cast<float>(Hotel->GetServerWorldTimeSeconds())) : 0.0f;
}

void ARDPlayer::Die()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	if (bDead || bPossessed || !Hotel)
	{
		return;
	}
	if (Carried)
	{
		Carried->Release(FVector::ZeroVector);
	}
	bDead = true;
	DeadUntil = Hotel->GetServerWorldTimeSeconds() + DeathTime;
	OnRep_StaffNumber();
	ForceNetUpdate();
}

void ARDPlayer::Revive()
{
	bDead = false;
	OnRep_StaffNumber();
	ForceNetUpdate();
}

void ARDPlayer::Wash()
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	ARDPlayer* Washer = Grab->LastHolder.Get();
	if (Washer == this || GetWorld()->GetTimeSeconds() - Grab->ReleasedAt > 6.0)
	{
		Washer = nullptr;
	}
	const bool bWasPainted = PaintedAs != 0;
	PaintedAs = 0;
	bSoaked = true;
	DryAt = GetWorld()->GetTimeSeconds() + 20.0;
	OnRep_StaffNumber();
	if (bDead)
	{
		Revive();
		if (Hotel)
		{
			Hotel->Say(FString::Printf(TEXT("%s has been washed back to life. Delicates cycle."), *StaffName()));
		}
		return;
	}
	if (!Hotel || !Hotel->IsOpen())
	{
		return;
	}
	if (bPossessed)
	{
		Hotel->EndPossession(this, true);
		Hotel->Deed(ERDDeed::CuredColleague, Washer);
	}
	else if (!bWasPainted && Washer)
	{
		Hotel->Deed(ERDDeed::WashedInnocent, Washer);
		Hotel->Say(FString::Printf(TEXT("%s was perfectly normal. And is now wet."), *StaffName()));
	}
}

// ---------------------------------------------------------------- Grabbing

URDGrabbable* ARDPlayer::FindTarget() const
{
	if (bDead)
	{
		return nullptr;
	}
	const FVector From = GetPawnViewLocation();
	const FVector To = From + GetControlRotation().Vector() * Reach;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(RoomGrab), false, this);
	FHitResult Hit;
	if (!GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(14.0f), Query))
	{
		return nullptr;
	}
	return Hit.GetActor() ? Hit.GetActor()->FindComponentByClass<URDGrabbable>() : nullptr;
}

void ARDPlayer::PressGrab()
{
	if (Carried)
	{
		ChargeStarted = -1.0;
		ServerLetGo(GetControlRotation().Vector(), 0.0f);
	}
	else if (!Grab->IsHeld() && !IsStunned() && !bTumbling)
	{
		if (const URDGrabbable* Target = FindTarget())
		{
			ServerGrab(Target->GetOwner());
		}
	}
}

void ARDPlayer::StartThrow()
{
	if (Carried)
	{
		ChargeStarted = GetWorld()->GetTimeSeconds();
	}
}

void ARDPlayer::FinishThrow()
{
	if (Carried && ChargeStarted >= 0.0)
	{
		ServerLetGo(GetControlRotation().Vector(), FMath::Lerp(0.35f, 1.0f, GetCharge()));
	}
	ChargeStarted = -1.0;
}

float ARDPlayer::GetCharge() const
{
	return ChargeStarted < 0.0 ? 0.0f : FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - ChargeStarted) / FullChargeTime, 0.0f, 1.0f);
}

void ARDPlayer::ServerGrab_Implementation(AActor* Target)
{
	URDGrabbable* Thing = IsValid(Target) ? Target->FindComponentByClass<URDGrabbable>() : nullptr;
	if (!Thing || bDead || Target == this || Carried || Grab->IsHeld() || IsStunned() || bTumbling || !Thing->CanBeTaken())
	{
		return;
	}
	// A little slack, because the other computer sees things slightly late.
	if (FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > Reach + 180.0f)
	{
		return;
	}
	Thing->Take(this);
	ARDHotel::Noise(this, ERDNoise::Grab, Target->GetActorLocation());
}

void ARDPlayer::ServerLetGo_Implementation(FVector_NetQuantizeNormal Aim, float Power)
{
	if (!Carried)
	{
		return;
	}
	Power = FMath::Clamp(Power, 0.0f, 1.0f);
	const FVector Way = FVector(Aim).GetSafeNormal();
	FVector Speed = GetVelocity();
	if (Power > 0.0f)
	{
		const ARDHotel* Gym = ARDHotel::Get(this);
		Speed += Way * FMath::Lerp(1500.0f, 1000.0f, Carried->Heft) * (1.0f + (Gym ? 0.15f * Gym->Level(ERDUpgrade::Gym) : 0.0f)) * Power + FVector(0.0f, 0.0f, 260.0f * Power);
	}
	if (Power > 0.0f && Carried->GetOwner()->IsA<ARDPlayer>())
	{
		if (ARDHotel* Hotel = ARDHotel::Get(this))
		{
			Hotel->Deed(ERDDeed::ThrewColleague, this);
		}
	}
	if (Power > 0.0f)
	{
		ARDHotel::Noise(this, ERDNoise::Throw, GetActorLocation());
	}
	Carried->Release(Speed);
}

void ARDPlayer::ServerStruggle_Implementation()
{
	if (Grab->IsHeld() && !Grab->IsPinned() && ++Struggles >= StrugglesToEscape)
	{
		Grab->NoGrabUntil = GetWorld()->GetTimeSeconds() + 1.0;
		Grab->Release(FVector(0.0f, 0.0f, 250.0f));
	}
}

void ARDPlayer::SetCarried(URDGrabbable* Thing)
{
	Carried = Thing;
}

void ARDPlayer::Knock(const FVector& Velocity)
{
	if (Grab->IsHeld() || bTumbling)
	{
		return;
	}
	FVector Push = Velocity.GetClampedToMaxSize(900.0f);
	Push.Z = FMath::Max(Push.Z, 0.0) + 300.0;
	ARDHotel::Noise(this, ERDNoise::Thud, GetActorLocation());
	Grab->Release(Push);
}

FVector ARDPlayer::HoldPoint(const URDGrabbable& Thing) const
{
	// Use the smoothed body for other players, so what they carry does not jitter.
	const FVector Middle = GetMesh()->GetComponentLocation() + FVector(0.0f, 0.0f, 88.0f);
	FRotator Aim = GetBaseAimRotation();
	Aim.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -35.0f, 50.0f);
	Aim.Roll = 0.0f;
	const bool bPerson = Thing.HalfHeight > 80.0f;
	const float Lift = bPerson ? 25.0f : 15.0f;
	const FVector To = Middle + FVector(0.0f, 0.0f, Lift) + Aim.Vector() * Thing.HoldDistance;

	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(RoomHold), false, this);
	Query.AddIgnoredActor(Thing.GetOwner());
	const FCollisionShape Shape = bPerson ? FCollisionShape::MakeCapsule(Thing.Radius - 2.0f, Thing.HalfHeight - 2.0f) : FCollisionShape::MakeSphere(FMath::Min(Thing.Radius, 32.0f));
	FHitResult Hit;
	return GetWorld()->SweepSingleByObjectType(Hit, Middle, To, FQuat::Identity, Solid, Shape, Query) ? Hit.Location : To;
}

// ---------------------------------------------------------------- Being thrown around

void ARDPlayer::Taken()
{
	Struggles = 0;
	bTumbling = false;
	StunnedUntil = 0.0;
	ChargeStarted = -1.0;
	if (HasAuthority() && Carried)
	{
		Carried->Release(FVector::ZeroVector);
	}
	UCharacterMovementComponent* Legs = GetCharacterMovement();
	Legs->DisableMovement();
	Legs->Deactivate();
	ForgetOldSteps();
	bAwaitingTakeOff = false;
	GetMesh()->SetRelativeLocation(GetBaseTranslationOffset());
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARDPlayer::ForgetOldSteps()
{
	if (IsLocallyControlled() && !HasAuthority())
	{
		// Steps the host never confirmed no longer matter.
		FNetworkPredictionData_Client_Character* Pending = GetCharacterMovement()->GetPredictionData_Client_Character();
		Pending->SavedMoves.Empty();
		Pending->PendingMove = nullptr;
	}
}

void ARDPlayer::ServerTakeOff_Implementation(float ClientClock)
{
	if (bAwaitingTakeOff)
	{
		GetCharacterMovement()->GetPredictionData_Server_Character()->CurrentClientTimeStamp = ClientClock;
		TakeOff();
	}
}

void ARDPlayer::TakeOff()
{
	bAwaitingTakeOff = false;
	UCharacterMovementComponent* Legs = GetCharacterMovement();
	Legs->Activate(true);
	Legs->SetMovementMode(MOVE_Falling);
	Legs->Velocity = TakeOffVelocity;
	Legs->GetPredictionData_Server_Character()->ServerTimeStamp = GetWorld()->GetTimeSeconds() + 0.3;
}

void ARDPlayer::Released(const FVector& Location, const FVector& Velocity)
{
	if (HasAuthority() && Carried)
	{
		Carried->Release(GetVelocity());
	}
	ChargeStarted = -1.0;
	Struggles = 0;
	UCharacterMovementComponent* Legs = GetCharacterMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	Legs->Activate(true);
	Legs->SetMovementMode(MOVE_Falling);
	Legs->Velocity = Velocity;
	bTumbling = Velocity.Size() > 350.0f;
	TumbleTime = 0.0f;
	if (HasAuthority())
	{
		Thrower = Grab->LastHolder;
		if (!IsLocallyControlled() && GetController())
		{
			// If the host set off now it would be a round trip ahead, and the thrown player would see a jerk.
			bAwaitingTakeOff = true;
			TakeOffVelocity = Velocity;
			TakeOffDeadline = GetWorld()->GetTimeSeconds() + 1.0;
			Legs->DisableMovement();
			Legs->Deactivate();
		}
	}
	else if (IsLocallyControlled())
	{
		ForgetOldSteps();
		ServerTakeOff(Legs->GetPredictionData_Client_Character()->CurrentTimeStamp);
	}
	if (ARDPlayer* Holder = Grab->GetHolder())
	{
		// Do not bump into whoever threw us on the way out.
		GetCapsuleComponent()->IgnoreActorWhenMoving(Holder, true);
		Holder->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
		TWeakObjectPtr<ARDPlayer> Other = Holder;
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, Other]()
		{
			if (Other.IsValid())
			{
				GetCapsuleComponent()->IgnoreActorWhenMoving(Other.Get(), false);
				Other->GetCapsuleComponent()->IgnoreActorWhenMoving(this, false);
			}
		}), 0.6f, false);
	}
}

void ARDPlayer::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);
	// A flying colleague knocks over whoever they land on.
	if (HasAuthority() && bTumbling && bSelfMoved && FlightVelocity.Size() > 300.0f)
	{
		ARDPlayer* Victim = Cast<ARDPlayer>(Other);
		if (Victim && (Victim != Thrower || TumbleTime > 0.6f))
		{
			Victim->Knock(FlightVelocity * 0.7f);
		}
	}
}

bool ARDPlayer::IsStunned() const
{
	return GetWorld()->GetTimeSeconds() < StunnedUntil;
}

void ARDPlayer::OnRep_ReplicatedMovement()
{
	if (!Grab->IsHeld())
	{
		Super::OnRep_ReplicatedMovement();
	}
}

void ARDPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UCharacterMovementComponent* Legs = GetCharacterMovement();
	if (bAwaitingTakeOff && GetWorld()->GetTimeSeconds() > TakeOffDeadline)
	{
		TakeOff();
	}
	if (bTumbling && !bAwaitingTakeOff)
	{
		TumbleTime += DeltaSeconds;
		if (TumbleTime > 0.1f && !Legs->IsFalling())
		{
			bTumbling = false;
			ARDHotel::Noise(this, ERDNoise::Thud, GetActorLocation());
			StunnedUntil = GetWorld()->GetTimeSeconds() + StunTime;
		}
	}
	FlightVelocity = GetVelocity();
	if (HasAuthority())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (bSoaked && Now > DryAt)
		{
			bSoaked = false;
			OnRep_StaffNumber();
		}
		if (bDead && DeathLeft() <= 0.0f)
		{
			Revive();
		}
		if (bPossessed && Now > NextClue)
		{
			NextClue = Now + FMath::FRandRange(6.0, 11.0) / (1.0 + 0.5 * ARDHotel::Get(this)->Level(ERDUpgrade::Glasses));
			AllShowEyes();
		}
		if (bPossessed && PossessionLeft() <= 0.0f)
		{
			ARDHotel::Get(this)->EndPossession(this, false);
		}
	}
	const ARDHotel* Hotel = ARDHotel::Get(this);
	Torch->SetVisibility(Hotel && Hotel->IsOpen() && (!Hotel->HasPower() || GetActorLocation().Z < -100.0));
	Legs->AirControl = bTumbling ? 0.0f : 0.35f;
	Legs->MaxWalkSpeed = WalkSpeed * (Carried ? 1.0f - 0.5f * Carried->Heft : 1.0f) * (Hotel ? 1.0f + 0.1f * Hotel->Level(ERDUpgrade::Coffee) : 1.0f);
	const ERDTwist Twist = Hotel ? Hotel->GetTwist() : ERDTwist::None;
	Legs->GravityScale = Twist == ERDTwist::LowGravity || bDead ? 0.45f : 1.3f;
	const bool bSlippery = Twist == ERDTwist::WaxedFloors || (Hotel && Hotel->IsWet(GetActorLocation()));
	Legs->GroundFriction = bSlippery ? 0.7f : 8.0f;
	Legs->BrakingDecelerationWalking = bSlippery ? 120.0f : 2048.0f;
	UpdateLook(DeltaSeconds);
}

void ARDPlayer::UpdateLook(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	FRotator Pose = FRotator::ZeroRotator;
	float Height = 88.0f;
	float WantedRoll = 0.0f;
	const bool bHeldNow = Grab->IsHeld();
	if (bHeldNow)
	{
		// Carried sideways, kicking.
		Pose = FRotator(0.0f, 0.0f, 80.0f + 8.0f * FMath::Sin(Now * 14.0));
		WantedRoll = 14.0f;
	}
	else if (bTumbling)
	{
		Pose = FRotator(-TumbleTime * 540.0f, 0.0f, 0.0f);
		WantedRoll = 30.0f * FMath::Sin(TumbleTime * 9.0f);
	}
	else if (IsStunned())
	{
		Pose = FRotator(-88.0f, 0.0f, 0.0f);
		Height = 32.0f;
		WantedRoll = 45.0f;
	}
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, FMath::FInterpTo(Body->GetRelativeLocation().Z, Height, DeltaSeconds, 14.0f)));
	Body->SetRelativeRotation(bTumbling ? Pose : FMath::RInterpTo(Body->GetRelativeRotation(), Pose, DeltaSeconds, 12.0f));
	Roll = FMath::FInterpTo(Roll, WantedRoll, DeltaSeconds, 8.0f);

	UpdateSmoke();
	const bool bScreaming = Now < ScreamUntil;
	const bool bGlow = Now < EyesUntil;
	Mouth->SetRelativeScale3D(FMath::VInterpTo(Mouth->GetRelativeScale3D(), bScreaming ? FVector(0.08, 0.24, 0.30) : FVector(0.05, 0.14, 0.04), DeltaSeconds, 25.0f));
	for (const int32 Index : { LeftPupilIndex, RightPupilIndex })
	{
		Parts[Index]->SetRelativeScale3D(bGlow ? FVector(0.12, 0.16, 0.20) : FVector(0.07, 0.07, 0.09));
		if (UMaterialInstanceDynamic* Coat = Cast<UMaterialInstanceDynamic>(Parts[Index]->GetMaterial(0)))
		{
			Coat->SetVectorParameterValue(TEXT("Color"), bGlow ? FLinearColor(1.0f, 0.0f, 0.0f) : FLinearColor(0.01f, 0.01f, 0.01f));
		}
	}

	const bool bArmsOut = Carried || bHeldNow || bTumbling;
	const double Flail = bHeldNow || bTumbling ? 14.0 * FMath::Sin(Now * 22.0) : 0.0;
	LeftHand->SetRelativeLocation(FMath::VInterpTo(LeftHand->GetRelativeLocation(), bArmsOut ? FVector(46, -26, 8 + Flail) : FVector(5, -42, -15), DeltaSeconds, 12.0f));
	RightHand->SetRelativeLocation(FMath::VInterpTo(RightHand->GetRelativeLocation(), bArmsOut ? FVector(46, 26, 8 - Flail) : FVector(5, 42, -15), DeltaSeconds, 12.0f));
	const float Back = GetCharge() * 18.0f;
	MyLeftHand->SetRelativeLocation(FMath::VInterpTo(MyLeftHand->GetRelativeLocation(), Carried ? FVector(58 - Back, -32, -20) : FVector(45, -30, -30), DeltaSeconds, 14.0f));
	MyRightHand->SetRelativeLocation(FMath::VInterpTo(MyRightHand->GetRelativeLocation(), Carried ? FVector(58 - Back, 32, -20) : FVector(45, 30, -30), DeltaSeconds, 14.0f));
}

void ARDPlayer::CalcCamera(float DeltaTime, FMinimalViewInfo& Out)
{
	Super::CalcCamera(DeltaTime, Out);
	Out.Rotation.Roll += Roll;
	// Screams nearby shake the view.
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		const float Near = 1.0f - FMath::Clamp(FVector::Dist(It->GetActorLocation(), GetActorLocation()) / 700.0f, 0.0f, 1.0f);
		if (Now < It->ScreamUntil && Near > 0.0f)
		{
			Out.Rotation.Roll += 1.6f * Near * FMath::Sin(Now * 60.0);
			Out.Rotation.Pitch += 0.8f * Near * FMath::Sin(Now * 47.0);
		}
	}
	if (Grab->IsPinned())
	{
		Out.Rotation.Roll += static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds() * 420.0, 360.0));
	}
	if (IsStunned())
	{
		Out.Location.Z -= 70.0f;
	}
}

void ARDPlayer::FellOutOfWorld(const UDamageType& DamageType)
{
	if (HasAuthority())
	{
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
		TeleportTo(Home, GetActorRotation());
	}
}

void ARDPlayer::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && Reason == EEndPlayReason::Destroyed)
	{
		if (Possessor)
		{
			Possessor->ReturnFrom(GetActorLocation(), false);
		}
		if (Carried)
		{
			Carried->Release(FVector::ZeroVector);
		}
		if (Grab->IsHeld() && IsValid(Grab->GetHolder()))
		{
			Grab->GetHolder()->SetCarried(nullptr);
		}
	}
	Super::EndPlay(Reason);
}
