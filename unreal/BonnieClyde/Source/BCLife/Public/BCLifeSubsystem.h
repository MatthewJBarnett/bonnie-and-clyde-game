#pragma once

#include "BCLifeTypes.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCLifeSubsystem.generated.h"

class ABCGameState;
class ABCPlayerState;
class APlayerState;
class FBCLegend;
class FBCLegendBook;
class FBCLifeData;
class FBCLifeScenes;
class FBCWord;
class FJsonObject;
class IBCAIPerson;
class IBCAIService;
class IBCLawInterface;
class UBCLegendStateComponent;
class UBCLifePlayerComponent;
class UBCLifeStateComponent;
class UBCRecordComponent;
struct FBCEvent;
struct FBCGate;
struct FBCResidentData;
struct FBCResidentLife;
struct FBCRoutineRow;

/** Something that happened, as it really was. Only the server knows this one. */
struct FBCLifeFact
{
	FBCPublicFact Public;
	/** Who did it, recognised or not. */
	TArray<FName> Doers;
	FVector Position = FVector::ZeroVector;
	/** 1 is ordinary, 3 the talk of the state. */
	float Weight = 1.f;
	/** Residents saw it, a body lies there, or a till is empty. */
	bool bPublic = false;
	/** Total hours after which the papers have done with it. */
	float NewsUntil = 0.f;
};

/** One thing somebody knows. */
struct FBCKnownFact
{
	int32 Fact = 0;
	/** None: saw it. */
	FName From;
	float Hours = 0.f;
	uint8 Hops = 0;
	/** Knows who did it. */
	bool bNames = false;
};

/** Where somebody last saw a player. */
struct FBCSighting
{
	FName Place;
	FVector Position = FVector::ZeroVector;
	float Hours = -1000.f;
};

/** Away: in jail, on a journey, gone for good. Nobody meets them until they are back. */
enum class EBCFate : uint8 { Fine, Hurt, Dead, Away };
enum class EBCFavourStage : uint8 { None, Asked, Done };
enum class EBCMotion : uint8 { There, Walking, Driving };
enum class EBCPlaceChange : uint8 { Shut, Board, Guard, Burn, Restore };
enum class EBCBodyMode : uint8 { Settling, Moving, Busy, Talking, Scared, Riding };

/** One named person. The first part is saved. */
struct FBCResidentState
{
	const FBCResidentData* Data = nullptr;

	/** Feelings about each member of the cast, on top of BaseOpinion. */
	TMap<FName, float> Opinion;
	TArray<FBCKnownFact> Known;
	TMap<FName, FBCSighting> Seen;
	/** The mission whose "after" they live now. */
	FName Stage;
	EBCFate Fate = EBCFate::Fine;
	float FateUntil = 0.f;
	/** While away, or about to go: jail left visit. */
	FName AwayWhy;
	/** Hours they will be away, 0 for good; counted from when they have really gone. */
	float AwayFor = 0.f;
	/** A mind of BCAI sent them, and a mind brings them back. */
	bool bAwayByMind = false;
	/** Above 0: the resident is dead, and this is whoever came after them (IBCRippleInterface). Same work, another person. */
	int32 Generation = 0;
	FString StandName;
	FString StandLine;
	int32 StandSeed = 0;
	EBCFavourStage Favour = EBCFavourStage::None;
	FName FavourBy;
	/** Total hours until which money, or fear, keeps their mouth shut. */
	float SilentUntil = 0.f;
	TSet<FName> Met;
	/** Mission lines already spoken. */
	TSet<FName> SaidAbout;

	// ---- Live
	FName At;
	FName Do;
	FVector Target = FVector::ZeroVector;
	float TargetYaw = 0.f;
	bool bTargetInside = false;
	/** The day on which they last turned the key of the place they work at. */
	int32 KeyDay = -1;
	int32 PlanKey = -1;
	EBCMotion Motion = EBCMotion::There;
	FVector Position = FVector::ZeroVector;
	/** Corners of the way still to go. */
	TArray<FVector> Route;
	float RouteLength = 0.f;
	float RouteDone = 0.f;
	float RouteSpeed = 0.f;
	/** Total hours until which a knock on the door keeps them up. */
	float AwakeUntil = 0.f;
	FName LastLineOf;
	int32 LastLine = INDEX_NONE;

	TWeakObjectPtr<APawn> Body;
	TWeakObjectPtr<APawn> Car;
	EBCBodyMode Mode = EBCBodyMode::Settling;
	/** World seconds. */
	double ModeSince = 0.0;
	double NextTry = 0.0;
	uint32 MoveSerial = 0;
	/** On the way to Route[Waypoint]. */
	bool bWalking = false;
	int32 Waypoint = 0;
	int32 Fails = 0;
	FName BorrowedBy;

	/** Alive and in this part of the world. */
	bool IsAlive() const { return Fate != EBCFate::Dead && Fate != EBCFate::Away; }
	const FBCKnownFact* Knows(int32 Fact) const
	{
		return Known.FindByPredicate([Fact](const FBCKnownFact& Item) { return Item.Fact == Fact; });
	}
};

/** What has happened to one place. All times are total game hours. */
struct FBCPlaceRecord
{
	float ShutUntil = 0.f;
	float BoardedUntil = 0.f;
	float GuardedUntil = 0.f;
	float BurntUntil = 0.f;
	float MourningUntil = 0.f;
	float GratefulUntil = 0.f;
	/** When it was robbed; the last ten days count. */
	TArray<float> Robbed;
	/** The regular keeper is dead since then; 0 when not. */
	float KeeperDied = 0.f;

	// Live
	float BurnSeconds = 0.f;
	/** Really shut: the last customer, or robber, has left. */
	bool bDoorLocked = false;
	/** Cast id of whoever lit the last fire here. */
	FName FireBy;
	/** World seconds of that fire; negative when there was none. */
	double FireAt = -1.0;
	TWeakObjectPtr<APawn> Guard;
	double NextGuard = 0.0;
};

/** What a member of the cast has going with the residents. It belongs to the character, so it survives reconnecting. */
struct FBCLifeDealings
{
	TArray<FBCLifeSecret> Secrets;
	/** Letters in the pocket: the resident who wrote it. */
	TArray<FName> Letters;
	/** Informers a friend has warned about. */
	TSet<FName> Warned;
	/** Total hours of the last betrayal. */
	float LastBetrayal = -1000.f;

	// Live
	FBCLifeTalk Talk;
	double TalkSince = 0.0;
	/** The small game: with whom, when, and how many times in a row. */
	FName PlainWith;
	double PlainAt = 0.0;
	int32 PlainTimes = 0;
	FName HiddenBy;
	double HiddenSince = 0.0;
	double CoolSince = 0.0;
	FVector HiddenFrom = FVector::ZeroVector;
	TWeakObjectPtr<APawn> HiddenPawn;
	/** The prompt that lets them out. A friend can use it too. */
	TWeakObjectPtr<AActor> WayOut;
	/** Seconds spent listening where a secret can be overheard. */
	float Listening = 0.f;
};

/** Somebody has told the law; it takes a while to arrive. */
struct FBCTip
{
	FName Resident;
	FName CastId;
	FVector Position = FVector::ZeroVector;
	FName Place;
	float Due = 0.f;
	int32 Fact = 0;
};

/** One player as this module sees them. */
struct FBCLifePlayer
{
	ABCPlayerState* State = nullptr;
	APawn* Pawn = nullptr;
	FName CastId;
	FVector Position = FVector::ZeroVector;
	bool bMasked = false;
	bool bInCar = false;
	float Heat = 0.f;
};

/**
 * The lives of the residents. Runs on the server only: far away they are a few numbers, near a player each has one body, made by BCAI.
 * Everyone sees them through UBCLifeStateComponent, UBCLifePlayerComponent and the bodies. Other modules use IBCLifeInterface, never this class.
 */
UCLASS()
class BCLIFE_API UBCLifeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool IsReady() const { return bReady; }
	/** Total game hours. */
	float Now() const;
	double Seconds() const;

	// ---- People
	FBCResidentState* Find(FName Id) const;
	FBCResidentState* FindByBody(const AActor* Actor) const;
	const TArray<TSharedPtr<FBCResidentState>>& GetPeople() const { return People; }
	const TArray<FBCLifePlayer>& GetPlayers() const { return Players; }
	const FBCLifePlayer* FindPlayer(const APawn* Pawn) const;
	const FBCLifePlayer* FindPlayer(const APlayerState* State) const;
	const FBCLifePlayer* FindPlayerByCast(FName CastId) const;
	bool SetAway(FName Id, float Hours, FName Why, bool bByMind = false);
	APawn* Borrow(FName Id, FName Reason, const FTransform& At);
	void BringBack(FName Id);
	void Return(FName Id, FName Reason);
	bool Knock(FName Building, APawn* By);
	/** A living resident who works there and is there, or none. */
	FName KeeperOf(FName Place) const;

	// ---- Feelings and memory
	float OpinionOf(const FBCResidentState& Resident, FName CastId) const;
	void Shift(FBCResidentState& Resident, FName CastId, float Delta);
	void Report(const FBCDeedReport& Report);
	int32 AddFact(EBCDeed Deed, const TArray<FName>& Doers, bool bRecognised, FName Place, FName Victim, const FVector& Position, int32 Amount, float Weight, bool bPublic);
	void Learn(FBCResidentState& Resident, int32 Fact, FName From, uint8 Hops, bool bNames);
	const FBCLifeFact* FindFact(int32 Id) const { return Facts.Find(Id); }
	void NotifyLodging(const APlayerState* Player, FName Place);
	void NotifyMission(FName Mission, const TArray<FName>& Doers);
	void Publish(const FString& Headline, const FString& Body, FName Town, int32 Importance);

	// ---- Talk
	bool Talk(APawn* Person, APawn* By);
	void Choose(ABCPlayerState* Player, FName Option, uint8 Serial);
	void EndTalk(FName CastId, bool bSayGoodbye);
	void ComeOut(FName CastId);

	// ---- Places
	void ChangePlace(FName Place, EBCPlaceChange Change, float Hours);

	// ---- Shared by the parts of this module
	FBCWeatherSample WeatherAt(const FVector& Where) const;
	void SetPriceFactor(FName PlaceId, float Factor, FName Source);
	FString ExportSave() const;
	bool ImportSave(const FString& Json);
	const FBCLifeData& Data() const;
	UBCLifeStateComponent* State() const { return StateComponent.Get(); }
	// ---- The word, the legend and the record. Only once IsReady
	FBCWord& Word() const { return *WordDesk; }
	FBCLegend& Legend() const { return *LegendDesk; }
	UBCLegendStateComponent* LegendState() const { return LegendComponent.Get(); }
	UBCRecordComponent* Record() const { return RecordComponent.Get(); }
	/** Somebody here has heard of them, or knows what they did. */
	bool HasHeard(const FBCResidentState& Resident, FName CastId) const;
	FName NearestPlaceTo(const FVector& Position) const { return NearestPlace(Position, 6000.f); }
	void TellPlayer(const FBCLifePlayer& Player, const FString& Text, bool bBad) const { Tell(Player, Text, bBad); }
	IBCAIService* AI() const;
	IBCLawInterface* Law() const;
	void Raise(const TCHAR* Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name = NAME_None, float Amount = 0.f) const;
	/** The spot for an activity in a building, or in front of it. Seed picks one of several. False when the place is unknown. */
	bool FindSpot(FName Place, FName Do, uint32 Seed, FTransform& Out, bool& bOutInside) const;
	FVector DoorOf(FName Place) const;
	/** Puts a point on whatever is under it: pavement, porch, ground. False when nothing has loaded there. */
	bool Ground(FVector& InOut) const;
	/** True when some player could see a person appear or vanish there. */
	bool IsWatched(const FVector& Where, float MinimumDistance) const;
	float NearestPlayer(const FVector& Where) const;
	/** Actor to cast id: a player, their car, a companion. None for everybody else. */
	FName CastOf(const AActor* Actor) const;
	/** Speaks for a resident: aloud when they have a body. */
	void SayAloud(FBCResidentState& Resident, const FString& Line) const;

	// ---- For the console
	FString Describe(FName Id) const;
	bool ForceScene(FName Id);
	/** Skips the reasons for and against. */
	bool ForceTip(FName Id);
	bool TryBetray(FBCResidentState& Resident, const FBCLifePlayer& Player, bool bForced);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void StartUp();
	void Listen(const TCHAR* Tag, void (UBCLifeSubsystem::*Function)(const FBCEvent&));
	void RefreshPlayers();
	/** Before unused objects are thrown away: Players holds bare pointers between two rounds, and whoever has left must not stay in it. */
	void ForgetGone();
	FDelegateHandle GarbageHandle;

	// BCLifeResidents.cpp
	bool IsOpen(const FBCGate& Gate) const;
	/** On the map at this point of the story. */
	bool IsHere(const FBCResidentState& Resident) const;
	const FBCResidentLife& LifeOf(const FBCResidentState& Resident) const;
	const FBCRoutineRow* RowFor(const FBCResidentState& Resident, int32 Weekday, float Hour) const;
	void Plan(FBCResidentState& Resident, bool bJump);
	void SetOff(FBCResidentState& Resident, const FTransform& To, bool bInside, bool bJump);
	void StepFar(FBCResidentState& Resident, float DeltaHours);
	void StepPeople(float DeltaTime);
	bool WantsBody(const FBCResidentState& Resident, float Distance) const;
	void Embody(FBCResidentState& Resident);
	void Release(FBCResidentState& Resident);
	void StepBody(FBCResidentState& Resident);
	void WalkOn(FBCResidentState& Resident);
	/** The first to come to work in the morning unlocks the door. */
	bool BringsKey(const FBCResidentState& Resident) const;
	void Alarm(const FVector& Where, float Radius);
	/** So that BCAI does not seat a customer on the same chair. */
	void ReserveSpot(const FBCResidentState& Resident) const;
	void SetMode(FBCResidentState& Resident, EBCBodyMode Mode);
	APawn* FindBodyInWorld(FName Id) const;
	void Die(FBCResidentState& Resident, AActor* By);
	/** Successors who have arrived take over the counter, the bed and the way to work. */
	void StepSuccessors();
	/** The few the story needs take a great deal before they fall, and nothing more once they lie there. */
	void Protect(FBCResidentState& Resident) const;
	/** Whoever sings for a living sings about the crew, once there is a song. */
	void StepSingers();
	void PublishDead();
	/** Those who go, are gone, or come back; and what the minds of BCAI know of it. */
	void StepAway();
	void GoAway(FBCResidentState& Resident);
	void ComeBack(FBCResidentState& Resident);
	/** One small story in the paper of their town, unless somebody else has told it. */
	void PrintAway(const FBCResidentState& Resident, const TCHAR* What);
	FString NameOf(const FBCResidentState& Resident) const;
	FString SuccessorLine(FBCResidentState& Resident) const;

	// BCLifeMemory.cpp
	void OnCombat(const FBCEvent& Event);
	void OnDeath(const FBCEvent& Event);
	void OnAI(const FBCEvent& Event);
	void OnVehicle(const FBCEvent& Event);
	void OnLaw(const FBCEvent& Event);
	void OnRobbery(const FBCEvent& Event);
	void OnMission(const FBCEvent& Event);
	void OnPrompt(const FBCEvent& Event);
	void OnPoem(const FBCEvent& Event);
	/** A player has said to somebody's face who did it. */
	void OnTold(const FBCEvent& Event);
	/** Puts a fact into the record of deeds, and sees to it that somebody finds out in the end. */
	void WriteDown(FBCLifeFact& Fact);
	/** An officer writes his report: escapes and arrests. */
	void TellOffice(int32 Id, FName Crime, FName CastId, const FVector& Position, float Stars, float Sympathy, float Weight);
	bool IsMasked(FName CastId) const { const FBCLifePlayer* Player = FindPlayerByCast(CastId); return Player && Player->bMasked; }
	/** Opinion from which somebody opens the door to them. */
	float HideNeeds(FName CastId) const;
	float FeelAbout(const FBCResidentState& Resident, const FBCLifeFact& Fact) const;
	void Witness(FBCLifeFact& Fact, bool bRecognised);
	void Gossip();
	void Tell(FBCResidentState& From, FBCResidentState& To, FName Place);
	void Look();
	void Listeners(float DeltaTime);
	void Forget();
	void ThinkOfBetrayal();
	void StepTips();
	void Press(bool bNewDay);
	FName NearestPlace(const FVector& Position, float Radius) const;

	// BCLifeTalk.cpp
	FString Line(FBCResidentState& Resident, FName Kind);
	FString Greeting(FBCResidentState& Resident, const FBCLifePlayer& Player);
	void Offer(FBCResidentState& Resident, const FBCLifePlayer& Player, const FString& LineText);
	FString News(FBCResidentState& Resident, const FBCLifePlayer& Player);
	void Finish(FBCResidentState& Resident, const FBCLifePlayer& Player);
	bool IsHarmKnown(const FBCResidentState& Resident, FName CastId) const;
	FString Gossipy(const FBCLifeFact& Fact, const FBCKnownFact& Known) const;
	bool Hide(FBCResidentState& Resident, const FBCLifePlayer& Player);
	void StepHidden(float DeltaTime);
	bool LearnSecret(const FBCLifePlayer& Player, FName Secret);
	void StepTalks();
	void PublishDealings();
	void StepSearchPrompts();
	void Search(const FBCLifePlayer& Player, FName Secret);
	bool SearchSpot(FName Secret, FVector& Out) const;
	void Tell(const FBCLifePlayer& Player, const FString& Text, bool bBad) const;
	UBCLifePlayerComponent* ComponentOf(APlayerState* Player) const;

	// BCLifePlaces.cpp
	void Robbed(FName Place, bool bViolent);
	/** How long a place stays shut that was to be shut for so many hours. In the small game never longer than until six the next morning. */
	float ShutUntilAfter(float Hours) const;
	void StepPlaces(float DeltaTime);
	void StepGuard(FName Id, FBCPlaceRecord& Record);
	void PublishPlaces();

	TArray<TSharedPtr<FBCResidentState>> People;
	TMap<FName, TSharedPtr<FBCResidentState>> ById;
	TMap<int32, FBCLifeFact> Facts;
	int32 NextFact = 1;
	int32 AwayLook = 0;
	/** Only while a death is being written down: the name of the dead, when they were somebody of BCAI's minds. */
	FString FallenName;
	TMap<FName, FBCPlaceRecord> Places;
	TMap<FName, FBCLifeDealings> Dealings;
	TArray<FBCTip> Tips;
	TArray<FBCLifePlayer> Players;
	/** Missions already counted, so that a replay of a save does not print them twice. */
	TSet<FName> MissionsDone;
	TMap<FName, TWeakObjectPtr<AActor>> SearchPrompts;
	/** Places where dynamite opened the safe, until the robbery is over. */
	TSet<FName> VaultsBlown;
	/** Story and person, and the hour it was last told. */
	TMap<FName, float> LastStory;
	void TellStory(FName Kind, FName About, const FVector& Position, int32 Cents, int32 Importance);
	/** What missions did to prices, by place. 1 is ordinary and not listed. */
	/** Place, then who set it. */
	TMap<FName, TMap<FName, float>> PriceFactors;
	/** Secrets whose money is gone, for everybody. */
	TSet<FName> Emptied;
	TSharedPtr<FBCLifeScenes> Scenes;
	TSharedPtr<FBCWord> WordDesk;
	TSharedPtr<FBCLegend> LegendDesk;
	TWeakObjectPtr<UBCLegendStateComponent> LegendComponent;
	TWeakObjectPtr<UBCRecordComponent> RecordComponent;
	/** Place to how the job there began: door dark con. */
	TMap<FName, FName> JobHow;
	double NextVerse = 0.0;
	int32 VerseIndex = 0;

	TWeakObjectPtr<UBCLifeStateComponent> StateComponent;
	struct FListener
	{
		FGameplayTag Tag;
		FDelegateHandle Handle;
	};
	TArray<FListener> Handles;

	bool bReady = false;
	float LastHours = -1.f;
	float LastPlanHours = -1000.f;
	double LastAlarm = 0.0;
	int32 LastHour = -1;
	float FastIn = 0.f;
	float SlowIn = 0.f;
	float GossipHours = 0.f;
	int32 LookCursor = 0;
	/** At most one long search for a road route in a frame. */
	int32 RoutesLeft = 0;

	friend class FBCLifeScenes;
};
