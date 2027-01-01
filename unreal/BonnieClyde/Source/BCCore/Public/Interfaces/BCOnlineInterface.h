#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/Interface.h"
#include "BCOnlineInterface.generated.h"

class ABCPlayerState;
class APlayerState;

/** Who may come in. The host can change it at any time. */
UENUM(BlueprintType)
enum class EBCJoinAccess : uint8
{
	/** Nobody. */
	Solo,
	/** Those who have the code or an invitation. */
	Invited,
	/** Also friends on the platform, without a code. Needs Epic Online Services. */
	Friends,
	/** Anyone on the same local network, without a code. */
	Local
};

UENUM(BlueprintType)
enum class EBCOnlineState : uint8
{
	/** Not in a game that others could join. */
	Offline,
	/** The world is loading as host. */
	Opening,
	Hosting,
	Connecting,
	Joined,
	/** The line dropped. The place in the game is kept while this machine tries again. */
	Reconnecting,
	/** The host is gone. Waiting for the next one, or becoming it. */
	Migrating
};

/** One place in the crew. Replicated to everybody, late joiners included. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCrewMember
{
	GENERATED_BODY()

	/** The same number as APlayerState::GetPlayerId, also after a reconnection. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") int32 PlayerId = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Online") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Online") FName CastId;
	/** Null while away. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") TObjectPtr<APlayerState> PlayerState = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bHost = false;
	/** Lost the connection. The character stands where it was until AwayUntil (server world time). */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bAway = false;
	UPROPERTY(BlueprintReadOnly, Category = "Online") float AwayUntil = 0.f;
	/** The line of this player is bad right now. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bWeakLine = false;
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bTalking = false;
	/** Has just come and still looks at the page of the characters. False for the host: that one's own screen knows. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bChoosing = false;

	bool operator==(const FBCCrewMember& Other) const
	{
		return PlayerId == Other.PlayerId && Name == Other.Name && CastId == Other.CastId && PlayerState == Other.PlayerState && bHost == Other.bHost
			&& bAway == Other.bAway && AwayUntil == Other.AwayUntil && bWeakLine == Other.bWeakLine && bTalking == Other.bTalking && bChoosing == Other.bChoosing;
	}
	bool operator!=(const FBCCrewMember& Other) const { return !(*this == Other); }
};

/** One saved game on this computer. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCSavedGame
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Online") FString Id;
	/** "14 May 1932, Dallas" */
	UPROPERTY(BlueprintReadOnly, Category = "Online") FString Title;
	UPROPERTY(BlueprintReadOnly, Category = "Online") FDateTime SavedAt = FDateTime(0);
	UPROPERTY(BlueprintReadOnly, Category = "Online") float HoursPlayed = 0.f;
	/** Everybody who has a character in it. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") TArray<FString> Players;
	/** Somebody else hosted it: this copy was received while playing together. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bFromAnotherHost = false;
	/** False when a newer version of the game wrote it. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bCanLoad = true;
	/** Saved by the game of before 31 December 2026, whose jobs and places were others. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bOlderGame = false;
	/** "Grapevine only" or "The whole country". */
	UPROPERTY(BlueprintReadOnly, Category = "Online") FString Place;
	/** False when this copy of the game was made without the map it was played on. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") bool bHasMap = true;
	/** Who could join when it was played last. Alone for a copy of a friend's game. */
	UPROPERTY(BlueprintReadOnly, Category = "Online") EBCJoinAccess Access = EBCJoinAccess::Solo;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCSaveable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implement this on a component of the game state, on the game state, or on a world or game instance subsystem, and your state is in every saved game,
 * and in the copy each player holds in case the host disappears. Nothing to register.
 * Called on the server, for the world about every ten seconds and for each player every second: be quick, and write the same text for the same state, because only sections that changed are sent.
 * Keep the text small: aim below 8 KB. Text is usually JSON.
 */
class IBCSaveable
{
	GENERATED_BODY()

public:
	/** Unique and never changed: "economy". */
	virtual FName GetSaveName() const = 0;
	/** Raise it when the meaning of the text changes. ReadSave receives the version that was written. */
	virtual int32 GetSaveVersion() const { return 1; }
	/** What belongs to the world. */
	virtual FString WriteSave() const { return FString(); }
	/** After the world has started and before any player is restored. */
	virtual void ReadSave(const FString& Text, int32 Version) {}
	/** What belongs to one player besides character, clothes, weapons, money, sacks and seat, which are saved already. */
	virtual FString WritePlayerSave(const ABCPlayerState* Player) const { return FString(); }
	/** When that player is back in the world with a pawn. */
	virtual void ReadPlayerSave(ABCPlayerState* Player, const FString& Text, int32 Version) {}
};

DECLARE_MULTICAST_DELEGATE(FBCOnlineChanged);
/** A line for the player, and whether it is bad news. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FBCOnlineNotice, const FString&, bool);

/**
 * Hosting, joining, reconnecting, saving and talking, for the player at this machine. Implemented by BCOnline.
 * The interface module gets most of this through IBCUIProvider (GetUISession, GetUIGames, RunUIAction); this is the complete list.
 */
UCLASS(Abstract)
class BCCORE_API UBCOnlineServiceBase : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBCOnlineServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
		return Instance ? Instance->GetSubsystem<UBCOnlineServiceBase>() : nullptr;
	}

	virtual EBCOnlineState GetState() const PURE_VIRTUAL(UBCOnlineServiceBase::GetState, return EBCOnlineState::Offline;);
	/** One sentence about what is going on, for a loading screen. Empty when all is well. */
	virtual FString GetStatusText() const PURE_VIRTUAL(UBCOnlineServiceBase::GetStatusText, return FString(););
	/** Why the last attempt failed. Cleared by the next one. */
	virtual FString GetError() const PURE_VIRTUAL(UBCOnlineServiceBase::GetError, return FString(););
	/** For the first page and the telephone: "31 December, 8:05 (8E4EA3)". The same on two computers when they have the same version. */
	virtual FString GetVersionText() const PURE_VIRTUAL(UBCOnlineServiceBase::GetVersionText, return FString(););
	/** Everybody with a place, also those who are reconnecting. */
	virtual void GetCrew(TArray<FBCCrewMember>& Out) const PURE_VIRTUAL(UBCOnlineServiceBase::GetCrew, );

	// ---- Hosting and joining
	/** Starts a new game, or a saved one, with this machine as host. Everything is loaded anew. */
	virtual void StartGame(const FString& SaveId, EBCJoinAccess Access) PURE_VIRTUAL(UBCOnlineServiceBase::StartGame, );
	/** Host: opens or closes the running game. Only opening a solo game to the internet has to load the world again. */
	virtual void SetAccess(EBCJoinAccess Access) PURE_VIRTUAL(UBCOnlineServiceBase::SetAccess, );
	virtual EBCJoinAccess GetAccess() const PURE_VIRTUAL(UBCOnlineServiceBase::GetAccess, return EBCJoinAccess::Solo;);
	/** A code such as KDRMP, an address such as 192.168.1.20 or 203.0.113.5:7777, or both: KDRMP@203.0.113.5 */
	virtual void Join(const FString& CodeOrAddress) PURE_VIRTUAL(UBCOnlineServiceBase::Join, );
	/** The game this computer dropped out of, if it was less than a few hours ago. */
	virtual bool CanRejoin() const PURE_VIRTUAL(UBCOnlineServiceBase::CanRejoin, return false;);
	virtual void Rejoin() PURE_VIRTUAL(UBCOnlineServiceBase::Rejoin, );
	/** The host's game goes on with another player. */
	virtual void Leave() PURE_VIRTUAL(UBCOnlineServiceBase::Leave, );
	/** False in the world behind the first page, which is nobody's game. */
	virtual bool IsRealGame() const { return true; }

	/** Five letters. Empty when nobody can join. */
	virtual FString GetCode() const PURE_VIRTUAL(UBCOnlineServiceBase::GetCode, return FString(););
	/**
	 * "KDRMP@192.168.1.20": what a friend types whose computer does not find the game. Only for the host, only while others may join over the network at home, and only
	 * with an address that nobody outside can use. bPrivateNetwork: the one of a private network between two houses. Else empty.
	 */
	virtual FString GetJoinLine(bool bPrivateNetwork) const { return FString(); }
	/** Puts that line on the clipboard. */
	virtual void CopyJoinLine(bool bPrivateNetwork) {}
	/** Puts a short text with the code on the clipboard. */
	virtual void CopyInvite() PURE_VIRTUAL(UBCOnlineServiceBase::CopyInvite, );
	/** Opens the friends window of the platform; false when there is none, then use the code. */
	virtual bool OpenInviteWindow() PURE_VIRTUAL(UBCOnlineServiceBase::OpenInviteWindow, return false;);

	// ---- The player
	virtual FString GetPlayerName() const PURE_VIRTUAL(UBCOnlineServiceBase::GetPlayerName, return FString(););
	virtual void SetPlayerName(const FString& Name) PURE_VIRTUAL(UBCOnlineServiceBase::SetPlayerName, );
	/** Before joining: the wish for the next game. In a game: asks the host. Nobody gets a character somebody else plays. */
	virtual void ChooseCast(FName CastId) PURE_VIRTUAL(UBCOnlineServiceBase::ChooseCast, );
	virtual bool IsCastTaken(FName CastId) const PURE_VIRTUAL(UBCOnlineServiceBase::IsCastTaken, return false;);

	// ---- Others
	/** Two friends have lost each other: beside this one, or into the car that drives. The server says no in a chase, in custody and with a sack of money. */
	virtual void GoToFriend(int32 PlayerId) {}
	/** Host. A ban lasts as long as the game is open. */
	virtual void Kick(int32 PlayerId, bool bBan) PURE_VIRTUAL(UBCOnlineServiceBase::Kick, );
	/** For this machine only. */
	virtual void SetMuted(int32 PlayerId, bool bMuted) PURE_VIRTUAL(UBCOnlineServiceBase::SetMuted, );
	virtual bool IsMuted(int32 PlayerId) const PURE_VIRTUAL(UBCOnlineServiceBase::IsMuted, return false;);
	/** Push to talk. The interface module binds the key, so that typing a name does not open the microphone. */
	virtual void SetTalking(bool bTalking) PURE_VIRTUAL(UBCOnlineServiceBase::SetTalking, );

	// ---- Saved games, kept by the host
	/** Newest first. */
	virtual void GetSavedGames(TArray<FBCSavedGame>& Out) const PURE_VIRTUAL(UBCOnlineServiceBase::GetSavedGames, );
	/** Saves this game without a word and opens it once more from there. What cannot be saved, a replay for instance, goes back to its last save, or to the beginning without one. False for a guest, with guests in it, and when the world cannot be opened. */
	virtual bool LoadLastSave() { return false; }
	/** Host. Also happens every minute and before leaving. */
	virtual bool SaveGame() PURE_VIRTUAL(UBCOnlineServiceBase::SaveGame, return false;);
	/** Host. A job or a step of it is done: saved within a few seconds, without a pause and without a word. */
	virtual void SaveSoon() {}
	/** Seconds left of the two for which the small sign turns, after such a save has begun. 0: none. */
	virtual float GetSavingShown() const { return 0.f; }
	/** For tests, host only: the game that was loaded last against the world as it is now, in one line. OutDifferent: parts that are not as they were, -1 when nothing was loaded. */
	virtual FString CompareWithLoaded(int32& OutDifferent) { OutDifferent = -1; return FString(); }
	virtual bool DeleteSavedGame(const FString& SaveId) PURE_VIRTUAL(UBCOnlineServiceBase::DeleteSavedGame, return false;);

	// ---- A finished mission played again
	/** Host. Saves the game and opens a copy of it, with the guests, in which only this mission is played. The copy is never written to disk. False, with a notice, when it cannot be done now. */
	virtual bool StartReplay(FName Mission) { return false; }
	/** Server: the mission this copy was opened for, or none in an ordinary game. OutCrew: how many were there when it was opened. */
	virtual FName GetReplay(int32& OutCrew) const { OutCrew = 0; return NAME_None; }
	/** Host: throws the copy away and opens the game itself again. Medals and seconds are kept for TakeReplayResult; no seconds: not finished. */
	virtual void EndReplay(uint8 Medals, float Seconds) {}
	/** Server, once, back in the game itself. */
	virtual bool TakeReplayResult(FName& OutMission, uint8& OutMedals, float& OutSeconds) { return false; }

	/** Anything above changed. */
	FBCOnlineChanged OnChanged;
	FBCOnlineNotice OnNotice;
};
