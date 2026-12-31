#pragma once

#include "BCAITypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "SmartObjectRuntime.h"
#include "BCBrainComponent.generated.h"

class ABCNPCCharacter;
class ABCNPCController;

/** What a person bases a decision on. State Trees test these. */
UENUM(BlueprintType)
enum class EBCFact : uint8
{
	Down,
	Held,
	/** A mission is directing this person. */
	Commanded,
	Riding,
	Surrendering,
	/** Has an enemy and the nerve to fight. */
	WillFight,
	Cowering,
	Phoning,
	Panicked,
	/** Heard or saw something worth a look. */
	Alerted,
	Curious,
	Talking,
	FriendDown,
	/** An outlaw nearby has given up. */
	CanArrest,
	/** Told to stay or to watch the crowd. */
	Ordered,
	HasSeat,
	HasPost,
	Always,
	Count UMETA(Hidden)
};

/** The first row whose fact is true decides. Content/Python/bc/ai.py builds the State Trees from the same rows. */
struct FBCDecisionRow
{
	EBCFact Fact;
	EBCAIBehavior Behavior;
};

/** Where a fighter is in the plan. */
enum class EBCTactic : uint8 { Think, ToCover, InCover, Open, Advance, Flank, Retreat, Hunt };

struct FBCCoverSpot
{
	FVector Position = FVector::ZeroVector;
	/** Low cover is shot over; at a corner the person steps out to this side: -1 or 1. */
	int8 Side = 0;
	bool bLow = false;
	bool bValid = false;
};

/** Decides and acts for one person. Exists on the server only. */
UCLASS()
class BCAI_API UBCBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCBrainComponent();

	static TConstArrayView<FBCDecisionRow> GetTable(EBCAIRole Role);
	static FString GetTreeName(EBCAIRole Role);

	void SetPerson(ABCNPCCharacter* InPerson);
	void Start(const FBCAISpawn& Spawn);
	ABCNPCCharacter* GetPerson() const { return Person.Get(); }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- for the State Tree
	bool HasFact(EBCFact Fact) const { return (Facts & (1u << static_cast<uint8>(Fact))) != 0; }
	void BeginBehavior(EBCAIBehavior Next);

	// ---- from the world
	/** Somebody means this person harm, or a mission says so. */
	void Provoke(AActor* Attacker);
	/** Saw or heard something. Distance in cm; bSeen when it was in view. */
	void OnStimulus(const FBCAIStimulus& Stimulus, float Distance, bool bSeen);
	/** A gun is pointed at this person from close by. */
	void OnThreatened(APawn* By);
	/** With what: a weapon, or "vehicle" and "crash". */
	void OnHurt(AActor* By, float Amount, FName With);
	void OnCondition(EBCCondition Condition, AActor* By);
	void OnMoveDone(bool bSuccess);
	/** A friend shares where an enemy is. */
	void HearOf(AActor* Attacker, const FVector& Where);
	/** Out of the way of a car. Slowly, when it only creeps. */
	/** A car comes at them and is here in Seconds. They need a moment to understand it, more when they look elsewhere; then they run, jump, or stand there. */
	void SeeCar(const FVector& Aside, float Seconds, bool bSees);
	/** See IBCAIPerson::GetCarNoticed. */
	FVector2D CarNoticed = FVector2D::ZeroVector;
	void RecognisedOutlaw(APawn* Outlaw, float Fame, float Sympathy);
	void OnTalkedTo(APawn* By);
	bool TakeHostage(APawn* By);
	void ReleaseHostage(bool bKindly);
	void SendAway(APawn* By);
	/** Robbed: away from here, and once out of reach they tell it. */
	void RunRobbed(APawn* By);
	void OrderQuiet(APawn* By);
	void AddGrudge() { Sympathy -= 0.6f; }
	void AddThanks() { Sympathy += 0.4f; }
	/** Sits down here, for this many seconds. */
	void SitAt(const FTransform& Seat, float Seconds);
	bool RunToPhone(const FVector& Location);
	void OnWitnessEvent(EBCWitnessEvent Event);
	float GetWitnessNerve() const;
	void SearchCover();

	// ---- commands
	void CommandMove(const FVector& Destination, bool bRun, TFunction<void(bool)> OnDone);
	void CommandBehavior(EBCAIBehavior InBehavior, AActor* Focus);
	void ReleaseCommand();
	/** Whoever has walked to their work looks at it, and not the way they looked where they were made. */
	void SetPostYaw(float Yaw) { HomeYaw = Yaw; }
	void SetCommandSoft() { bSoftCommand = bCommanded; }
	void SetOrder(EBCAIOrder InOrder, AActor* Target, const FVector& Position);
	void SetLeader(APawn* InLeader, int32 InSlot);
	APawn* GetLeader() const { return Leader.Get(); }

	bool IsCalm() const;
	bool HasGoneInside() const { return bGoneInside; }
	AActor* GetEnemy() const { return Enemy.Get(); }
	const FVector& GetEnemyLastSeen() const { return LastSeen; }
	bool SeesEnemy() const { return bSeesEnemy; }
	/** Whoever gave up does not begin again when the robbers turn to go. */
	void MakePeace();
	float GetSympathy() const;
	float GetNosiness() const { return Nosiness; }
	float GetBravery() const { return Bravery; }
	bool HasSeen(const AActor* Outlaw) const { return Seen.Contains(Outlaw); }
	/** They have just sold something to somebody at their counter. */
	void OnSold();
	/** They have just seen somebody die. */
	void Shock(float Seconds) { ShockedUntil = FMath::Max(ShockedUntil, Now() + Seconds); }
	bool Say(FName Event, float Chance = 1.f, const TMap<FString, FString>& Words = TMap<FString, FString>());
	int32 CountGrudges() const { return Grudges.Num(); }

private:
	void Think(float DeltaTime);
	void GatherFacts();
	EBCAIBehavior Choose() const;
	void TickBehavior(float DeltaTime);
	/** The behaviour that really runs: a command may stand for any of them. */
	EBCAIBehavior Effective() const;
	void EndBehavior(EBCAIBehavior Old);

	void TickStroll(float DeltaTime);
	void TickWork(float DeltaTime);
	void TickSit(float DeltaTime);
	void TickTalk(float DeltaTime);
	void TickGawk(float DeltaTime);
	void TickFlee(float DeltaTime);
	void TickPhone(float DeltaTime);
	void TickSurrender(float DeltaTime);
	void TickGuard(float DeltaTime);
	void TickInvestigate(float DeltaTime);
	void TickFollow(float DeltaTime);
	void TickRide(float DeltaTime);
	void TickRevive(float DeltaTime);
	void TickArrest(float DeltaTime);
	void TickMoveTo(float DeltaTime);
	void FindSeat(bool bWanted = false);
	void LeaveSeat();
	void SmallLife();

	void StartCombat();
	void EndCombat();
	void TickCombat(float DeltaTime);
	void WatchEnemy(float DeltaTime);
	bool FindEnemy();
	void Attack();
	void AskForCover();
	bool StartFlank();
	void StartRetreat();
	void GiveUp(AActor* To);
	float GetNerve() const;
	bool IsEnemy(const AActor* Other) const;
	/** Somebody else of the town has already taken up the fight with a player, here in this street. */
	bool IsAnotherFighting() const;

	bool Go(const FVector& Where, float Speed, float Accept = 60.f);
	void Halt();
	void FaceActor(const AActor* Other);
	void FacePoint(const FVector& Point);
	void ClearFacing();
	void TurnTo(float Yaw, float DeltaTime);
	void SetSpeed(float Speed);
	/** As last asked for, before wounds. */
	float WantedSpeed = 0.f;
	IBCCombatantInterface* GetCombatant() const;
	ABCNPCController* GetMind() const;
	float Now() const;
	float DistanceTo(const FVector& Point) const;

	TWeakObjectPtr<ABCNPCCharacter> Person;
	TWeakObjectPtr<AActor> Enemy;
	TWeakObjectPtr<AActor> Fright;	// who or what to run from
	TWeakObjectPtr<APawn> Leader;
	TWeakObjectPtr<APawn> TalkPartner;
	TWeakObjectPtr<AActor> ArrestTarget;
	TWeakObjectPtr<AActor> CommandFocus;
	TWeakObjectPtr<AActor> OrderTarget;
	TWeakObjectPtr<APawn> FriendInNeed;
	TSet<TWeakObjectPtr<const AActor>> Seen;
	TSet<TWeakObjectPtr<const AActor>> Grudges;
	/** Whom this person watched doing something unlawful. */
	TSet<TWeakObjectPtr<const AActor>> SawCrimeOf;

	EBCAIRole Role = EBCAIRole::Civilian;
	EBCAIBehavior Current = EBCAIBehavior::Idle;
	uint32 Facts = 0;
	bool bHasTree = false;
	/** Robbed: who did it, and when they begin to tell. 0: nothing to tell. */
	TWeakObjectPtr<APawn> Robber;
	float TellAt = 0.f;
	float RunAt = 0.f;
	/** Since when the hand is on its way to the money; 0: it is not. */
	float ThrowSince = 0.f;
	void StopThrow();
	/** Told a player to drop the gun. Then putting it away ends the fight. */
	bool bToldGun = false;
	bool bStarted = false;
	float ThinkTimer = 0.f;
	float ThinkElapsed = 0.f;
	float BehaviorTime = 0.f;
	int32 Stage = 0;
	float StageTime = 0.f;
	/** What they were doing before they saw a face from the newspaper. */
	FName ActBefore;
	/** Out of a chair without a jump: up, down before it, or staying in it with the hands up. */
	void TickRise(float DeltaTime);
	bool bOnChair = false;
	bool bGetsUp = false;
	bool bSeatFear = false;
	/** Seconds since they began to get up; negative: not now. */
	float RiseAge = -1.f;
	float RiseRate = 1.f;
	FName RiseWord;
	FVector RiseFrom = FVector::ZeroVector;
	FVector RiseTo = FVector::ZeroVector;
	/** Hands up, and a step away from the gun. */
	float NextBackStep = 0.f;
	float BackUntil = 0.f;
	FVector BackWay = FVector::ZeroVector;
	bool bMoving = false;
	bool bArrived = false;

	// Character
	float Bravery = 0.4f;
	float Skill = 0.35f;
	float Nosiness = 0.5f;
	float Sympathy = 0.f;
	float HomeRadius = 0.f;
	FVector Home = FVector::ZeroVector;
	float HomeYaw = 0.f;

	// Feelings, as world times at which they end
	float PanicUntil = 0.f;
	float CowerUntil = 0.f;
	float GawkUntil = 0.f;
	float AlertUntil = 0.f;
	float TalkUntil = 0.f;
	float WorkPause = 14.f + FMath::FRandRange(0.f, 40.f);
	/** In a conversation on their chair: they stay on it. */
	bool TalksSeated(EBCAIBehavior Wanted) const;
	float DodgeUntil = 0.f;
	float DodgeFrom = 0.f;
	float NextCar = 0.f;
	bool bDives = false;
	bool bWasFallen = false;
	/** Seconds since the jump; negative: none. */
	float DiveAge = -1.f;
	bool TickDive(float DeltaTime);
	float CalmSince = 0.f;
	float NextSmallLife = 0.f;
	/** Shoulders at a wall for a while. */
	bool FindWall();
	float LeanUntil = 0.f;
	float NextLean = 0.f;
	float LeanYaw = 0.f;
	float NextWish = 0.f;
	/** After a word to a passer-by, quiet until then. */
	float NextHello = 0.f;
	/** The same for a horn, an elbow and a thing sold. */
	float NextGrumble = 0.f;
	/** They have seen somebody die: no small talk before this. */
	float ShockedUntil = 0.f;
	float FollowedFor = 0.f;
	float NextFollower = 0.f;
	float NextSale = 0.f;
	void NoticeBump();
	/** Think: a player who walks behind them for some seconds. */
	void NoticeFollower(float DeltaTime);
	/** Nobody stands in a doorway like a post: whoever is pushed by a player takes a step aside. */
	void MakeRoom();
	float NextThreatRoll = 0.f;
	FVector FrightPosition = FVector::ZeroVector;
	FVector AlertPosition = FVector::ZeroVector;
	FVector DodgeDirection = FVector::ZeroVector;
	float DodgeSpeed = 560.f;
	bool bPhoning = false;
	FVector PhoneLocation = FVector::ZeroVector;
	bool bSurrendering = false;
	bool bQuiet = false;	// told to lie still
	bool bGoneInside = false;
	float GoInsideBy = 0.f;
	int32 Talks = 0;
	/** When they were spoken to last. After two minutes it is a new conversation. */
	float TalkedAt = -1000.f;
	float Awareness = 0.f;
	int32 Challenges = 0;
	float NextChallenge = 0.f;

	// Commands and orders
	bool bCommanded = false;
	/** Ends at the first shot. */
	bool bSoftCommand = false;
	void DropSoftCommand();
	bool bCommandRun = false;
	EBCAIBehavior CommandType = EBCAIBehavior::MoveTo;
	FVector CommandPosition = FVector::ZeroVector;
	TFunction<void(bool)> CommandDone;
	EBCAIOrder Order = EBCAIOrder::Follow;
	FVector OrderPosition = FVector::ZeroVector;
	int32 Slot = 0;

	// Fighting
	EBCTactic Tactic = EBCTactic::Think;
	FBCCoverSpot Cover;
	bool bSeesEnemy = false;
	bool bCoverAsked = false;
	bool bPeeking = false;
	FVector LastSeen = FVector::ZeroVector;
	float LastSeenTime = -100.f;
	float SeenFor = 0.f;
	float ReactAt = 0.f;
	float TacticUntil = 0.f;
	float PeekUntil = 0.f;
	float NoCoverUntil = 0.f;
	float RetreatAgain = 0.f;
	float FightFear = 0.f;
	float NextEnemySearch = 0.f;
	float NextFlankRoll = 0.f;
	int32 Hunts = 0;
	bool bToldLost = false;

	/** When somebody at a rail looks again whether a horse stands there. */
	double NextHorseLook = 0.0;
	bool bHasSeat = false;
	/** The seat came from the building plan... */
	FName SeatMarker;
	/** ...or from a smart object somebody placed by hand. */
	FSmartObjectClaimHandle SeatClaim;
	FTransform SeatTransform;
	float SeatFor = 0.f;
	float NextSeatSearch = 0.f;
};
