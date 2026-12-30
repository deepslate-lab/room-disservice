#include "RDRoom.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ARDRoom::ARDRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	WallPaint.Init(ERDPaint::Plain, 3);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	PaintBase = Basic.Object;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// The door is on the -Y side, so that wall is left out.
	const FVector Spots[3] = { FVector(-HalfX, 0, 160), FVector(HalfX, 0, 160), FVector(0, HalfY, 160) };
	const FVector Sizes[3] = { FVector(0.06, 5.4, 3.2), FVector(0.06, 5.4, 3.2), FVector(4.6, 0.06, 3.2) };
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* Wall = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wall%d"), i));
		Wall->SetupAttachment(RootComponent);
		Wall->SetStaticMesh(Cube.Object);
		Wall->SetRelativeLocation(Spots[i]);
		Wall->SetRelativeScale3D(Sizes[i]);
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
		Walls.Add(Wall);
	}
	Shutter = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shutter"));
	Shutter->SetupAttachment(RootComponent);
	Shutter->SetStaticMesh(Cube.Object);
	Shutter->SetRelativeLocation(FVector(0, -HalfY - 10.0f, 117.0f));
	Shutter->SetRelativeScale3D(FVector(1.6, 0.08, 2.35));
	Shutter->SetCollisionProfileName(TEXT("BlockAll"));
	LampShade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LampShade"));
	LampShade->SetupAttachment(RootComponent);
	LampShade->SetStaticMesh(Cone.Object);
	LampShade->SetRelativeLocation(FVector(0, 0, 285));
	LampShade->SetRelativeScale3D(FVector(0.6, 0.6, 0.35));
	LampShade->SetCollisionProfileName(TEXT("BlockAll"));
	LampShade->SetCastShadow(false);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(FVector(0, 0, 240));
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetIntensityUnits(ELightUnits::Unitless);
	Lamp->SetIntensity(3500.0f);
	Lamp->SetAttenuationRadius(560.0f);
	Lamp->SetCastShadows(false);
}

void ARDRoom::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDRoom, Number);
	DOREPLIFETIME(ARDRoom, bClosed);
	DOREPLIFETIME(ARDRoom, WallPaint);
	DOREPLIFETIME(ARDRoom, bLampOn);
	DOREPLIFETIME(ARDRoom, bLampBroken);
	DOREPLIFETIME(ARDRoom, bCold);
}

FLinearColor ARDRoom::PaintColour(ERDPaint Colour)
{
	switch (Colour)
	{
	case ERDPaint::Red: return FLinearColor(0.60f, 0.03f, 0.04f);
	case ERDPaint::Blue: return FLinearColor(0.04f, 0.14f, 0.60f);
	case ERDPaint::Green: return FLinearColor(0.05f, 0.42f, 0.08f);
	default: return FLinearColor(0.52f, 0.46f, 0.36f);
	}
}

const TCHAR* ARDRoom::PaintName(ERDPaint Colour)
{
	switch (Colour)
	{
	case ERDPaint::Red: return TEXT("red");
	case ERDPaint::Blue: return TEXT("blue");
	case ERDPaint::Green: return TEXT("green");
	default: return TEXT("plain");
	}
}

void ARDRoom::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Wall : Walls)
	{
		UMaterialInterface* Paper = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/MP_WallRoom.MP_WallRoom"));
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Paper ? Paper : PaintBase.Get(), this);
		Coat->SetScalarParameterValue(TEXT("Base"), static_cast<float>(GetActorLocation().Z));
		Wall->SetMaterial(0, Coat);
		Coats.Add(Coat);
	}
	ShadeCoat = UMaterialInstanceDynamic::Create(PaintBase, this);
	LampShade->SetMaterial(0, ShadeCoat);
	UMaterialInstanceDynamic* Wood = UMaterialInstanceDynamic::Create(PaintBase, this);
	Wood->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.16f, 0.07f, 0.03f));
	Shutter->SetMaterial(0, Wood);
	OnRep_Closed();
	OnRep_Walls();
	// Nobody sees a bedroom lamp from the far end of the hotel, and lamps are expensive.
	Lamp->MaxDrawDistance = 1900.0f;
	Lamp->MaxDistanceFadeRange = 400.0f;
	Lamp->MarkRenderStateDirty();
}

void ARDRoom::SetClosed(bool bNew)
{
	bClosed = bNew;
	OnRep_Closed();
	ForceNetUpdate();
	if (!bClosed)
	{
		return;
	}
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (Contains(It->GetActorLocation()))
		{
			It->TeleportTo(Inside(FVector(0, -HalfY - 110.0f, 95.0f)), It->GetActorRotation());
		}
	}
}

void ARDRoom::OnRep_Closed()
{
	Shutter->SetVisibility(bClosed);
	Shutter->SetCollisionEnabled(bClosed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void ARDRoom::OnRep_Walls()
{
	for (int32 i = 0; i < Coats.Num() && i < WallPaint.Num(); ++i)
	{
		Coats[i]->SetVectorParameterValue(TEXT("Color"), PaintColour(WallPaint[i]));
	}
}

bool ARDRoom::Contains(const FVector& Point) const
{
	const FVector Local = Point - GetActorLocation();
	const FVector Size = GetActorScale3D().GetAbs();
	return FMath::Abs(Local.X) < HalfX * Size.X + 5.0f && FMath::Abs(Local.Y) < HalfY * Size.Y + 5.0f && Local.Z > -30.0f && Local.Z < 330.0f;
}

FString ARDRoom::Label() const
{
	return Number == GymNumber ? FString(TEXT("The gym")) : Number == SpaNumber ? FString(TEXT("The spa")) : Number == BarNumber ? FString(TEXT("The bar")) : FString::Printf(TEXT("Room %d"), Number);
}

ERDPaint ARDRoom::WallColour() const
{
	return WallPaint[0] == WallPaint[1] && WallPaint[1] == WallPaint[2] ? WallPaint[0] : ERDPaint::Plain;
}

bool ARDRoom::IsCold() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return bCold || (Hotel && Hotel->IsBoilerDead());
}

bool ARDRoom::IsBright() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return bLampOn && !bLampBroken && (!Hotel || Hotel->HasPower());
}

void ARDRoom::Paint(const UPrimitiveComponent* Wall, ERDPaint Colour, ARDPlayer* By)
{
	const int32 Index = Walls.IndexOfByPredicate([Wall](const UStaticMeshComponent* Each) { return Each == Wall; });
	if (Index != INDEX_NONE && WallPaint[Index] != Colour)
	{
		WallPaint[Index] = Colour;
		ARDHotel::Noise(this, ERDNoise::Splat, Wall->GetComponentLocation());
		OnRep_Walls();
		if (ARDHotel* Hotel = ARDHotel::Get(this))
		{
			Hotel->Deed(ERDDeed::PaintedRoom, By);
		}
	}
}

void ARDRoom::PaintAll(ERDPaint Colour)
{
	WallPaint.Init(Colour, 3);
	OnRep_Walls();
}

void ARDRoom::BreakLamp(ARDPlayer* By)
{
	if (!bLampBroken)
	{
		bLampBroken = true;
		if (By)
		{
			ARDHotel::Noise(this, ERDNoise::Glass, LampShade->GetComponentLocation());
		}
		if (ARDHotel* Hotel = ARDHotel::Get(this))
		{
			Hotel->Deed(ERDDeed::BrokeLight, By);
			if (Hotel->GetPhase() == ERDPhase::Night)
			{
				Hotel->HearLampBreak();
			}
		}
	}
}

void ARDRoom::Tidy()
{
	PaintAll(ERDPaint::Plain);
	bLampOn = true;
	bLampBroken = false;
	bCold = false;
}

void ARDRoom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bool bLit = IsBright();
	if (FlickerFor > 0.0f)
	{
		FlickerFor -= DeltaSeconds;
		bLit = bLit && FMath::Frac(GetWorld()->GetTimeSeconds() * 9.0) > 0.45;
	}
	Lamp->SetVisibility(bLit);
	Lamp->SetLightColor(bCold ? FLinearColor(0.35f, 0.65f, 1.0f) : FLinearColor(1.0f, 0.78f, 0.48f));
	ShadeCoat->SetVectorParameterValue(TEXT("Color"), bLampBroken ? FLinearColor(0.02f, 0.02f, 0.02f) : bLit ? FLinearColor(1.0f, 0.85f, 0.5f) : FLinearColor(0.25f, 0.2f, 0.12f));
}
