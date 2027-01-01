#pragma once

#include "BCGroundRescue.h"
#include "BCFall.h"
#include "CoreMinimal.h"
#include "BCCharacterMovement.h"
#include "BCPlayStyle.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "BCCharacter.generated.h"

class ABCPlayerController;
class UAnimMontage;
class UBCAnimInstance;
class UBCAppearanceComponent;
class UBCFaceComponent;
class UMotionWarpingComponent;
class UPhysicalAnimationComponent;

/** Who this is and what they wear. */
USTRUCT(BlueprintType)
struct BCCHARACTER_API FBCLook
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Look") FName CastId;
	/** None is the default of the body. */
	UPROPERTY(BlueprintReadOnly, Category = "Look") FName Outfit;
	UPROPERTY(BlueprintReadOnly, Category = "Look") FName Hat;
	UPROPERTY(BlueprintReadOnly, Category = "Look") FName Mask;
	UPROPERTY(BlueprintReadOnly, Category = "Look") bool bMaskOn = false;
};

/** Movement that others need to see and that is not in the movement mode. Four bytes and a bit. */
USTRUCT()
struct FBCPoseRep
{
	GENERATED_BODY()

	/** 1 sprint, 2 aim, 4 low cover, 8 cover side right, 16 leaning out, 32 swimming fast. */
	UPROPERTY() uint8 Flags = 0;
	/** Direction of the wall normal, 256 to a circle. */
	UPROPERTY() uint8 WallYaw = 0;
	UPROPERTY() EBCTraverse Traverse = EBCTraverse::None;
	/** In hundredths of a second. */
	UPROPERTY() uint8 TraverseTime = 0;
	/** Where somebody in a seat looks, relative to the world, 256 to a circle. */
	UPROPERTY() uint8 ViewYaw = 0;
	UPROPERTY() uint8 ViewPitch = 0;

	bool operator==(const FBCPoseRep& Other) const
	{
		return Flags == Other.Flags && WallYaw == Other.WallYaw && Traverse == Other.Traverse && TraverseTime == Other.TraverseTime && ViewYaw == Other.ViewYaw && ViewPitch == Other.ViewPitch;
	}
	bool operator!=(const FBCPoseRep& Other) const { return !(*this == Other); }
};

/** The action clip that runs now. A new Serial starts it again. */
USTRUCT()
struct FBCClipRep
{
	GENERATED_BODY()

	UPROPERTY() FName Clip;
	UPROPERTY() uint8 Serial = 0;
	UPROPERTY() bool bUpperBody = false;
	UPROPERTY() bool bLoop = false;
	UPROPERTY() bool bWarp = false;
	/** WarpLocation is where the hands go. */
	UPROPERTY() bool bReach = false;
	UPROPERTY() float Rate = 1.f;
	/** Server time. */
	UPROPERTY() float StartTime = 0.f;
	/** Seconds into the clip at which it begins; below zero they wait first. Only for clips into a seat. */
	UPROPERTY() float Skip = 0.f;
	UPROPERTY() FVector_NetQuantize10 WarpLocation = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() FRotator WarpRotation = FRotator::ZeroRotator;
	/** Only for clips into and out of a seat. */
	UPROPERTY() TObjectPtr<AActor> Vehicle = nullptr;
	UPROPERTY() uint8 VehicleSeat = 0;
};

/** On foot to the door of a car. The machine that moves them does it. */
USTRUCT()
struct FBCCarWalkRep
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AActor> Vehicle = nullptr;
	UPROPERTY() uint8 Seat = 0;
	/** The door on the left of the car, whichever the seat. */
	UPROPERTY() bool bLeftSide = true;
	UPROPERTY() bool bHaste = false;
};

/** What somebody who bleeds is doing. Replicated in full, so that late joiners see it. Times are server time. */
USTRUCT()
struct FBCHelplessRep
{
	GENERATED_BODY()

	/** A hand on the wound: no crawling, slower bleeding. */
	UPROPERTY() bool bPressing = false;
	/** Counts the cries for help. */
	UPROPERTY() uint8 Calls = 0;
	UPROPERTY() float CallTime = 0.f;
	/** The arm points until then, at this person or this place. */
	UPROPERTY() float PointUntil = 0.f;
	UPROPERTY() TObjectPtr<AActor> PointTarget = nullptr;
	UPROPERTY() FVector_NetQuantize PointAt = FVector_NetQuantize(ForceInitToZero);
	/** Who drags them by the collar. */
	UPROPERTY() TObjectPtr<APawn> Dragger = nullptr;
};

/** Hands on their way to something, as this machine shows it. */
struct FBCReach
{
	bool bActive = false;
	bool bLoop = false;
	FName Clip;
	FVector At = FVector::ZeroVector;
	/** World time on this machine. */
	double Start = 0.0;
};

/** Getting into a car or out of it, as this machine shows it. Started by the replicated clip; the animation bends the clip between door and seat. */
struct FBCBoard
{
	bool bActive = false;
	bool bLeaving = false;
	/** By the door on the left of the car. */
	bool bLeftSide = true;
	/** Down from the bench of a wagon. */
	bool bFromBench = false;
	/** Pulls somebody out: stays at the door. */
	bool bStays = false;
	/** The clip for a door with the hinge at the back. */
	bool bRear = false;
	FName Clip;
	TWeakObjectPtr<AActor> Vehicle;
	int32 Seat = 0;
	/** Seconds of the clip that have passed. Counted in steps, so that one long frame does not swallow half of it. */
	float Time = 0.f;
	/** Real seconds since the start, and how fast the clip runs. */
	float Age = 0.f;
	float Rate = 1.f;
	/** Seconds until the body stands at the door point. */
	float Glide = 0.2f;
	/** Getting out: from here on they may walk, and here it is over. */
	float Free = 0.8f;
	float Length = 1.4f;
	double Ended = -100.0;
	/** Getting in: the door point on the ground, turned like the mesh, in the space of the car. */
	FTransform Door = FTransform::Identity;
	/** Where the person came from. */
	FVector From = FVector::ZeroVector;
	float FromYaw = 0.f;

	/** 0 where they came from, 1 at the door point. */
	float Share() const { return FMath::SmoothStep(0.f, 1.f, Age / FMath::Max(0.05f, Glide)); }
};

/** Where somebody got out of a seat. Owners do not receive ReplicatedMovement, so they learn it here. */
USTRUCT()
struct FBCSeatExit
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 Location = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() FVector_NetQuantize Velocity = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY() float Yaw = 0.f;
};

/** Knocked off the feet until a server time. */
USTRUCT()
struct FBCKnockRep
{
	GENERATED_BODY()

	UPROPERTY() float Until = 0.f;
	UPROPERTY() uint8 Serial = 0;
	UPROPERTY() FVector_NetQuantize Impulse = FVector_NetQuantize(ForceInitToZero);
	/** What was hit; zero when nobody knows. */
	UPROPERTY() FVector_NetQuantize At = FVector_NetQuantize(ForceInitToZero);
	/** EBCFallHow */
	UPROPERTY() uint8 How = 0;
};

/** Bleeding out and being helped, in server time. All zero when standing. */
USTRUCT()
struct FBCDownRep
{
	GENERATED_BODY()

	UPROPERTY() float Start = 0.f;
	UPROPERTY() float End = 0.f;
	UPROPERTY() float ReviveStart = 0.f;
	UPROPERTY() float ReviveEnd = 0.f;
	UPROPERTY() TObjectPtr<APawn> Reviver = nullptr;
};

/**
 * One person: a player, a partner, or anybody else with a body definition.
 * Health and weapons are a component that BCCombat adds; this class shows and moves the person and decides about helping, dying and coming back.
 */
UCLASS()
class BCCHARACTER_API ABCCharacter : public ACharacter, public IBCCharacterInterface, public IBCCombatPawnInterface, public IBCAITarget, public IBCLawSuspectInterface
{
	GENERATED_BODY()

public:
	explicit ABCCharacter(const FObjectInitializer& ObjectInitializer);

	// ---- for this module
	UBCCharacterMovement* GetBCMovement() const { return BCMovement; }
	UBCAppearanceComponent* GetAppearance() const { return Appearance; }
	UBCFaceComponent* GetFace() const { return Face; }
	/** Health, weapons and wounds. Null for the first moments of a life. */
	IBCCombatantInterface* GetCombatant() const;
	const FBCPlayStyle& GetStyle() const;
	const FBCLook& GetLook() const { return Look; }
	const FBCBoard& GetBoard() const { return Board; }
	/** Just sat down somewhere without a clip that led there: how far the body still is from the seat, in the world. */
	FVector GetSeatSlip() const;
	const FBCReach& GetReach() const { return Reach; }

	virtual bool IsDowned() const override { return Condition == EBCCondition::Down; }
	EBCCondition GetCondition() const { return Condition; }
	/** How a weapon is held once it is out. None for fists. */
	static EBCHoldStance StanceOf(FName Weapon);
	/** Server. The special of this member of the cast (cast.json), if it has cooled down. Three work here; every one raises BC.Event.Character.Special for others to act on. */
	void UseSpecial();
	/** Server. A cast provider that does a special itself says so before the first use; the event still comes. */
	void SetSpecialHandledElsewhere(bool bElsewhere) { bSpecialElsewhere = bElsewhere; }
	/** Can walk, take cover, vault. The same on the server and for the owner. */
	bool CanAct() const;
	bool IsRagdoll() const { return bRagdoll; }
	virtual bool IsHeldForGround() const override { return bHoldForGround; }
	/** An officer has hold of them: BCPair::Arrest. On every machine. */
	bool IsBeingArrested() const { return ClipRep.Clip == TEXT("arrested"); }
	/** Product of all speed factors, wounds included. */
	float GetSpeedScale() const;
	bool HasFreeVault() const { return bFreeVault; }
	AActor* GetGazeTarget() const { return GazeTarget; }
	EBCEmotion GetEmotion() const { return Emotion; }
	/** Stands with nothing in the hands and nothing to do with them, as this machine sees it. */
	bool HasFreeHands() const;
	/** This machine only: a gesture beside the words. Gives way to every other clip. */
	void PlayGesture(FName Clip, float Seconds, bool bHold);
	/** When its time is over, or at once: when bNow, or when the hands are needed. */
	void EndGesture(bool bNow);
	USceneComponent* GetLeftHandGrip(FName& OutSocket) const { OutSocket = LeftGripSocket; return LeftGrip.Get(); }
	/** World direction of the head and the gun, right for every kind of controller and seat. */
	FRotator GetViewDirection() const;
	/** 0 to 1 through the current vault or climb, on every machine. */
	float GetTraverseAlpha() const;
	EBCTraverse GetTraverseKind() const;
	float TakeRecoilPose() { const float Value = RecoilPose; RecoilPose = 0.f; return Value; }
	float GetServerTime() const;

	/** Local. Jump key: over what is ahead if there is something, else a jump. */
	void TraverseOrJump();
	/** Local. */
	void SetWantsCover(bool bWants);
	/** Local. Asks the server to put the mask on or off. */
	void RequestMask(bool bOn);

	/** Server. Makes this person somebody of the cast (or a resident with a body definition). */
	void SetCast(FName CastId);
	/** Server. The one human or partner characters count as the players' side. */
	void SetPlayerSide(bool bSide);
	/** Server. For the special of the vault man. */
	void SetFreeVault(bool bFree);
	bool IsLimping() const { return bLimps; }
	/** Server, from the controller. */
	void SetSeatView(uint8 Yaw, uint8 Pitch);
	/** Server, from the owner's machine: its ground has loaded. */
	void ConfirmGround(const FVector& At);
	/** Server. Down or dead: gives up waiting. */
	void GiveUp();
	// ---- bleeding, but not idle. BCCharacterDowned.cpp. Server, from the player's controller:
	void PressWound(bool bPress);
	void CallOut();
	void PointOut(const FVector& Direction);
	/** A sack or the loose rounds, to the nearest friend on that side. */
	void TossToFriend(const FVector& Direction);
	void SetDraggedBy(APawn* By, bool bDrag);
	// Any machine:
	const FBCHelplessRep& GetHelpless() const { return Helpless; }
	/** The friend whose collar is in this person's left hand. */
	ABCCharacter* GetDragging() const { return Dragging; }
	bool GetPointing(FVector& OutPlace) const;
	/** Fired a moment ago while lying: the arm is still up. */
	bool IsShootingDown() const;

	/** Server. Healthy, on their feet, nothing held over. */
	void RestoreForRespawn();

	/** From the movement component, on the machines that predict. */
	void OnTraverseStarted(EBCTraverse Kind);
	/** From the animation, on every machine. */
	void OnFootstep(bool bLeft, const FVector& Location, float Loudness, FName Surface);
	/** The body and its clips have loaded. */
	void OnBodyReady();

	// ---- IBCCharacterInterface
	virtual float GetStaminaFraction() const override;
	virtual float GetBreathFraction() const override;
	virtual float GetBleedOutFraction() const override;
	virtual float GetReviveFraction() const override;
	virtual FName GetCastId() const override { return Look.CastId; }
	virtual float GetStyleMod(FName Key) const override { return GetStyle().Mod(Key); }
	virtual bool IsPlayerSide() const override { return bPlayerSide; }
	virtual bool IsAimingNow() const override;
	virtual bool IsInCover() const override;
	virtual bool IsSprintingNow() const override;
	virtual bool IsMasked() const override { return Look.bMaskOn; }
	virtual const FBCSeat& GetSeat() const override { return ActiveSeat; }
	virtual EBCHoldStance GetHoldStance() const override { return HoldStance; }
	virtual void GetAimRay(FVector& OutOrigin, FVector& OutDirection) const override;
	virtual float GetNoiseRadius() const override;
	virtual USkeletalMeshComponent* GetBodyMesh() const override { return GetMesh(); }
	virtual void SetRevivedBy(APawn* By, bool bReviving) override;
	virtual void KnockDown(const FVector& ImpulseNs, float Seconds) override;
	virtual void KnockDownAt(const FVector& ImpulseNs, float Seconds, const FVector& At, EBCFallHow How) override;
	virtual void EnterSeat(const FBCSeat& NewSeat) override;
	virtual void LeaveSeat(const FVector& Location, const FRotator& Rotation) override;
	virtual void SetHoldStance(EBCHoldStance Stance) override;
	virtual void SetOutfit(FName Outfit) override;
	virtual void SetHat(FName Hat) override;
	virtual void SetMask(FName Mask, bool bOn) override;
	virtual void SetSpeedScale(FName Source, float Scale) override;
	virtual void SetMovementLocked(FName Source, bool bLocked) override;
	virtual void PlayClip(FName Clip, bool bUpperBody, bool bLoop, float Rate) override;
	virtual bool PlayPairClip(FName Clip, float Yaw, bool bPlay) override;
	virtual void PlayReach(FName Clip, bool bLoop, const FVector& At) override;
	virtual void TurnTowards(const FVector& At, AActor* Whom = nullptr) override;
	virtual void StepBefore(const FVector& Hand, const FVector& Front) override;
	/** The player walks by themselves again. */
	void EndStep() { StepUntil = 0.0; }
	virtual void PlayWarpedClip(FName Clip, const FTransform& Target, float Rate) override;
	virtual void StopClip(FName Clip) override;
	virtual bool HasClip(FName Clip) const override;
	virtual void WalkToCar(AActor* Vehicle, int32 Place, FName Clip) override;
	virtual void StopWalkToCar() override;
	virtual const AActor* GetCarAhead() const override { return IsValid(CarWalk.Vehicle) ? CarWalk.Vehicle.Get() : nullptr; }
	virtual void PlayCarClip(FName Clip, const FTransform& Target, float Rate, float Skip) override;
	virtual float GetHaste() const override;
	/** On the way to a car: the keys of the player do not steer. True when this push leads away from it, long enough to be meant. */
	bool IsLeavingCar(const FVector& Push);
	virtual void SetEmotion(EBCEmotion NewEmotion) override;
	virtual void SetLimp(bool bOn) override;
	virtual void SetGazeTarget(AActor* Target) override;
	virtual void TeleportCharacter(const FVector& Location, const FRotator& Rotation) override;
	virtual void WriteRecord(FBCCharacterRecord& OutRecord) const override;
	virtual void ReadRecord(const FBCCharacterRecord& Record) override;
	virtual void SetLeftHandGrip(USceneComponent* Grip, FName Socket) override;
	virtual void AddRecoilPose(float Strength) override { RecoilPose = FMath::Min(1.5f, RecoilPose + Strength); }
	virtual void Speak(float Seconds) override;
	virtual void SpeakLine(const FString& Line, float Seconds) override;
	virtual void SetVoiceLevel(float Level) override;
	virtual void NoticeVoice(AActor* Speaker, float Seconds) override;
	virtual void NoticeBang(const FVector& Where, float Strength) override;

	// ---- IBCCombatPawnInterface
	virtual bool GetCoverInfo(FBCCoverInfo& Out) const override;
	virtual AActor* GetSeatVehicle() const override { return ActiveSeat.Vehicle; }
	virtual bool IsDrivingVehicle() const override { return ActiveSeat.Vehicle && ActiveSeat.Pose == EBCSeatPose::Drive; }
	virtual FName GetCombatCastId() const override { return Look.CastId; }
	virtual bool HasFaceCovering() const override { return Look.bMaskOn; }

	// ---- IBCAITarget
	virtual bool IsGunOut() const override;
	virtual bool IsAiming() const override { return IsAimingNow(); }
	virtual bool IsCrouching() const override { return bIsCrouched; }
	virtual APawn* GetCurrentVehicle() const override { return Cast<APawn>(ActiveSeat.Vehicle); }
	virtual float GetCastMod(FName Key) const override { return GetStyle().Mod(Key); }

	// ---- IBCLawSuspectInterface
	virtual FName GetOutlawId() const override { return bPlayerSide ? Look.CastId : NAME_None; }
	virtual FBCLawLook GetLawLook() const override;
	virtual FBCLawBody GetLawBody() const override;
	virtual AActor* GetLawVehicle() const override { return ActiveSeat.Vehicle; }
	virtual void LeaveVehicleForLaw() override;
	virtual void OnCustodyChanged(EBCCustody Custody) override;

	// ---- AActor, ACharacter
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void FellOutOfWorld(const UDamageType& DamageType) override;
	/** What keeps the feet where they are, by name, for the log. Empty when nothing does. */
	FString WhatHolds() const;
	/** Whatever it is. Only for ABCPlayerController::WatchStuck. */
	void LetGo();
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMode, uint8 PreviousCustomMode) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual FVector GetPawnViewLocation() const override;

protected:
	virtual bool CanJumpInternal_Implementation() const override;

	UFUNCTION(Server, Reliable) void ServerSetMask(bool bOn);

	UFUNCTION() void OnRep_Look();
	UFUNCTION() void OnRep_PoseRep();
	UFUNCTION() void OnRep_Seat();
	UFUNCTION() void OnRep_ClipRep();
	UFUNCTION() void OnRep_CarWalk();
	UFUNCTION() void OnRep_Knock();
	UFUNCTION() void OnRep_HoldForGround();
	UFUNCTION() void OnRep_Helpless(const FBCHelplessRep& Old);

	UPROPERTY(ReplicatedUsing = OnRep_Look) FBCLook Look;
	UPROPERTY(ReplicatedUsing = OnRep_PoseRep) FBCPoseRep PoseRep;
	UPROPERTY(ReplicatedUsing = OnRep_Seat) FBCSeat Seat;
	UPROPERTY(Replicated) FBCSeatExit SeatExit;
	UPROPERTY(ReplicatedUsing = OnRep_ClipRep) FBCClipRep ClipRep;
	UPROPERTY(ReplicatedUsing = OnRep_CarWalk) FBCCarWalkRep CarWalk;
	UPROPERTY(ReplicatedUsing = OnRep_Knock) FBCKnockRep Knock;
	UPROPERTY(Replicated) FBCDownRep Down;
	UPROPERTY(ReplicatedUsing = OnRep_Helpless) FBCHelplessRep Helpless;
	UPROPERTY(Replicated) TObjectPtr<ABCCharacter> Dragging = nullptr;
	UPROPERTY(Replicated) TObjectPtr<AActor> GazeTarget;
	UPROPERTY(Replicated) EBCEmotion Emotion = EBCEmotion::Neutral;
	UPROPERTY(Replicated) EBCHoldStance HoldStance = EBCHoldStance::None;
	UPROPERTY(Replicated) float SpeedScaleRep = 1.f;
	UPROPERTY(Replicated) bool bLocked = false;
	UPROPERTY(Replicated) bool bPlayerSide = false;
	UPROPERTY(Replicated) bool bFreeVault = false;
	UPROPERTY(Replicated) bool bLimps = false;
	UPROPERTY(ReplicatedUsing = OnRep_HoldForGround) bool bHoldForGround = false;
	/** They were only moved a few steps: the town around is there already, EBCWhole::Near. */
	UPROPERTY(Replicated) bool bHoldNear = false;

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UBCAppearanceComponent> Appearance;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UBCFaceComponent> Face;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UMotionWarpingComponent> MotionWarping;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimation;
	UPROPERTY(Transient) TObjectPtr<UBCCharacterMovement> BCMovement;

private:
	void ServerTick(float DeltaSeconds);
	void WritePoseRep();
	void WatchCondition();
	void TickDown();
	void TickGroundHold();
	void TickHelpless(float DeltaSeconds);
	/** Friends walk through each other instead of blocking a door. */
	void LetFriendsPass(float DeltaSeconds);
	void ResetHelpless();
	void FollowDragger(float DeltaSeconds);
	void ShowCall();
	void ShowPoint();
	bool FindGround(const FVector& Near, FVector& OutLocation) const;
	void ApplySeat();
	/** Also understands vehicles that attach people themselves. */
	void ResolveSeat();
	EBCHoldStance StanceForWeapon() const;
	bool bArmedOnce = false;
	void EndSpecial();
	bool bSpecialElsewhere = false;
	/** World time. */
	double SpecialReady = 0.0;
	double SpecialEnds = 0.0;
	/** Going and Speed in cm/s. */
	void StartRagdoll(const FVector& Going, const FVector& Speed, const FVector& At, EBCFallHow How);
	void StopRagdoll();
	/** Ends all simulation and hangs the mesh where it belongs. */
	void PutBodyBack();
	/** A few times a second: a body that has left its capsule, or a person under the ground, is put back. */
	void WatchFooting(float DeltaSeconds);
	bool IsUnderGround(const FVector& Point) const;
	/** Server, every frame: whoever has sunk through the ground is on it again before they see the town from below. */
	void LiftOntoLand();
	/** Server: the only rescue for people out of the world; a car does it for those who sit in it. */
	bool RescueFromBelow();
	/** Server: stays where it is until there is ground, here and on the computer of the owner. */
	void HoldForGround(bool bNear = false);
	/** The menu has changed the graphics, and the engine may be making the ground anew: whoever stands is held where they are until it answers. */
	void OnGraphicsChanged();
	/** Held by OnGraphicsChanged: the floor under the feet is waited for, and not the first roof that is back. */
	bool bHoldHere = false;
	void TickRagdoll(float DeltaSeconds);
	void TickHitPhysics(float DeltaSeconds);
	void ReactToHit(const FVector& From, float Amount, EBCBodyPart Part = EBCBodyPart::Torso);
	/** The bodies must not come to rest inside the floor. */
	void LiftOutOfGround(float DeltaSeconds);
	void OnCombatAction(EBCCombatAction Action, FName Weapon, float Seconds, int32 Variant);
	void PlayClipLocal(bool bFresh);
	/** Clips that lead from the door to the seat or back: no root motion, the hips carry the body. */
	static bool IsBoardClip(FName Clip);
	void StartBoard(float Age);
	void EndBoard();
	void TickBoard(float DeltaSeconds);
	/** The door point in the space of the car, on the ground, and the way one faces there. bLeftSide: by that door, also to the seat behind it. */
	static FVector DoorOf(const AActor& Car, int32 Place, bool bLeftSide, float& OutYaw);
	/** From here to the door without going through the car. */
	void PlanCarWalk();
	void TickCarWalk();
	/** In the space of the car. */
	TArray<FVector> CarWay;
	/** Server world time. The car ends the walk; should it ever not, nobody stays without their keys. */
	float CarWalkSince = 0.f;
	/** World times: since when the player pushes away from the car, and when they did last. */
	double AwaySince = 0.0;
	double AwayLast = -1.0;
	/** From the seat to where the body was, in the space of the car. */
	FVector SeatSlip = FVector::ZeroVector;
	double SeatSlipAt = -100.0;
	/** The moment of getting out in which nobody can walk off yet. The same on the server and for the owner. */
	bool IsClimbingOut() const;
	/** Plays a clip from the set on this machine only. Seconds above 0 stretches it to that length. False when there is no such clip. */
	void PlayTurned(FName Clip, float Yaw);
	bool IsStandingUpWith() const { return GetWorld()->GetTimeSeconds() < PairUntil; }
	/** The small step before a till, a safe or a door, see StepBefore. It is walked like any other, so the server follows by itself. */
	void TickStep();
	FVector StepPlace = FVector::ZeroVector;
	double StepUntil = 0.0;
	void StartReach(FName Clip, bool bLoop, const FVector& At, float Age);
	bool PlayLocal(FName Clip, bool bUpperBody, bool bLoop, float Rate, float StartAt, float Seconds = 0.f);
	void SetPersonCollision(bool bOn);
	void RefreshSpeedScale();
	void RaiseEvent(const FGameplayTag& Tag, AActor* EventInstigator, AActor* Target, FName Name, float Amount) const;
	UBCAnimInstance* GetBCAnim() const;

	/** Server: seconds that pressing the wound has gained, and what is not yet added. */
	float WoundGained = 0.f;
	float PendingGain = 0.f;
	bool bWasDragged = false;
	bool bWasDragging = false;
	double NextToss = 0.0;
	double LastShotDown = -100.0;

	FBCBoard Board;
	float FootingTime = 0.f;
	float LostTime = 0.f;
	/** Server: where this person last stood on something. */
	FBCGoodGround GoodGround;
	/** World time until when nobody tries again because there was nowhere to go. */
	double NoRescueUntil = 0.0;

	/** The seat that was left last. */
	TWeakObjectPtr<AActor> LeftVehicle;
	int32 LeftSeat = 0;

	/** Seat, or what ResolveSeat found. */
	UPROPERTY(Transient) FBCSeat ActiveSeat;

	mutable TWeakObjectPtr<UActorComponent> CombatComponent;
	EBCCondition Condition = EBCCondition::Able;
	bool bConditionKnown = false;
	bool bCarrying = false;
	bool bRespawnAsked = false;
	/** Limp for the first moments after going down. World time. */
	float LimpUntil = 0.f;
	bool bCombatBound = false;
	bool bRagdoll = false;
	bool bSeatApplied = false;
	bool bOwnerHasGround = false;
	float GroundHoldTime = 0.f;
	/** After this only what a town is made of is waited for, and not the word of a guest, whose own computer covers the picture. Longer than each of the waits in BCWholeWorld.cpp. */
	static constexpr float LetGoSeconds = 40.f;
	FString HoldLacks;
	float PassWait = 0.f;
	float SinceHurt = 100.f;
	float LastHealth = 100.f;
	float DrownTimer = 0.f;
	float SyncTime = 0.f;
	/** Server: until then the owner plays a warped clip on his own clock. */
	float WarpUntil = 0.f;
	float DeadTime = 0.f;
	float RecoilPose = 0.f;
	float HitPhysicsTime = 0.f;
	float TraverseStart = -100.f;
	FName PlayingClip;
	/** Gestures of talk, and the plain talking arm that the missions ask for: they may replace each other, nothing else. */
	TWeakObjectPtr<UAnimMontage> TalkMontage;
	TWeakObjectPtr<UAnimMontage> PlainTalk;
	TWeakObjectPtr<UAnimMontage> ReloadMontage;
	double TalkUntil = 0.0;
	FBCReach Reach;
	/** Hand in hand with somebody until then: nobody walks away with the arm of the other. */
	double PairUntil = 0.0;
	/** The click of the handcuffs, on every machine. */
	FTimerHandle CuffTimer;
	/** The last blow, as this machine knows it: gives a fall its direction. */
	FVector LastBlow = FVector::ZeroVector;
	double LastBlowTime = -100.0;
	EBCBodyPart LastPart = EBCBodyPart::Torso;
	FBCFallState FallState;
	float LiftIn = 0.f;
	/** Started here before the server said so. */
	FName PredictedClip;
	double PredictedAt = -100.0;
	bool bPhysicsReady = false;
	TMap<FName, float> SpeedScales;
	TSet<FName> Locks;
	TWeakObjectPtr<USceneComponent> LeftGrip;
	FName LeftGripSocket;
};

/** People at the keyboard and their partner. Always relevant, so everybody sees all friends on the map and joins into a complete world. */
UCLASS()
class BCCHARACTER_API ABCPlayerCharacter : public ABCCharacter
{
	GENERATED_BODY()

public:
	explicit ABCPlayerCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void PreInitializeComponents() override;
};
