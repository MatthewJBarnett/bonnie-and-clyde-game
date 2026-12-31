#pragma once

#include "Async/Future.h"
#include "BCGameFramework.h"
#include "BCOnlineTypes.h"
#include "GameplayTagContainer.h"
#include "BCOnlineGameMode.generated.h"

class ABCOnlineLink;
struct FBCEvent;
class UBCOnlineSubsystem;
class UNetConnection;

/** One place in the crew, as the server knows it. It outlives the connection. */
struct FBCCrewPlace
{
	FString Id;
	FString Key;
	FString Name;
	FString Address;
	FName CastId;
	int32 PlayerId = 0;
	TWeakObjectPtr<APlayerController> Player;
	TWeakObjectPtr<ABCOnlineLink> Link;
	/** The character, also while somebody is away and the character module keeps it. */
	TWeakObjectPtr<APawn> Person;
	/** How the character module names a waiting character: see IBCPartyInterface::Reclaim. */
	FString PartyKey;
	FBCPlayerSave Save;
	double JoinedAt = 0.0;
	double AwayUntil = 0.0;
	double CloseAt = 0.0;
	double RestoreSince = 0.0;
	double SeatUntil = 0.0;
	/** New in the game: until then a place in the moving car of a friend is taken. */
	double RideUntil = 0.0;
	/** Next time this player may go to a friend by the page of the friends. */
	double NextVisit = 0.0;
	/** The player typed Name. Otherwise it is the name of the character and changes with it. */
	bool bNamed = false;
	bool bHost = false;
	bool bAway = false;
	bool bWeakLine = false;
	/** Leaving on purpose or removed: no place is kept. */
	bool bLeaves = false;
	/** Save still has to be put into the world. */
	bool bRestore = false;
	/** The save comes from a loaded game: sacks are in it, not lying in the world. */
	bool bFromFile = false;
	/** The partner whose things are being written down, and one who has just appeared and gets them back first. */
	TWeakObjectPtr<APawn> PartnerSeen;
	TWeakObjectPtr<APawn> PartnerNew;
	double PartnerSince = 0.0;
};

/**
 * The host's side: who may come in, places kept for those who dropped out, saved games, and the copy of the world every guest holds.
 * Set as the project's game mode by the module at start; see docs/unreal/online.md.
 */
UCLASS()
class BCONLINE_API ABCOnlineGameMode : public ABCGameMode
{
	GENERATED_BODY()

public:
	ABCOnlineGameMode();

	/** The player at the host's own machine, or a guest through the private line. False with a reason in words. */
	bool ChangeCast(APlayerController* Player, FName CastId, FString& OutProblem);
	/** For friends who have lost each other. Never a way out of a chase. */
	bool GoToFriend(APlayerController* Player, int32 PlayerId, FString& OutProblem);
	/** The guest said goodbye. */
	void PlayerLeaves(APlayerController* Player);
	void Kick(int32 PlayerId, bool bBan);
	void SetAccess(EBCJoinAccess NewAccess);
	EBCJoinAccess GetAccess() const { return Access; }

	/** Reads the whole world into the saved game and returns it. */
	const FBCWorldSave& Capture() { return CaptureAll(true); }
	/** At once. Waits for a file that is still being written. */
	bool SaveToDisk();
	/** Starts the last copy to every guest. */
	void BeginHandover();
	void CancelHandover() { bHandover = false; }
	/** Call until it is true. */
	bool IsHandoverDone();
	void SayFarewell(EBCFarewell Kind, const FString& Reason);

	int32 CountGuests() const;
	int32 CountPlaces() const { return Places.Num(); }
	const FBCWorldSave& GetSave() const { return Game; }
	/** For the console. */
	void Describe(TArray<FString>& Out) const;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void StartPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** To the disk with the next copy of the world, which is made in a second or a few. */
	void SaveSoon();

protected:
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;
	virtual FTransform FindSpawnTransform(const AController* NewPlayer, const AActor* StartSpot) const override;
	virtual bool IsReturningPlayer(const FString& Options, const FUniqueNetIdRepl& UniqueId) const override;

private:
	void Watch();
	/** Without bModules: Watch has just read those, a little each time. */
	const FBCWorldSave& CaptureAll(bool bModules);
	/** The same as SaveToDisk on another thread, so that the game does not stand still. */
	void SaveBehind();
	void WatchLine(FBCCrewPlace& Place, double Now);
	void Restore(FBCCrewPlace& Place, double Now);
	void BringVehicles();
	void OfferRides();
	void OnMoneyMoved(const FBCEvent& Event);
	/** Test maps have no traffic: something to drive, with the keys in it. */
	void ParkTestCars();
	void PublishCrew();
	void SendTickets();
	void MarkAway(FBCCrewPlace& Place);
	/** Takes the character from a connection that is dead or replaced, and closes it. */
	void Detach(FBCCrewPlace& Place);
	void RemovePlace(int32 Index);
	void StoreRecord(FBCCrewPlace& Place);
	/** Guns, clothes and wounds of the partner of somebody who plays alone. */
	void StorePartner(FBCCrewPlace& Place, double Time);
	/** A saved game that is older, or that this version does not wholly understand: the file is kept as it was, and the player is told what is missing. */
	void KeepOldFile();
	/** Whoever has typed no name is called like the character. */
	void NameByCast(FBCCrewPlace& Place);
	FString MakeUniqueName(const FString& Wanted, const FString& Id) const;
	/** The small game begins on the pavement of Main Street in Grapevine, across from the bank. Tests keep the start of the map. */
	bool FindTownStart(FTransform& Out) const;
	/** With Only: beside this friend and no other. */
	bool FindSafePlace(const AController* NewPlayer, FTransform& Out, const APawn* Only = nullptr) const;
	int32 FindPlace(const AController* Player) const;
	int32 FindPlaceById(const FString& Id) const;
	bool IsBanned(const FString& Id, const FString& Address) const;
	double Now() const;
	UBCOnlineSubsystem* GetOnline() const;

	FBCWorldSave Game;
	FString HostKey;
	EBCJoinAccess Access = EBCJoinAccess::Solo;
	bool bStarted = false;
	bool bHandover = false;
	bool bKeepOnDisk = false;
	/** Ids of the crew after a change of host. */
	TArray<FString> Expected;

	/** A handful, in the order in which they came. */
	TArray<FBCCrewPlace> Places;
	TArray<FBCVehicleRecord> WaitingVehicles;
	/** Sacks that lay in those. */
	TArray<FBCLooseBag> WaitingBags;
	FTimerHandle TroubleTimer;
	bool bWriteFailed = false;
	TSet<FString> BannedIds;
	TSet<FString> BannedAddresses;
	TMap<FString, int32> WrongCodes;
	FString TicketsSent;

	FTimerHandle WatchTimer;
	double NextCapture = 0.0;
	double NextSnapshot = 0.0;
	double NextAutosave = 0.0;
	/** The next save is one that the player sees: a step of a job is done. */
	bool bTellSave = false;
	double LastCapture = 0.0;
	int32 NextModule = 0;
	int32 Snapshots = 0;
	bool bTalkDue = true;
	TFuture<bool> Writing;
	/** Guests who still get the newest copy of the world. */
	TArray<TWeakObjectPtr<ABCOnlineLink>> CopiesDue;
	TArray<TPair<FGameplayTag, FDelegateHandle>> CopyListeners;
};
