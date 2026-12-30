#include "BCSessionService.h"

#include "BCLog.h"
#include "BCOnlineSettings.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemTypes.h"

namespace
{
	const FName KeyCode = TEXT("BCCODE");
	const FName KeyGame = TEXT("BCGAME");
	const FName KeyGeneration = TEXT("BCGENERATION");
	const FName KeyReady = TEXT("BCREADY");
	const FName KeyHost = TEXT("BCHOST");
	const FName KeyVersion = TEXT("BCVERSION");

	void Fill(FOnlineSessionSettings& Settings, const FBCFoundGame& Game)
	{
		const bool bOpen = Game.Access != EBCJoinAccess::Solo;
		Settings.NumPublicConnections = 6;
		Settings.NumPrivateConnections = 0;
		Settings.bIsLANMatch = false;
		Settings.bIsDedicated = false;
		Settings.bUsesPresence = true;
		Settings.bAllowJoinInProgress = bOpen;
		Settings.bAllowInvites = bOpen;
		Settings.bAllowJoinViaPresence = Game.Access == EBCJoinAccess::Friends;
		Settings.bAllowJoinViaPresenceFriendsOnly = false;
		Settings.bShouldAdvertise = bOpen;
		// Sessions, not lobbies: a lobby closes with its owner, and our game goes on with another host.
		Settings.bUseLobbiesIfAvailable = false;
		Settings.Set(KeyCode, Game.Code, EOnlineDataAdvertisementType::ViaOnlineService);
		Settings.Set(KeyGame, Game.GameId, EOnlineDataAdvertisementType::ViaOnlineService);
		Settings.Set(KeyGeneration, Game.Generation, EOnlineDataAdvertisementType::ViaOnlineService);
		Settings.Set(KeyReady, Game.bReady ? 1 : 0, EOnlineDataAdvertisementType::ViaOnlineService);
		Settings.Set(KeyHost, BCOnline::EncodeName(Game.HostName), EOnlineDataAdvertisementType::ViaOnlineService);
		Settings.Set(KeyVersion, Game.Version, EOnlineDataAdvertisementType::ViaOnlineService);
	}
}

FBCSessionService::~FBCSessionService()
{
	*Alive = false;
	if (const IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(InviteHandle);
	}
}

IOnlineSubsystem* FBCSessionService::GetSubsystem() const
{
	// Asking for a subsystem that is not set up writes errors to the log, so look at the settings first.
	static const bool bConfigured = []
	{
		FString Artifact;
		bool bEnabled = false;
		GConfig->GetBool(TEXT("OnlineSubsystemEOS"), TEXT("bEnabled"), bEnabled, GEngineIni);
		GConfig->GetString(TEXT("/Script/OnlineSubsystemEOS.EOSSettings"), TEXT("DefaultArtifactName"), Artifact, GEngineIni);
		return bEnabled && !Artifact.IsEmpty() && UBCOnlineSettings::Get().bUseEpicOnlineServices && FModuleManager::Get().ModuleExists(TEXT("OnlineSubsystemEOS"));
	}();
	return bConfigured ? IOnlineSubsystem::Get(TEXT("EOS")) : nullptr;
}

IOnlineSessionPtr FBCSessionService::GetSessions() const
{
	IOnlineSubsystem* Subsystem = GetSubsystem();
	return Subsystem ? Subsystem->GetSessionInterface() : nullptr;
}

bool FBCSessionService::IsAvailable() const
{
	return GetSessions().IsValid();
}

bool FBCSessionService::IsLoggedIn() const
{
	const IOnlineSubsystem* Subsystem = GetSubsystem();
	const IOnlineIdentityPtr Identity = Subsystem ? Subsystem->GetIdentityInterface() : nullptr;
	return Identity.IsValid() && Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn;
}

void FBCSessionService::Login(FDone Done)
{
	IOnlineSubsystem* Subsystem = GetSubsystem();
	const IOnlineIdentityPtr Identity = Subsystem ? Subsystem->GetIdentityInterface() : nullptr;
	if (!Identity.IsValid())
	{
		Done(false, TEXT("Games over the internet are not set up in this build."));
		return;
	}
	if (IsLoggedIn())
	{
		Done(true, FString());
		return;
	}
	Identity->ClearOnLoginCompleteDelegate_Handle(0, LoginHandle);
	const auto Finish = [Done, StillThere = Alive](const FString& Error, bool bOk)
	{
		if (*StillThere)
		{
			Done(bOk, bOk ? FString() : FString(TEXT("Could not sign in to Epic Online Services. ")) + Error);
		}
	};
	const auto Forget = [this, StillThere = Alive]
	{
		IOnlineSubsystem* Service = *StillThere ? GetSubsystem() : nullptr;
		if (const IOnlineIdentityPtr Who = Service ? Service->GetIdentityInterface() : nullptr)
		{
			Who->ClearOnLoginCompleteDelegate_Handle(0, LoginHandle);
		}
	};

	// First the account of last time, silently. If there is none, the account window.
	const TSharedRef<bool> bAskedPlayer = MakeShared<bool>(false);
	const FOnlineAccountCredentials Portal(TEXT("accountportal"), FString(), FString());
	LoginHandle = Identity->AddOnLoginCompleteDelegate_Handle(0, FOnLoginCompleteDelegate::CreateLambda(
		[this, Finish, Forget, bAskedPlayer, Portal, StillThere = Alive](int32 User, bool bOk, const FUniqueNetId& Id, const FString& Error)
		{
			if (!*StillThere)
			{
				return;
			}
			// Clearing the delegate destroys this lambda and what it holds.
			const auto Finished = Finish;
			const FString Reason = Error;
			IOnlineSubsystem* Service = GetSubsystem();
			const IOnlineIdentityPtr Who = Service ? Service->GetIdentityInterface() : nullptr;
			if (!bOk && !*bAskedPlayer && Who.IsValid())
			{
				*bAskedPlayer = true;
				if (Who->Login(0, Portal))
				{
					return;
				}
			}
			const auto ForgetNow = Forget;
			ForgetNow();
			Finished(Reason, bOk);
		}));
	const FOnlineAccountCredentials Last(TEXT("persistentauth"), FString(), FString());
	FString DeveloperType;
	const bool bCommandLine = FParse::Value(FCommandLine::Get(), TEXT("AUTH_TYPE="), DeveloperType);
	const bool bStarted = bCommandLine ? Identity->AutoLogin(0) : Identity->Login(0, Last);
	if (!bStarted && !*bAskedPlayer)
	{
		*bAskedPlayer = true;
		if (!Identity->Login(0, Portal))
		{
			Forget();
			Finish(FString(), false);
		}
	}
}

void FBCSessionService::Announce(const FBCFoundGame& Game, FDone Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		Done(false, TEXT("Games over the internet are not set up in this build."));
		return;
	}
	Announced = Game;
	AnnounceDone = MoveTemp(Done);
	if (!Sessions->GetNamedSession(NAME_GameSession))
	{
		Create();
		return;
	}
	Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateLambda([this, StillThere = Alive](FName Name, bool bOk)
	{
		if (*StillThere && Name == NAME_GameSession)
		{
			if (const IOnlineSessionPtr Current = GetSessions())
			{
				Create();
				// Last, because this destroys the running lambda.
				Current->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
			}
		}
	}));
	if (!Sessions->DestroySession(NAME_GameSession))
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		Create();
	}
}

void FBCSessionService::Create()
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		return;
	}
	const auto Finish = [this, StillThere = Alive](bool bOk)
	{
		if (*StillThere && AnnounceDone)
		{
			const FDone Done = MoveTemp(AnnounceDone);
			AnnounceDone = nullptr;
			Done(bOk, bOk ? FString() : FString(TEXT("Epic Online Services did not accept the game. Friends on the same network can still join.")));
		}
	};
	Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda([Finish](FName Name, bool bOk)
	{
		if (Name == NAME_GameSession)
		{
			const auto Finished = Finish;
			Finished(bOk);
		}
	}));
	FOnlineSessionSettings Settings;
	Fill(Settings, Announced);
	if (!Sessions->CreateSession(0, NAME_GameSession, Settings))
	{
		Finish(false);
	}
}

void FBCSessionService::Update(const FBCFoundGame& Game)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions.IsValid() && Sessions->GetNamedSession(NAME_GameSession))
	{
		Announced = Game;
		FOnlineSessionSettings Settings;
		Fill(Settings, Game);
		Sessions->UpdateSession(NAME_GameSession, Settings, true);
	}
}

void FBCSessionService::TakeDown()
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions.IsValid() && Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
}

void FBCSessionService::Search(const FString& Code)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || bSearching || Code.IsEmpty() || !IsLoggedIn())
	{
		return;
	}
	const TSharedRef<FOnlineSessionSearch> State = MakeShared<FOnlineSessionSearch>();
	State->bIsLanQuery = false;
	State->MaxSearchResults = 10;
	State->TimeoutInSeconds = 8.f;
	State->QuerySettings.SearchParams.Empty();
	State->QuerySettings.Set(KeyCode, Code, EOnlineComparisonOp::Equals);
	SearchState = State;
	bSearching = true;

	Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateLambda([this, State, StillThere = Alive](bool bOk)
	{
		if (!*StillThere || SearchState != State)
		{
			return;
		}
		bSearching = false;
		Found.Reset();
		for (int32 Index = 0; bOk && Index < State->SearchResults.Num(); ++Index)
		{
			const FOnlineSessionSearchResult& Result = State->SearchResults[Index];
			if (!Result.IsValid())
			{
				continue;
			}
			const FOnlineSessionSettings& Settings = Result.Session.SessionSettings;
			FBCFoundGame& Game = Found.AddDefaulted_GetRef();
			FString Host;
			int32 Ready = 1;
			Settings.Get(KeyCode, Game.Code);
			Settings.Get(KeyGame, Game.GameId);
			Settings.Get(KeyGeneration, Game.Generation);
			Settings.Get(KeyReady, Ready);
			Settings.Get(KeyHost, Host);
			Settings.Get(KeyVersion, Game.Version);
			Game.HostName = BCOnline::DecodeName(Host);
			Game.bReady = Ready != 0;
			Game.Players = Settings.NumPublicConnections - Result.Session.NumOpenPublicConnections;
			Game.SessionIndex = Index;
			Game.SeenAt = FPlatformTime::Seconds();
		}
	}));
	if (!Sessions->FindSessions(0, State))
	{
		bSearching = false;
	}
}

void FBCSessionService::Collect(TArray<FBCFoundGame>& Out)
{
	Out.Append(Found);
	Found.Reset();
}

void FBCSessionService::Join(int32 SessionIndex, FDone Done)
{
	if (!SearchState.IsValid() || !SearchState->SearchResults.IsValidIndex(SessionIndex))
	{
		Done(false, TEXT("That game is no longer there."));
		return;
	}
	const FOnlineSessionSearchResult Result = SearchState->SearchResults[SessionIndex];
	JoinResult(Result, MoveTemp(Done));
}

void FBCSessionService::JoinResult(const FOnlineSessionSearchResult& Result, FDone Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		Done(false, TEXT("Games over the internet are not set up in this build."));
		return;
	}
	const auto Start = [this, Result, Done, StillThere = Alive]
	{
		const IOnlineSessionPtr Current = *StillThere ? GetSessions() : nullptr;
		if (!Current.IsValid())
		{
			return;
		}
		Current->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		JoinHandle = Current->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateLambda([this, Done, StillThere](FName Name, EOnJoinSessionCompleteResult::Type Outcome)
		{
			if (!*StillThere || Name != NAME_GameSession)
			{
				return;
			}
			const FDone Finished = Done;
			if (Outcome == EOnJoinSessionCompleteResult::Success || Outcome == EOnJoinSessionCompleteResult::AlreadyInSession)
			{
				FinishJoin(Finished);
			}
			else if (Outcome == EOnJoinSessionCompleteResult::SessionIsFull)
			{
				Finished(false, TEXT("This game already has six players."));
			}
			else
			{
				Finished(false, TEXT("That game is no longer there."));
			}
		}));
		if (!Current->JoinSession(0, NAME_GameSession, Result))
		{
			Done(false, TEXT("That game could not be joined."));
		}
	};

	if (!Sessions->GetNamedSession(NAME_GameSession))
	{
		Start();
		return;
	}
	// The place in the game before this one has to be given up first.
	Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateLambda([this, Start, StillThere = Alive](FName Name, bool bOk)
	{
		if (*StillThere && Name == NAME_GameSession)
		{
			const auto StartNow = Start;
			const IOnlineSessionPtr Current = GetSessions();
			if (Current.IsValid())
			{
				Current->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
			}
			StartNow();
		}
	}));
	if (!Sessions->DestroySession(NAME_GameSession))
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		Start();
	}
}

void FBCSessionService::FinishJoin(FDone Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	FString Address;
	if (Sessions.IsValid() && Sessions->GetResolvedConnectString(NAME_GameSession, Address) && !Address.IsEmpty())
	{
		Done(true, Address);
	}
	else
	{
		Done(false, TEXT("The host could not be reached."));
	}
}

bool FBCSessionService::ShowInviteWindow()
{
	IOnlineSubsystem* Subsystem = GetSubsystem();
	const IOnlineExternalUIPtr External = Subsystem ? Subsystem->GetExternalUIInterface() : nullptr;
	return External.IsValid() && External->ShowInviteUI(0, NAME_GameSession);
}

void FBCSessionService::ListenForInvites()
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || InviteHandle.IsValid())
	{
		return;
	}
	InviteHandle = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateLambda(
		[this, StillThere = Alive](const bool bOk, const int32 User, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& Result)
		{
			if (!*StillThere || !bOk || !Result.IsValid())
			{
				return;
			}
			FString Code;
			Result.Session.SessionSettings.Get(KeyCode, Code);
			JoinResult(Result, [this, Code](bool bJoined, const FString& Address)
			{
				if (bJoined && OnInviteAccepted)
				{
					OnInviteAccepted(Address, Code);
				}
			});
		}));
}
