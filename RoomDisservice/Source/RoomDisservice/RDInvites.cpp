#include "RDInvites.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/Engine.h"
#include "RoomDisservice.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"

void URDInvites::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Failed = GEngine->OnNetworkFailure().AddUObject(this, &URDInvites::OnNetworkFailure);
	const IOnlineSubsystem* Online = IOnlineSubsystem::Get();
	if (!Online || Online->GetSubsystemName() != STEAM_SUBSYSTEM)
	{
		return;
	}
	Sessions = Online->GetSessionInterface();
	if (Sessions)
	{
		Created = Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &URDInvites::OnCreated));
		Accepted = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &URDInvites::OnAccepted));
		Cleared = Sessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateUObject(this, &URDInvites::OnCleared));
		Joined = Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &URDInvites::OnJoined));
		UE_LOG(LogRoom, Display, TEXT("Steam invites are ready"));
	}
}

void URDInvites::OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Detail)
{
	// The host hears about friends leaving too, and carries on as before.
	// When joining fails before it has begun, there is no world yet.
	if ((World && World->GetGameInstance() != GetGameInstance()) || (Driver && Driver->IsServer()) || Kind == ENetworkFailure::NetDriverListenFailure)
	{
		return;
	}
	switch (Kind)
	{
	case ENetworkFailure::PendingConnectionFailure:
	case ENetworkFailure::ConnectionTimeout: TroubleText = TEXT("Could not reach your friend's hotel."); break;
	case ENetworkFailure::OutdatedClient:
	case ENetworkFailure::OutdatedServer:
	case ENetworkFailure::NetChecksumMismatch: TroubleText = TEXT("You and your friend have different versions of the game."); break;
	default: TroubleText = TEXT("The connection to your friend's hotel was lost."); break;
	}
	TroubleAt = FPlatformTime::Seconds();
	UE_LOG(LogRoom, Display, TEXT("Connection trouble: %s (%s)"), *TroubleText, *Detail);
}

FString URDInvites::Trouble() const
{
	return FPlatformTime::Seconds() - TroubleAt < 25.0 ? TroubleText : FString();
}

void URDInvites::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(Failed);
	}
	if (Sessions)
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(Created);
		Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(Accepted);
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(Cleared);
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(Joined);
		Sessions.Reset();
	}
	Super::Deinitialize();
}

void URDInvites::Leave()
{
	if (Sessions && Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
}

void URDInvites::Invite()
{
	if (!Sessions)
	{
		return;
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		ShowFriends();
		return;
	}
	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = 8;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowInvites = true;
	Settings.bAllowJoinViaPresence = true;
	Settings.bUsesPresence = true;
	Settings.bUseLobbiesIfAvailable = true;
	// Friends come by invite, so the hotel is not listed for strangers.
	Settings.bShouldAdvertise = false;
	Sessions->CreateSession(0, NAME_GameSession, Settings);
}

void URDInvites::OnCreated(FName Name, bool bWorked)
{
	UE_LOG(LogRoom, Display, TEXT("Steam session created: %d"), bWorked);
	if (bWorked)
	{
		ShowFriends();
	}
}

void URDInvites::ShowFriends() const
{
	const IOnlineSubsystem* Online = IOnlineSubsystem::Get();
	if (const IOnlineExternalUIPtr Screen = Online ? Online->GetExternalUIInterface() : nullptr)
	{
		Screen->ShowInviteUI(0, NAME_GameSession);
	}
}

void URDInvites::OnAccepted(const bool bWorked, const int32 User, FUniqueNetIdPtr Who, const FOnlineSessionSearchResult& Found)
{
	UE_LOG(LogRoom, Display, TEXT("Steam invite accepted: %d, valid %d"), bWorked, Found.IsValid());
	if (!bWorked || !Found.IsValid())
	{
		return;
	}
	Wanted = MakeShared<FOnlineSessionSearchResult>(Found);
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		// Leave our own hotel first; OnCleared carries on.
		Sessions->DestroySession(NAME_GameSession);
	}
	else
	{
		JoinWanted();
	}
}

void URDInvites::OnCleared(FName Name, bool bWorked)
{
	JoinWanted();
}

void URDInvites::JoinWanted()
{
	if (Wanted)
	{
		const TSharedPtr<FOnlineSessionSearchResult> Target = MoveTemp(Wanted);
		Wanted.Reset();
		Target->Session.SessionSettings.bUsesPresence = true;
		Target->Session.SessionSettings.bUseLobbiesIfAvailable = true;
		Sessions->JoinSession(0, NAME_GameSession, *Target);
	}
}

void URDInvites::OnJoined(FName Name, EOnJoinSessionCompleteResult::Type Result)
{
	FString Address;
	const bool bFound = Result == EOnJoinSessionCompleteResult::Success && Sessions->GetResolvedConnectString(Name, Address);
	UE_LOG(LogRoom, Display, TEXT("Steam join result %d, address found %d"), static_cast<int32>(Result), bFound);
	APlayerController* Me = GetGameInstance()->GetFirstLocalPlayerController();
	if (bFound && Me)
	{
		Me->ClientTravel(Address, TRAVEL_Absolute);
	}
}
