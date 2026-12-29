#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RDInvites.generated.h"

/** Tells the player when a connection goes wrong, and lets friends join over the internet through Steam. The Steam part does nothing unless the game was started with Steam switched on. */
UCLASS()
class ROOMDISSERVICE_API URDInvites : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsReady() const { return Sessions.IsValid(); }
	/** Opens Steam's list of friends, making this hotel joinable first if needed. */
	void Invite();
	/** Ends our part in the Steam session when we go back to the title screen. */
	void Leave();
	/** What went wrong with the connection, for a short while after it did. */
	FString Trouble() const;

private:
	void OnNetworkFailure(class UWorld* World, class UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Detail);
	FString TroubleText;
	double TroubleAt = -1000.0;
	FDelegateHandle Failed;
	void ShowFriends() const;
	void OnCreated(FName Name, bool bWorked);
	void OnAccepted(const bool bWorked, const int32 User, FUniqueNetIdPtr Who, const FOnlineSessionSearchResult& Found);
	void OnCleared(FName Name, bool bWorked);
	void OnJoined(FName Name, EOnJoinSessionCompleteResult::Type Result);
	void JoinWanted();

	IOnlineSessionPtr Sessions;
	TSharedPtr<FOnlineSessionSearchResult> Wanted;
	FDelegateHandle Created;
	FDelegateHandle Accepted;
	FDelegateHandle Cleared;
	FDelegateHandle Joined;
};
