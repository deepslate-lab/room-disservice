#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/SaveGame.h"
#include "RDHotel.generated.h"

class ARDGhost;
class ARDPlayer;
class ARDRoom;
enum class ERDWant : uint8;

UENUM()
enum class ERDPhase : uint8 { None, Prep, Night, Morning, Lobby };

/** Things people do that the hotel remembers, for reviews and for a possessed player's secret job. */
enum class ERDDeed : uint8 { BrokeLight, CutPower, ThrewColleague, PaintedColleague, PaintedRoom, PleasedGuest, WashedInnocent, CuredColleague, Sabotage, LoosenedPipe, LoosenedBoiler, FlippedSwitch, Repaired, LoosenedPlank, OrderedRubbish, UnpluggedCamera, Tripped, Cooked, Served, Died, Accused, Count };

UENUM()
enum class ERDNoise : uint8 { Scream, Throw, Grab, Thud, Glass, Bell, Splat, Cash, PowerDown, PowerUp, Click, Laugh, Moan, Wash, Angry, Drone, Mumble, Meow, Burst, Creak, Honk, Boom, Quack, Gong, Hum, Hammer, Sizzle, Shake, Pour, Flush, Squeak, Knock, Breath, Step, Zap, Slap, Shutter, Ding, Chew, Count };

/** Things the hotel can buy. Each has up to three levels. */
UENUM(BlueprintType)
enum class ERDUpgrade : uint8 { Coffee, Pillows, Generator, Gym, Glasses, Rooms, Spa, Bar, Cameras, Count };

/** Things to order on the reception computer. They land outside the front door. */
UENUM()
enum class ERDGoods : uint8 { Bulbs, CheapBulbs, Food, CheapFood, Ducks, Count };

/** A risky deal for one night, chosen while the hotel is closed. */
UENUM()
enum class ERDContract : uint8 { None, LightsOut, FullHouse, CursedFloors, DryHouse, NoCoffee, Count };

/** Something extra to aim for tonight. */
UENUM()
enum class ERDGoal : uint8 { None, NobodyDies, NoBrokenLamps, NoTantrums, FewTrips, NoThrowing, BigTips, Count };

UENUM()
enum class ERDBigNight : uint8 { None, Wedding, Vip };

/** Something odd about tonight, from the second night on. */
UENUM()
enum class ERDTwist : uint8 { None, FullMoon, LowGravity, WaxedFloors, BadWiring, Count };

/** What the host's computer remembers between sessions. */
UCLASS()
class ROOMDISSERVICE_API URDSavedHotel : public USaveGame
{
	GENERATED_BODY()

public:
	/** The night to play next. */
	UPROPERTY() int32 Night = 1;
	UPROPERTY() int32 Money = 0;
	UPROPERTY() TArray<uint8> Levels;
	UPROPERTY() int32 Bulbs = 4;
	UPROPERTY() int32 CheapBulbs = 0;
	UPROPERTY() int32 Meals = 4;
	UPROPERTY() int32 CheapMeals = 0;
	UPROPERTY() float Rating = 2.5f;
	/** Lobby records and who holds them. */
	UPROPERTY() TArray<int32> Records;
	UPROPERTY() TArray<FString> Holders;
	/** These two survive a bankruptcy. */
	UPROPERTY() int32 KeyPieces = 0;
	UPROPERTY() bool bSecretOpen = false;
};

/** Runs the night: the clock, the money, the power and the morning reviews. Does nothing on maps without guests. */
UCLASS()
class ROOMDISSERVICE_API ARDHotel : public AGameStateBase
{
	GENERATED_BODY()

public:
	ARDHotel();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static ARDHotel* Get(const UObject* Near);

	/** Host only: everybody hears this from that place. */
	static void Noise(const UObject* Near, ERDNoise What, const FVector& Where);

	bool IsOpen() const { return Phase != ERDPhase::None; }
	ERDPhase GetPhase() const { return Phase; }
	float TimeLeft() const { return FMath::Max(0.0f, PhaseEnds - GetServerWorldTimeSeconds()); }
	int32 GetMoney() const { return Money; }
	int32 GetNight() const { return Night; }
	/** Between shifts: the sign on the door says closed, and people fool around. */
	bool IsLobby() const { return Phase == ERDPhase::Lobby; }
	/** The night we are in, or the one that comes next. */
	int32 ShownNight() const { return IsLobby() ? Night + 1 : Night; }
	/** Seconds until the sign on the door takes effect, or below 0. */
	float Countdown() const { return OpensAt > 0.0f ? FMath::Max(0.0f, OpensAt - static_cast<float>(GetServerWorldTimeSeconds())) : -1.0f; }
	static constexpr float SignTime = 5.0f;
	/** Is this a place where nobody should be right now? */
	bool IsOffLimits(const FVector& Where) const;
	/** Just looking round: everything is open, no clock runs and nothing is saved. */
	static bool IsWalk();
	bool HasPower() const { return bPower; }
	bool IsBoilerDead() const { return bBoilerDead; }
	/** Is somebody standing here in the water of a burst pipe? */
	bool IsWet(const FVector& Feet) const;
	int32 GetRent() const;
	int32 StaffCount() const { return FMath::Max(1, PlayerArray.Num()); }
	// Fewer people get more patient guests with longer breaks. Tuned with Balance/simulate.py.
	float PatienceFactor() const { return StaffCount() == 1 ? 2.3f : StaffCount() == 2 ? 1.45f : StaffCount() == 3 ? 1.2f : StaffCount() == 4 ? 1.1f : 1.0f; }
	/** With more guests than a team this size usually gets, each of them rests longer between wishes. */
	float RestFactor() const
	{
		const int32 Usual = 3 + (StaffCount() >= 4) + (StaffCount() >= 6);
		const float Calm = 1.0f + static_cast<float>(FMath::Max(0, Guests.Num() - Usual)) / Usual;
		return Calm * (StaffCount() == 1 ? 2.8f : StaffCount() == 2 ? 1.7f : FMath::Max(0.3f, 1.45f - 0.17f * (StaffCount() - 1)));
	}
	bool IsBankrupt() const { return bBankrupt; }
	ERDTwist GetTwist() const { return Twist; }
	static FString TwistText(ERDTwist What);
	int32 Level(ERDUpgrade What) const { return Levels.IsValidIndex(static_cast<int32>(What)) ? Levels[static_cast<int32>(What)] : 0; }
	int32 Price(ERDUpgrade What) const;
	static FString UpgradeText(ERDUpgrade What);
	static constexpr int32 TopLevel = 3;
	/** There are only so many rooms to open. */
	static int32 Highest(ERDUpgrade What) { return What == ERDUpgrade::Rooms ? 2 : What >= ERDUpgrade::Spa ? 1 : TopLevel; }
	/** More staff and more open rooms mean more guests. */
	int32 GuestsTonight() const;
	int32 RoomsOpen() const;
	// ---- Version 4: orders, contracts, goals, stars, meetings and secrets
	static FString GoodsText(ERDGoods What);
	static FString GoodsNote(ERDGoods What);
	static int32 GoodsPrice(ERDGoods What);
	static FString UpgradeName(ERDUpgrade What);
	static FString ContractName(ERDContract What);
	static FString ContractText(ERDContract What);
	/** What a contract does to tips. */
	static float ContractPay(ERDContract What);
	FString GoalText() const;
	int32 GoalReward() const { return 90 + 15 * FMath::Min(Night, 10); }
	ERDContract GetContract() const { return Contract; }
	ERDGoal GetGoal() const { return Goal; }
	ERDBigNight GetBigNight() const { return BigNight; }
	/** 1 to 5. Better hotels get richer, fussier guests. */
	float GetRating() const { return Rating; }
	/** Everything that changes how much a tip is worth. */
	float TipFactor() const;
	int32 GetMeals() const { return Meals + CheapMeals; }
	int32 CountBulbs() const;
	/** How many deliveries are still on the road. */
	int32 OnTheWay() const { return Expected; }
	int32 ReviveFee() const { return 50 + 10 * FMath::Clamp(Night, 1, 10); }
	int32 GetReportNumber() const { return ReportNumber; }
	const TArray<FString>& GetAwards() const { return Awards; }
	ARDPlayer* GetBest() const { return Best; }
	ARDPlayer* GetWorst() const { return Worst; }
	bool IsMeeting() const { return MeetingEnds > 0.0f; }
	int32 GetMeetingNumber() const { return MeetingNumber; }
	float MeetingLeft() const { return FMath::Max(0.0f, MeetingEnds - static_cast<float>(GetServerWorldTimeSeconds())); }
	static constexpr float MeetingTime = 35.0f;
	/** The normal ones always outnumber the possessed ones. */
	int32 MaxPossessed() const { return StaffCount() <= 4 ? 1 : StaffCount() <= 6 ? 2 : 3; }
	int32 GetKeyPieces() const { return KeyPieces; }
	bool IsSecretOpen() const { return bSecretOpen; }
	static constexpr int32 KeysNeeded = 4;
	const TArray<TObjectPtr<ARDRoom>>& GetAmenities() const { return Amenities; }
	/** The gym, spa and bar that have been bought. */
	TArray<ARDRoom*> OpenAmenities() const;
	bool IsWashingOff() const { return Contract == ERDContract::DryHouse && Phase == ERDPhase::Night; }
	const TArray<FString>& GetReviews() const { return Reviews; }
	const FString& GetNews() const { return News; }
	bool IsNewsFresh() const { return GetServerWorldTimeSeconds() < NewsUntil; }
	const TArray<TObjectPtr<ARDGhost>>& GetGuests() const { return Guests; }
	/** Host only. */
	class ARDStalker* GetStalker() const { return Stalker; }
	ARDStalker* GetTwin() const { return Twin; }
	const TArray<TObjectPtr<ARDRoom>>& GetRooms() const { return Rooms; }
	ARDRoom* RoomAt(const FVector& Point) const;

	// ---- Version 5, in RDHotelMore.cpp
	/** A second stove for a big team or a big hotel. */
	bool HasSecondStove() const { return StaffCount() >= 4 || Level(ERDUpgrade::Rooms) > 0; }
	bool IsRacing() const { return RaceFrom > 0.0f; }
	FString ScoreText() const;
	/** The lobby game that is running right now, in one line. */
	FString GameText() const;
	/** Where the delivery truck is. Below 0 is not here. */
	float TruckAge() const { return TruckFrom > 0.0f ? static_cast<float>(GetServerWorldTimeSeconds()) - TruckFrom : -1.0f; }
	static const FVector& Porch();
	static const FVector& Desk();
	static const FVector& FrontDoor();
	/** How far the hotel's lights have failed, from 0 to 1. */
	float Failing() const;
	static constexpr int32 RacePosts = 5;
	static FVector RacePost(int32 Index);
	enum { Bowling, Whacking, Racing, Painting, Records_ };

	// Everything below is for the host only.
	/** Deals wishes like cards: nothing comes round again until the rest have had a turn. */
	ERDWant Deal(const TArray<ERDWant>& Ideas, ERDWant Favourite);
	void HearDealt(ERDWant What);
	int32 TimesDealt(ERDWant What) const { return Dealt.FindRef(static_cast<uint8>(What)); }
	void ReturnMeal(bool bCheap) { ++(bCheap ? CheapMeals : Meals); }
	void WhackGhost(class ARDFixture* Hole, ARDPlayer* Who);
	void StartRace(ARDPlayer* Who);
	void HitTarget(class ARDProp* With, ARDPlayer* Who);
	void SetRecord(int32 Game, int32 Score, const FString& Who, bool bLowWins);
	/** For tests. */
	void StartFailing() { FailFrom = static_cast<float>(GetServerWorldTimeSeconds()); }
	void StartPhase(ERDPhase NewPhase);
	/** The desk bell: skips the rest of the preparation, or the reviews. */
	void RingBell(ARDPlayer* By);
	/** Turns the sign on the front door. Turning it back in time cancels. */
	void FlipSign(ARDPlayer* By);
	void PunchedGary();
	void Earn(int32 Amount);
	void Buy(ERDUpgrade What, ARDPlayer* Who);
	void SetTwist(ERDTwist What) { Twist = What; }
	/** For tests: jumps to well past midnight, as if nobody had been possessed yet. */
	void SkipToLate() { PhaseEnds = GetServerWorldTimeSeconds() + NightTime * 0.4f; bPossessionSeen = false; }
	void Say(const FString& Text);
	void Deed(ERDDeed What, ARDPlayer* Who);
	void SetPower(bool bOn, ARDPlayer* Who);
	/** Something broke or was mended. */
	void BreakdownsChanged();
	/** Breaks something at random, unless enough is broken already. */
	void BreakSomething();
	int32 CountBroken() const;
	/** An angry guest climbs into somebody. Returns false if there is nobody free. */
	bool Possess(ARDGhost* Ghost);
	void EndPossession(ARDPlayer* Who, bool bCured);

	static constexpr float PrepTime = 100.0f;
	static constexpr float NightTime = 360.0f;
	/** Only for robots. People stay until somebody rings the bell. */
	static constexpr float RobotMorning = 15.0f;

	// Host only, version 4.
	void Order(ERDGoods What, ARDPlayer* Who);
	void Sign(ERDContract What, ARDPlayer* Who);
	/** 99 is nobody. */
	void Vote(ARDPlayer* Who, uint8 Number);
	void CallMeeting(ARDPlayer* Who);
	/** Takes one meal out of the larder. False if it is empty. */
	bool TakeMeal(bool& bCheap);
	/** Puts a box of food away. */
	void StoreFood(class ARDProp* Box, ARDPlayer* Who);
	void FoundKey(ARDProp* Piece, ARDPlayer* Who);
	void HearTantrum() { ++Tantrums; }
	void HearLampBreak() { ++LampsBroken; }
	void HearDeath(ARDPlayer* Who) { ++Deaths; Deed(ERDDeed::Died, Who); }
	/** The wedding: the groom has cold feet, and the bride is counting. */
	bool IsGroomMissing() const { return BigNight == ERDBigNight::Wedding && !bGroomFound; }
	void WeddingNews(ARDGhost* Guest, bool bWasHiding);
	/** For tests. */
	void SetNight(int32 NewNight) { Night = NewNight; }
	void SetRating(float NewRating) { Rating = NewRating; }
	void SetUpgrade(ERDUpgrade What, int32 NewLevel) { Levels[static_cast<int32>(What)] = static_cast<uint8>(NewLevel); }
	void SetMoney(int32 NewMoney) { Money = NewMoney; }
	void SetStock(int32 NewMeals, int32 NewCheap) { Meals = NewMeals; CheapMeals = NewCheap; }
	void SetGoal(ERDGoal What) { Goal = What; }
	void SetContract(ERDContract What) { Contract = What; }
	void Judge();
	void InspectNow();
	class ARDFixture* LoosenPlank(ARDPlayer* By);
	int32 CountLoosePlanks() const;

private:
	void TickMore();
	void TickGames();
	void TickScares();
	TMap<uint8, int32> Dealt;
	UPROPERTY(Replicated) TArray<int32> Records;
	UPROPERTY(Replicated) TArray<FString> Holders;
	UPROPERTY(Replicated) float TruckFrom = 0.0f;
	UPROPERTY(Replicated) float FailFrom = 0.0f;
	UPROPERTY(Replicated) float RaceFrom = 0.0f;
	UPROPERTY(Replicated) uint8 RaceNext = 0;
	UPROPERTY(Replicated) FString GameNow;
	TWeakObjectPtr<ARDPlayer> Racer;
	TWeakObjectPtr<ARDPlayer> Whacker;
	UPROPERTY() TArray<TObjectPtr<class ARDFixture>> Holes;
	double WhackUntil = 0.0;
	double NextGhost = 0.0;
	int32 Whacks = 0;
	double PinsFellAt = 0.0;
	/** Pins that wobble over just after being set up are stood up again, and nobody gets points for them. */
	double PinsSetAt = -100.0;
	double PinsFixAt = 0.0;
	double NextScare = 0.0;
	int32 Scares = 0;
	bool bLightsHidden = false;
	void ShowLights();
	UFUNCTION() void OnRep_Power();
	UFUNCTION(NetMulticast, Unreliable) void AllHear(ERDNoise What, FVector_NetQuantize Where);
	class USoundBase* Find(ERDNoise What);
	/** Picks the tune for the moment and keeps the volume as the player set it. */
	void PlayMusic(float DeltaSeconds);
	UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Tunes;
	TArray<float> TuneLoudness;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Sounds;
	UPROPERTY() TObjectPtr<class USoundAttenuation> Fade;
	void WriteReviews();
	void TakeBookings();
	/** Books as many guests as there should be, keeping the ones already on the list. */
	void FillBookings();
	/** Every ghost there is. Guests only has tonight's. */
	UPROPERTY() TArray<TObjectPtr<ARDGhost>> Everybody;
	void SaveHotel(int32 NextNight) const;
	void NewOwners();
	void ShooStragglers();
	void LoadHotel();
	void ResetHotel();
	TArray<ARDPlayer*> Staff() const;

	UPROPERTY(Replicated) ERDPhase Phase = ERDPhase::None;
	UPROPERTY(Replicated) float PhaseEnds = 0.0f;
	UPROPERTY(Replicated) float OpensAt = 0.0f;
	double PhaseBegan = 0.0;
	double NextShoo = 0.0;
	int32 LastBeep = 0;
	int32 Punches = 0;
	UPROPERTY(Replicated) int32 Money = 0;
	UPROPERTY(Replicated) int32 Night = 0;
	UPROPERTY(Replicated) TArray<uint8> Levels;
	UPROPERTY(Replicated) ERDTwist Twist = ERDTwist::None;
	UPROPERTY(Replicated) bool bBankrupt = false;
	UPROPERTY(ReplicatedUsing = OnRep_Power) bool bPower = true;
	UPROPERTY(Replicated) bool bBoilerDead = false;
	/** Where the puddles are. */
	UPROPERTY(Replicated) TArray<FVector_NetQuantize> Puddles;
	UPROPERTY() TArray<TObjectPtr<class ARDFixture>> Breakable;
	double NextBreakdown = 0.0;
	UPROPERTY(Replicated) TArray<FString> Reviews;
	UPROPERTY(Replicated) FString News;
	UPROPERTY(Replicated) float NewsUntil = 0.0f;
	UPROPERTY(Replicated) TArray<TObjectPtr<ARDGhost>> Guests;
	UPROPERTY(Replicated) TArray<TObjectPtr<ARDRoom>> Rooms;
	UPROPERTY(Replicated) TArray<TObjectPtr<ARDRoom>> Amenities;

	UPROPERTY(Replicated) ERDContract Contract = ERDContract::None;
	UPROPERTY(Replicated) ERDGoal Goal = ERDGoal::None;
	UPROPERTY(Replicated) ERDBigNight BigNight = ERDBigNight::None;
	UPROPERTY(Replicated) float Rating = 2.5f;
	UPROPERTY(Replicated) int32 Meals = 4;
	UPROPERTY(Replicated) int32 CheapMeals = 0;
	UPROPERTY(Replicated) int32 Expected = 0;
	UPROPERTY(Replicated) int32 ReportNumber = 0;
	UPROPERTY(Replicated) TArray<FString> Awards;
	UPROPERTY(Replicated) TObjectPtr<ARDPlayer> Best;
	UPROPERTY(Replicated) TObjectPtr<ARDPlayer> Worst;
	UPROPERTY(Replicated) float MeetingEnds = 0.0f;
	UPROPERTY(Replicated) int32 MeetingNumber = 0;
	UPROPERTY(Replicated) int32 KeyPieces = 0;
	UPROPERTY(Replicated) bool bSecretOpen = false;
	struct FDelivery { ERDGoods What; double At; };
	TArray<FDelivery> Deliveries;
	/** The shelf in the basement where bulbs live. */
	TArray<FTransform> BulbSpots;
	UPROPERTY() TArray<TObjectPtr<class ARDFixture>> Planks;
	TMap<TWeakObjectPtr<ARDPlayer>, double> TripAgain;
	double NextPlank = 0.0;
	double NextCreak = 0.0;
	bool bMeetingHeld = false;
	bool bGroomFound = false;
	bool bMarried = false;
	int32 WeddingJoy = 0;
	int32 Tantrums = 0;
	int32 LampsBroken = 0;
	int32 Deaths = 0;
	int32 Trips = 0;
	int32 Throws = 0;
	int32 InspectorStage = 0;
	void BeginPlayStock();
	void PutBulbs(int32 Good, int32 Cheap);
	void ShelveBulbs();
	void Deliver(ERDGoods What);
	void PrepareNight();
	void TickExtras();
	void TickPlanks();
	int32 PlanksWanted() const;
	bool IsGoalMet() const;
	void GiveAwards();

	struct FTally { int32 Count[static_cast<int32>(ERDDeed::Count)] = {}; };
	TMap<TWeakObjectPtr<ARDPlayer>, FTally> Tallies;
	UPROPERTY() TObjectPtr<ARDStalker> Stalker;
	/** The other one. Do not look at it. */
	UPROPERTY() TObjectPtr<ARDStalker> Twin;
	int32 MoneyAtDusk = 0;
	bool bMidnightDone = false;
	bool bSecondCutDone = false;
	bool bPossessionSeen = false;
	double PowerOutAt = 0.0;
};
