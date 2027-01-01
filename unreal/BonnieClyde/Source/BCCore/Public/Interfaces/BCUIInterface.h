#pragma once

#include "CoreMinimal.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UObject/Interface.h"
#include "BCUIInterface.generated.h"

class AActor;
class APlayerState;

/**
 * The interface shows what others know. Two ways to reach it, both on the player's own machine, never on a dedicated server:
 *
 * 1. Tell it something:  if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(PlayerController)) UI->ShowToast(...)
 * 2. Let it ask you: implement IBCUIProvider on any component of the game state, the player controller, the player state or the pawn, on one
 *    of those actors, or on a world or game instance subsystem. The interface finds it by itself. All functions have empty defaults.
 *
 * Everything is a view. Buttons call IBCUIProvider::RunUIAction on this machine; the module that owns the thing sends its own server request and checks it there.
 * Long text comes from the data files, so it is FString here.
 */

/** Pages that cover the screen. The world goes on behind all of them. */
UENUM(BlueprintType)
enum class EBCUIPage : uint8
{
	None,
	Title,
	Host,
	Join,
	Cast,
	Pause,
	Map,
	Journal,
	Newspaper,
	Shop,
	Crew,
	Settings,
	Photo,
	/** An offer of work: FBCUIMission from GetUIMission. */
	Briefing,
	/** Finished or failed: the same structure. */
	Result,
	/** A question with a few answers: GetUIChoice. */
	Choice,
	/** What the player carries. */
	Pockets,
	/** After the last chapter: what came of it all. */
	Epilogue,
	/** "Tell us what's wrong here": one line for the people who make the game. */
	Note,
	/** The card with the keys. */
	Keys,
	/** The keys that nobody needs, and the switch that turns them on. */
	MoreKeys,
	About
};

UENUM(BlueprintType)
enum class EBCUITone : uint8
{
	Plain,
	Good,
	Bad,
	Law,
	Money
};

/** What the player can do right here, such as "E  Open the till". */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIPrompt
{
	GENERATED_BODY()

	/** A name from BCInput, for the key drawn next to the text. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName InputAction = TEXT("Interact");
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Text;
	/** Smaller second line: a price, a warning, why it cannot be done. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Detail;
	/** 0 to 1 while a key is held or work is going on; negative hides the bar. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float Progress = -1.f;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bHold = false;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bEnabled = true;
	/** Unlawful: shown in red. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCrime = false;
	/** The highest is shown first; at most four are shown. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Priority = 0;
};

/** The task at the top of the screen. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIObjective
{
	GENERATED_BODY()

	/** For about a second when nothing has happened for half a minute: the mark and the line on the map move once. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bNudge = false;

	/** Mission title. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Title;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Text;
	/** Smaller tasks, optional ones and medals still open. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FString> Extra;
	/** Counters such as 3 of 5. Needed 0 hides them. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Count = 0;
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Needed = 0;
	/** Seconds left, or negative for none. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float TimeLeft = -1.f;
	/** 0 to 1, or negative: health of what is guarded, how well somebody is followed, how much noise was made. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float Meter = -1.f;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString MeterLabel;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bMeterIsDanger = false;
};

/** What a job is, for the card at its mark and for the page "Jobs". Whole sentences, ready to be shown; keys are written {Interact}. Empty Title: no card. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIJobCard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Title;
	/** STORY and a gold star, or SIDE JOB and a blue round mark with a dollar sign. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bStory = false;
	/** "Knuckles Doyle" */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Giver;
	/** "in front of the store in Main Street". The interface adds the distance. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Where;
	/** One sentence. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString About;
	/** "about 15 minutes" */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Length;
	/** "$60". Empty when nobody pays. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Pay;
	/** "Walk up to Knuckles Doyle and press {Interact}." */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString How;
	/** Why it cannot be had now, or not at this hour. Empty when it can. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString WhyNot;
};

/** Something on the map, and in the world when bInWorld is set. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIMarker
{
	GENERATED_BODY()

	/** Stable while the marker exists. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	/** objective, mission_story, mission_side, shop, safehouse, car, danger, police, loot, person, station... See docs/unreal/ui.md. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Kind = TEXT("objective");
	UPROPERTY(BlueprintReadWrite, Category = "UI") FVector Position = FVector::ZeroVector;
	/** Followed smoothly when given. Position is used while this is null. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") TObjectPtr<AActor> Actor = nullptr;
	/** Above 0 a circle on the map: a search area. Centimetres. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float Radius = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Label;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bInWorld = false;
	/** Stays at the edge of the small map when it is further away. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bEdge = false;
	/** Only a job that can be had has one: Kind mission_story or mission_side. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FBCUIJobCard Card;
};

/** One line of a shop. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIShopRow
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	/** Icon name; empty uses Id. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Icon;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Name;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Sub;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Description;
	/** Cents. Negative pays the player; 0 shows PriceText. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int64 Price = 0;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString PriceText;
	/** Text of the button, such as Buy, Sell or Repair. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Verb;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bEnabled = true;
	/** Why not, when it is not enabled. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Why;
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Owned = 0;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCUIShopTab
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Name;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString EmptyText;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FBCUIShopRow> Rows;
};

/** A counter, a fence, a garage, a doctor, a wardrobe. The buttons run the action "shop.use" with the row's Id. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIShop
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Title;
	/** What the keeper says. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Greeting;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Footer;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FBCUIShopTab> Tabs;
	/** Change it whenever something changed; the page is then drawn again. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Revision = 0;
};

UENUM(BlueprintType)
enum class EBCUIJournalKind : uint8
{
	Story,
	Side,
	Person,
	/** Poems, letters, photographs, handbills that were found. */
	Paper,
	Stat
};

UENUM(BlueprintType)
enum class EBCUIJournalState : uint8
{
	Open,
	Active,
	Done,
	Failed
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCUIJournalEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "UI") EBCUIJournalKind Kind = EBCUIJournalKind::Side;
	UPROPERTY(BlueprintReadWrite, Category = "UI") EBCUIJournalState State = EBCUIJournalState::Open;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Title;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Date;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Body;
	/** "What really happened", below a finished chapter. Empty for everything else: the page says nothing about what is missing. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString History;
	/** Where it goes on, from locations.json. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName LocationId;
	/** For a job that can be had now: the same as at its mark. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FBCUIJobCard Card;
	/** Marked for the player. The button runs "journal.track". */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bTracked = false;
	/** Finished, and it can be played again: the button runs "journal.replay". Only the host sees it. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCanReplay = false;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FString> Medals;
};

/** One story in a paper. The first with bLead fills the front page. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIArticle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Headline;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Body;
	/** A cast id or picture name for the engraving. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Picture;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bLead = false;
	/** An advertisement or a small notice. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bNotice = false;
	/** Days since 1 March 1932. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Day = 0;
	/** Name of the newspaper; empty is The Dallas Dispatch. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Paper;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCUIMedal
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Text;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bWon = false;
};

/** An offer, a result or a failure. Actions: "mission.accept", "mission.decline", "mission.retry", "mission.quit", "mission.continue", all with Id. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIMission
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Title;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Date;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Giver;
	/** Blurb of an offer, epilogue of a result, reason of a failure. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Text;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bFinished = false;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bFailed = false;
	/** Failed often enough: "mission.pass" goes on behind this task. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCanPass = false;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FBCUIMedal> Medals;
	/** "Cash" and "$120", "Time" and "8:12". */
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FString> LineNames;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FString> LineValues;
	/** Player ids that agreed already, for work done together. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<int32> Ready;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCanAnswer = true;
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Revision = 0;
};

/** A question of a mission or a conversation. The answer runs "choice.pick" with Id and the index. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIChoice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Speaker;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Question;
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<FString> Options;
	/** How many players chose each. Empty when one person decides. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") TArray<int32> Votes;
	/** Negative: no hurry. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float TimeLeft = -1.f;
	/** Somebody else decides: it opens once and does not come back by itself. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bAdvice = false;
	/** No question but a list of things one may do: it never opens by itself, and its last line closes it. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bOnlyAsked = false;
	/** Nobody has answered yet, and for somebody who plays alone the world may stand still until then. False as soon as the answer is in: it needs a moving world to be counted. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bStopsTheGame = false;
	/** False: somebody else decides; the player only watches. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCanAnswer = true;
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Revision = 0;
};

UENUM(BlueprintType)
enum class EBCUISessionStatus : uint8
{
	/** Alone, nobody can join. */
	Offline,
	Opening,
	/** Playing a game that others can join. */
	Hosting,
	Connecting,
	/** In somebody else's game. */
	Joined,
	/** The connection dropped and is being repaired. */
	Reconnecting,
	/** The host left and the game is moving to another player. */
	Migrating
};

/** Filled by the online module through GetUISession. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUISession
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") EBCUISessionStatus Status = EBCUISessionStatus::Offline;
	/** What friends type in. Empty when there is none. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Code;
	/** Why the last attempt failed, in words for the player. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Error;
	/** Seconds left to reconnect, or negative. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") float TimeLeft = -1.f;
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bCanInvite = false;
};

/** A saved game, or a game that can be joined. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCUIGameEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "UI") FName Id;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Name;
	UPROPERTY(BlueprintReadWrite, Category = "UI") FString Detail;
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Players = 0;
	/** Milliseconds, or negative when unknown. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") int32 Ping = -1;
	/** True for a saved game of this computer, false for somebody's open game. */
	UPROPERTY(BlueprintReadWrite, Category = "UI") bool bSave = false;
	/** A game nearby that asks for its code the first time. */
	UPROPERTY(BlueprintReadOnly, Category = "UI") bool bNeedsCode = false;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCUIProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Asked on the local machine, about ten times a second for prompts and objectives and once a second for the rest while a page shows it.
 * Answer from replicated state, so that somebody who joined late sees the same. Add to the arrays, never empty them.
 */
class IBCUIProvider
{
	GENERATED_BODY()

public:
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const {}
	/** Return true when there is a task. */
	virtual bool GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const { return false; }
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const {}
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const {}
	virtual void GetUIArticles(const APlayerController* Player, TArray<FBCUIArticle>& Out) const {}
	/** The shop this player is standing at. */
	virtual bool GetUIShop(const APlayerController* Player, FBCUIShop& Out) const { return false; }
	virtual bool GetUIMission(const APlayerController* Player, FBCUIMission& Out) const { return false; }
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const { return false; }

	// Online module
	virtual bool GetUISession(FBCUISession& Out) const { return false; }
	virtual void GetUIGames(TArray<FBCUIGameEntry>& Out) const {}

	/**
	 * A button was pressed. Return true if it was yours. Id and Amount depend on the action:
	 * shop.use (row id), shop.close, journal.track (entry id), mission.* (mission id), choice.pick (choice id, index), choice.leave (choice id: walked away without an answer),
	 * online.host (save id or none; Amount 0 invited people only, 1 friends, 2 anyone on the local network), online.join (code or game id), online.find,
	 * screen.close (Esc with no page open: true if something of yours lay on the screen and goes now),
	 * online.invite, online.leave, online.kick (Amount is the player id), online.mute (Amount is the player id), game.save, crew.message (message id).
	 */
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) { return false; }
};

DECLARE_MULTICAST_DELEGATE(FBCUISettingsChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FBCUIPageChanged, EBCUIPage);

/** One per person at the keyboard. */
UCLASS(Abstract)
class BCCORE_API UBCUIServiceBase : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** Null on servers, for other people's controllers and in worlds without a player. */
	static UBCUIServiceBase* Get(const APlayerController* Player)
	{
		const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
		return Local ? Local->GetSubsystem<UBCUIServiceBase>() : nullptr;
	}
	/** The first person on this computer. */
	static UBCUIServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const ULocalPlayer* Local = World ? World->GetFirstLocalPlayerFromController() : nullptr;
		return Local ? Local->GetSubsystem<UBCUIServiceBase>() : nullptr;
	}
	/** The last thing that was touched is a gamepad. */
	virtual bool IsOnGamepad() const { return false; }

	/** Opens a page on top of what is open, or goes back to it. */
	virtual void OpenPage(EBCUIPage Page) PURE_VIRTUAL(UBCUIServiceBase::OpenPage, );
	/** Closes this page and those above it; None closes everything. */
	virtual void ClosePage(EBCUIPage Page) PURE_VIRTUAL(UBCUIServiceBase::ClosePage, );
	/** The title page is up, or the world behind it is about to be left for another: nothing of the game begins yet. */
	virtual bool IsInTitle() const { return false; }
	/** The first page has not come yet, because the town is still being made ready behind the black: the camera belongs to that. */
	virtual bool IsPreparing() const { return false; }
	/** 0 to 1: how much of the picture is black or behind a photograph. */
	virtual float GetDark() const { return 0.f; }
	/** The page on top, or None. */
	virtual EBCUIPage GetPage() const PURE_VIRTUAL(UBCUIServiceBase::GetPage, return EBCUIPage::None;);

	/** A line of news at the side: found an item, lost the law. The same Key replaces the older one. */
	virtual void ShowToast(const FString& Text, EBCUITone Tone = EBCUITone::Plain, FName Icon = NAME_None, FName Key = NAME_None) PURE_VIRTUAL(UBCUIServiceBase::ShowToast, );
	/** The newest of these lines, also when it is no longer on the screen. For tests. */
	virtual FString GetLastToast() const { return FString(); }
	/** Large letters in the middle: chapter titles, "Busted". */
	virtual void ShowTitleCard(const FString& Title, const FString& Sub, float Seconds = 4.f) PURE_VIRTUAL(UBCUIServiceBase::ShowTitleCard, );
	/** Speaker may be empty; the actor points the reader to who is talking when that person is out of view. Seconds 0 works it out from the length. */
	virtual void ShowSubtitle(const FString& Speaker, const FString& Text, float Seconds = 0.f, const AActor* SpeakerActor = nullptr) PURE_VIRTUAL(UBCUIServiceBase::ShowSubtitle, );
	virtual void ClearSubtitles() PURE_VIRTUAL(UBCUIServiceBase::ClearSubtitles, );
	/** A hint, once per player unless bAgain. Keys are written as {Interact}. */
	virtual void ShowHint(FName Id, const FString& Text, float Seconds = 8.f, bool bAgain = false) PURE_VIRTUAL(UBCUIServiceBase::ShowHint, );

	/** Cutscenes and minigames: hides the instruments while any Source asks for it. Subtitles stay. Whoever hides them asks again every frame: after two seconds of silence they come back. */
	virtual void SetHudHidden(FName Source, bool bHidden, bool bLetterbox = false) PURE_VIRTUAL(UBCUIServiceBase::SetHudHidden, );
	/** For tests: every word that the instruments painted the last time, and whether the small map was among them. Seconds since then, or -1 when they have never been painted. */
	virtual double GetPainted(TArray<FString>& OutWords, bool& bOutMap) const { OutWords.Reset(); bOutMap = false; return -1.0; }
	/** For tests: everything that lies on the screen now and is not an instrument, one line each: "page 5", "wheel", "black", "hidden by ...", "title ...", "hint ...", "words ...". */
	virtual void GetOnScreen(TArray<FString>& Out) const { Out.Reset(); }
	/** For tests: the place that the mark of the running job was last painted at, on the strip with the compass (0), the small map (1), the big map (2) or in the world (3), and how many seconds ago. False when it never was. */
	virtual bool GetGoalPainted(int32 Where, FVector& OutPlace, double& OutAge) const { return false; }
	/** For tests: how many pieces of text stand on the screen while one plays: the goal, a button, a line of talk, help, news, the name of a place, keys. Numbers and names of friends do not count. */
	virtual int32 GetTextPieces() const { return 0; }
	/** For tests: seconds since the paper of a page was painted, or -1 when there never was one. */
	virtual double GetPaperAge() const { return -1.0; }
	/** Fades to black (1) and back (0). Black needs an owner: somebody who hides the instruments, or who asks for the black again every frame. Without one it goes after a second. */
	virtual void SetFade(float Target, float Seconds) PURE_VIRTUAL(UBCUIServiceBase::SetFade, );

	/** The waypoint everybody in the crew can see. */
	virtual void SetWaypoint(const FVector& Position) PURE_VIRTUAL(UBCUIServiceBase::SetWaypoint, );
	virtual void ClearWaypoint() PURE_VIRTUAL(UBCUIServiceBase::ClearWaypoint, );
	virtual bool GetWaypoint(FVector& OutPosition) const PURE_VIRTUAL(UBCUIServiceBase::GetWaypoint, return false;);

	/** What the player chose in the settings, by the names in docs/unreal/ui.md: camera.sensitivity, camera.shake, audio.music... Default is returned for unknown names. */
	virtual float GetSetting(FName Key, float Default = 0.f) const PURE_VIRTUAL(UBCUIServiceBase::GetSetting, return Default;);

	FBCUISettingsChanged OnSettingsChanged;
	FBCUIPageChanged OnPageChanged;
};
