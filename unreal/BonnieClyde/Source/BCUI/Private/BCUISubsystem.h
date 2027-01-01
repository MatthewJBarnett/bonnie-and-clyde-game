#pragma once

#include "BCPreparing.h"
#include "BCWholeWorld.h"
#include "BCCrewComponent.h"
#include "BCMapData.h"
#include "BCTypes.h"
#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "GameplayTagContainer.h"
#include "BCUISubsystem.generated.h"

class APlayerState;
class FBCNotes;
class UBCPageWidget;
class UBCRootLayout;
struct FInputActionValue;

/** One player as the screen shows them. */
struct FBCCrewView
{
	TWeakObjectPtr<APlayerState> Player;
	int32 PlayerId = 0;
	int32 Slot = 0;
	FString Name;
	FName CastId;
	bool bLocal = false;
	bool bHost = false;
	bool bAway = false;
	float AwayLeft = 0.f;
	bool bWeakLine = false;
	bool bTalking = false;
	bool bHasPlace = false;
	FVector Place = FVector::ZeroVector;
	float Yaw = 0.f;
	float Health = 1.f;
	EBCCondition Condition = EBCCondition::Able;
	float BleedOut = 1.f;
	float Revive = 0.f;
	bool bInCar = false;
	EBCCustody Custody = EBCCustody::Free;
	float Heat = 0.f;
	int64 Money = 0;
	int32 Ping = 0;
	bool bWaypoint = false;
	FVector Waypoint = FVector::ZeroVector;
	/** What they said in the last few seconds. */
	FString Said;
};

struct FBCPingView
{
	FVector Position = FVector::ZeroVector;
	EBCPing Kind = EBCPing::Look;
	int32 Slot = 0;
	float Age = 0.f;
};

/** Somebody on the maps: told apart by colour and by shape. */
struct FBCBlip
{
	enum class EKind : uint8 { Enemy, Police, Friend };
	TWeakObjectPtr<const AActor> Actor;
	EKind Kind = EKind::Enemy;
};

/** A house where one can buy or do something, with its sign for the maps. */
struct FBCShopSign
{
	FVector Place = FVector::ZeroVector;
	FName Icon;
	FString Name;
};

/** The ground a house stands on, for the big map from close up. */
struct FBCMapHouse
{
	/** Map metres: the middle, and how wide and deep. */
	FVector2f Middle = FVector2f::ZeroVector;
	FVector2f Size = FVector2f::ZeroVector;
	float Yaw = 0.f;
};

/** A mark on the strip with the compass. */
struct FBCStripMark
{
	/** Degrees to the right of where one looks, -180 to 180. */
	float Side = 0.f;
	FName Icon;
	FLinearColor Colour = FLinearColor::White;
	float Size = 26.f;
	/** Where the running job goes on. */
	bool bGoal = false;
};

/** A dot at something that can be used, already placed on the screen. */
struct FBCThingDot
{
	FVector2f Screen = FVector2f::ZeroVector;
	/** 1 close by, less far away. */
	float Alpha = 1.f;
	/** Closed, locked, or not now. */
	bool bEnabled = true;
};

/** A sign that floats in the world, already placed on the screen. */
struct FBCWorldSign
{
	FVector2f Screen = FVector2f::ZeroVector;
	/** At the edge, pointing outwards by this angle. */
	bool bEdge = false;
	float Angle = 0.f;
	FName Icon;
	FString Text;
	FString Sub;
	FLinearColor Colour = FLinearColor::White;
	float Alpha = 1.f;
	/** The way to go: a place in Markers, or -1. Larger, and on top of the instruments. */
	int32 Goal = INDEX_NONE;
	/** Bar under a name, or negative. */
	float Bar = -1.f;
};

struct FBCToast
{
	FString Text;
	EBCUITone Tone = EBCUITone::Plain;
	FName Icon;
	FName Key;
	float Age = 0.f;
	float Life = 5.f;
	/** Seconds behind the others that are read first. */
	float Waited = 0.f;
	bool bShown = false;
};

struct FBCSubtitleLine
{
	FString Speaker;
	FString Text;
	TWeakObjectPtr<const AActor> Actor;
	/** -1 to 1 when the speaker is out of view: which side. 0 otherwise. */
	float Side = 0.f;
	float Left = 0.f;
	bool bAmbient = false;
};

struct FBCHurtMark
{
	FVector From = FVector::ZeroVector;
	float Strength = 0.f;
	float Age = 0.f;
};

struct FBCSoundSign
{
	FVector From = FVector::ZeroVector;
	FName Icon;
	float Age = 0.f;
};

struct FBCWheelItem
{
	FName Weapon;
	int32 Clip = 0;
	int32 Reserve = 0;
};

/** Everything the HUD draws, gathered once a frame so that drawing only reads. */
struct FBCHudData
{
	/** Why the last press did nothing: grey, two seconds, where the button was. */
	FString Refusal;
	float RefusalLife = 0.f;
	bool bRefusalAt = false;
	FVector2f RefusalScreen = FVector2f::ZeroVector;
	bool bPlaying = false;
	bool bHidden = false;
	float Letterbox = 0.f;
	float Fade = 0.f;
	float Time = 0.f;

	float Health = 1.f;
	float Stamina = 1.f;
	float Breath = 1.f;
	EBCCondition Condition = EBCCondition::Able;
	float BleedOut = 1.f;
	float Revive = 0.f;
	bool bBeingHeld = false;
	/** Seconds since the person was put somewhere else, while the ground there still loads and the picture is dark. */
	float Arriving = 0.f;
	EBCCustody Custody = EBCCustody::Free;
	/** In jail: seconds, and the fine in cents. */
	float JailLeft = 0.f;
	int32 JailFine = 0;

	FName Weapon;
	bool bHolstered = true;
	bool bAiming = false;
	/** Somebody who stands and breathes is under the cross. */
	/** What a shot would meet. */
	EBCSight Sight = EBCSight::Nothing;
	/** Seconds for which the name of the gun is still shown: it was just drawn or changed. */
	float WeaponNamed = 0.f;
	bool bReloading = false;
	int32 Clip = 0;
	int32 Reserve = 0;
	float Spread = 0.f;
	float Suppression = 0.f;
	float VerticalFov = 50.f;

	bool bInCar = false;
	bool bDriving = false;
	FBCVehicleReadout Car;
	FString Station;

	float Heat = 0.f;
	int32 Hunter = 0;
	bool bWanted = false;
	/** 0 nobody is after them, 1 the police see them, 2 they search close by, 3 they search somewhere else. */
	int32 Hunt = 0;
	/** 0 to 1: how nearly the police have given up. */
	float HuntOver = 0.f;
	/** They sit in the car that the police are looking for. */
	bool bCarKnown = false;

	FVector Place = FVector::ZeroVector;
	/** Of the camera. */
	float ViewYaw = 0.f;
	int32 Bags = 0;

	int64 Money = 0;
	float MoneyShown = 0.f;
	int64 MoneyChange = 0;
	float HealthShown = 0.f;
	float WeaponShown = 0.f;

	FString PromptName;
	bool bPromptAt = false;
	FVector2f PromptScreen = FVector2f::ZeroVector;
	/** Where the player's own body is in the picture, when it stands between the eye and the thing. The button goes beside it: 1 right, -1 left. */
	bool bPromptBody = false;
	/** The lines under the first button: the second key, and what holding the first one does. */
	TArray<FBCUIPrompt> Below;
	float BodyLeft = 0.f;
	float BodyRight = 0.f;
	float BodyTop = 0.f;
	float BodyFoot = 0.f;
	float PromptSide = 1.f;
	TArray<FBCUIPrompt> Prompts;
	TArray<FBCThingDot> Dots;
	/** The last one is painted on top. */
	TArray<FBCStripMark> Strip;
	/** Where the running job goes on, or -1: a place in Markers. The one place for the strip, both maps, the red line, the words and the mark in the world. */
	int32 GoalOf = INDEX_NONE;
	/** The job to begin next, when none is running: the chosen one, else the nearest. A place in Markers, or -1. */
	int32 JobOf = INDEX_NONE;
	/** The one place to go to now: where the running job goes on, else a flag of one's own or of a friend, else the next job. For the line at the top, both maps, the route and the mark in the world. */
	bool bWay = false;
	FVector Way3 = FVector::ZeroVector;
	/** 1 when nobody has got on for a while, and fades: the mark and the route light up once. */
	float WayPulse = 0.f;
	/** Seconds that a scene still says how it is skipped. */
	float SkipShown = 0.f;
	/** Seconds that the small sign for saving still turns. */
	float Saving = 0.f;
	TArray<FBCBlip> Blips;
	TArray<FBCShopSign> Shops;
	TArray<FBCMapHouse> Houses;
	/** Stores that can be robbed now: open, and not robbed today. Only once the town is free and no job is going on. The nearest first. */
	TArray<FBCShopSign> Tills;
	/** The ring of light on the ground at the goal, on the screen: its foot, and its upper edge. Empty when it is far away or behind something. */
	TArray<FVector2f> Ring;
	TArray<FVector2f> RingTop;

	bool bObjective = false;
	FBCUIObjective Objective;
	/** One sentence that says what to do now and where, when no mission does. */
	FString Now;
	/** How far away the task is, and in which direction. */
	FString Way;
	/** What to do, with the thing between stars: "Go to the *bank*." Large for some seconds after it came, then small under the small map. */
	FString Line;
	float LineAge = 100.f;
	/** Never more than three pieces of text while one plays: what has no room waits. */
	bool bHintShown = false;
	bool bNewsShown = false;
	bool bLineShown = false;
	int32 Pieces = 0;
	float ObjectiveShown = 0.f;

	TArray<FBCUIMarker> Markers;
	TArray<FBCWorldSign> Signs;
	TArray<FBCCrewView> Crew;
	TArray<FBCPingView> Pings;
	TArray<FVector2f> Route;

	float HitAge = 10.f;
	/** The last hit was only a car. */
	bool bHitCar = false;
	bool bHitKill = false;
	bool bHitHead = false;
	TArray<FBCHurtMark> Hurts;
	TArray<FBCSoundSign> Sounds;

	FString TitleText;
	FString TitleSub;
	float TitleAge = 0.f;
	float TitleLife = 0.f;
	FString PlaceName;
	FString PlaceSub;
	float PlaceAge = 100.f;
	FString Street;
	/** "Tuesday 3 May 1932, 9:05" */
	FString ClockText;
	FString Hint;
	float HintAge = 0.f;
	float HintLife = 0.f;

	/** Weapon wheel: eight places with a few weapons each. */
	bool bWheel = false;
	TArray<FBCWheelItem> Wheel[8];
	int32 WheelPlace = 0;
	int32 WheelItem[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	/** The same wheel with short calls to the friends instead: numbers of UBCCrewComponent::Lines(). */
	bool bCalls = false;
	uint8 Calls[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	/** INDEX_NONE until the mouse has moved: then nothing is said. */
	int32 CallPlace = INDEX_NONE;
};

/** The interface of one person at this machine. Lives as long as they do, across worlds. */
/** A printed photograph for the time a map needs to open: Content/Data/UI/stills.json, written by the look director. */
struct FBCStill
{
	/** As BCStyle::Brush finds it: T_UI_<name> or Data/UI/<name>.png. None: words on black. */
	FName Picture;
	FString Caption;
	/** One line of help, with keys in braces. */
	FString Help;
	/** Where the words stand. */
	bool bRight = false;
	bool bTop = false;
};

UCLASS()
class UBCUISubsystem : public UBCUIServiceBase
{
	GENERATED_BODY()

public:
	// ---- USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- UBCUIServiceBase
	virtual void OpenPage(EBCUIPage Page) override;
	virtual void ClosePage(EBCUIPage Page) override;
	virtual EBCUIPage GetPage() const override;
	virtual bool IsInTitle() const override;
	virtual bool IsPreparing() const override { return bPreparing; }
	virtual float GetDark() const override { return Hud.Fade; }
	virtual void ShowToast(const FString& Text, EBCUITone Tone, FName Icon, FName Key) override;
	virtual FString GetLastToast() const override { return LastToast; }
	virtual void ShowTitleCard(const FString& Title, const FString& Sub, float Seconds) override;
	virtual void ShowSubtitle(const FString& Speaker, const FString& Text, float Seconds, const AActor* SpeakerActor) override;
	virtual void ClearSubtitles() override;
	virtual void ShowHint(FName Id, const FString& Text, float Seconds, bool bAgain) override;
	virtual void SetHudHidden(FName Source, bool bHidden, bool bLetterbox) override;
	virtual double GetPainted(TArray<FString>& OutWords, bool& bOutMap) const override;
	virtual void SetFade(float Target, float Seconds) override;
	virtual void GetOnScreen(TArray<FString>& Out) const override;
	virtual bool GetGoalPainted(int32 Where, FVector& OutPlace, double& OutAge) const override;
	virtual int32 GetTextPieces() const override { return Hud.bPlaying && !Hud.bHidden ? Hud.Pieces : 0; }
	virtual double GetPaperAge() const override { return PaperAt > 0.0 ? FPlatformTime::Seconds() - PaperAt : -1.0; }
	virtual void SetWaypoint(const FVector& Position) override;
	virtual bool IsOnGamepad() const override { return bGamepad; }
	virtual void ClearWaypoint() override;
	virtual bool GetWaypoint(FVector& OutPosition) const override;
	virtual float GetSetting(FName Key, float Default) const override;

	// ---- For the pages and the HUD
	const FBCHudData& GetHud() const { return Hud; }
	/** The instruments say that they are really on the screen. */
	void NotePainted() const { PaintedAt = FPlatformTime::Seconds(); }
	void NoteMapPainted() const { MapPaintedAt = FPlatformTime::Seconds(); }
	/** Where: see GetGoalPainted. */
	void NoteGoal(int32 Where, const FVector& Place) const { GoalAt[Where] = Place; GoalPaintedAt[Where] = FPlatformTime::Seconds(); }
	void NoteStrip() const { StripPaintedAt = FPlatformTime::Seconds(); }
	void NotePaper() const { PaperAt = FPlatformTime::Seconds(); }
	/** Null as long as no test has asked. */
	TArray<FString>* GetWordSink() const { return bWordsWanted ? &PaintedWords : nullptr; }
	/** At most this many notes at once. The others wait their turn at the end of the list. */
	static constexpr int32 MostToasts = 1;
	const TArray<FBCToast>& GetToasts() const { return Toasts; }
	const TArray<FBCSubtitleLine>& GetSubtitles() const { return Subtitles; }
	/** The last sentence that was meant for this player, if it was said a moment ago. A question stands under it, so that nobody has to guess what it is about. */
	const FBCSubtitleLine* GetLastWords() const;
	const TSharedPtr<FBCMapData>& GetMap() const { return Map; }
	APlayerController* GetController() const;
	UWorld* GetPlayWorld() const;
	APlayerState* GetLocalState() const;
	APawn* GetPerson() const;
	UBCOnlineServiceBase* GetOnline() const;
	/** Asks every provider in turn. True when one of them took it. */
	bool RunAction(FName Action, FName Id = NAME_None, int32 Amount = 0);
	/** Calls Visit for each provider until it returns true. */
	bool VisitProviders(TFunctionRef<bool(IBCUIProvider&)> Visit) const;
	void PlaySound(FName Sound) const;
	bool IsGamepad() const { return bGamepad; }
	/** What to print on a key: "E", "A", "LB". */
	FString GetKeyLabel(FName InputAction) const;
	/** False for the extra keys while they are off: then no text speaks of them. */
	bool HasKey(FName InputAction) const;
	/** After a long rest: the new date in the middle of the screen, and how long it was. */
	void TellNewDate(int32 Day, const FString& Date);
	/** "{Aim} aims" with the key of this player. */
	FString FillKeys(const FString& Text) const;
	static FString GetKeyLabel(const FKey& Key);
	/** Everybody in the game is at this keyboard. */
	bool IsAlone() const;
	void SettingsChanged();
	void Ping(EBCPing Kind, const FVector& Position);
	void Shout(uint8 Line);
	FString GetCastName(FName CastId) const;
	const FBCUIMission& GetMission() const { return Mission; }
	const FBCUIChoice& GetChoice() const { return Choice; }
	const FBCUIShop& GetShop() const { return Shop; }
	bool HasChoice() const { return bChoice; }
	/** Work is offered and nobody has looked at it yet. */
	bool HasOffer() const { return bMission && !Mission.bFinished && !Mission.bFailed; }
	/** Leaves the title page for good and starts playing here. */
	void EnterGame();
	/** Dark until there is something to see: a body in the world, and in a new story the first scene. */
	void DrawCurtain();
	/** The photograph over the curtain while a map opens. Null when none is shown. */
	const FBCStill* GetStill() const { return bStill ? &Still : nullptr; }
	/** What stands over the photograph: "Loading...", or how far the first start is. */
	FString GetCurtainText() const { return bPreparing ? Preparing.GetText() : FString(TEXT("Loading...")); }
	/** 0 to 1 while the town is being prepared, otherwise -1: no bar. */
	float GetCurtainShare() const { return bPreparing ? Preparing.GetShare() : -1.f; }
	/** Whether the player sees the HUD, and if not, why. For a report. */
	FString DescribeHud() const;
	/** Leaves the game with others and comes back to the title page. */
	void LeaveGame();
	/** The one sentence of the first page after a game that ended by itself. */
	const FString& GetFarewell() const { return Farewell; }
	/** The person has chosen a character, or keeps the one they have. */
	void CastDone() { bCastOffered = true; }
	bool IsTitleDone() const { return bTitleDone; }
	/** The back key was pressed once on the page of a failed job: the next press stops the job. */
	bool IsStopAsked() const { return Mission.bFailed && StopAsked == Mission.Id; }
	/** A page went away by itself (back key). */
	void PageClosed(EBCUIPage Page);
	/** Photo mode takes the camera; the HUD then stays away. */
	void SetPhotoMode(bool bOn) { bPhoto = bOn; }
	/** "Tell us what's wrong here". Null on a server without a screen. */
	const TSharedPtr<FBCNotes>& GetNotes() const { return Notes; }
	/** For the picture of a note: friends appear under the names of their parts, for this frame. */
	void HideNames();

private:
	struct FOpenPage
	{
		EBCUIPage Page = EBCUIPage::None;
		TWeakObjectPtr<UBCPageWidget> Widget;
	};

	bool Tick(float DeltaTime);
	void AttachTo(APlayerController* Controller);
	void Detach();
	void BindInput(APlayerController* Controller);
	void FindProviders();
	void Poll();
	/** Which question the page shows now. */
	void AskChoice();
	/** Every frame: tells the controller who still holds the keys, and ends a black screen that nobody ends. */
	void WatchBlocks(float DeltaTime);
	float BlackFor = 0.f;
	/** Seconds since somebody asked for the black. */
	float BlackUnasked = 0.f;
	/** Seconds the wheel has been open with no key held. */
	float WheelAlone = 0.f;
	/** What has no living owner any more goes within a second, with a line in the log. */
	void DropOrphans(float DeltaTime);
	void PollPages();
	void Gather(float DeltaTime);
	void GatherCrew();
	void GatherWheel();
	void GatherPrompt();
	void GatherSigns();
	/** The strip with the compass, and the card of a job close by. From the same marks as the maps. */
	void GatherStrip();
	/** Which of the marks of the running job is the way to go: Hud.GoalOf. */
	void ChooseGoal();
	/** Who is near and matters: whoever fights the player, the police while they hunt, a partner. */
	void GatherBlips(float DeltaTime);
	/** The shops of the town, from the first minute on. */
	void GatherShops(float DeltaTime);
	/** After the bank: the nearest store that can be robbed is the goal, with mark and line like any other, until it has been done once. */
	void AddStoreGoal();
	void GatherRing();
	float BlipWait = 0.f;
	float ShopWait = 0.f;
	FName JobId;
	/** Which words may stand on the screen now: Hud.Pieces is at most three. */
	void ShareScreen(float DeltaTime);
	FString LastLine;
	float HintWaited = 0.f;
	FName HintId;
	/** How near one has come to the goal, and for how long not nearer. */
	double WayBest = 0.0;
	float WayStuck = 0.f;
	bool bNudged = false;
	int32 LastHunter = 0;
	FName GoalId;
	mutable FVector GoalAt[4];
	mutable double GoalPaintedAt[4] = { 0.0, 0.0, 0.0, 0.0 };
	mutable double StripPaintedAt = 0.0;
	/** A friend who bleeds calls, or points at somebody. */
	void OnCall(const FBCEvent& Event);
	void OnPoint(const FBCEvent& Event);
	/** This person can hear or see that friend from where they are. */
	bool IsWithinSenses(const AActor* Friend, double Earshot) const;
	/** Short notes at the moment something becomes possible, and only to somebody who has not done it by themselves. BCUIFirstSteps.cpp */
	void TeachFirstSteps(float DeltaTime);
	/** The first seconds of the small game: which bank, who has work and where, with the flag on the map, and whose car that is. */
	bool SayWhereWorkIs();
	/** Somebody speaks for the story, or there is something else to read just now. */
	bool IsBusy() const;
	void PutHint(FName Id, const FString& Text, float Seconds);
	void UpdateCurtain(float DeltaTime);
	/** The first page of a start comes when the town has been made. True as long as it has not. */
	bool PrepareTown();
	void OnPictureLowered();
	FBCPreparing Preparing;
	bool bPreparing = false;
	/** The town around them is not whole (BCWholeWorld.h): behind the picture until it is. */
	bool bMending = false;
	/** The town does not get whole: load it anew, or the first page. */
	void GetHelp(EBCWholeHelp Help);
	FString Farewell;
	/** The morning paper is out. */
	void OnPaper(const FBCEvent& Event);

	struct FHintWaiting
	{
		FName Id;
		FString Text;
		float Seconds = 8.f;
	};
	TArray<FHintWaiting> HintsWaiting;
	/** The hint on the screen with its keys still in braces: whoever picks up a gamepad sees the other buttons at once. */
	FString HintText;
	/** Seconds the screen may stay dark at the most, 0 when it is open. */
	float Curtain = 0.f;
	float CurtainSeen = 0.f;
	TWeakObjectPtr<UWorld> CurtainWorld;

	/** What a friend has called out or pointed at. */
	struct FHelpMark
	{
		TWeakObjectPtr<const AActor> Actor;
		FVector Position = FVector::ZeroVector;
		FName Icon;
		FString Label;
		double Until = 0.0;
	};
	TArray<FHelpMark> HelpMarks;
	struct FFirstSteps
	{
		float Still = 0.f;
		float AtPrompt = 0.f;
		float AtWheel = 0.f;
		float Rest = 0.f;
		/** Seconds without a task and without trouble. */
		float Free = 0.f;
		FVector Last = FVector::ZeroVector;
		bool bWasWanted = false;
		/** The small game: in which world the two opening lines were said, and how many of them. */
		TWeakObjectPtr<const UWorld> Told;
		/** Seconds of play in this world, for the opening scene of Grapevine to begin before anything else is said. */
		float Played = 0.f;
		int32 Lines = 0;
		/** One store has been robbed, or one has left town: the goal "Rob a store" does not come again. */
		bool bStoreDone = false;
		/** The job that is going on, and those that the player walked away from. */
		FName Job;
		TSet<FName> Left;
		/** The store that has the mark, so that it does not jump from door to door. */
		FVector StoreAt = FVector::ZeroVector;
		/** Jobs that were pointed out in this world. */
		TSet<FName> Jobs;
		/** Seconds until the next idea of what else there is to do. Not Rest: news that matters does not wait for it. */
		float NextIdea = 0.f;
	};
	FFirstSteps First;
	FBCStill Still;
	bool bStill = false;
	FName LastStill;
	void GatherRoute();
	/** Along the streets on the map between two places near each other, in map metres. False when they do not lead there. */
	bool FindStreetRoute(const FVector2f& From, const FVector2f& To, TArray<FVector2f>& Out) const;
	/** Sets the flag for a hint. */
	void Point(const FVector& Position);
	/** At the wheel, wanted, with a gun in the hand or just hurt: nothing opens by itself now. */
	bool AreHandsFull() const;
	/** Another photograph than the last time. BCUIStill.cpp */
	void PickStill();
	/** The small game, when nothing goes on: what else can be done here. True when something was said. */
	bool SayWhatElse();
	/** The big game: the date of the next chapter, once for each, and how to get there. */
	bool SayWhenStoryGoesOn();
	void AddSign(const FVector& World, FName Icon, const FString& Text, const FString& Sub, const FLinearColor& Colour, bool bEdge, float Alpha, float Bar, int32 Goal = INDEX_NONE);
	void UpdatePlaceName(float DeltaTime);
	void UpdateTimers(float DeltaTime);
	void UpdatePause();
	void UpdateCrewNews();
	void BindCombat(APawn* Person);
	void PagesChanged();
	void CloseDownTo(int32 Count);
	void OfferPages();
	void AddSubtitle(const FString& Speaker, const FString& Text, float Seconds, const AActor* Actor, bool bAmbient);

	void OnMenuKey();
	void OnMapKey();
	void OnJournalKey();
	void OnPhotoKey();
	void OnTellKey();
	/** A short press points at something, a long one opens the wheel of calls. */
	void OnPingStart();
	void OnPingStop();
	void PointAtView();
	void OnWheelCalls();
	void OnHelpKey();
	void OpenCalls();
	/** Somebody in the same car has set a flag: the driver follows it. */
	const FBCCrewView* FindGuide() const;
	void OnTalkStart();
	void OnTalkStop();
	void OnWheelStart();
	void OnWheelStop();
	void OnWheelLook(const FInputActionValue& Value);
	void OnWheelNext();
	void OnWheelPrevious();
	void OpenWheel();
	void CloseWheel(bool bChoose);
	/** The game has the keys: no page is open and nothing hides the screen. */
	bool CanUseGameKeys() const;

	void OnHit(bool bKilled, bool bHead, bool bVehicle);
	void OnHurt(FVector From, float Amount);
	void OnOnlineNotice(const FString& Text, bool bBad);
	void OnSpeech(const FBCEvent& Event);
	void OnMoney(const FBCEvent& Event);
	void OnLoudNoise(const FBCEvent& Event);
	/** 0 to 1, with the share chosen on the settings page. */
	float GetDeafness() const;

	UPROPERTY(Transient) TObjectPtr<UBCRootLayout> Layout;

	TWeakObjectPtr<APlayerController> Bound;
	TWeakObjectPtr<UWorld> BoundWorld;
	TWeakObjectPtr<UObject> PromptSource;
	TWeakObjectPtr<UActorComponent> CombatSource;
	TWeakObjectPtr<UBCOnlineServiceBase> OnlineSource;
	FDelegateHandle HitHandle;
	FDelegateHandle HurtHandle;
	FDelegateHandle OnlineHandle;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventHandles;
	bool bInputBound = false;

	TArray<TWeakObjectPtr<UObject>> Providers;
	TArray<FOpenPage> Pages;
	FBCHudData Hud;
	TArray<FBCToast> Toasts;
	TArray<FBCSubtitleLine> Subtitles;
	FBCSubtitleLine LastWords;
	/** Real seconds: when they were over. */
	double LastWordsUntil = -1000.0;
	TMap<FName, bool> Hiders;
	/** Seconds since each of them has asked the last time. */
	TMap<FName, float> HiderAge;
	/** Lets go of a scene or a small game that has ended without giving the screen back. */
	void DropOldHiders(float DeltaTime);

	// BCUINow.cpp
	/** What to do now and where, in one sentence. */
	void SayNow();
	/** The street goes on at a quarter of its speed while the wheel of weapons is open. Only for somebody who plays alone: it is everybody's time. */
	void SlowTime(bool bOn);
	bool bSlowed = false;
	/** False in the small game until its first job is done or turned down: until then nothing else is suggested. */
	bool IsTownOpen() const;
	/** How near the player has come to the job, and since when nothing has changed. */
	/** Which keys stand at the side: those that count now and that the player has not used yet. */
	/** The instruments must be on the screen. If they are not, says so in the log and puts them there again. */
	void WatchHud(float DeltaTime);
	/** Its lines of the page READY, see BCReady.h. */
	void AnswerReady();
	float LastYaw = 0.f;
	float Unpainted = 0.f;
	float TitleGone = 0.f;
	int32 HudRenewed = 0;
	FString HudState;
	mutable double PaintedAt = 0.0;
	mutable double MapPaintedAt = 0.0;
	mutable double PaperAt = 0.0;
	mutable TArray<FString> PaintedWords;
	mutable bool bWordsWanted = false;
	float FadeTarget = 0.f;
	float FadeRate = 1.f;

	TFuture<TSharedPtr<FBCMapData>> MapLoading;
	TSharedPtr<FBCMapData> Map;

	TArray<FBCUIPrompt> ProviderPrompts;
	TArray<FBCUIPrompt> SourcePrompts;
	/** Things near that can be used, asked a few times a second. */
	TArray<FBCThingView> Things;
	float ThingWait = 0.f;
	/** Beside Hud.Markers. */
	TArray<TWeakObjectPtr<AActor>> MarkerActors;
	TMap<int32, FVector> SmoothPlaces;
	FBCUIMission Mission;
	FBCUIChoice Choice;
	FBCUIShop Shop;
	bool bMission = false;
	bool bChoice = false;
	bool bShop = false;
	FName MissionShown;
	uint8 MissionShownPhase = 0;
	FName MissionTold;
	/** A question that waits until the hands are free, and has been announced. */
	FName ChoiceTold;
	/** The flag on the map was set by a hint and not by the player: it gives way to a task. */
	bool bOurFlag = false;
	FName ChoiceShown;
	float ChoiceAgain = 0.f;
	/** The question that the player has put away. Closed by anybody else, a question comes back at once. Until its time comes every other question goes first. */
	FName ChoicePutAway;
	FName StopAsked;
	FString LastToast;
	FName ShopShown;

	float ProviderWait = 0.f;
	float PollWait = 0.f;
	float RouteWait = 0.f;
	/** Where the player and the goal were when the route was made. */
	FVector RouteFrom = FVector::ZeroVector;
	FVector RouteTo = FVector::ZeroVector;
	float PlaceWait = 0.f;
	FName LastTown;
	FString LastStreet;
	int64 LastMoney = -1;
	float SinceBodyChange = 100.f;
	float SinceWeaponChange = 100.f;
	FName LastWeapon;
	int32 LastClip = 0;
	FString LastObjective;
	FVector2f WheelAim = FVector2f::ZeroVector;
	bool bWheelBlocks = false;
	/** When the key was pressed, or 0. */
	double PingSince = 0.0;
	TMap<int32, FString> KnownCrew;
	TMap<int32, float> ShoutsSeen;
	TMap<int32, float> PingsSeen;
	bool bCrewKnown = false;

	/** Kept for the life of the program, so that travelling between worlds does not bring the title back. */
	bool bTitleDone = false;
	/** The last day this screen has shown, and whose world it was. */
	TWeakObjectPtr<const UWorld> DayWorld;
	int32 DayShown = INDEX_NONE;
	bool bTitleShown = false;
	bool bCastOffered = false;
	bool bGamepad = false;
	bool bPhoto = false;
	bool bPausedByUs = false;
	/** Seconds since the person was last held until the town was there. */
	float HeldAgo = 100.f;
	FTSTicker::FDelegateHandle TickHandle;
	TSharedPtr<FBCNotes> Notes;
};
