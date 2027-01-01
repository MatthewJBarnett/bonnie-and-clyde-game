#pragma once

#include "BCFall.h"
#include "BCAITypes.h"
#include "GameFramework/Character.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Templates/PimplPtr.h"
#include "BCNPCCharacter.generated.h"

class ABCNPCController;
class UAnimSequence;
class UBCBrainComponent;
struct FBCNPCLife;
class UBCNPCAnimInstance;
class UNavigationInvokerComponent;
class UStaticMeshComponent;

/** Who this person is. Sent once. */
USTRUCT(BlueprintType)
struct FBCNPCIdentity
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "AI") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "AI") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "AI") FName Look;
	UPROPERTY(BlueprintReadOnly, Category = "AI") int32 Seed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "AI") EBCAIRole Role = EBCAIRole::Civilian;
	UPROPERTY(BlueprintReadOnly, Category = "AI") EBCAIFaction Faction = EBCAIFaction::Civilian;
	/** Index in the crowd plan, or -1. */
	UPROPERTY(BlueprintReadOnly, Category = "AI") int32 CrowdPerson = INDEX_NONE;
};

USTRUCT()
struct FBCNPCSpeech
{
	GENERATED_BODY()

	UPROPERTY() FString Line;
	UPROPERTY() uint8 Serial = 0;
	/** Server world time: a line heard late is not spoken again. */
	UPROPERTY() float Time = -100.f;
	/** Kind of voice, or "scream": without words. */
	UPROPERTY() FName Voice;
	/** EBCVoiceRank. */
	UPROPERTY() uint8 Rank = 0;
	/** Whoever has asked for it with the key. */
	UPROPERTY() TObjectPtr<APawn> To;
};

/** What they are shown doing: a pastime that goes on, or their half of a scene for two. */
USTRUCT()
struct FBCNPCAct
{
	GENERATED_BODY()

	UPROPERTY() FName Name;
	UPROPERTY() uint8 Serial = 0;
	UPROPERTY() bool bScene = false;
	/** Server world time. */
	UPROPERTY() float Time = 0.f;
};

USTRUCT()
struct FBCNPCRide
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APawn> Vehicle = nullptr;
	UPROPERTY() int8 Seat = -1;
	/** Out of the car: with the clip of getting out or of being pulled out, and in how many seconds at which speed. */
	UPROPERTY() bool bClip = false;
	UPROPERTY() bool bDragged = false;
	UPROPERTY() float Seconds = 0.5f;
	UPROPERTY() float Rate = 1.f;
};

/** Thrown over, and up again: one message for each. */
USTRUCT()
struct FBCNPCKnock
{
	GENERATED_BODY()

	UPROPERTY() uint8 Serial = 0;
	UPROPERTY() bool bUp = false;
	/** Up: from the back, not from the belly. */
	UPROPERTY() bool bOnBack = false;
	/** cm/s. */
	UPROPERTY() FVector_NetQuantize10 Speed;
	/** Up: where they stand then. Down: what was hit; zero when nobody knows. */
	UPROPERTY() FVector_NetQuantize10 At;
	/** EBCFallHow */
	UPROPERTY() uint8 How = 0;
	UPROPERTY() float Yaw = 0.f;
};

/**
 * Any person who is not a player: passer-by, clerk, guard, gunman, gang member. Moves with ordinary character movement on the server and is smoothed
 * elsewhere. Health, weapons and wounds belong to the component that BCCombat adds to every character; thinking to UBCBrainComponent on the server.
 */
UCLASS()
class BCAI_API ABCNPCCharacter : public ACharacter, public IBCAIPerson, public IBCAITarget, public IBCCombatPawnInterface, public IBCLawWitnessInterface, public IBCLawSuspectInterface
{
	GENERATED_BODY()

public:
	explicit ABCNPCCharacter(const FObjectInitializer& ObjectInitializer);

	/** Server, before FinishSpawning. */
	void Setup(const FBCAISpawn& Spawn, int32 InCrowdPerson);

	const FBCNPCIdentity& GetIdentity() const { return Identity; }
	const FBCAISpawn& GetSpawn() const { return Spawned; }
	int32 GetCrowdPerson() const { return Identity.CrowdPerson; }
	virtual bool IsFemale() const override { return bFemale; }
	/** Server. Null once dead. */
	UBCBrainComponent* GetBrain() const;
	IBCCombatantInterface* GetCombatant() const;
	/** Server, twice a second: cm to the nearest player. Whoever is far away or stands still is worked out less often. */
	void SetPlayerDistance(double Distance);
	EBCCondition GetCondition() const;
	bool IsGang() const { return Identity.Faction == EBCAIFaction::Gang; }
	APawn* GetRide() const { return Ride.Vehicle; }
	int32 GetRideSeat() const { return Ride.Seat; }

	/** Server. */
	void SetBehavior(EBCAIBehavior NewBehavior);
	void SetHeldBy(APawn* Holder);
	APawn* GetHeldBy() const { return HeldBy; }
	/** Any machine. Something worth a look, or a start: see BCNPCLife.h. Nothing happens to people too far from the camera to be seen well. */
	void NoticeVoice(AActor* Speaker, float Seconds);
	void NoticeBang(const FVector& Where, float Strength);
	const TArray<TObjectPtr<USkeletalMeshComponent>>& GetClothes() const { return Clothes; }
	/** Server. Seconds since the behaviour last changed. */
	float GetBehaviorAge() const;
	void SetAimingPose(bool bInAiming);

	// ---- IBCAIPerson
	virtual EBCAIBehavior GetBehavior() const override { return Behavior; }
	virtual EBCAIFaction GetFaction() const override { return Identity.Faction; }
	virtual EBCAIRole GetAIRole() const override { return Identity.Role; }
	virtual FName GetPersonId() const override { return Identity.Id; }
	virtual FString GetPersonName() const override { return Identity.Name; }
	virtual bool IsAliveAndUp() const override;
	virtual FName GetWeaponId() const override;
	virtual bool IsEssential() const override { return Spawned.bEssential; }
	virtual void CombatReady() override { if (!bCombatBound) { BindCombat(); } }
	virtual void CommandMove(const FVector& Destination, bool bRun, TFunction<void(bool)> OnDone) override;
	virtual void CommandBehavior(EBCAIBehavior InBehavior, AActor* Focus) override;
	virtual void ReleaseCommand() override;
	virtual void SetPostYaw(float Yaw) override;
	virtual void SetCommandSoft() override;
	virtual void SetEnemy(AActor* Enemy) override;
	virtual AActor* GetEnemyActor() const override;
	bool IsChild() const;
	/** Any machine. Their money is gone; nobody is robbed twice. */
	bool IsRobbed() const { return (Taken & 1) != 0; }
	/** Server. Held at gunpoint: the wallet falls on the ground, and whoever walks over it has it. */
	bool ThrowWallet(APawn* By, bool bFromHand = false);
	/** Server. The clip before it: one hand stays up, the other takes the money out. ThrowWallet with bFromHand is due after WalletInHand seconds. False: no clip, or they cannot now. */
	bool BeginThrow(const APawn* By);
	/** Server. The gun looks elsewhere before the money is in the hand. */
	void StopThrow();
	static constexpr float WalletInHand = 0.55f;
	virtual void GetActions(const APawn* By, TArray<FName>& OutActions) const override;
	virtual bool DoAction(FName Action, APawn* By) override;
	virtual void Say(const FString& Line) override;
	virtual bool SayOneOf(const TArray<FString>& Lines, bool bUrgent, bool bAnswer = false) override;
	virtual FString GetLastLine() const override { return Speech.Line; }
	virtual FName GetLastVoice() const override { return Speech.Voice; }
	virtual bool WasSaidTo(const APawn* By) const override { return By && Speech.To == By; }
	virtual const APawn* GetLastAsker() const override { return Speech.To; }
	/** Server. The next line, if it comes at once, is the answer to this player: always with a voice, and before whatever else is said near by. */
	void AnswerTo(APawn* By);
	/** Server. Say, with its rank. An empty line with Fear: a scream without words. False: the budget has no place for it now (UBCPerceptionSubsystem::AskVoice). */
	bool SayAs(EBCVoiceRank Rank, const FString& Line);
	virtual EBCVoiceRank GetLastRank() const override { return static_cast<EBCVoiceRank>(Speech.Rank); }
	/** Server. Sex, age and trade as one of the kinds of BCVoiceLines::FindKind. Companions have their own name. */
	FName GetVoiceKind() const;
	virtual void SpeakLine(const FString& Line, float Seconds) override;
	virtual void SetVehicle(APawn* Vehicle, int32 Seat) override;
	virtual bool HasClip(FName Clip) const override { return FindClip(Clip) != nullptr; }
	virtual bool BeDragged(const FTransform& Stand, FName Clip, float Rate, float Seconds) override;
	virtual bool PlayPairClip(FName Clip, float Yaw, bool bPlay) override;
	virtual void KnockDown(const FVector& ImpulseNs, float Seconds) override;
	virtual void KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How) override;
	virtual FVector2D GetCarNoticed() const override;
	/** Any machine. In the air, on the ground or getting up again. */
	bool IsFallen() const;
	virtual void ShowAct(FName InAct) override;
	FName GetAct() const { return Act.bScene ? FName() : Act.Name; }
	/** Any machine: a mission, a robbery or a table of cards tells them what to do. */
	bool IsOrdered() const { return bOrdered; }
	void SetOrdered(bool bNew);

	// ---- IBCAITarget
	virtual bool IsGunOut() const override;
	virtual bool IsAiming() const override { return bAimPose; }
	virtual bool IsDowned() const override { return GetCondition() == EBCCondition::Down; }
	virtual bool IsCrouching() const override { return IsCrouched(); }
	virtual APawn* GetCurrentVehicle() const override { return Ride.Vehicle; }

	// ---- IBCCombatPawnInterface
	virtual AActor* GetSeatVehicle() const override { return Ride.Vehicle; }
	virtual bool IsDrivingVehicle() const override { return Ride.Vehicle && Ride.Seat == 0; }
	virtual FName GetCombatCastId() const override { return IsGang() ? Identity.Id : NAME_None; }

	// ---- IBCLawWitnessInterface
	virtual bool CanWitness() const override;
	virtual bool IsLawman() const override { return Identity.Faction == EBCAIFaction::Police || Identity.Faction == EBCAIFaction::Ranger || Identity.Faction == EBCAIFaction::Guard; }
	virtual float GetWitnessNerve() const override;
	virtual bool RunToPhone(const FVector& Location) override;
	virtual void OnWitnessEvent(EBCWitnessEvent Event) override;

	// ---- IBCLawSuspectInterface: companions are wanted too
	virtual FName GetOutlawId() const override { return IsGang() ? Identity.Id : NAME_None; }
	virtual FBCLawBody GetLawBody() const override;
	virtual AActor* GetLawVehicle() const override { return Ride.Vehicle; }
	virtual void LeaveVehicleForLaw() override { SetVehicle(nullptr, INDEX_NONE); }

	// ---- AActor
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	/** Server, twice a second: lets go when the ground has come, and puts back whoever fell. */
	void WatchGround();

protected:
	UFUNCTION() void OnRep_Identity();
	UFUNCTION() void OnRep_Speech();
	UFUNCTION() void OnRep_Ride();
	UFUNCTION() void OnRep_Act();
	UFUNCTION() void OnRep_HeldBy();

	UPROPERTY(ReplicatedUsing = OnRep_Identity) FBCNPCIdentity Identity;
	UPROPERTY(Replicated) EBCAIBehavior Behavior = EBCAIBehavior::Idle;
	UPROPERTY(Replicated) bool bAimPose = false;
	UPROPERTY(Replicated) bool bOrdered = false;
	UPROPERTY(ReplicatedUsing = OnRep_Speech) FBCNPCSpeech Speech;
	UPROPERTY(ReplicatedUsing = OnRep_Ride) FBCNPCRide Ride;
	UPROPERTY(ReplicatedUsing = OnRep_Act) FBCNPCAct Act;
	/** 1 robbed, 2 looted, 4 given a dollar. */
	UPROPERTY(Replicated) uint8 Taken = 0;
	UPROPERTY(ReplicatedUsing = OnRep_HeldBy) TObjectPtr<APawn> HeldBy;
	UPROPERTY(ReplicatedUsing = OnRep_Knock) FBCNPCKnock Knock;
	UFUNCTION() void OnRep_Knock();

private:
	void ApplyLook();
	void ApplyRide();
	/** Between the street and a seat, on this machine. They sit in the car or stand beside it from one moment to the next, because everybody who gives them orders counts on it; what is seen of them comes after. */
	struct FRideShow
	{
		bool bActive = false;
		bool bOut = false;
		TWeakObjectPtr<AActor> Car;
		/** Where the body was last seen, in the space of the car. */
		FTransform From = FTransform::Identity;
		/** The door point, turned like the mesh, and the seat, in the space of the car. */
		FTransform Door = FTransform::Identity;
		FVector Seat = FVector::ZeroVector;
		bool bLeftSide = true;
		/** The clip for a door with the hinge at the back. */
		bool bRear = false;
		int32 Place = 0;
		/** None: along the way through the door without a clip. */
		FName Clip;
		float Rate = 1.f;
		float Time = 0.f;
		/** Seconds on foot to the door, and after that until they sit; getting out only the second. */
		float Walk = 0.f;
		float Rest = 0.6f;
		float Speed = 0.f;
		bool bWalks = false;
		bool bInClip = false;
	};
	FRideShow RideShow;
	/** The seat that this machine has shown last. */
	TWeakObjectPtr<APawn> ShownCar;
	int32 ShownSeat = -1;
	/** Where the body was seen in the last frame, as the mesh stands in the world. */
	FTransform LastPlace = FTransform::Identity;
	bool bPlaceKnown = false;
	void BeginRideShow();
	/** Moves it on, and tells the animation where the body is. */
	void TickRideShow(class UBCNPCAnimInstance& Anim, float DeltaSeconds);
	void ApplyHold();
	void BindCombat();
	void OnConditionChanged(EBCCondition NewCondition, AActor* By);
	void OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant);
	void ShowSpeech();
	void UpdateAnimation(float DeltaSeconds);
	void UpdateMoveRate();
	UAnimSequence* FindClip(FName Clip) const;
	/** The clip for this way of going, with the ground speed it was made for and how far its way lies from the front. */
	UAnimSequence* ChooseGait(float Speed, float Direction, float& OutSpeed, float& OutTurned) const;
	void StartRagdoll(const AActor* By);
	/** Server: the place of the person follows the body, and after a while they get up. */
	void TickThrown(float DeltaSeconds);
	void StandUp();
	bool bThrown = false;
	/** Without a physics asset the clip of dying does it, and without that the whole body tips over. */
	bool bFallsByClip = false;
	FVector ThrowSpeed = FVector::ZeroVector;
	double ThrownAt = -100.0;
	double KnockUntil = 0.0;
	double GetUpUntil = 0.0;
	FName GetUpClip;
	uint8 ShownKnock = 0;
	/** A body that lies must not lie in the floor. */
	void LiftOutOfGround();
	/** Server: set down in a room or on a bridge that is not there yet, they stay where they are until it is. */
	bool bWaitsForGround = false;
	void MarkTaken(uint8 Bits);
	int32 PurseCents() const;
	TWeakObjectPtr<APawn> WhoAsked;
	double AskedAt = -10.0;
	/** Server: from now on it is on their lips. */
	void Speak(EBCVoiceRank Rank, const FString& Line, FName Voice, APawn* To);
	/** Their answer to this player can still be heard. */
	bool IsAnswering(const APawn* By) const;
	bool MayThrowWallet(const APawn* By) const;
	/** On the ground, a metre before whoever holds the gun when they are close; never behind a wall, on a roof, on a counter or under a car. */
	FVector WalletPlace(const APawn* By) const;
	bool MayAct(const APawn* By) const;

	UPROPERTY(VisibleAnywhere, Category = "AI") TObjectPtr<UStaticMeshComponent> StandIn;
	UPROPERTY(VisibleAnywhere, Category = "AI") TObjectPtr<UNavigationInvokerComponent> NavInvoker;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Clips;
	/** Head, hair, coat, hat: they follow the pose of the body. */
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Clothes;
	/** Looks, blinking, lips, ways to wait. TPimplPtr, because this header knows only the name. */
	TPimplPtr<FBCNPCLife> Life;
	/** Close enough to the camera for the small things, and for the face. */
	bool bSeenNear = false;
	bool bSeenFace = false;
	/** Ahead, right, back, left. */
	int32 GaitSide = 0;

	UPROPERTY(Transient) FBCAISpawn Spawned;
	bool bFemale = false;
	bool bCombatBound = false;
	bool bLookApplied = false;
	bool bRagdoll = false;
	/** World time on this machine until which the half of a scene is shown; on the server nobody walks away before SceneHold. */
	double SceneUntil = 0.0;
	double SceneHold = 0.0;
	FName SceneClip;
	/** The last blow as this machine saw it: a fall has a direction. */
	FVector LastBlow = FVector::ZeroVector;
	double LastBlowTime = -100.0;
	double RagdollSince = 0.0;
	FBCFallState FallState;
	EBCBodyPart LastPart = EBCBodyPart::Torso;
	double NextLift = 0.0;
	float ActionClipUntil = 0.f;
	FName ActionClip;
	bool bActionWholeBody = false;
	double BehaviorSince = 0.0;
	uint8 ShownSpeech = 0;
	TWeakObjectPtr<APawn> AttachedTo;
	/** Asked for dozens of times a frame, by everybody who looks at this person. */
	mutable TWeakObjectPtr<UActorComponent> CombatantObject;
	mutable IBCCombatantInterface* CombatantFound = nullptr;
	/** Movement of somebody on the move: 0 near a player. */
	float MoveInterval = 0.f;
	/** Part of what the rays for light and reflections meet, on this machine. */
	bool bInRays = true;
};
