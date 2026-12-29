#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/SaveGame.h"
#include "RDHotel.generated.h"

class ARDGhost;
class ARDPlayer;
class ARDRoom;

UENUM()
enum class ERDPhase : uint8 { None, Prep, Night, Morning, Lobby };

/** Things people do that the hotel remembers, for reviews and for a possessed player's secret job. */
enum class ERDDeed : uint8 { BrokeLight, CutPower, ThrewColleague, PaintedColleague, PaintedRoom, PleasedGuest, WashedInnocent, CuredColleague, Sabotage, LoosenedPipe, LoosenedBoiler, FlippedSwitch, Repaired, Count };

UENUM()
enum class ERDNoise : uint8 { Scream, Throw, Grab, Thud, Glass, Bell, Splat, Cash, PowerDown, PowerUp, Click, Laugh, Moan, Wash, Angry, Drone, Mumble, Meow, Burst, Count };

/** Things the hotel can buy. Each has up to three levels. */
UENUM(BlueprintType)
enum class ERDUpgrade : uint8 { Coffee, Pillows, Generator, Gym, Glasses, Rooms, Count };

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
	bool HasPower() const { return bPower; }
	bool IsBoilerDead() const { return bBoilerDead; }
	/** Is somebody standing here in the water of a burst pipe? */
	bool IsWet(const FVector& Feet) const;
	int32 GetRent() const;
	int32 StaffCount() const { return FMath::Max(1, PlayerArray.Num()); }
	// Fewer people get more patient guests with longer breaks. Tuned with Balance/simulate.py.
	float PatienceFactor() const { return StaffCount() == 1 ? 2.0f : StaffCount() == 2 ? 1.45f : StaffCount() == 3 ? 1.2f : StaffCount() == 4 ? 1.1f : 1.0f; }
	float RestFactor() const { return StaffCount() == 1 ? 2.8f : StaffCount() == 2 ? 1.7f : FMath::Max(0.3f, 1.45f - 0.17f * (StaffCount() - 1)); }
	bool IsBankrupt() const { return bBankrupt; }
	ERDTwist GetTwist() const { return Twist; }
	static FString TwistText(ERDTwist What);
	int32 Level(ERDUpgrade What) const { return Levels.IsValidIndex(static_cast<int32>(What)) ? Levels[static_cast<int32>(What)] : 0; }
	int32 Price(ERDUpgrade What) const;
	static FString UpgradeText(ERDUpgrade What);
	static constexpr int32 TopLevel = 3;
	/** There are only so many rooms to open. */
	static int32 Highest(ERDUpgrade What) { return What == ERDUpgrade::Rooms ? 2 : TopLevel; }
	/** More staff and more open rooms mean more guests. */
	int32 GuestsTonight() const;
	int32 RoomsOpen() const;
	const TArray<FString>& GetReviews() const { return Reviews; }
	const FString& GetNews() const { return News; }
	bool IsNewsFresh() const { return GetServerWorldTimeSeconds() < NewsUntil; }
	const TArray<TObjectPtr<ARDGhost>>& GetGuests() const { return Guests; }
	/** Host only. */
	class ARDStalker* GetStalker() const { return Stalker; }
	const TArray<TObjectPtr<ARDRoom>>& GetRooms() const { return Rooms; }
	ARDRoom* RoomAt(const FVector& Point) const;

	// Everything below is for the host only.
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
	static constexpr float MorningTime = 45.0f;
	/** The review card goes away after this long, so people can go shopping. */
	static constexpr float ReviewTime = 20.0f;

private:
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

	struct FTally { int32 Count[static_cast<int32>(ERDDeed::Count)] = {}; };
	TMap<TWeakObjectPtr<ARDPlayer>, FTally> Tallies;
	UPROPERTY() TObjectPtr<ARDStalker> Stalker;
	int32 MoneyAtDusk = 0;
	bool bMidnightDone = false;
	bool bSecondCutDone = false;
	bool bPossessionSeen = false;
	double PowerOutAt = 0.0;
};
