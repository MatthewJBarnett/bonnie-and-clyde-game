#pragma once

#include "BCOnlineTypes.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineSessionInterface.h"

class FOnlineSessionSearch;
class IOnlineSubsystem;

/**
 * Games over the internet without open ports: Epic Online Services through the engine's OnlineSubsystem interfaces.
 * Everything here answers "not available" when the plugin is off or no product has been configured, and the game then uses plain addresses.
 * Game thread only.
 */
class FBCSessionService
{
public:
	using FDone = TFunction<void(bool /*bOk*/, const FString& /*Error or address*/)>;

	~FBCSessionService();

	bool IsAvailable() const;
	bool IsLoggedIn() const;
	/** Remembers the account; the first time a browser or the overlay asks for it. */
	void Login(FDone Done);

	/** Announces a game under its code. An older announcement of this machine is taken down first. */
	void Announce(const FBCFoundGame& Game, FDone Done);
	/** Changes players, access and readiness. */
	void Update(const FBCFoundGame& Game);
	void TakeDown();

	/** Results arrive through Collect. Ignored while a search is running. */
	void Search(const FString& Code);
	void Collect(TArray<FBCFoundGame>& Out);
	/** Gives the address to travel to. */
	void Join(int32 SessionIndex, FDone Done);

	/** Friends window of the platform. */
	bool ShowInviteWindow();
	/** The player accepted an invitation, possibly before this game was even started: the address to travel to, and the code. */
	TFunction<void(const FString& Address, const FString& Code)> OnInviteAccepted;
	void ListenForInvites();

private:
	IOnlineSubsystem* GetSubsystem() const;
	IOnlineSessionPtr GetSessions() const;
	void Create();
	void JoinResult(const FOnlineSessionSearchResult& Result, FDone Done);
	void FinishJoin(FDone Done);

	FDelegateHandle LoginHandle;
	FDelegateHandle CreateHandle;
	FDelegateHandle DestroyHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
	FDelegateHandle InviteHandle;
	TSharedPtr<FOnlineSessionSearch> SearchState;
	bool bSearching = false;
	TArray<FBCFoundGame> Found;
	FBCFoundGame Announced;
	FDone AnnounceDone;
	/** Lambdas given to the engine check this, because it may answer after we are gone. */
	TSharedRef<bool> Alive = MakeShared<bool>(true);
};
