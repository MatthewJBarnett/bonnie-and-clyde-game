#pragma once

#include "CoreMinimal.h"

class FJsonObject;
class FJsonValue;

/**
 * Missions, encounters and collectibles as read from Content/Data. Plain data, the same on every machine, never replicated.
 * The format is "Content format" in docs/ARCHITECTURE.md; docs/unreal/missions.md lists what was added to it.
 */

/** Which surface of a place is meant when several lie above each other. */
enum class EBCPlaceSlot : uint8
{
	Open,
	/** On the road surface, on the right-hand lane when the point is close to one. */
	Road,
	/** On a floor with a ceiling over it. */
	Inside,
	/** In a room of the highest storey. */
	Top,
	Roof,
	/** Cellar, tunnel, drain, mine. */
	Below,
	/** A use point or a door of a building: the height is right already, and nothing may be moved. */
	Mark
};

struct FBCPlaceDef
{
	enum class EKind : uint8 { None, Location, Point, Actor, Anchor };

	EKind Kind = EKind::None;
	/** Location id or actor key. */
	FName Id;
	/** World centimetres: the point itself, or the offset from the location, actor or anchor. Z is an extra height. */
	FVector Offset = FVector::ZeroVector;
	EBCPlaceSlot Slot = EBCPlaceSlot::Open;

	/**
	 * What the point means. The towns of the game have other lots and roads than the one the data was measured in, so this is looked up first.
	 * Front, Back, In: from the front door, the back wall or the middle of the building Ref; Right and Out in metres, as seen by somebody in the doorway who looks at the street.
	 * Way: Right is the share of the trip by road from Ref to RefTo.
	 */
	enum class ERef : uint8 { None, Front, Back, In, Way };
	ERef RefKind = ERef::None;
	FName Ref;
	FName RefTo;
	float Right = 0.f;
	float Out = 0.f;
	/** A use point of the building: its type, and its role or item: safe, work:teller, seat:customer. */
	FName Mark;
	FName MarkRole;
	/** A door of the building by kind: back, vault, main. In front of it, outside when it leads outside. */
	FName Door;

	bool IsSet() const { return Kind != EKind::None; }
};

struct FBCLineDef
{
	FName Speaker;
	FString Text;

	// ---- "Any crew" in docs/ARCHITECTURE.md: for every party but exactly Clyde and Bonnie. BCMissionCrew works it out.
	/** Cast id to what that person says, or is told, instead. */
	TMap<FName, FString> Own;
	/** Anyone may say it; with Any filled in, in these words. */
	bool bAny = false;
	FString Any;
	/** A part that one player keeps for the whole mission. */
	FName As;
	/** Left out unless the party is this large, or has this person in it. */
	int32 IfParty = 0;
	FName IfCast;
	/** Left out while this one is there: nobody mourns a person to their face. */
	FName UnlessCast;

	/** Worked out when it is said: this line and all others of its scene are recorded. */
	bool bVoiced = false;
};

/** What a choice, a stage or a reward changes in the world. */
struct FBCEffectsDef
{
	TMap<FName, FString> Flags;
	/** Dollars, added; may be negative. */
	double Money = 0.0;
	float Sympathy = 0.f;
	float Fame = 0.f;
	/** Stars, added. */
	float Heat = 0.f;
	TMap<FName, float> Opinions;
	/** Location id to changes of its state: guarded, boarded, open, priceFactor, burnt, robbedTimes. */
	TMap<FName, TMap<FName, float>> Places;
	TMap<FName, int32> Items;
	TArray<FName> Safehouses;
	TArray<FName> Weapons;
	TArray<FName> Vehicles;

	bool IsEmpty() const;
	void Append(const FBCEffectsDef& Other);
	/** For saved games: the same fields as in the content files. */
	TSharedRef<FJsonObject> ToJson() const;
	static FBCEffectsDef FromJson(const TSharedPtr<FJsonObject>& Object);
};

enum class EBCSpawnType : uint8 { Person, Vehicle, Prop, Pickup };

struct FBCSpawnDef
{
	FName Key;
	EBCSpawnType Type = EBCSpawnType::Person;
	FBCPlaceDef At;
	/** Unreal yaw in degrees. */
	float Yaw = 0.f;
	bool bHasYaw = false;
	/** Above 0 makes a group Key_0, Key_1... within Spread metres. */
	int32 Count = 0;
	float Spread = 4.f;
	/** Preset, vehicle model, prop or item. */
	FName What;
	FString Name;
	FName Behavior;
	FName Weapon;
	FName Faction;
	FName Resident;
	FName Outfit;
	FName Role;
	FName Driver;
	float Health = 0.f;
	bool bEssential = false;
	bool bFemale = false;
	bool bLocked = false;
	bool bHasColor = false;
	FColor Color = FColor::Black;
	/** Pickups: only of use in this mission, never goes into the pockets for good. */
	bool bQuest = false;
};

struct FBCShotDef
{
	FBCPlaceDef At;
	FBCPlaceDef Look;
	/** Centimetres in world axes, from the ground at At. */
	FVector From = FVector::ZeroVector;
	/** How far the camera travels during the shot. */
	FVector Move = FVector::ZeroVector;
	/** Vertical, degrees. */
	float Fov = 40.f;
	float Duration = 4.f;
	TArray<FBCLineDef> Lines;
	/** Somebody does something as the shot begins, like a nod. */
	FName ActKey;
	FName ActClip;
};

/** Where an actor stands in a scene and what they do. */
struct FBCMarkDef
{
	FName Key;
	FBCPlaceDef At;
	FBCPlaceDef Face;
	FName Clip;
};

struct FBCOptionDef
{
	FName Id;
	FString Text;
	FName Goto;
	FBCEffectsDef Effects;
};

enum class EBCFailKind : uint8 { Dead, VehicleDestroyed, HeatAbove, Distance, Detected, Kills, Everybody, Fragile };

struct FBCFailDef
{
	EBCFailKind Kind = EBCFailKind::Dead;
	FName Key;
	float Value = 0.f;
	/** Fragile: what the bar is called. Empty: Slipping. */
	FString Label;
	/** Said instead of the failMessage of the stage when it is this that went wrong. */
	FString Message;
};

struct FBCWaveDef
{
	float Delay = 0.f;
	TArray<FBCSpawnDef> Spawns;
};

enum class EBCStageType : uint8
{
	Goto, Cutscene, Dialogue, Choice, Enter, Steal, Deliver, Collect, Eliminate, Defend, Escape, Lose, Chase, Follow, Escort, Destroy, Rob, Race,
	Minigame, Survive, Wait, Interact, Photograph, Sneak, HoldUp, Rescue, Buy, Plant, Switch, Label, Jump, Ending, Count
};

/** One thing to do in a second task, at a place or at somebody. */
struct FBCFriendStepDef
{
	FBCPlaceDef At;
	FString Prompt;
	float Hold = 1.5f;
};

/** A second task beside the story, for whoever is not busy with the first. Never needed, and never there for one person alone. */
struct FBCFriendDef
{
	FString Task;
	/** Only for this character. None: for anybody. */
	FName Who;
	FName Not;
	/** From how many players on. */
	int32 Party = 2;
	/** A post: whoever stands within Radius metres of the first place is not seen, and the people of a sneak notice the others more slowly. */
	bool bWatch = false;
	float Radius = 4.f;
	/** The people of a sneak look the other way for so many seconds. Can be done again after a while. */
	float Distract = 0.f;
	TArray<FBCFriendStepDef> Steps;
	FBCEffectsDef OnDone;
	/** Seconds that the main task gains, when it has a clock. */
	float Time = 0.f;
};

struct FBCStageDef
{
	EBCStageType Type = EBCStageType::Wait;

	// ---- any stage
	FString Objective;
	/** A gun in the hand answers for the player: in the house the job is about, or at a question, it goes on at this label and the robbery begins. */
	FName Gun;
	TArray<FBCLineDef> Say;
	TArray<FBCFailDef> FailIf;
	TArray<FBCSpawnDef> Spawns;
	TArray<FName> Remove;
	FBCEffectsDef OnDone;
	/** Losing is a turn in the story: these effects instead of OnDone, and on to FailGoto or the next stage. No failed screen. */
	FBCEffectsDef OnFail;
	FName FailGoto;
	bool bGoesOnWhenLost = false;
	/** On a way with a time limit: when the time is up onFail happens, but the way still has to be gone to its end. */
	bool bArriveLate = false;
	/** On sneak: seconds in which something loud covers every step, and seconds of quiet in between. They are heard then, not seen. */
	float NoiseLoud = 0.f;
	float NoiseQuiet = 0.f;
	FString FailMessage;
	/** Second tasks. They stay until another stage brings its own (or an empty list), or moves everybody. */
	TArray<FBCFriendDef> Friends;
	bool bFriends = false;
	FBCPlaceDef Teleport;
	FName Music;
	FName Weather;
	FName Grade;
	TMap<FName, int32> Weapons;
	TMap<FName, FName> Outfits;
	float TimeLimit = 0.f;
	/** Negative: leave as it is. */
	float Heat = -1.f;
	float Hour = -1.f;
	bool bMusic = false;
	bool bCheckpoint = false;
	bool bOptional = false;
	bool bOnFoot = false;
	bool bInVehicle = false;
	/** On sneak: being seen is harmless, hurrying is not. */
	bool bAmongPeople = false;
	bool bLimp = false;
	bool bDisarm = false;
	/** "<place>/<kind of door>" to open, shut, locked or unlocked. Put back when the mission is over and nobody is near. */
	TMap<FName, FName> Doors;
	/** People who walk to a place when the stage begins. */
	TMap<FName, FBCPlaceDef> Moves;
	/** Whoever finishes this stage has cut the telephone line of this place. */
	FName CutLine;
	/** A car that stands across the road at the stage's place once it is done. */
	FName Across;

	// ---- by type
	FBCPlaceDef At;
	/** Metres. */
	float Radius = 0.f;
	bool bStealth = false;
	FString Title;
	TArray<FBCShotDef> Shots;
	TArray<FBCMarkDef> Marks;
	FName Swap;
	FName Flash;
	FName Ambient;
	FName Fade;
	bool bSilence = false;
	/** Somebody dies here: see ABCMissionRun::HushUntil. */
	bool bHush = false;
	FName With;
	TArray<FBCLineDef> Lines;
	FString Prompt;
	TArray<FBCOptionDef> Options;
	/** An actor key, "any" or a model. */
	FName Vehicle;
	FBCPlaceDef Deliver;
	int32 Seat = INDEX_NONE;
	FName Item;
	int32 Count = 1;
	FName Ped;
	FName Key;
	TArray<FName> Keys;
	TArray<FName> Detectors;
	float Seconds = 0.f;
	TArray<FBCWaveDef> Waves;
	float HeatBelow = 1.f;
	/** Metres. */
	float Distance = 0.f;
	float MinDistance = 0.f;
	float MaxDistance = 0.f;
	TArray<FBCPlaceDef> Path;
	/** Dollars. */
	float MinMoney = 0.f;
	/** Rob: all of it lies in the open, in the drawers, and the first of them is called this. */
	FString Till;
	int32 Laps = 1;
	TArray<FName> Rivals;
	FName Game;
	/** The opts object, for the minigames module. May be null. */
	TSharedPtr<FJsonObject> GameOptions;
	float Hold = 1.5f;
	/** On interact: the office whose file has to be read (IBCWordInterface). Done when the reader has chosen what to do with it; sets file_took, file_changed, file_planted or file_left, and file_empty. */
	FName Desk;
	float Fuse = 0.f;
	/** Character of a switch, label of a jump, name of a label. */
	FName To;
	FName IfFlag;
	FName EndingId;
	FString EndingText;
	/** Stop the train near this place, or roll it from TrainStop to TrainTo. */
	FName TrainStop;
	FName TrainTo;

	/** Things done by hand have their "say" lines when they are done, everything else when the task is given. */
	bool SpeaksAfterwards() const;
	/** Label, jump: no time passes. */
	bool IsControl() const { return Type == EBCStageType::Label || Type == EBCStageType::Jump; }
	static FName TypeName(EBCStageType Of);
};

enum class EBCMedalKind : uint8 { Time, NoKills, NoDamage, Stealth, Accuracy, VehicleHealth };

struct FBCMedalDef
{
	FName Id;
	FString Text;
	EBCMedalKind Kind = EBCMedalKind::Time;
	float Value = 0.f;
};

struct FBCSetupDef
{
	float Hour = -1.f;
	FName Weather;
	float Heat = -1.f;
	FName Character;
	TMap<FName, int32> Weapons;
	FBCPlaceDef Teleport;
	TArray<FName> Companions;
	bool bSolo = false;
	bool bDisarm = false;
	/** They walk with a limp and lose no speed. */
	TArray<FName> Limp;
	/** Places this mission has for itself: it brings the staff, keeps the shop open by day, and nobody else robs it meanwhile. */
	TArray<FName> Holds;
};

/** Where an encounter may happen. */
struct FBCWhereDef
{
	/** road, town, wild or camp. */
	FName Kind;
	FName Surface;
	TArray<FName> Regions;
	/** 1 night only, 0 day only, -1 any time. */
	int32 Night = -1;
	/** Location ids: it happens within sight of one of them. */
	TArray<FName> Near;
	/** From and to, game hours; from above to crosses midnight. Both negative: any hour. */
	float FromHour = -1.f;
	float ToHour = -1.f;
	/** clear, rain... as in the missions; empty for any. */
	TArray<FName> Weather;
	/** 1 to 12; empty for any. */
	TArray<int32> Months;
};

struct FBCMissionDef
{
	FName Id;
	FString Title;
	FString Date;
	FString Chapter;
	FName Theme;
	FString Blurb;
	/** For the card of the job: how long it takes, 0 when nobody has said, and the pay in words where one number will not do. */
	int32 Minutes = 0;
	FString Pays;
	FString Epilogue;
	/** What really happened: for the journal, once the chapter is over, and the same for every character. */
	FString History;
	bool bStory = false;
	/** Offered by itself as soon as it can be. */
	bool bAuto = false;
	bool bEncounter = false;
	/** A scene, not a job: over as soon as it ends, without a result page, and not in the journal. */
	bool bQuiet = false;
	int32 Order = 0;

	bool bHasGiver = false;
	FString GiverName;
	FName GiverPreset;
	FName GiverResident;
	FBCPlaceDef GiverAt;
	/** Which way they look while they wait, where the file says so ("heading" of the giver). */
	bool bGiverYaw = false;
	float GiverYaw = 0.f;

	TArray<FName> NeedMissions;
	TMap<FName, FString> NeedFlags;
	float HeatMax = -1.f;
	int32 AfterDay = -1;
	int32 BeforeDay = -1;
	/** Side missions that feel the same when one follows the other share a word here. */
	TArray<FName> Alike;
	/** When more side missions are open than are offered at once, the smallest comes first. 0: after those, by the day on which they open. */
	int32 Turn = 0;
	/** Chapters of 1930: their day, before the calendar of 1932 begins, so it is negative. 0: none. */
	int32 RememberedDay = 0;
	FName NeedCharacter;
	/** The party needs at least one of these. */
	TArray<FName> NeedCast;
	/** Written text to what every party but Clyde and Bonnie reads: objectives, prompts, options, endings, titles, blurb, epilogue. */
	TMap<FString, FString> CrewText;

	FBCSetupDef Setup;
	TArray<FBCSpawnDef> Spawns;
	TArray<FBCStageDef> Stages;
	FBCEffectsDef Rewards;
	TArray<FBCMedalDef> Medals;

	// ---- encounters
	FBCWhereDef Where;
	float Weight = 1.f;
	float CooldownHours = 24.f;
	bool bOnce = false;

	/** The text as this party reads it. */
	const FString& Words(const FString& Text, bool bPair) const
	{
		const FString* Other = bPair || CrewText.IsEmpty() ? nullptr : CrewText.Find(Text);
		return Other ? *Other : Text;
	}
	int32 FindLabel(FName Label) const;
	/** The robbery that this stage leads up to without a choice in between, or null: aiming at the guard already begins it. */
	const FBCStageDef* FindRobberyAhead(int32 Stage) const;
	/** The spawn that makes this key, also Key_3 of a group. Null when nothing does. */
	const FBCSpawnDef* FindSpawn(FName Key) const;
	/** Stays with the mission instead of going into the pockets. */
	void MarkQuestItem(FName Key);
	/**
	 * Bank jobs are written in words and distances ("behind the counter", "round the back"). This works out which safe, window, door, telephone line and car they mean,
	 * where the file does not say so itself. Banks: ids of all banks.
	 */
	void Understand(const TSet<FName>& Banks);
	/** Walks every branch without a world: labels exist, keys are spawned somewhere, every path ends. Locations and Cast are the known ids. */
	void Check(const TSet<FName>& Locations, const TSet<FName>& Cast, TArray<FString>& OutProblems) const;
};

struct FBCCollectibleDef
{
	FName Id;
	/** poems, photos, clippings, coins, records or plates. */
	FName Set;
	FString Title;
	FString Text;
	FBCPlaceDef At;
	FBCEffectsDef Reward;
};

/** All of it, parsed once per game. */
class FBCMissionLibrary
{
public:
	/** Entries returns what is in Content/Data/<name>.json. */
	void Load(TFunctionRef<TArray<TSharedPtr<FJsonValue>>(FName)> Entries);

	const FBCMissionDef* Find(FName Id) const;
	const TArray<TSharedPtr<FBCMissionDef>>& GetMissions() const { return Missions; }
	const TArray<TSharedPtr<FBCMissionDef>>& GetEncounters() const { return Encounters; }
	const TArray<FBCCollectibleDef>& GetCollectibles() const { return Collectibles; }
	/** What the parser did not understand. Empty for healthy data. */
	const TArray<FString>& GetProblems() const { return Problems; }

private:
	TArray<TSharedPtr<FBCMissionDef>> Missions;
	TArray<TSharedPtr<FBCMissionDef>> Encounters;
	TArray<FBCCollectibleDef> Collectibles;
	TMap<FName, TSharedPtr<FBCMissionDef>> ById;
	TArray<FString> Problems;
};
