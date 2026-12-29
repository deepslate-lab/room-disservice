#include "RDLobby.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "UObject/ConstructorHelpers.h"

ARDHoop::ARDHoop()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Paint = Basic.Object;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	constexpr int32 Beads = 18;
	for (int32 i = 0; i < Beads + 2; ++i)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Piece%d"), i));
		Piece->SetupAttachment(RootComponent);
		Piece->SetStaticMesh(i < 2 ? Cube.Object : Sphere.Object);
		Piece->SetCollisionProfileName(i == 0 ? TEXT("BlockAll") : TEXT("NoCollision"));
		Piece->SetCastShadow(false);
		const double Turn = 2.0 * PI * (i - 2) / Beads;
		Piece->SetRelativeLocation(i == 0 ? FVector(0, 0, 32) : i == 1 ? FVector(3, 0, 25) : FVector(56 + Radius * FMath::Cos(Turn), Radius * FMath::Sin(Turn), 0));
		Piece->SetRelativeScale3D(i == 0 ? FVector(0.05, 1.30, 0.85) : i == 1 ? FVector(0.02, 0.46, 0.36) : FVector(0.09));
		Pieces.Add(Piece);
	}
}

void ARDHoop::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Pieces.Num(); ++i)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paint, this);
		Coat->SetVectorParameterValue(TEXT("Color"), i == 0 ? FLinearColor(0.75f, 0.73f, 0.68f) : FLinearColor(0.85f, 0.16f, 0.02f));
		Pieces[i]->SetMaterial(0, Coat);
	}
}

FVector ARDHoop::Middle() const
{
	return GetActorTransform().TransformPosition(FVector(56, 0, 0));
}

void ARDHoop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (!HasAuthority() || !Hotel || !Hotel->IsLobby())
	{
		Before.Reset();
		return;
	}
	const FVector Ring = Middle();
	auto Watch = [this, &Ring, Hotel](AActor* Thing, const URDGrabbable* Grab, int32 Points)
	{
		const FVector Now = Thing->GetActorLocation();
		const FVector* Last = Before.Find(Thing);
		if (Last && !Grab->IsHeld() && Last->Z > Ring.Z && Now.Z <= Ring.Z && FVector::Dist2D(FMath::Lerp(*Last, Now, 0.5), Ring) < Radius)
		{
			ARDPlayer* Hero = Grab->LastHolder.Get();
			if (Hero && Hero->IsStaff())
			{
				Hero->ScoreHoop(Points);
				Hotel->Say(Points > 1 ? FString::Printf(TEXT("%s put a colleague through the hoop! %d points"), *Hero->StaffName(), Points) : FString::Printf(TEXT("%s scores! %d in total"), *Hero->StaffName(), Hero->GetHoops()));
				ARDHotel::Noise(this, ERDNoise::Cash, Ring);
			}
		}
		Before.Add(Thing, Now);
	};
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		Watch(*It, It->Grab, 1);
	}
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		Watch(*It, It->Grab, 3);
	}
}

ARDMirror::ARDMirror()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mirror(TEXT("/Game/Materials/M_Mirror"));
	Paint = Basic.Object;
	Silver = Mirror.Object;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(RootComponent);
	Frame->SetStaticMesh(Cube.Object);
	Frame->SetRelativeScale3D(FVector(0.06, 1.44, 2.12));
	Frame->SetCollisionProfileName(TEXT("BlockAll"));
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(RootComponent);
	Glass->SetStaticMesh(Plane.Object);
	Glass->SetRelativeLocation(FVector(4, 0, 0));
	Glass->SetRelativeRotation(FRotator(-90, 0, 0));
	Glass->SetRelativeScale3D(FVector(1.98, 1.30, 1.0));
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glass->SetCastShadow(false);
	Eye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->SetRelativeLocation(FVector(6, 0, 5));
	Eye->bCaptureEveryFrame = false;
	Eye->bCaptureOnMovement = false;
	Eye->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Eye->FOVAngle = 62.0f;
}

void ARDMirror::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInstanceDynamic* Gold = UMaterialInstanceDynamic::Create(Paint, this);
	Gold->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.36f, 0.07f));
	Frame->SetMaterial(0, Gold);
	if (!FApp::CanEverRender())
	{
		return;
	}
	Picture = NewObject<UTextureRenderTarget2D>(this);
	Picture->RenderTargetFormat = RTF_RGBA8_SRGB;
	Picture->InitAutoFormat(416, 640);
	Eye->TextureTarget = Picture;
	UMaterialInstanceDynamic* Shine = UMaterialInstanceDynamic::Create(Silver, this);
	Shine->SetTextureParameterValue(TEXT("Tex"), Picture);
	Glass->SetMaterial(0, Shine);
}

void ARDMirror::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Boss = GetWorld()->GetFirstPlayerController();
	const APawn* Me = Boss ? Boss->GetPawn() : nullptr;
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Picture || !Me || Now < NextLook || FVector::Dist(Me->GetActorLocation(), GetActorLocation()) > 620.0 || FVector::DotProduct(Boss->GetControlRotation().Vector(), GetActorForwardVector()) > 0.35)
	{
		return;
	}
	NextLook = Now + 1.0 / 30.0;
	Eye->CaptureScene();
}
