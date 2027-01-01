#pragma once

#include "BCOnlineTypes.h"
#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCOnlineSubsystem.generated.h"

class ABCOnlineGameMode;
class ABCOnlineLink;
class FBCLanBeacon;
class FBCSessionService;
class FBCSoak;
class IFileHandle;
class UNetDriver;

/**
 * This machine's part in playing together. Lives as long as the program, so it carries the game from one host to the next while worlds come and go.
 * Buttons and pages reach it as IBCUIProvider, other modules as UBCOnlineServiceBase.
 */
UCLASS()
class BCONLINE_API UBCOnlineSubsystem : public UBCOnlineServiceBase, public IBCUIProvider, public IBCVoiceTransport
{
	GENERATED_BODY()

public:
	static UBCOnlineSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- UBCOnlineServiceBase
	virtual EBCOnlineState GetState() const override { return State; }
	virtual FString GetStatusText() const override { return Status; }
	virtual FString GetError() const override { return Error; }
	virtual FString GetVersionText() const override { return BCOnline::GetVersionText(); }
	virtual void GetCrew(TArray<FBCCrewMember>& Out) const override;
	virtual void StartGame(const FString& SaveId, EBCJoinAccess Access) override;
	virtual void SetAccess(EBCJoinAccess Access) override;
	virtual EBCJoinAccess GetAccess() const override;
	virtual void Join(const FString& CodeOrAddress) override;
	virtual bool CanRejoin() const override;
	virtual void Rejoin() override;
	virtual void Leave() override;
	virtual bool IsRealGame() const override { return bOwnGame || State == EBCOnlineState::Joined; }
	virtual FString GetCode() const override;
	virtual FString GetJoinLine(bool bPrivateNetwork) const override;
	virtual void CopyJoinLine(bool bPrivateNetwork) override;
	virtual void CopyInvite() override;
	virtual bool OpenInviteWindow() override;
	/** The name that was typed, else the one of the character, else nothing. */
	virtual FString GetPlayerName() const override;
	virtual void SetPlayerName(const FString& Name) override;
	virtual void ChooseCast(FName CastId) override;
	virtual bool IsCastTaken(FName CastId) const override;
	virtual void GoToFriend(int32 PlayerId) override;
	virtual void Kick(int32 PlayerId, bool bBan) override;
	virtual void SetMuted(int32 PlayerId, bool bMuted) override;
	virtual bool IsMuted(int32 PlayerId) const override { return Muted.Contains(PlayerId); }
	virtual void SetTalking(bool bTalking) override;
	virtual void GetSavedGames(TArray<FBCSavedGame>& Out) const override;
	virtual bool LoadLastSave() override;
	virtual bool SaveGame() override;
	virtual void SaveSoon() override;
	virtual float GetSavingShown() const override { return static_cast<float>(FMath::Clamp(2.0 - (FPlatformTime::Seconds() - SavingShownAt), 0.0, 2.0)); }
	void ShowSaving() { SavingShownAt = FPlatformTime::Seconds(); }
	virtual FString CompareWithLoaded(int32& OutDifferent) override;
	virtual bool DeleteSavedGame(const FString& SaveId) override;
	virtual bool StartReplay(FName Mission) override;
	virtual FName GetReplay(int32& OutCrew) const override;
	virtual void EndReplay(uint8 Medals, float Seconds) override;
	virtual bool TakeReplayResult(FName& OutMission, uint8& OutMedals, float& OutSeconds) override;

	// ---- IBCVoiceTransport: BCAudio works out how loud each friend is here
	virtual void SetSpeakerMix(const APlayerState* Speaker, float Gain, float Pan, float Muffle) override;
	virtual bool IsSpeaking(const APlayerState* Speaker) const override;

	// ---- IBCUIProvider
	virtual bool GetUISession(FBCUISession& Out) const override;
	virtual void GetUIGames(TArray<FBCUIGameEntry>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

	// ---- For this module
	bool TakePlan(FBCHostPlan& Out);
	void HostIsReady(ABCOnlineGameMode* Mode);
	void SetLink(ABCOnlineLink* NewLink);
	void ClearLink(ABCOnlineLink* OldLink);
	void ReceiveTicket(const FBCTicket& NewTicket);
	void ReceiveCrewCopy(FBCWorldSave&& Patch);
	void ReceiveFarewell(EBCFarewell Kind, const FString& Reason);
	FString GetSavePath(const FString& SaveId) const;
	bool IsTalking() const { return bTalkingNow; }
	const FBCTicket& GetTicket() const { return Ticket; }
	int32 GetCopySections() const { return CrewCopy.Sections.Num(); }
	double GetSilence() const;

private:
	enum class ERecovery : uint8
	{
		None,
		/** Trying the old host again. */
		Probe,
		/** Looking for the next host, or becoming it. */
		Search
	};

	bool Tick(float DeltaSeconds);
	void TickSearch();
	void TickRecovery();
	void TickLine();
	void TickVoice();
	/** Tells the host once when this guest has finished with the page of the characters. */
	void TickChoosing();
	void TickAnnouncement();
	void After(double Seconds, TFunction<void()> What);

	void SetState(EBCOnlineState NewState, const FString& NewStatus = FString());
	void Fail(const FString& Reason);
	ABCOnlineGameMode* GetMode() const;
	ABCOnlineLink* GetLink() const { return Link.Get(); }

	/** Tells the guests, waits until they have the last copy, then goes on. At once when there are none. */
	void PartFromGuests(EBCFarewell Kind, TFunction<void()> Then);
	void OpenWorld(FBCHostPlan&& NewPlan);
	void TravelAsHost();
	/** Nobody waits for ever: a world that does not open, or a search that has nothing left to do. */
	void WatchWaiting();
	void GoToTitle();
	void UseNetDriver(bool bInternet);
	FBCFoundGame DescribeMyGame(const FBCWorldSave& Save, EBCJoinAccess Access, int32 Players, bool bReady) const;
	FString MakeOptions(const FString& Key) const;

	void JoinNow(const FString& CodeOrAddress);
	void Ask(const FString& Code);
	const FBCFoundGame* FindGame(TFunctionRef<bool(const FBCFoundGame&)> Filter) const;
	void ConnectTo(const FBCFoundGame& Game, const FString& Key);
	void ConnectTo(const FString& Address, const FString& Code, const FString& Key, float Seconds);
	/** The host has let us in and the line is alive: the map is loading or the first things are arriving. Slow, but no failure. */
	bool IsLoadingIn() const;
	void StopConnecting();
	void ConnectionFailed(const FString& Reason);

	void StartRecovery(bool bProbeOldHost, bool bSameHost, const FString& Why);
	void TakeOver();
	void GiveUp(const FString& Reason);
	/** The engine wants to show the title screen after every failure; not while we are repairing the connection. */
	void StopReturnToTitle();

	void OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Message);
	void OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Message);
	static FString InPlainWords(ENetworkFailure::Type Type, const FString& Message);

	void LoadProfile();
	void SaveProfile() const;
	const FBCKnownGame* FindKnownGame(const FString& GameId) const;
	void Remember(const FBCTicket& Known, const FString& Address, bool bUnfinished);
	void Forget();

	EBCOnlineState State = EBCOnlineState::Offline;
	FString Status;
	FString Error;
	FString Folder;
	/** Open as long as we run: the next copy of the game takes another folder. */
	IFileHandle* FolderLock = nullptr;
	FBCOnlineProfile Profile;
	/** Seconds of running time; a long hitch counts as a quarter of a second, so that loading does not eat up the patience. */
	double Clock = 0.0;
	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle NetworkFailureHandle;
	FDelegateHandle TravelFailureHandle;
	TArray<TPair<double, TFunction<void()>>> Later;

	TSharedPtr<FBCLanBeacon> Beacon;
	TSharedPtr<FBCSessionService> Sessions;
	TSharedPtr<FBCSoak> Soak;

	// Hosting
	FBCHostPlan Plan;
	bool bInternet = false;
	/** A game was started on purpose, not just the world behind the title. */
	bool bOwnGame = false;
	/** A new game that friends may enter with the code, though nobody has asked for friends yet: no messages about it. */
	bool bQuietDoor = false;
	bool bParting = false;
	/** Counts the worlds that were asked for: a late answer of Epic to an older one is not heard. */
	int32 OpenSerial = 0;
	double WaitingSince = -1.0;
	/** Real seconds. */
	double SavingShownAt = -100.0;
	double NextAnnouncement = 0.0;
	FString AnnouncedSign;

	// Joining
	TArray<FBCFoundGame> Found;
	FString SearchCode;
	double SearchSince = 0.0;
	double NextQuestion = 0.0;
	double NextSessionSearch = 0.0;
	double BrowseUntil = 0.0;
	bool bTriedLogin = false;
	bool bConnecting = false;
	bool bSentKey = false;
	double ConnectUntil = 0.0;
	double ConnectSince = 0.0;
	int32 BusyTries = 0;
	FString CurrentCode;
	FString CurrentAddress;

	// Being a guest
	TWeakObjectPtr<ABCOnlineLink> Link;
	FBCTicket Ticket;
	FBCWorldSave CrewCopy;
	/** The next patch holds everything, because it comes from a new line. */
	bool bCopyStartsAnew = true;
	EBCJoinAccess LastAccess = EBCJoinAccess::Invited;
	double JoinedSince = 0.0;
	bool bToldWeak = false;
	bool bToldChosen = false;
	bool bSawCastPage = false;

	// Repairing
	ERecovery Recovery = ERecovery::None;
	double RecoverySince = 0.0;
	double SearchPhaseSince = 0.0;
	double LastSign = -1000.0;
	bool bHostStays = false;
	bool bHostLost = false;

	// Took over without a goodbye from the old host: perhaps only our own line was dead.
	void LookBack();
	bool bBlindTakeover = false;
	/** Since when this computer is the host without having heard from the old one. */
	double TakeoverSince = 0.0;
	/** The computer has been asked not to go to sleep: friends are in the game. */
	bool bKeptAwake = false;
	void KeepAwake(bool bAwake);
	FBCTicket OldTicket;
	FString OldAddress;
	double NextLookBack = 0.0;

	// Voice
	bool bTalkingNow = false;
	double NextLips = 0.0;
	TSet<int32> Muted;
	/** One of the engine's voice components for each friend. Stays empty while BC_ENGINE_VOICE is 0. */
	TMap<TWeakObjectPtr<const APlayerState>, TWeakObjectPtr<UActorComponent>> Talkers;

	mutable TArray<FBCSavedGame> SavedCache;
	/** Only in builds for tests. */
	TSharedPtr<FBCWorldSave> AsLoaded;
	mutable double SavedCacheAt = -1000.0;

	/** What StartGame writes into the replay section of the copy it opens. */
	FString NextReplay;
	/** The game of this machine that waits on the disk while a copy of it is open. */
	FString ReplayHome;
	FName ReplayDone;
	uint8 ReplayMedals = 0;
	float ReplaySeconds = 0.f;
};
