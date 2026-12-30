#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDArt.h"
#include "RDRoom.h"
#include "RDGhost.generated.h"

class ARDPlayer;

UENUM(BlueprintType)
enum class ERDGuestKind : uint8 { Bride, Miner, Colonel, Diva, Chef, Vampire, Pirate, Librarian, Jester, Magician, Groom };

UENUM(BlueprintType)
enum class ERDGuestState : uint8 { Away, AtDesk, Settling, Waiting, Content, Possessing, Tantrum };

UENUM(BlueprintType)
enum class ERDWant : uint8 { None, RedWalls, BlueWalls, GreenWalls, Dark, Bright, Cold, Warm, Scream, Head, Vase, Luggage, Dinner, Dance, Story, Hide, Armchair, Colleague, Choir, Cat, Wine, Towel, Dumbbell, Water, Coffee, Cocktail, Bath, Toilet, BedMade, Bats, Plant, Knocking, WakeUp, Present, Photo, Aerial, Coffin, Seance, PillowFight, Count };

/** A guest. Floats through walls, wants things, and gets into people when ignored. */
UCLASS()
class ROOMDISSERVICE_API ARDGhost : public AActor
{
	GENERATED_BODY()

public:
	ARDGhost();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	FString GuestName() const;
	/** What it says right now, in its own words. */
	FString Speech() const;
	/** The same wish in plain words, for the order list. */
	/** How to do it, for somebody standing in the room. Empty if it is obvious. */
	static FString WantHint(ERDWant What);
	static FString WantText(ERDWant What);
	/** The wish with the recipe, for the order list. */
	FString OrderText() const;
	const FRDDish& GetOrder() const { return Order; }
	void SetOrder(const FRDDish& New) { Order = New; ForceNetUpdate(); }
	/** Host only: a pillow landed near here. */
	void FeelPillow(ARDPlayer* By, const FVector& At, bool bHitSomebody);
	/** Wishes that are done at the thing itself: the bath, the toilet and so on. */
	static bool IsChore(ERDWant What);
	ERDGuestState GetState() const { return State; }
	ERDWant GetWant() const { return Want; }
	ERDWant FirstWish() const;
	/** Is the room already the way this guest wants to find it? */
	bool IsRoomReady() const;
	/** Host only: tonight's room and first wish. None means the usual one for this guest. */
	void Book(ARDRoom* InRoom, ERDWant Wish);
	/** Host only: which ghost turns up tonight. */
	void BecomeKind(ERDGuestKind NewKind) { Kind = NewKind; ForceNetUpdate(); }
	/** The ghost this guest was on the map, and is again on every first night. */
	ERDGuestKind UsualKind() const { return FirstKind; }
	ERDGuestKind GetKind() const { return Kind; }
	float PatienceLeft() const;
	ARDRoom* GetRoom() const { return Room; }
	/** Where it is waiting: its own room, or the gym, the spa or the bar. */
	ARDRoom* Where() const { return Venue ? Venue.Get() : Room.Get(); }
	/** Host only: very important, very impatient, very rich. */
	void SetVip(bool bNew) { bVip = bNew; ForceNetUpdate(); }
	bool IsVip() const { return bVip; }
	/** For tests. */
	void SendTo(ARDRoom* NewVenue) { Venue = NewVenue; ForceNetUpdate(); }

	// Host only.
	void Arrive(float Delay);
	void CheckIn();
	/** Somebody jumped near us. Counts as dancing. */
	void SeeJump(ARDPlayer* By);
	/** 0 to 1, for wishes that take a while. */
	float GetProgress() const { return Progress; }
	bool IsHiding() const { return State == ERDGuestState::Waiting && Want == ERDWant::Hide; }
	void HearScream(ARDPlayer* By, int32 Worth = 1);
	void LeaveHotel();
	/** Comes back out of somebody. */
	void ReturnFrom(const FVector& Where, bool bCured);
	/** Possess a member of staff out of pure boredom. False if this guest is busy or nobody is free. */
	bool ClimbIntoSomebody();
	/** Host only. */
	void ThrowTantrum();
	void ForceWant(ERDWant What, float Seconds);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") ERDGuestKind Kind = ERDGuestKind::Bride;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Room") TObjectPtr<ARDRoom> Room;

private:
	void SetState(ERDGuestState NewState);
	void NextWant();
	/** Sets everything up for a new wish. */
	void Begin(ERDWant What);
	FVector HomeSpot() const;
	/** Worth is how well it was done. 0 is an insult, and somebody gets slapped for it. */
	void Pleased(ARDPlayer* By, float Worth = 1.0f, const FString& Verdict = FString());
	UPROPERTY(Replicated) FRDDish Order;
	/** What it wants straight after this. */
	ERDWant Follow = ERDWant::None;
	float Served = 1.0f;
	FString Taste;
	void ClearBats();
	void RunOutOfPatience();
	bool IsSatisfied(ARDPlayer*& By);
	/** What this ghost in particular does when furious, on top of the usual. */
	void SignatureTantrum();
	class UStaticMeshComponent* Part(const TCHAR* Name, class UStaticMesh* Shape, const FVector& At, const FVector& Size, const FLinearColor& Colour, bool bSolid = false);

	UPROPERTY() TObjectPtr<USceneComponent> Look;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TArray<FLinearColor> Colours;
	TArray<bool> Solid;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Face;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BrideParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MinerParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ColonelParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> DivaParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ChefParts;
	/** The clothes of the newer guests, and who wears each piece. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Costume;
	TArray<ERDGuestKind> CostumeOf;
	void DressUp();
	ERDGuestKind FirstKind = ERDGuestKind::Bride;
	ERDGuestKind ShownKind = ERDGuestKind::Bride;
	UPROPERTY() TObjectPtr<class UMaterialInterface> GhostPaint;
	UPROPERTY() TObjectPtr<UMaterialInterface> SolidPaint;

	UPROPERTY(Replicated) ERDGuestState State = ERDGuestState::Away;
	UPROPERTY(Replicated) ERDWant Want = ERDWant::None;
	UPROPERTY(Replicated) ERDWant Booking = ERDWant::None;
	UPROPERTY(Replicated) float WantEnds = 0.0f;

	UPROPERTY(Replicated) float Progress = 0.0f;
	UPROPERTY(Replicated) TObjectPtr<ARDRoom> Venue;
	UPROPERTY(Replicated) bool bVip = false;
	TSet<TWeakObjectPtr<ARDPlayer>> Dancers;
	TWeakObjectPtr<ARDPlayer> LastSinger;
	double LastSang = -100.0;
	double NextGiggle = 0.0;
	double NextFlicker = 0.0;

	FVector Target = FVector::ZeroVector;
	float StateTime = 0.0f;
	/** Below 0 means not booked tonight. */
	float ArriveDelay = -1.0f;
	float Rest = 0.0f;
	int32 Screams = 0;
	int32 WantsDone = 0;
	ERDWant LastWant = ERDWant::None;
	FVector Door = FVector::ZeroVector;
};
