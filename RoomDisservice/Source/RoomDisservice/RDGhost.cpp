#include "RDGhost.h"
#include "RDControls.h"
#include "RDFixture.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ARDGhost::ARDGhost()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.0f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghostly(TEXT("/Game/Materials/M_Ghost"));
	SolidPaint = Basic.Object;
	GhostPaint = Ghostly.Object;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Look = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	Look->SetupAttachment(RootComponent);
	// Swings freely so other computers can smooth the movement.
	Look->SetUsingAbsoluteLocation(true);

	const FLinearColor Pale(0.45f, 0.75f, 0.95f);
	const FLinearColor Black(0.0f, 0.0f, 0.0f);
	UStaticMeshComponent* Gown = Part(TEXT("Gown"), Cone.Object, FVector(0, 0, 80), FVector(0.95, 0.95, 1.6), Pale);
	Gown->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Gown->SetCollisionResponseToAllChannels(ECR_Ignore);
	Gown->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Head = Part(TEXT("Head"), Sphere.Object, FVector(0, 0, 165), FVector(0.55, 0.55, 0.6), Pale);
	Face.Add(Part(TEXT("LeftEye"), Sphere.Object, FVector(23, -10, 172), FVector(0.12, 0.12, 0.2), Black, true));
	Face.Add(Part(TEXT("RightEye"), Sphere.Object, FVector(23, 10, 172), FVector(0.12, 0.12, 0.2), Black, true));
	Face.Add(Part(TEXT("Mouth"), Sphere.Object, FVector(25, 0, 150), FVector(0.10, 0.14, 0.12), Black, true));
	Part(TEXT("LeftHand"), Sphere.Object, FVector(25, -45, 105), FVector(0.18, 0.18, 0.18), Pale);
	Part(TEXT("RightHand"), Sphere.Object, FVector(25, 45, 105), FVector(0.18, 0.18, 0.18), Pale);

	BrideParts.Add(Part(TEXT("Veil"), Cone.Object, FVector(-14, 0, 165), FVector(0.85, 0.85, 1.0), FLinearColor(0.9f, 0.9f, 1.0f)));
	BrideParts.Add(Part(TEXT("Bouquet"), Sphere.Object, FVector(40, 0, 105), FVector(0.25, 0.25, 0.25), FLinearColor(0.7f, 0.05f, 0.15f), true));
	MinerParts.Add(Part(TEXT("Helmet"), Sphere.Object, FVector(0, 0, 185), FVector(0.62, 0.62, 0.42), FLinearColor(0.8f, 0.5f, 0.02f), true));
	MinerParts.Add(Part(TEXT("Beard"), Cone.Object, FVector(18, 0, 132), FVector(0.4, 0.4, 0.45), FLinearColor(0.35f, 0.33f, 0.3f), true));
	ColonelParts.Add(Part(TEXT("Collar"), Cylinder.Object, FVector(0, 0, 142), FVector(0.4, 0.4, 0.1), FLinearColor(0.5f, 0.03f, 0.03f), true));
	ColonelParts.Add(Part(TEXT("Medal1"), Sphere.Object, FVector(24, -12, 112), FVector(0.09, 0.09, 0.09), FLinearColor(0.8f, 0.55f, 0.05f), true));
	ColonelParts.Add(Part(TEXT("Medal2"), Sphere.Object, FVector(26, -2, 108), FVector(0.09, 0.09, 0.09), FLinearColor(0.8f, 0.55f, 0.05f), true));
	const FLinearColor Pink(0.75f, 0.06f, 0.35f);
	const FLinearColor Pearl(0.85f, 0.8f, 0.65f);
	DivaParts.Add(Part(TEXT("Hair"), Sphere.Object, FVector(-6, 0, 200), FVector(0.55, 0.62, 0.8), FLinearColor(0.35f, 0.05f, 0.03f), true));
	DivaParts.Add(Part(TEXT("Bun"), Sphere.Object, FVector(-6, 0, 245), FVector(0.32, 0.32, 0.32), FLinearColor(0.35f, 0.05f, 0.03f), true));
	DivaParts.Add(Part(TEXT("Boa1"), Sphere.Object, FVector(12, -26, 132), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("Boa2"), Sphere.Object, FVector(22, 0, 126), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("Boa3"), Sphere.Object, FVector(12, 26, 132), FVector(0.3, 0.34, 0.24), Pink, true));
	DivaParts.Add(Part(TEXT("LeftPearl"), Sphere.Object, FVector(8, -29, 155), FVector(0.08, 0.08, 0.12), Pearl, true));
	DivaParts.Add(Part(TEXT("RightPearl"), Sphere.Object, FVector(8, 29, 155), FVector(0.08, 0.08, 0.12), Pearl, true));
	const FLinearColor White(0.85f, 0.85f, 0.85f);
	const FLinearColor Whiskers(0.04f, 0.03f, 0.02f);
	ChefParts.Add(Part(TEXT("HatBand"), Cylinder.Object, FVector(0, 0, 200), FVector(0.48, 0.48, 0.28), White, true));
	ChefParts.Add(Part(TEXT("HatTop"), Sphere.Object, FVector(0, 0, 226), FVector(0.72, 0.72, 0.42), White, true));
	ChefParts.Add(Part(TEXT("LeftWhisker"), Sphere.Object, FVector(27, -9, 158), FVector(0.08, 0.2, 0.07), Whiskers, true));
	ChefParts.Add(Part(TEXT("RightWhisker"), Sphere.Object, FVector(27, 9, 158), FVector(0.08, 0.2, 0.07), Whiskers, true));
	ChefParts.Add(Part(TEXT("Scarf"), Cylinder.Object, FVector(0, 0, 140), FVector(0.42, 0.42, 0.09), FLinearColor(0.6f, 0.04f, 0.03f), true));

	auto Wear = [this](ERDGuestKind Who, const TCHAR* Name, UStaticMesh* Shape, const FVector& At, const FVector& Size, const FLinearColor& Colour, const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Piece = Part(Name, Shape, At, Size, Colour, true);
		Piece->SetRelativeRotation(Turn);
		Costume.Add(Piece);
		CostumeOf.Add(Who);
	};
	const FLinearColor Night(0.012f, 0.01f, 0.016f);
	const FLinearColor Blood(0.45f, 0.01f, 0.02f);
	const FLinearColor Gold(0.8f, 0.5f, 0.05f);
	const FLinearColor Grey(0.35f, 0.35f, 0.37f);
	Wear(ERDGuestKind::Vampire, TEXT("Cape"), Cone.Object, FVector(-16, 0, 92), FVector(1.05, 1.15, 1.5), Night);
	Wear(ERDGuestKind::Vampire, TEXT("CapeCollar"), Cube.Object, FVector(-20, 0, 150), FVector(0.06, 0.75, 0.42), Blood, FRotator(12, 0, 0));
	Wear(ERDGuestKind::Vampire, TEXT("Slick"), Sphere.Object, FVector(-6, 0, 180), FVector(0.56, 0.58, 0.48), Night);
	Wear(ERDGuestKind::Vampire, TEXT("LeftFang"), Cone.Object, FVector(30, -5, 143), FVector(0.04, 0.04, 0.09), White, FRotator(180, 0, 0));
	Wear(ERDGuestKind::Vampire, TEXT("RightFang"), Cone.Object, FVector(30, 5, 143), FVector(0.04, 0.04, 0.09), White, FRotator(180, 0, 0));
	Wear(ERDGuestKind::Pirate, TEXT("Tricorn"), Sphere.Object, FVector(0, 0, 192), FVector(0.95, 1.05, 0.16), Night);
	Wear(ERDGuestKind::Pirate, TEXT("Crown"), Sphere.Object, FVector(-2, 0, 199), FVector(0.52, 0.52, 0.42), Night);
	Wear(ERDGuestKind::Pirate, TEXT("Skull"), Sphere.Object, FVector(25, 0, 205), FVector(0.08, 0.13, 0.13), White);
	Wear(ERDGuestKind::Pirate, TEXT("Patch"), Sphere.Object, FVector(25, -10, 173), FVector(0.10, 0.20, 0.20), Night);
	Wear(ERDGuestKind::Pirate, TEXT("RedBeard"), Cone.Object, FVector(17, 0, 130), FVector(0.42, 0.42, 0.42), FLinearColor(0.5f, 0.1f, 0.01f));
	Wear(ERDGuestKind::Librarian, TEXT("GreyBun"), Sphere.Object, FVector(-8, 0, 205), FVector(0.30, 0.30, 0.30), Grey);
	Wear(ERDGuestKind::Librarian, TEXT("GreyHair"), Sphere.Object, FVector(-6, 0, 178), FVector(0.58, 0.60, 0.52), Grey);
	Wear(ERDGuestKind::Librarian, TEXT("LeftLens"), Cylinder.Object, FVector(26, -11, 172), FVector(0.24, 0.24, 0.02), Gold, FRotator(90, 0, 0));
	Wear(ERDGuestKind::Librarian, TEXT("RightLens"), Cylinder.Object, FVector(26, 11, 172), FVector(0.24, 0.24, 0.02), Gold, FRotator(90, 0, 0));
	Wear(ERDGuestKind::Librarian, TEXT("Book"), Cube.Object, FVector(42, 14, 108), FVector(0.10, 0.34, 0.44), FLinearColor(0.12f, 0.03f, 0.25f), FRotator(-15, 0, 0));
	Wear(ERDGuestKind::Jester, TEXT("LeftHorn"), Cone.Object, FVector(-2, -30, 200), FVector(0.36, 0.36, 0.62), FLinearColor(0.6f, 0.02f, 0.04f), FRotator(0, 0, -48));
	Wear(ERDGuestKind::Jester, TEXT("RightHorn"), Cone.Object, FVector(-2, 30, 200), FVector(0.36, 0.36, 0.62), FLinearColor(0.02f, 0.12f, 0.5f), FRotator(0, 0, 48));
	Wear(ERDGuestKind::Jester, TEXT("LeftBell"), Sphere.Object, FVector(-2, -55, 222), FVector(0.13), Gold);
	Wear(ERDGuestKind::Jester, TEXT("RightBell"), Sphere.Object, FVector(-2, 55, 222), FVector(0.13), Gold);
	Wear(ERDGuestKind::Jester, TEXT("RedNose"), Sphere.Object, FVector(29, 0, 162), FVector(0.12), FLinearColor(0.8f, 0.02f, 0.02f));
	Wear(ERDGuestKind::Magician, TEXT("Brim"), Cylinder.Object, FVector(0, 0, 190), FVector(0.85, 0.85, 0.03), Night);
	Wear(ERDGuestKind::Magician, TEXT("TopHat"), Cylinder.Object, FVector(0, 0, 217), FVector(0.50, 0.50, 0.54), Night);
	Wear(ERDGuestKind::Magician, TEXT("Ribbon"), Cylinder.Object, FVector(0, 0, 198), FVector(0.52, 0.52, 0.09), FLinearColor(0.3f, 0.02f, 0.5f));
	Wear(ERDGuestKind::Magician, TEXT("Wand"), Cylinder.Object, FVector(45, 45, 118), FVector(0.04, 0.04, 0.55), White, FRotator(-35, 0, 0));
	Wear(ERDGuestKind::Groom, TEXT("Hair2"), Sphere.Object, FVector(-6, 0, 179), FVector(0.57, 0.59, 0.50), FLinearColor(0.12f, 0.05f, 0.02f));
	Wear(ERDGuestKind::Groom, TEXT("BowLeft"), Cone.Object, FVector(20, -9, 138), FVector(0.16, 0.10, 0.18), Night, FRotator(0, 0, 90));
	Wear(ERDGuestKind::Groom, TEXT("BowRight"), Cone.Object, FVector(20, 9, 138), FVector(0.16, 0.10, 0.18), Night, FRotator(0, 0, -90));
	Wear(ERDGuestKind::Groom, TEXT("Flower"), Sphere.Object, FVector(24, -17, 118), FVector(0.12), White);
}

UStaticMeshComponent* ARDGhost::Part(const TCHAR* Name, UStaticMesh* Shape, const FVector& At, const FVector& Size, const FLinearColor& Colour, bool bSolid)
{
	UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Piece->SetupAttachment(Look);
	Piece->SetStaticMesh(Shape);
	Piece->SetRelativeLocation(At);
	Piece->SetRelativeScale3D(Size);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetCastShadow(false);
	Parts.Add(Piece);
	Colours.Add(Colour);
	Solid.Add(bSolid);
	return Piece;
}

void ARDGhost::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDGhost, Order);
	DOREPLIFETIME(ARDGhost, Kind);
	DOREPLIFETIME(ARDGhost, Room);
	DOREPLIFETIME(ARDGhost, State);
	DOREPLIFETIME(ARDGhost, Want);
	DOREPLIFETIME(ARDGhost, Booking);
	DOREPLIFETIME(ARDGhost, WantEnds);
	DOREPLIFETIME(ARDGhost, Progress);
	DOREPLIFETIME(ARDGhost, Venue);
	DOREPLIFETIME(ARDGhost, bVip);
}

void ARDGhost::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Solid[i] || !GhostPaint ? SolidPaint : GhostPaint, this);
		Coat->SetVectorParameterValue(TEXT("Color"), Colours[i]);
		Parts[i]->SetMaterial(0, Coat);
	}
	FirstKind = Kind;
	DressUp();
	Door = GetActorLocation();
	Target = Door;
	Look->SetWorldLocation(Door);
}

void ARDGhost::DressUp()
{
	ShownKind = Kind;
	for (int32 i = 0; i < Costume.Num(); ++i) { Costume[i]->SetVisibility(Kind == CostumeOf[i]); }
	for (UStaticMeshComponent* Piece : BrideParts) { Piece->SetVisibility(Kind == ERDGuestKind::Bride); }
	for (UStaticMeshComponent* Piece : MinerParts) { Piece->SetVisibility(Kind == ERDGuestKind::Miner); }
	for (UStaticMeshComponent* Piece : ColonelParts) { Piece->SetVisibility(Kind == ERDGuestKind::Colonel); }
	for (UStaticMeshComponent* Piece : DivaParts) { Piece->SetVisibility(Kind == ERDGuestKind::Diva); }
	for (UStaticMeshComponent* Piece : ChefParts) { Piece->SetVisibility(Kind == ERDGuestKind::Chef); }
}

FString ARDGhost::GuestName() const
{
	static const TCHAR* const Names[] = { TEXT("Bride"), TEXT("Miner"), TEXT("Colonel"), TEXT("Diva"), TEXT("Chef"), TEXT("Vampire"), TEXT("Pirate"), TEXT("Librarian"), TEXT("Jester"), TEXT("Magician"), TEXT("Groom") };
	return FString(bVip ? TEXT("VIP ") : TEXT("The ")) + Names[static_cast<int32>(Kind)];
}

bool ARDGhost::IsRoomReady() const
{
	if (!Room)
	{
		return false;
	}
	switch (FirstWish())
	{
	case ERDWant::RedWalls: return Room->WallColour() == ERDPaint::Red;
	case ERDWant::BlueWalls: return Room->WallColour() == ERDPaint::Blue;
	case ERDWant::GreenWalls: return Room->WallColour() == ERDPaint::Green;
	case ERDWant::Cold: return Room->IsCold();
	case ERDWant::BedMade:
	case ERDWant::Toilet:
	case ERDWant::Bath:
	{
		const ARDFixture* Chore = ARDFixture::ChoreOf(Room);
		return Chore && Chore->GetJob() == FirstWish() && Chore->IsJobDone();
	}
	default: return !Room->IsBright();
	}
}

void ARDGhost::Book(ARDRoom* InRoom, ERDWant Wish)
{
	Room = InRoom;
	Booking = Wish;
	if (ARDFixture* Chore = ARDFixture::ChoreOf(InRoom))
	{
		Chore->SetJob(IsChore(Wish) ? Wish : ERDWant::None);
	}
	ForceNetUpdate();
}

ERDWant ARDGhost::FirstWish() const
{
	if (Booking != ERDWant::None)
	{
		return Booking;
	}
	return Kind == ERDGuestKind::Bride ? ERDWant::RedWalls : Kind == ERDGuestKind::Miner ? ERDWant::Dark : Kind == ERDGuestKind::Diva ? ERDWant::GreenWalls : Kind == ERDGuestKind::Chef ? ERDWant::Cold : Kind == ERDGuestKind::Vampire ? ERDWant::Dark : Kind == ERDGuestKind::Jester ? ERDWant::RedWalls : Kind == ERDGuestKind::Librarian ? ERDWant::GreenWalls : ERDWant::BlueWalls;
}

FString ARDGhost::WantText(ERDWant What)
{
	switch (What)
	{
	case ERDWant::RedWalls: return TEXT("wants red walls");
	case ERDWant::BlueWalls: return TEXT("wants blue walls");
	case ERDWant::GreenWalls: return TEXT("wants green walls");
	case ERDWant::Dark: return TEXT("wants it dark");
	case ERDWant::Bright: return TEXT("wants the light on");
	case ERDWant::Cold: return TEXT("wants it freezing");
	case ERDWant::Warm: return TEXT("wants it warm");
	case ERDWant::Scream: return TEXT("wants to be screamed at");
	case ERDWant::Head: return TEXT("wants a missing head");
	case ERDWant::Vase: return TEXT("wants a vase");
	case ERDWant::Luggage: return TEXT("wants a purple suitcase");
	case ERDWant::Dinner: return TEXT("wants a cooked dinner");
	case ERDWant::Dance: return TEXT("wants a dance show");
	case ERDWant::Story: return TEXT("wants a bedtime story");
	case ERDWant::Hide: return TEXT("is hiding. Find them!");
	case ERDWant::Armchair: return TEXT("wants an armchair");
	case ERDWant::Colleague: return TEXT("wants staff thrown at them");
	case ERDWant::Choir: return TEXT("wants a screaming duet");
	case ERDWant::Cat: return TEXT("wants their cat back");
	case ERDWant::Wine: return TEXT("wants wine from the cellar");
	case ERDWant::Towel: return TEXT("wants a clean towel");
	case ERDWant::Dumbbell: return TEXT("wants a dumbbell");
	case ERDWant::Water: return TEXT("wants a full cup of water");
	case ERDWant::Coffee: return TEXT("wants a full cup of coffee");
	case ERDWant::Cocktail: return TEXT("wants a cocktail");
	case ERDWant::Bath: return TEXT("wants a bath");
	case ERDWant::Toilet: return TEXT("has a blocked toilet");
	case ERDWant::BedMade: return TEXT("wants the bed made");
	case ERDWant::Bats: return TEXT("has bats");
	case ERDWant::Plant: return TEXT("wants the plant fed");
	case ERDWant::Knocking: return TEXT("hears knocking");
	case ERDWant::WakeUp: return TEXT("wants a wake-up call");
	case ERDWant::Present: return TEXT("wants a present");
	case ERDWant::Photo: return TEXT("wants a photo with the staff");
	case ERDWant::Aerial: return TEXT("has no TV picture");
	case ERDWant::Coffin: return TEXT("wants their own coffin");
	case ERDWant::Seance: return TEXT("wants a seance");
	case ERDWant::PillowFight: return TEXT("wants a pillow fight");
	default: return TEXT("is happy");
	}
}

FString ARDGhost::WantHint(ERDWant What)
{
	const FString Use = URDControls::Name(ERDButton::Use);
	switch (What)
	{
	case ERDWant::RedWalls:
	case ERDWant::BlueWalls:
	case ERDWant::GreenWalls: return TEXT("Throw a paint bucket at each wall. The buckets are in the lobby.");
	case ERDWant::Dark:
	case ERDWant::Bright: return FString::Printf(TEXT("%s on the light switch by the door, outside."), *Use);
	case ERDWant::Cold:
	case ERDWant::Warm: return FString::Printf(TEXT("%s on the thermostat by the door, outside."), *Use);
	case ERDWant::Scream: return FString::Printf(TEXT("Press %s to scream%s. Three times!"), *URDControls::Name(ERDButton::Scream), URDControls::Me().bMic ? TEXT(", or shout into your microphone") : TEXT(""));
	case ERDWant::Head: return TEXT("It has rolled off somewhere. Listen for the mumbling.");
	case ERDWant::Luggage: return TEXT("The purple cases by the front door. They will not come quietly.");
	case ERDWant::Dinner: return TEXT("Fridge, pan, salt and pepper, flip it once, then a plate. The recipe is on the order list.");
	case ERDWant::Dance: return FString::Printf(TEXT("Dance! Jump with %s, right here. With friends, two of you must dance."), *URDControls::Name(ERDButton::Jump));
	case ERDWant::Story: return TEXT("Stand still in the room until the story is over. No screaming.");
	case ERDWant::Hide: return TEXT("Found them! Get closer.");
	case ERDWant::Armchair: return TEXT("There are armchairs in the bar and in the lounge upstairs. They are heavy.");
	case ERDWant::Colleague: return TEXT("Pick up a colleague and throw them at the guest. Gary will do.");
	case ERDWant::Choir: return FString::Printf(TEXT("Two of you, screaming at the same time. Press %s together."), *URDControls::Name(ERDButton::Scream));
	case ERDWant::Cat: return TEXT("It is somewhere in the hotel. Listen for the meowing.");
	case ERDWant::Wine: return TEXT("The cellar is at the bottom of the back stairs. Bottles break if you throw them hard.");
	case ERDWant::Towel: return TEXT("Clean towels are in the laundry, in the basement.");
	case ERDWant::Dumbbell: return TEXT("There are dumbbells in the gym. Lift with your knees.");
	case ERDWant::Water: return TEXT("Take a cup in the kitchen and fill it at the water dispenser. Do not jump with it.");
	case ERDWant::Coffee: return TEXT("Take a cup in the kitchen and fill it at the coffee machine. Do not jump with it.");
	case ERDWant::Cocktail: return TEXT("Take a cocktail glass at the cocktail counter in the kitchen, and pour exactly what is on the order.");
	case ERDWant::Bath: return FString::Printf(TEXT("%s on the bath to run it. Come back before it overflows."), *Use);
	case ERDWant::Toilet: return FString::Printf(TEXT("Mash %s on the toilet. Stand back at the end."), *Use);
	case ERDWant::BedMade: return FString::Printf(TEXT("%s on the bed, four times."), *Use);
	case ERDWant::Bats: return TEXT("Grab the bats and carry them out of the room. There are three.");
	case ERDWant::Plant: return TEXT("It wants raw meat from the kitchen fridge. Do not stand close without any.");
	case ERDWant::Knocking: return FString::Printf(TEXT("Follow the knocking and bang back with %s. It moves."), *Use);
	case ERDWant::WakeUp: return FString::Printf(TEXT("Wait until the bar is FULL, then scream (%s). Not before!"), *URDControls::Name(ERDButton::Scream));
	case ERDWant::Present: return TEXT("Take anything small to the wrapping table in the storage room, in the basement.");
	case ERDWant::Photo: return TEXT("Stand still in the room and smile. With friends, two of you.");
	case ERDWant::Aerial: return FString::Printf(TEXT("Turn the aerial on the TV with %s until the picture is 100%%."), *Use);
	case ERDWant::Coffin: return TEXT("The coffins are in the basement storage. Heavy. Use the lift, if you dare.");
	case ERDWant::Seance: return TEXT("Three of you, standing still in the room, very quiet.");
	case ERDWant::PillowFight: return TEXT("Pillows are in the linen cupboard upstairs. Throw them at each other, in this room.");
	default: return FString();
	}
}

FString ARDGhost::Speech() const
{
	switch (State)
	{
	case ERDGuestState::AtDesk: return bVip ? TEXT("Do you know who I AM? I was somebody!") : Kind == ERDGuestKind::Pirate ? TEXT("Arr. A room, and no questions about the parrot.") : Kind == ERDGuestKind::Vampire ? TEXT("May I come in? You have to say yes.") : Kind == ERDGuestKind::Librarian ? TEXT("I have been queueing. QUIETLY.") : TEXT("Hello? I have a booking. I have been dead for hours.");
	case ERDGuestState::Settling: return TEXT("I shall find my own way.");
	case ERDGuestState::Content: return TEXT("Mmm. Acceptable.");
	case ERDGuestState::Tantrum: return TEXT("THIS IS THE WORST HOTEL I HAVE EVER HAUNTED!");
	case ERDGuestState::Waiting: break;
	default: return FString();
	}
	switch (Want)
	{
	case ERDWant::RedWalls: return Kind == ERDGuestKind::Bride ? TEXT("I asked for a RED room. Red. Like my wedding.") : TEXT("I asked for a RED room. Do I look like I am joking?");
	case ERDWant::BlueWalls: return TEXT("These walls should be BLUE, soldier!");
	case ERDWant::GreenWalls: return TEXT("I would like it GREEN in here. Like mould.");
	case ERDWant::Dark: return TEXT("Too bright! Put that light out!");
	case ERDWant::Bright: return TEXT("I am scared of the dark. Light, please.");
	case ERDWant::Cold: return TEXT("Why is it warm? I want to see my breath. If I had any.");
	case ERDWant::Warm: return TEXT("It is freezing. I will catch my death.");
	case ERDWant::Scream: return Kind == ERDGuestKind::Diva ? TEXT("Where are my FANS? Scream for me, darling!") : TEXT("I am bored. Somebody SCREAM at me. Properly.");
	case ERDWant::Head: return Kind == ERDGuestKind::Colonel ? TEXT("I have lost my head. Fetch it, would you?") : Kind == ERDGuestKind::Chef ? TEXT("The soup needs a head in it. Do not ask whose.") : TEXT("Bring me a head. Any head.");
	case ERDWant::Vase: return TEXT("No flowers? Not even a vase? Bring me a vase.");
	case ERDWant::Luggage: return TEXT("My luggage has run off again. The purple one. It bites.");
	case ERDWant::Dance: return Kind == ERDGuestKind::Bride ? TEXT("Nobody danced at my wedding. DANCE.") : TEXT("Entertain me. Dance, little mortals.");
	case ERDWant::Story: return TEXT("I cannot sleep. Tell me a story. Stand still and do it properly.");
	case ERDWant::Hide: return TEXT("You found me? Come closer and say boo.");
	case ERDWant::Armchair: return TEXT("I have been floating for a century. I want to SIT.");
	case ERDWant::Colleague: return Kind == ERDGuestKind::Colonel ? TEXT("Fire one member of staff. At me.") : TEXT("Throw somebody at me. I want to feel something.");
	case ERDWant::Choir: return Kind == ERDGuestKind::Diva ? TEXT("A duet, darlings! Scream it TOGETHER!") : TEXT("One scream is nice. Two at once is music.");
	case ERDWant::Cat: return TEXT("Where is my cat? He is black, he is rude and he is dead.");
	case ERDWant::Wine: return Kind == ERDGuestKind::Miner ? TEXT("Bring me a bottle from down below. Mind the props.") : TEXT("Red wine. It goes straight through me.");
	case ERDWant::Towel: return Venue ? TEXT("I am dripping everywhere. TOWEL.") : TEXT("This towel was used by somebody living. Another.");
	case ERDWant::Dumbbell: return TEXT("I am wasting away. Bring me something heavy.");
	case ERDWant::Water: return TEXT("My throat is dust. Actual dust. WATER.");
	case ERDWant::Coffee: return TEXT("I have not slept in two hundred years. Coffee.");
	case ERDWant::Cocktail: return FString::Printf(TEXT("One cocktail: %s. I WILL notice."), *Order.Recipe());
	case ERDWant::Bath: return TEXT("Run me a bath. I drowned in the last one, so be careful.");
	case ERDWant::Toilet: return TEXT("Something is living in the toilet. It is not me.");
	case ERDWant::BedMade: return TEXT("Who slept in this bed? WHO?");
	case ERDWant::Bats: return TEXT("Bats! I am dead, not an animal shelter.");
	case ERDWant::Plant: return TEXT("My plant is hungry. It has started looking at people.");
	case ERDWant::Knocking: return TEXT("There is something in the walls. Make it stop.");
	case ERDWant::WakeUp: return Progress < 0.99f ? TEXT("Zzz... wake me when it is time... zzz") : TEXT("Zzz... it is time... zzz");
	case ERDWant::Present: return TEXT("It is my deathday. Did nobody get me anything?");
	case ERDWant::Photo: return TEXT("A photo for the family. Everybody look alive.");
	case ERDWant::Aerial: return TEXT("My programme is on and all I can see is snow.");
	case ERDWant::Coffin: return TEXT("I cannot sleep in a BED. Bring my coffin up.");
	case ERDWant::Seance: return TEXT("I would like to speak to the living. Three of you, please.");
	case ERDWant::PillowFight: return TEXT("I died before I ever had a pillow fight.");
	case ERDWant::Dinner: return !Order.IsEmpty() && Kind != ERDGuestKind::Chef ? FString::Printf(TEXT("I am starving. %s. Do not get it wrong."), *Order.Recipe()) : Kind == ERDGuestKind::Chef ? TEXT("Cook me something. I WILL be judging it.") : TEXT("I am starving. I have been starving since 1893.");
	default: return FString();
	}
}

float ARDGhost::PatienceLeft() const
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	return Hotel ? FMath::Max(0.0f, WantEnds - static_cast<float>(Hotel->GetServerWorldTimeSeconds())) : 0.0f;
}

void ARDGhost::SetState(ERDGuestState NewState)
{
	State = NewState;
	StateTime = 0.0f;
	ForceNetUpdate();
}

void ARDGhost::Arrive(float Delay)
{
	ArriveDelay = Delay;
	WantsDone = 0;
	Want = ERDWant::None;
	LastWant = ERDWant::None;
	Venue = nullptr;
	SetActorLocation(Door);
	Target = Door;
	SetState(ERDGuestState::Away);
}

void ARDGhost::LeaveHotel()
{
	if (Want == ERDWant::Bats) { ClearBats(); }
	Follow = ERDWant::None;
	Order = FRDDish();
	ArriveDelay = -1.0f;
	Want = ERDWant::None;
	Venue = nullptr;
	Target = Door;
	SetState(ERDGuestState::Away);
}

void ARDGhost::CheckIn()
{
	if (State == ERDGuestState::AtDesk && Room)
	{
		Target = Room->Inside(FVector(0, 110, 0));
		SetState(ERDGuestState::Settling);
	}
}

void ARDGhost::NextWant()
{
	const ARDHotel* Hotel = ARDHotel::Get(this);
	Venue = nullptr;
	const TArray<ARDRoom*> Places = Hotel->OpenAmenities();
	const ERDWant Next = Follow;
	Follow = ERDWant::None;
	const bool bLate = Kind == ERDGuestKind::Groom && Hotel->IsGroomMissing();
	if (bLate)
	{
		// Cold feet. Colder than usual.
		Want = ERDWant::Hide;
	}
	else if (Next != ERDWant::None)
	{
		Want = Next;
		ARDHotel::Get(this)->HearDealt(Want);
	}
	else if (WantsDone > 0 && !Places.IsEmpty() && FMath::FRand() < 0.35f)
	{
		// Off to the gym, the spa or the bar, with room service following.
		ARDRoom* Pick = Places[FMath::RandRange(0, Places.Num() - 1)];
		TArray<ERDWant> Orders;
		switch (Pick->GetNumber())
		{
		case ARDRoom::GymNumber: Orders = { ERDWant::Towel, ERDWant::Water, ERDWant::Dinner, ERDWant::Scream, ERDWant::Photo }; break;
		case ARDRoom::SpaNumber: Orders = { ERDWant::Towel, ERDWant::Wine, ERDWant::Vase, ERDWant::Water, ERDWant::Cocktail }; break;
		default: Orders = { ERDWant::Cocktail, ERDWant::Wine, ERDWant::Coffee, ERDWant::Head, ERDWant::Dance }; break;
		}
		if (Hotel->GetContract() == ERDContract::LightsOut)
		{
			Orders.Remove(ERDWant::Dinner);
			Orders.Remove(ERDWant::Coffee);
		}
		Orders.Remove(LastWant);
		Venue = Pick == Room ? nullptr : Pick;
		Want = ARDHotel::Get(this)->Deal(Orders, ERDWant::None);
	}
	else if (WantsDone == 0)
	{
		Want = FirstWish();
	}
	else
	{
		TArray<ERDWant> Ideas = { ERDWant::Dance, ERDWant::Story, ERDWant::Hide, ERDWant::Armchair, ERDWant::Colleague, ERDWant::Cat, ERDWant::Wine, ERDWant::Scream, ERDWant::Head, ERDWant::Vase, ERDWant::Luggage, ERDWant::Towel, Room->IsCold() ? ERDWant::Warm : ERDWant::Cold, Room->IsBright() ? ERDWant::Dark : ERDWant::Bright, ERDWant::GreenWalls,
			ERDWant::Water, ERDWant::Cocktail, ERDWant::Bats, ERDWant::Plant, ERDWant::WakeUp, ERDWant::Present, ERDWant::Photo, ERDWant::Coffin, ERDWant::PillowFight };
		if (ARDFixture::ChoreOf(Room))
		{
			Ideas.Append({ ERDWant::Bath, ERDWant::Toilet, ERDWant::BedMade, ERDWant::Knocking });
		}
		else
		{
			Ideas.Remove(ERDWant::Plant);
		}
		if (Hotel->StaffCount() > 1)
		{
			Ideas.Add(ERDWant::Choir);
		}
		if (Hotel->StaffCount() > 2)
		{
			Ideas.Add(ERDWant::Seance);
		}
		if (Hotel->Level(ERDUpgrade::Gym) > 0)
		{
			Ideas.Add(ERDWant::Dumbbell);
		}
		if (Hotel->GetContract() == ERDContract::LightsOut)
		{
			// There is no power, so do not ask for miracles.
			Ideas.Remove(ERDWant::Bright);
			Ideas.Remove(ERDWant::Dark);
		}
		else
		{
			Ideas.Append({ ERDWant::Dinner, ERDWant::Coffee });
			if (ARDFixture::ChoreOf(Room))
			{
				Ideas.Add(ERDWant::Aerial);
			}
		}
		Ideas.Remove(LastWant);
		// Nobody wants the same thing as the guest next door. There is only one head.
		for (const ARDGhost* Other : Hotel->GetGuests())
		{
			if (Other != this && Other->State == ERDGuestState::Waiting)
			{
				Ideas.Remove(Other->Want);
			}
		}
		if (Room->WallColour() == ERDPaint::Green)
		{
			Ideas.Remove(ERDWant::GreenWalls);
		}
		// Everybody has a favourite, so players learn what to expect of them.
		const ERDWant Favourite = Kind == ERDGuestKind::Diva ? (Hotel->StaffCount() > 1 && FMath::RandBool() ? ERDWant::Choir : ERDWant::Photo) : Kind == ERDGuestKind::Chef ? ERDWant::Dinner : Kind == ERDGuestKind::Bride ? ERDWant::Dance : Kind == ERDGuestKind::Miner ? ERDWant::Coffee : Kind == ERDGuestKind::Vampire ? ERDWant::Coffin : Kind == ERDGuestKind::Groom ? ERDWant::Cocktail : Kind == ERDGuestKind::Pirate ? ERDWant::Luggage : Kind == ERDGuestKind::Librarian ? ERDWant::Story : Kind == ERDGuestKind::Magician ? ERDWant::Hide : Kind == ERDGuestKind::Jester ? ERDWant::PillowFight : ERDWant::Colleague;
		Want = ARDHotel::Get(this)->Deal(Ideas, Favourite);
	}
	Begin(Want);
	WantEnds = static_cast<float>(Hotel->GetServerWorldTimeSeconds()) + FMath::Max(70.0f, 118.0f - 4.0f * Hotel->GetNight()) * Hotel->PatienceFactor() * (bVip ? 0.7f : 1.0f) * (bLate ? 1.8f : 1.0f) * (1.1f - 0.04f * Hotel->GetRating()) * (Hotel->GetTwist() == ERDTwist::FullMoon ? 0.75f : 1.0f) + 7.0f * Hotel->Level(ERDUpgrade::Pillows);
	SetState(ERDGuestState::Waiting);
}

FVector ARDGhost::HomeSpot() const
{
	return Venue ? Venue->Inside(FVector(-120 + 60 * (static_cast<int32>(Kind) % 5), 40, 0)) : Room->Inside(FVector(0, 110, 0));
}

void ARDGhost::Begin(ERDWant What)
{
	Want = What;
	LastWant = What;
	Screams = 0;
	Progress = 0.0f;
	Dancers.Reset();
	LastSinger = nullptr;
	Served = 1.0f;
	Taste.Reset();
	Target = HomeSpot();
	Order = FRDDish();
	ARDHotel* Desk = ARDHotel::Get(this);
	const int32 Night = Desk ? Desk->GetNight() : 1;
	if (What == ERDWant::Dinner)
	{
		// Easy to start with. Fussier every few nights.
		const int32 Most = Night <= 1 ? 1 : Night <= 4 ? 2 : 3;
		Order.Food = static_cast<uint8>(FMath::RandRange(1, 3));
		Order.Salt = static_cast<uint8>(FMath::RandRange(Night <= 1 ? 1 : 0, Most));
		Order.Pepper = static_cast<uint8>(FMath::RandRange(0, Most));
	}
	else if (What == ERDWant::Cocktail)
	{
		Order.Food = FRDDish::Cocktail;
		const int32 Shots = Night <= 2 ? 2 : FMath::RandRange(3, 4);
		for (int32 i = 0; i < Shots; ++i)
		{
			// Always at least two colours, or it is not a cocktail.
			const int32 Which = i == 0 ? FMath::RandRange(0, 2) : i == 1 ? (Order.A ? 1 : Order.B ? 2 : 0) : FMath::RandRange(0, 2);
			++(Which == 0 ? Order.A : Which == 1 ? Order.B : Order.Salt);
		}
	}
	else if (What == ERDWant::Water || What == ERDWant::Coffee)
	{
		Order.Food = What == ERDWant::Water ? FRDDish::Water : FRDDish::Coffee;
	}
	else if (What == ERDWant::Bats)
	{
		ClearBats();
		for (int32 i = 0; i < 3; ++i)
		{
			if (ARDProp* Bat = ARDProp::Make(GetWorld(), ERDPropKind::Bat, Where()->Inside(FVector(-80 + 80 * i, 0, 0)) + FVector(0, 0, 150), false))
			{
				Bat->Nest = Where();
			}
		}
	}
	if (ARDFixture* Chore = IsChore(What) ? ARDFixture::ChoreOf(Room) : nullptr)
	{
		// Somebody may have done it before the guest arrived.
		if (Chore->GetJob() != What || !Chore->IsJobDone() || WantsDone > 0)
		{
			Chore->SetJob(What);
		}
	}
	if (What == ERDWant::Hide)
	{
		// Somewhere far from the bedroom, on any floor.
		TArray<FVector> Spots;
		for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), Room->GetActorLocation()) > 700.0f)
			{
				Spots.Add(It->GetActorLocation() - FVector(0, 0, 25));
			}
		}
		if (!Spots.IsEmpty())
		{
			Target = Spots[FMath::RandRange(0, Spots.Num() - 1)];
		}
	}
}

bool ARDGhost::IsChore(ERDWant What)
{
	return What == ERDWant::Bath || What == ERDWant::Toilet || What == ERDWant::BedMade || What == ERDWant::Plant || What == ERDWant::Knocking || What == ERDWant::Aerial;
}

FString ARDGhost::OrderText() const
{
	return (Want == ERDWant::Dinner || Want == ERDWant::Cocktail) && !Order.IsEmpty() ? FString::Printf(TEXT("wants %s"), *Order.Recipe()) : WantText(Want);
}

void ARDGhost::ClearBats()
{
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (It->Kind == ERDPropKind::Bat && It->Nest == Where())
		{
			It->UseUp();
		}
	}
}

void ARDGhost::FeelPillow(ARDPlayer* By, const FVector& At, bool bHitSomebody)
{
	if (State != ERDGuestState::Waiting || Want != ERDWant::PillowFight || !Where()->Contains(At))
	{
		return;
	}
	Progress = FMath::Min(1.0f, Progress + (bHitSomebody ? 0.34f : 0.2f));
	ARDHotel::Noise(this, ERDNoise::Laugh, GetActorLocation());
	if (Progress > 0.99f)
	{
		Pleased(By);
	}
}

void ARDGhost::SeeJump(ARDPlayer* By)
{
	if (State != ERDGuestState::Waiting || Want != ERDWant::Dance || !Where()->Contains(By->GetActorLocation()))
	{
		return;
	}
	Dancers.Add(By);
	const int32 Needed = ARDHotel::Get(this)->StaffCount() > 1 ? 2 : 1;
	// The show cannot finish until everybody who has to dance has danced.
	Progress = FMath::Min(Progress + 1.0f / 6.0f, Dancers.Num() < Needed ? 0.67f : 1.0f);
	ARDHotel::Noise(this, ERDNoise::Grab, By->GetActorLocation());
	if (Progress > 0.99f)
	{
		Pleased(By);
	}
}

void ARDGhost::ForceWant(ERDWant What, float Seconds)
{
	Begin(What);
	WantsDone = FMath::Max(1, WantsDone);
	WantEnds = static_cast<float>(ARDHotel::Get(this)->GetServerWorldTimeSeconds()) + Seconds;
	SetState(ERDGuestState::Waiting);
}

void ARDGhost::HearScream(ARDPlayer* By, int32 Worth)
{
	if (State == ERDGuestState::Waiting && Want == ERDWant::Scream)
	{
		Screams += Worth;
		Progress = FMath::Min(1.0f, Screams / 3.0f);
		if (Screams >= 3)
		{
			Pleased(By);
		}
	}
	else if (State == ERDGuestState::Waiting && Want == ERDWant::Choir)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (LastSinger.IsValid() && LastSinger != By && Now - LastSang < 2.5)
		{
			Pleased(By);
			return;
		}
		LastSinger = By;
		LastSang = Now;
	}
	else if (State == ERDGuestState::Waiting && Want == ERDWant::WakeUp)
	{
		const bool bReady = Progress > 0.99f;
		Pleased(By, bReady ? 1.4f : 0.3f, bReady ? TEXT("Good evening. Right on time.") : TEXT("It was NOT time yet!"));
	}
	else if (State == ERDGuestState::Waiting && (Want == ERDWant::Story || Want == ERDWant::Seance))
	{
		// Well, now it is awake again.
		Progress = 0.0f;
	}
}

bool ARDGhost::IsSatisfied(ARDPlayer*& By)
{
	switch (Want)
	{
	case ERDWant::RedWalls: return Room->WallColour() == ERDPaint::Red;
	case ERDWant::BlueWalls: return Room->WallColour() == ERDPaint::Blue;
	case ERDWant::GreenWalls: return Room->WallColour() == ERDPaint::Green;
	case ERDWant::Dark: return !Room->IsBright();
	case ERDWant::Bright: return Room->IsBright();
	case ERDWant::Cold: return Room->IsCold();
	case ERDWant::Warm: return !Room->IsCold();
	case ERDWant::Head:
	case ERDWant::Vase:
	case ERDWant::Luggage:
	case ERDWant::Dinner:
	case ERDWant::Armchair:
	case ERDWant::Cat:
	case ERDWant::Wine:
	case ERDWant::Towel:
	case ERDWant::Dumbbell:
	case ERDWant::Water:
	case ERDWant::Coffee:
	case ERDWant::Cocktail:
	case ERDWant::Present:
	case ERDWant::Coffin:
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
		{
			const bool bRight = It->Kind == (Want == ERDWant::Head ? ERDPropKind::Head : Want == ERDWant::Vase ? ERDPropKind::Vase : Want == ERDWant::Dinner ? ERDPropKind::Dinner : Want == ERDWant::Armchair ? ERDPropKind::Armchair : Want == ERDWant::Cat ? ERDPropKind::Cat : Want == ERDWant::Wine ? ERDPropKind::Wine : Want == ERDWant::Towel ? ERDPropKind::Towel : Want == ERDWant::Dumbbell ? ERDPropKind::Dumbbell : Want == ERDWant::Water || Want == ERDWant::Coffee ? ERDPropKind::Cup : Want == ERDWant::Cocktail ? ERDPropKind::Glass : Want == ERDWant::Present ? ERDPropKind::Present : Want == ERDWant::Coffin ? ERDPropKind::Coffin : ERDPropKind::Luggage);
			if (bRight && Where()->Contains(It->GetActorLocation()))
			{
				const FRDDish Dish = It->Dish;
				if ((Want == ERDWant::Water || Want == ERDWant::Coffee) && (Dish.Food != Order.Food || Dish.A == 0))
				{
					continue;
				}
				if (Want == ERDWant::Cocktail && Dish.IsEmpty())
				{
					continue;
				}
				if (Want == ERDWant::Water || Want == ERDWant::Coffee)
				{
					Served = Dish.A >= 4 ? 1.3f : Dish.A == 3 ? 1.0f : 0.5f;
					Taste = Dish.A >= 4 ? TEXT("To the brim. Lovely.") : Dish.A == 3 ? TEXT("Did you drink some of this?") : TEXT("Is that all?");
				}
				else if (Want == ERDWant::Cocktail || (Want == ERDWant::Dinner && !Dish.IsEmpty()))
				{
					Served = FRDDish::Judge(Order, Dish, bVip || ARDHotel::Get(this)->GetNight() >= 4 || Kind == ERDGuestKind::Chef, Taste);
				}
				By = It->Grab->IsHeld() ? It->Grab->GetHolder() : It->Grab->LastHolder.Get();
				if (Want == ERDWant::Dinner)
				{
					ARDHotel::Get(this)->Deed(ERDDeed::Served, It->Cook.Get());
				}
				It->SendHome();
				return true;
			}
		}
		return false;
	case ERDWant::Story:
	{
		ARDPlayer* Teller = nullptr;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController() && !It->IsDead() && !It->IsTumbling() && !It->Grab->IsHeld() && It->GetVelocity().Size() < 30.0 && Where()->Contains(It->GetActorLocation()))
			{
				Teller = *It;
			}
		}
		Progress = FMath::Clamp(Progress + GetWorld()->GetDeltaSeconds() * (Teller ? 0.1f : -0.05f), 0.0f, 1.0f);
		By = Teller;
		return Teller && Progress >= 1.0f;
	}
	case ERDWant::Photo:
	case ERDWant::Seance:
	{
		const bool bPhoto = Want == ERDWant::Photo;
		int32 Still = 0;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController() && !It->IsTumbling() && !It->Grab->IsHeld() && It->GetVelocity().Size() < 30.0 && Where()->Contains(It->GetActorLocation()))
			{
				++Still;
				By = *It;
			}
		}
		const int32 Needed = FMath::Min(ARDHotel::Get(this)->StaffCount(), bPhoto ? 2 : 3);
		Progress = FMath::Clamp(Progress + GetWorld()->GetDeltaSeconds() * (Still >= Needed ? (bPhoto ? 0.34f : 0.14f) : -0.2f), 0.0f, 1.0f);
		if (Progress < 1.0f)
		{
			return false;
		}
		ARDHotel::Noise(this, bPhoto ? ERDNoise::Shutter : ERDNoise::Gong, GetActorLocation());
		Taste = bPhoto ? TEXT("Lovely. I am not in it, of course.") : TEXT("The living have nothing interesting to say. As I suspected.");
		return true;
	}
	case ERDWant::WakeUp:
		// Asleep. HearScream does the rest.
		Progress = FMath::Min(1.0f, Progress + GetWorld()->GetDeltaSeconds() / 24.0f);
		return false;
	case ERDWant::Bats:
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
		{
			if (It->Kind == ERDPropKind::Bat && !It->IsActorBeingDestroyed() && Where()->Contains(It->GetActorLocation()))
			{
				By = nullptr;
				return false;
			}
			if (It->Kind == ERDPropKind::Bat && It->Grab->IsHeld())
			{
				By = It->Grab->GetHolder();
			}
		}
		return true;
	case ERDWant::Bath:
	case ERDWant::Toilet:
	case ERDWant::BedMade:
	case ERDWant::Plant:
	case ERDWant::Knocking:
	case ERDWant::Aerial:
	{
		const ARDFixture* Chore = ARDFixture::ChoreOf(Room);
		if (Chore)
		{
			Progress = FMath::Clamp(Chore->GetAmount(), 0.0f, 1.0f);
			By = Chore->GetDoer();
		}
		return !Chore || (Chore->GetJob() == Want && Chore->IsJobDone());
	}
	case ERDWant::Hide:
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now > NextGiggle)
		{
			NextGiggle = Now + FMath::FRandRange(4.0, 6.0);
			ARDHotel::Noise(this, ERDNoise::Laugh, GetActorLocation());
		}
		if (FVector::Dist(GetActorLocation(), Target) > 20.0)
		{
			return false;
		}
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController() && !It->IsDead() && FVector::Dist(It->GetActorLocation(), GetActorLocation() + FVector(0, 0, 90)) < 190.0)
			{
				By = *It;
				return true;
			}
		}
		return false;
	}
	case ERDWant::Colleague:
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			ARDPlayer* Thrower = It->Grab->LastHolder.Get();
			if (It->IsTumbling() && Thrower && Thrower != *It && GetWorld()->GetTimeSeconds() - It->Grab->ReleasedAt < 3.0 && FVector::Dist(It->GetActorLocation(), GetActorLocation() + FVector(0, 0, 90)) < 190.0)
			{
				By = Thrower;
				return true;
			}
		}
		return false;
	default: return false;
	}
}

void ARDGhost::Pleased(ARDPlayer* By, float Worth, const FString& Verdict)
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	const FString Words = Verdict.IsEmpty() ? FString() : FString::Printf(TEXT(": \"%s\""), *Verdict);
	const ERDWant Was = Want;
	if (Worth <= 0.0f)
	{
		// That was not food. That was an insult.
		++WantsDone;
		Want = ERDWant::None;
		Hotel->Earn(-10);
		ARDHotel::Noise(this, ERDNoise::Slap, GetActorLocation());
		Hotel->Say(FString::Printf(TEXT("%s SLAPS %s%s  -$10"), *GuestName(), By ? *By->StaffName() : TEXT("the air"), *Words));
		if (By && FVector::Dist(By->GetActorLocation(), GetActorLocation()) < 900.0)
		{
			By->Knock((By->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 750.0);
		}
		Venue = nullptr;
		Target = HomeSpot();
		Progress = 0.0f;
		Rest = 9.0f;
		SetState(ERDGuestState::Content);
		return;
	}
	if (Was == ERDWant::Bath && FMath::FRand() < 0.5f)
	{
		Follow = ERDWant::Towel;
	}
	else if (Was == ERDWant::Dinner && Worth < 1.5f && FMath::FRand() < 0.4f)
	{
		Follow = ERDWant::Water;
	}
	// A bar that pours properly gets twice as much for a glass of red.
	const bool bRound = (Want == ERDWant::Wine || Want == ERDWant::Cocktail) && Hotel->Level(ERDUpgrade::Bar) > 0;
	const int32 Tip = FMath::RoundToInt((20.0f + PatienceLeft() * 0.6f) * Hotel->TipFactor() * (bVip ? 2.5f : 1.0f) * (bRound ? 2.0f : 1.0f) * Worth);
	const bool bWasHiding = Want == ERDWant::Hide;
	Venue = nullptr;
	++WantsDone;
	Target = HomeSpot();
	Progress = 0.0f;
	Hotel->Earn(Tip);
	ARDHotel::Noise(this, ERDNoise::Cash, GetActorLocation());
	Hotel->Deed(ERDDeed::PleasedGuest, By);
	Hotel->Say(FString::Printf(TEXT("%s %s%s  Tip: $%d"), *GuestName(), Worth < 0.7f ? TEXT("is not impressed") : TEXT("is pleased"), *Words, Tip));
	Hotel->WeddingNews(this, bWasHiding);
	Want = ERDWant::None;
	Rest = Follow != ERDWant::None ? 3.0f : FMath::RandRange(9.0f, 16.0f) * Hotel->RestFactor();
	SetState(ERDGuestState::Content);
}

bool ARDGhost::ClimbIntoSomebody()
{
	if (State != ERDGuestState::Content || !ARDHotel::Get(this)->Possess(this))
	{
		return false;
	}
	Want = ERDWant::None;
	SetState(ERDGuestState::Possessing);
	return true;
}

void ARDGhost::RunOutOfPatience()
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	++WantsDone;
	ClearBats();
	Want = ERDWant::None;
	Hotel->Earn(-15);
	if (Hotel->Possess(this))
	{
		SetState(ERDGuestState::Possessing);
	}
	else
	{
		Hotel->Say(FString::Printf(TEXT("%s is throwing a tantrum! %s."), *GuestName(), *Where()->Label()));
		ThrowTantrum();
		SetState(ERDGuestState::Tantrum);
	}
	Venue = nullptr;
	Target = HomeSpot();
}

void ARDGhost::ThrowTantrum()
{
	ARDHotel::Noise(this, ERDNoise::Angry, GetActorLocation());
	ARDRoom* Here = Where();
	ARDHotel::Get(this)->HearTantrum();
	Here->BreakLamp(nullptr);
	for (TActorIterator<ARDProp> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 700.0f && !It->Grab->IsHeld())
		{
			It->Grab->LastHolder = nullptr;
			It->Grab->Release(Here->GetActorRotation().RotateVector(FVector(FMath::FRandRange(-600.0f, 600.0f), FMath::FRandRange(-900.0f, 100.0f), 500.0f)));
		}
	}
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (Here->Contains(It->GetActorLocation()))
		{
			It->Knock(Here->GetActorRotation().RotateVector(FVector(0.0f, -800.0f, 200.0f)));
		}
	}
	SignatureTantrum();
}

void ARDGhost::SignatureTantrum()
{
	ARDHotel* Hotel = ARDHotel::Get(this);
	switch (Kind)
	{
	case ERDGuestKind::Bride:
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 900.0f)
			{
				It->GetPainted(static_cast<uint8>(ERDPaint::Red));
			}
		}
		Hotel->Say(TEXT("The Bride throws a bouquet of red paint. Everybody nearby caught it."));
		break;
	case ERDGuestKind::Miner:
		Hotel->SetPower(false, nullptr);
		Hotel->Say(TEXT("The Miner has decided the WHOLE hotel is too bright."));
		break;
	case ERDGuestKind::Diva:
		for (ARDRoom* Each : Hotel->GetRooms())
		{
			Each->BreakLamp(nullptr);
		}
		ARDHotel::Noise(this, ERDNoise::Scream, GetActorLocation());
		Hotel->Say(TEXT("The Diva hits a very high note. Every bedroom bulb is gone."));
		break;
	case ERDGuestKind::Chef:
		for (int32 i = 0; i < 3; ++i)
		{
			const FTransform Where(GetActorLocation() + Room->GetActorRotation().RotateVector(FVector(-45.0f + 45.0f * i, -70.0f, 130.0f)));
			if (ARDProp* Plate = GetWorld()->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Plate->Kind = ERDPropKind::Dinner;
				Plate->FinishSpawning(Where);
				Plate->Mesh->SetPhysicsLinearVelocity(Room->GetActorRotation().RotateVector(FVector(FMath::FRandRange(-250.0f, 250.0f), -900.0f, 250.0f)));
			}
		}
		Hotel->Say(TEXT("The Chef is sending the food back. By air."));
		break;
	case ERDGuestKind::Colonel:
	{
		// An order from headquarters: one unlucky colleague, wherever they are.
		TArray<ARDPlayer*> Ranks;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (It->GetController())
			{
				Ranks.Add(*It);
			}
		}
		if (!Ranks.IsEmpty())
		{
			ARDPlayer* Unlucky = Ranks[FMath::RandRange(0, Ranks.Num() - 1)];
			Unlucky->Knock(FVector(FMath::FRandRange(-500.0f, 500.0f), FMath::FRandRange(-500.0f, 500.0f), 450.0f));
			Hotel->Say(FString::Printf(TEXT("The Colonel orders artillery on %s."), *Unlucky->StaffName()));
		}
		break;
	}
	case ERDGuestKind::Vampire:
	case ERDGuestKind::Pirate:
	{
		const bool bBoiler = Kind == ERDGuestKind::Vampire;
		int32 Left = bBoiler ? 1 : 3;
		for (TActorIterator<ARDFixture> It(GetWorld()); It && Left > 0; ++It)
		{
			if (It->Kind == (bBoiler ? ERDFixtureKind::Boiler : ERDFixtureKind::Pipe) && !It->IsBroken())
			{
				It->Break(nullptr);
				--Left;
			}
		}
		Hotel->Say(bBoiler ? TEXT("The Vampire has drained the boiler. It was warm, and it was right there.") : TEXT("The Pirate wants to be at sea. The pipes burst on three sides."));
		break;
	}
	case ERDGuestKind::Librarian:
		Hotel->Earn(-40);
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 700.0f)
			{
				It->Knock((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 500.0);
			}
		}
		Hotel->Say(TEXT("The Librarian says SHHH. Late fee for a book borrowed in 1911: $40."));
		break;
	case ERDGuestKind::Jester:
		for (int32 i = 0; i < 5; ++i)
		{
			Hotel->LoosenPlank(nullptr);
		}
		Hotel->Say(TEXT("The Jester has been at the floorboards. All of them. Walk carefully."));
		break;
	case ERDGuestKind::Magician:
	{
		// Nothing up his sleeve. Everybody ends up where the next person was.
		TArray<ARDPlayer*> Crowd;
		TArray<FVector> Spots;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (!It->Grab->IsHeld())
			{
				Crowd.Add(*It);
				Spots.Add(It->GetActorLocation());
			}
		}
		for (int32 i = 0; Crowd.Num() > 1 && i < Crowd.Num(); ++i)
		{
			Crowd[i]->TeleportTo(Spots[(i + 1) % Spots.Num()] + FVector(0, 0, 4), Crowd[i]->GetActorRotation(), false, true);
		}
		ARDHotel::Noise(this, ERDNoise::PowerUp, GetActorLocation());
		Hotel->Say(TEXT("The Magician waves his wand. Is this where you were standing?"));
		break;
	}
	case ERDGuestKind::Groom:
		for (int32 i = 0; i < 8; ++i)
		{
			const FTransform At(GetActorLocation() + FVector(-60.0f + 40.0f * (i % 4), -20.0f + 40.0f * (i / 4), 140.0f));
			if (ARDProp* Gift = GetWorld()->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Gift->Kind = ERDPropKind::Duck;
				Gift->FinishSpawning(At);
				Gift->Mesh->SetPhysicsLinearVelocity(FVector(FMath::FRandRange(-500.0f, 500.0f), FMath::FRandRange(-500.0f, 500.0f), 350.0f));
			}
		}
		Hotel->Say(TEXT("The Groom is returning the wedding presents. They were all ducks."));
		break;
	default: break;
	}
}

void ARDGhost::ReturnFrom(const FVector& Where, bool bCured)
{
	SetActorLocation(Where);
	Target = Room->Inside(FVector(0, 110, 0));
	Rest = bCured ? 20.0f : 10.0f;
	SetState(ERDGuestState::Content);
}

void ARDGhost::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSeen = State != ERDGuestState::Possessing && !(State == ERDGuestState::Away && FVector::Dist(GetActorLocation(), Door) < 60.0f);
	Look->SetVisibility(bSeen, false);
	SetActorHiddenInGame(!bSeen);
	const float Shake = State == ERDGuestState::Tantrum ? 14.0f * FMath::Sin(Now * 50.0) : 0.0f;
	const FVector Bob(Shake, 0.0f, 12.0f * FMath::Sin(Now * 1.8 + GetUniqueID()) + 14.0f);
	const FVector Wanted = GetActorLocation() + Bob;
	Look->SetWorldLocation(FVector::Dist(Look->GetComponentLocation(), Wanted) > 1500.0f ? Wanted : FMath::VInterpTo(Look->GetComponentLocation(), Wanted, DeltaSeconds, 8.0f));

	if (ShownKind != Kind)
	{
		DressUp();
	}
	// The Colonel only has a head when somebody has just brought it back.
	const bool bHead = Kind != ERDGuestKind::Colonel || (State == ERDGuestState::Content && LastWant == ERDWant::Head);
	Head->SetVisibility(bHead);
	for (UStaticMeshComponent* Piece : Face) { Piece->SetVisibility(bHead); }

	// Look at the nearest member of staff.
	const ARDPlayer* Nearest = nullptr;
	for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
	{
		if (!Nearest || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FVector::DistSquared(Nearest->GetActorLocation(), GetActorLocation()))
		{
			Nearest = *It;
		}
	}
	if (Nearest)
	{
		const FRotator Facing(0.0f, (Nearest->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.0f);
		Look->SetWorldRotation(FMath::RInterpTo(Look->GetComponentRotation(), Facing, DeltaSeconds, 3.0f));
	}

	if (State == ERDGuestState::Waiting && Want == ERDWant::Story && Room && Now > NextFlicker)
	{
		// It is that sort of story.
		NextFlicker = Now + FMath::FRandRange(1.5, 3.5);
		Room->Flicker(0.4f);
	}

	if (!HasAuthority() || !Room)
	{
		return;
	}
	StateTime += DeltaSeconds;
	SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Target, DeltaSeconds, State == ERDGuestState::AtDesk || State == ERDGuestState::Away ? 260.0f : FMath::Max(330.0f, static_cast<float>(FVector::Dist(GetActorLocation(), Target)) * 0.35f)));
	ARDHotel* Hotel = ARDHotel::Get(this);
	if (!Hotel || Hotel->GetPhase() != ERDPhase::Night)
	{
		return;
	}
	switch (State)
	{
	case ERDGuestState::Away:
		if (ArriveDelay >= 0.0f && StateTime > ArriveDelay)
		{
			// The desk spots are just inside the front door, one per guest.
			Target = Door + FVector(-1480.0f, 0.0f, 0.0f);
			SetState(ERDGuestState::AtDesk);
			ARDHotel::Noise(this, ERDNoise::Moan, Target);
			Hotel->Say(FString::Printf(TEXT("%s is at reception"), *GuestName()));
		}
		break;
	case ERDGuestState::AtDesk:
		if (StateTime > 30.0f)
		{
			Hotel->Earn(-10);
			Hotel->Say(FString::Printf(TEXT("Nobody checked in %s. They are not amused."), *GuestName()));
			CheckIn();
		}
		break;
	case ERDGuestState::Settling:
		if (FVector::Dist(GetActorLocation(), Target) < 5.0f)
		{
			NextWant();
		}
		break;
	case ERDGuestState::Waiting:
	{
		ARDPlayer* By = nullptr;
		if (StateTime > 1.5f && IsSatisfied(By))
		{
			Pleased(By, Served, Taste);
		}
		else if (PatienceLeft() <= 0.0f)
		{
			RunOutOfPatience();
		}
		break;
	}
	case ERDGuestState::Content:
		if (StateTime > Rest && FVector::Dist(GetActorLocation(), Target) < 5.0f)
		{
			NextWant();
		}
		break;
	case ERDGuestState::Tantrum:
		if (StateTime > 4.0f)
		{
			Rest = 8.0f;
			SetState(ERDGuestState::Content);
		}
		break;
	default: break;
	}
}
