#pragma once

#include "BCGroundRescue.h"
#include "BCVehicleTypes.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCVehicle.generated.h"

class UBCVehicleHullComponent;
struct FBCCarClip;
class UBCVehicleMovementComponent;
class UBCVehicleVisualsComponent;
class UBoxComponent;

/** Who moves the body on this machine. */
enum class EBCVehicleMode : uint8
{
	/** Full physics here: the driver's machine, or the server when nobody human drives. */
	Simulate,
	/** Follows moves from elsewhere. */
	Follow,
	/** Parked: a fixed obstacle that costs nothing. */
	Frozen
};

struct FBCDriveInput
{
	float Throttle = 0.f;
	float Brake = 0.f;
	float Steer = 0.f;
	bool bHandbrake = false;
};

/**
 * Every road vehicle. The people inside keep their own controllers and abilities; nobody possesses the car except a computer driver.
 * The driver's machine simulates it and sends moves through UBCVehicleUserComponent; the server checks them, keeps everything else (seats, damage,
 * fuel, switches) and passes them on. See docs/unreal/vehicles.md.
 */
UCLASS()
class BCVEHICLES_API ABCVehicle : public APawn, public IBCVehicleInterface, public IBCDamageableInterface, public IBCAIVehicle, public IBCLawVehicleInterface
{
	GENERATED_BODY()

public:
	ABCVehicle();

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void FellOutOfWorld(const UDamageType& DamageType) override;
	/** Seconds that a driver of the computer has stood before a bridge that is not there. */
	float GetGapWait() const { return bGap && !HasPlayer() && GetVelocity().SizeSquared2D() < 40000.0 ? GapFor : 0.f; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FVector GetVelocity() const override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Server, before FinishSpawning or later. */
	void InitVehicle(const FBCVehicleSpawn& Spawn);
	void InitFromRecord(const FBCVehicleRecord& Record);

	// ---- IBCVehicleInterface
	virtual void GetReadout(FBCVehicleReadout& Out) const override;
	virtual FName GetLastDriver() const override { return LastDriver; }
	virtual int32 GetNumSeats() const override;
	virtual EBCSeatRole GetSeatRole(int32 Seat) const override;
	virtual EBCSeatPhase GetSeatPhase(int32 Seat) const override;
	virtual APawn* GetOccupant(int32 Seat) const override;
	virtual int32 FindSeatOf(const APawn* Pawn) const override;
	virtual int32 FindSeatNear(const FVector& Location, bool bWantDriver) const override;
	virtual FTransform GetSeatTransform(int32 Seat) const override;
	virtual FTransform GetDoorTransform(int32 Seat) const override;
	virtual bool IsRearHinged(int32 Seat) const override;
	virtual bool GetDoorPoint(int32 Seat, bool bLeftSide, EBCDoorPoint Point, FVector& Out) const override;
	virtual bool GetFireArc(int32 Seat, float& OutYaw, float& OutHalfAngle) const override;
	virtual bool HasHighSeat() const override;
	virtual FTransform GetWheelGrip(bool bLeft) const override;
	virtual bool GetSteeringWheel(FTransform& OutHub, float& OutRadius, float& OutDegrees) const override;
	/** Turn of the steering wheel at full lock. */
	static constexpr float WheelTurns = 210.f;
	virtual FTransform GetTransformAt(double WorldSeconds) const override;
	virtual bool TryEnter(APawn* Pawn, int32 Seat) override;
	virtual void SwingDoor(int32 Seat, float OpenIn, float ShutIn) override;
	/** Server: they think better of it. Only until the body is on its way into the car, or the driver has been taken hold of. */
	bool BreakOff(APawn* Pawn);
	virtual bool TryExit(APawn* Pawn, bool bForce) override;
	virtual bool TrySwitchSeat(APawn* Pawn, int32 Seat) override;
	virtual void FinishHotWire(APawn* Pawn, bool bSuccess) override;
	virtual void SetEngineOn(bool bOn) override;
	virtual void SetLocked(bool bLocked) override;
	virtual void SetLights(bool bOn) override;
	/** Server. The driver pressed the key: their word counts until the engine stops. */
	void ChooseLights(bool bOn);
	virtual void SetHorn(bool bOn) override;
	virtual void SetPaint(FColor Body, FColor Fender) override;
	virtual void SetPlate(const FString& Plate) override;
	virtual float AddFuel(float Fraction) override;
	virtual void AddWater() override;
	virtual void Repair(float Amount, bool bFull) override;
	virtual void FixTyre(int32 Wheel) override;
	virtual void PopTyre(int32 Wheel, AActor* By) override;
	virtual void Wash() override;
	virtual void PushAside(const FVector& Velocity) override;
	virtual void Explode(AActor* By) override;
	virtual void Boost(float Power, float Grip, float Seconds) override;
	virtual void SetProtected(bool bInProtected) override;
	virtual void WriteRecord(FBCVehicleRecord& Out) const override;

	// ---- IBCDamageableInterface
	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) override;

	// ---- IBCAIVehicle
	virtual void SetAIControls(float Throttle, float Brake, float Steering, bool bHandbrake) override;
	virtual int32 FindFreeSeat(bool bDriver) const override;
	virtual FBox GetFootprint() const override { return GetSpec().Chassis; }
	virtual void SetAppearance(FName Model, int32 PaintSeed) override;
	virtual void SetSeatOccupant(int32 Seat, APawn* Pawn) override;

	// ---- IBCLawVehicleInterface
	virtual void GetVehicleLook(FBCLawLook& OutLook) const override;
	virtual bool IsVehicleStolen() const override;
	virtual bool IsVehicleDriveable() const override;
	virtual APawn* GetVehicleDriver() const override;
	virtual void GetVehicleOccupants(TArray<APawn*>& Out) const override;
	virtual int32 GetSeatCount() const override;
	virtual bool SeatLawPawn(APawn* Pawn, int32 Seat) override;
	virtual void UnseatLawPawn(APawn* Pawn) override;
	virtual void SetLawDriveInput(float Throttle, float Steer, float Brake, bool bHandbrake) override;
	virtual void SetSiren(bool bOn) override;
	virtual void BurstTyreNear(const FVector& Point) override;

	// ---- For this module
	const FBCVehicleSpec& GetSpec() const;
	const FBCVehicleCondition& GetCondition() const { return Condition; }
	const FBCVehicleLook& GetLook() const { return Look; }
	const FBCVehicleMove& GetNetState() const { return NetState; }
	const TArray<FBCBulletHole>& GetHoles() const { return Holes; }
	const TArray<FBCDent>& GetDents() const { return Dents; }
	const TArray<FBCSeatState>& GetSeats() const { return Seats; }
	EBCVehicleMode GetMode() const { return Mode; }
	UBCVehicleMovementComponent* GetVehicleMovement() const { return Movement; }
	UBCVehicleHullComponent* GetHull() const { return Hull; }
	USceneComponent* GetVisualRoot() const { return VisualRoot; }
	UBCVehicleVisualsComponent* GetVisuals() const { return Visuals; }
	/** This machine's player is at the wheel. */
	bool IsLocallyDriven() const;
	/** Server: why this person cannot get in now, in words for the screen. Empty when they are on their way in or sit already. */
	FString WhyShut(const APawn* Pawn) const;
	bool IsWrecked() const { return Condition.Has(BCVehicleFlag::Wrecked); }
	bool HasOccupants() const;
	/** civilian, police or player. Server. */
	FName GetOwnerKind() const { return OwnerKind; }
	/** Steering, throttle and engine speed as shown here: from physics or from the last move. */
	float GetShownSteer() const { return ShownSteer; }
	float GetShownThrottle() const { return ShownThrottle; }
	float GetShownRpm01() const { return ShownRpm; }
	int32 GetShownGear() const { return ShownGear; }
	float GetShownSkid() const { return ShownSkid; }
	const BCVehicles::FSurface& GetShownSurface() const;
	float GetForwardSpeed() const;
	/** 0 dry to 1 soaked, where the car stands. */
	float GetWetness() const { return WetnessNow; }

	/** The driver's machine: this frame's wish. */
	void SetDriverInput(const FBCDriveInput& Input) { DriverInput = Input; }
	/** Server: a move from the driver's machine. */
	void ReceiveMove(const APawn* From, const FBCVehicleMove& Move);
	/** Server: hit by a train. Change of speed in cm/s. */
	void StruckByTrain(const FVector& DeltaVelocity, AActor* Train);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<UBCVehicleHullComponent> Hull;
	/** What people bump into and stand on. */
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<UBoxComponent> ShellLow;
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<UBoxComponent> ShellCabin;
	/** Carries the visible parts. Small corrections of the body are hidden by moving this back smoothly. */
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<USceneComponent> VisualRoot;
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<UBCVehicleMovementComponent> Movement;
	UPROPERTY(VisibleAnywhere, Category = "Vehicle") TObjectPtr<UBCVehicleVisualsComponent> Visuals;

	UPROPERTY(ReplicatedUsing = OnRep_Look) FBCVehicleLook Look;
	UPROPERTY(ReplicatedUsing = OnRep_NetState) FBCVehicleMove NetState;
	UPROPERTY(ReplicatedUsing = OnRep_Condition) FBCVehicleCondition Condition;
	UPROPERTY(ReplicatedUsing = OnRep_Seats) TArray<FBCSeatState> Seats;
	UPROPERTY(ReplicatedUsing = OnRep_Holes) TArray<FBCBulletHole> Holes;
	UPROPERTY(ReplicatedUsing = OnRep_Dents) TArray<FBCDent> Dents;
	/** x power, y grip, while the Boosted flag is up. */
	UPROPERTY(Replicated) FVector2D BoostFactors = FVector2D(1.0, 1.0);

	UFUNCTION() void OnRep_Look();
	UFUNCTION() void OnRep_NetState();
	UFUNCTION() void OnRep_Condition();
	UFUNCTION() void OnRep_Seats();
	UFUNCTION() void OnRep_Holes();
	UFUNCTION() void OnRep_Dents();

private:
	struct FHistory
	{
		double Time = 0.0;
		FTransform Pose;
	};

	// Model
	void ApplyModel();
	void ChooseLook(FName Model, int32 Seed, FColor Paint, const FString& Plate);

	// Movement and network: BCVehicleNet.cpp
	void UpdateMode();
	void SetMode(EBCVehicleMode NewMode);
	void TickSimulate(float DeltaSeconds);
	void TickFollow(float DeltaSeconds);
	void Publish(float DeltaSeconds);
	void FillMove(FBCVehicleMove& Out) const;
	void PushSample(const FBCVehicleMove& Move);
	void SnapTo(const FBCVehicleMove& Move, bool bSmooth);
	void Correct();
	/** Server: gives a car that somebody else simulates a new speed. Its driver takes over from there. */
	void Impose(const FVector& Velocity);
	bool IsMoveAllowed(const FBCVehicleMove& Move, double Now, bool& bOutIgnore);
	bool HasRemoteHumanDriver() const;
	bool WantsPhysicsWhileParked() const;
	void HideJump(const FTransform& Before);
	void RecordHistory();
	void TickDormancy(float DeltaSeconds);
	void WakeNet();
	uint32 ClockMs() const;

	// Seats: BCVehicleSeats.cpp
	void TickSeats(float DeltaSeconds);
	/** Server, not sent: what is shown at a seat now. */
	enum class EMove : uint8 { None, Wait, DragShut, DragOpen, DragPulled, DragDown, InShut, InOpen, InClosed, OutShut, OutOpen };
	struct FShow
	{
		EMove Move = EMove::None;
		/** Null: without a clip. */
		const FBCCarClip* Clip = nullptr;
		/** Seconds of the clip, counted in steps. */
		float Time = 0.f;
		float Rate = 1.f;
		/** Without a clip: until they sit. */
		float Wait = 0.f;
		bool bLeftSide = true;
		/** In by the door of the seat beside. */
		bool bAcross = false;
		/** The window has to be broken first. */
		bool bGlass = false;
		/** World times for SwingDoor; 0 is never. */
		double OpenAt = 0.0;
		double ShutAt = 0.0;
	};
	TArray<FShow> Shows;
	FShow& ShowOf(int32 Seat);
	/** Somebody on foot on the way to a door. The seat is not theirs yet. */
	struct FComer
	{
		TWeakObjectPtr<APawn> Pawn;
		int32 Seat = 0;
		FVector Door = FVector::ZeroVector;
		float For = 0.f;
		float Most = 0.f;
		/** Seconds without getting anywhere. */
		float Held = 0.f;
	};
	TArray<FComer> Comers;
	void TickComers(float DeltaSeconds);
	bool MayTake(const APawn* Pawn, int32 Seat) const;
	/** At the door: the seat is theirs, and the clip begins. */
	bool BeginEnter(APawn* Pawn, int32 Seat);
	void BeginClip(int32 Seat, APawn* Pawn, bool bDoorOpen);
	/** One step at most in each frame, so that no long frame leaves one out. */
	void TickEntering(int32 Seat, APawn* Pawn, float Step);
	/** The near door across the free seat beside, for this place in the space of the car. */
	bool GoesAcross(int32 Seat, const FVector& Local) const;
	void OpenDoor(int32 Seat);
	void ShutDoors(int32 Seat);
	/** The driver who is being pulled out. He sits at the wheel until he is gripped, though the seat is already the thief's. */
	TWeakObjectPtr<APawn> Dragged;
	/** Out of the seat; and a hand has hold of him, so that nobody goes back. */
	bool bDraggedOut = false;
	bool bGripped = false;
	bool bDragPair = false;
	FTransform DragStand = FTransform::Identity;
	bool FindDragStand(const APawn* Thief, bool bPair);
	void PullOut(float Rate, float Seconds, bool bClip);
	void ThrowDown(APawn* Thief);
	/** The thief lets go: a driver who still sits there drives off. */
	void LetDriverGo();
	/** Server: who stands outside can lose their hold. */
	void TickBoards();
	bool CanUse(const APawn* Pawn) const;
	void SitDown(int32 Seat, APawn* Pawn);
	void ClearSeat(int32 Seat, bool bAnimate);
	void EjectAll();
	void SetPhase(int32 Seat, EBCSeatPhase Phase);
	/** Server: guests who are told about a rider are told about this car. */
	void FollowRiders();
	void TakeWheel(APawn* Pawn);
	/** Night, or dust and fog in which one drives with lamps. */
	bool IsDark() const;
	/** Whoever stands nearest and sees a parked car being taken: it is theirs. */
	void OwnerSees(APawn* Thief) const;
	/** While somebody is pulled out at once, without a clip: who pulls. */
	APawn* Puller = nullptr;
	/** World time: when a driver was last pulled out. */
	double JackedAt = -100.0;
	float ServerNow() const;
	static float StyleMod(const APawn* Pawn, FName Key);

	// Damage and upkeep: BCVehicleDamage.cpp
	void TickServer(float DeltaSeconds);
	void TickUpkeep(float DeltaSeconds);
	/** Server: a car that has fallen through the ground stands on the last good ground again, or on the road, with everybody in it. */
	void WatchGround();
	bool PutBack();
	/** Something solid close under the car, and with a player in it or nobody the pieces of the map too. A standing car without it is not let go. */
	bool HasGround() const;
	/** Something solid close under it that is not the net under the town. */
	bool HasFloor() const;
	/** Before it is let go: a car that has not stood yet, or that the road has come up over, is put on its wheels, or it would fall or drop through. */
	void RaiseOntoGround();
	/** Height and lean at which the springs carry it, each wheel on its own ground. False: no ground close by. */
	bool FindRest(FVector& OutPlace, FQuat& OutTurn) const;
	/** Puts it there. False: no ground close by, or it lies on its side. */
	bool StandOnWheels();
	/** It stands where StandOnWheels has put it, and physics has not touched it since. */
	bool bPlaced = false;
	/** Made before its ground: not seen until that is there. */
	bool bWaitsUnseen = false;
	void SetUnseen(bool bUnseen);
	/** Two wheels or more are inside the ground. */
	bool HasWheelsInGround() const;
	/** Somebody stands on it. */
	bool IsStoodOn() const;
	double RestCheckAt = 0.0;
	/** Nobody has moved it since it was put on its wheels or came to rest. */
	bool HasStood() const { return FVector::DistSquared(StoodAt, GetActorLocation()) < 25.0; }
	FVector StoodAt = FVector(UE_BIG_NUMBER);
	/** bc.Cars.Watch: writes down how far the body went up and down in its first two seconds. */
	void WatchStart();
	double WatchedFrom = 0.0;
	/** Least and most height above the ground. */
	FVector2D WatchedHeight = FVector2D::ZeroVector;
	/** The computer of the driver: how fast it may go when the road ahead is not there yet. */
	void MindTheGap(float DeltaSeconds, FBCDriveInput& Input, bool bComputer);
	bool HasPlayer() const;
	/** The computer of the driver: a car that has come to rest on its side or its roof stands on its wheels again. */
	void RightItself(float DeltaSeconds);
	float OverFor = 0.f;
	FBCGoodGround GoodGround;
	FVector GapAt = FVector::ZeroVector;
	bool bGap = false;
	float GapTimer = 0.f;
	float GapFor = 0.f;
	float GroundWait = 0.f;
	float NoGroundFor = 0.f;
	void TickPeople(float DeltaSeconds);
	/** Out from under the car, no faster than somebody is pushed. */
	bool MakeWay(APawn& Person, const FVector& Local, float DeltaSeconds) const;
	/** Server: the wheels go over somebody who lies there. */
	void RollOver(APawn& Person, const FVector& Velocity);
	FVector PeopleFrom = FVector::ZeroVector;
	double NextPromote = 0.0;
	void WatchForCrash(float DeltaSeconds);
	void Crash(const FVector& DeltaVelocity);
	float TakeBullet(const FBCDamageInfo& Info);
	void Hurt(float Points, AActor* By, bool bCanKill);
	void AddDent(const FVector& Local, float Depth, float Radius);
	/** Dents, holes and lamps as text for a saved game, and back. */
	FString PackMarks() const;
	void UnpackMarks(const FString& Text);
	void AddHole(const FVector& World, const FVector& WorldNormal, EBCPart Part, float Size, EBCHoleKind Kind = EBCHoleKind::Entry, const FVector& Along = FVector::ZeroVector);
	void BreakGlass(int32 Pane, bool bGone, bool bShot = false);
	void BreakLampsNear(const FVector& Local, float Radius);
	void DropPart(EBCPart Part);
	/** Smoke that thickens for SmokeSeconds, in which one can still drive. Then it burns. */
	void StartSmoke(AActor* By);
	void SetFire(AActor* By);
	void TickFire(float DeltaSeconds);
	/** Without a blast it has burnt out where it stands. */
	void BecomeWreck(AActor* By, bool bBlast);
	void NoteAttacker(AActor* By);
	void SetFlag(uint16 Flag, bool bOn);
	void PushCondition();
	int32 NearestWheel(const FVector& Local, float MaxDistance) const;
	AActor* DriverActor() const;
	void Announce(const TCHAR* Tag, AActor* Who, AActor* What, FName Name = NAME_None, float Amount = 0.f) const;

	/** Server: people who are relevant everywhere and sit here, and so take the car along. */
	TArray<TWeakObjectPtr<APawn>> Riders;

	bool bModelReady = false;
	FName BuiltModel;
	EBCVehicleMode Mode = EBCVehicleMode::Frozen;

	// Shown
	float ShownSteer = 0.f;
	float ShownThrottle = 0.f;
	float ShownRpm = 0.f;
	float ShownSkid = 0.f;
	int32 ShownGear = 0;
	uint8 ShownSurface = 0;
	FVector FollowVelocity = FVector::ZeroVector;
	FVector FollowSpin = FVector::ZeroVector;

	FBCDriveInput DriverInput;
	FBCDriveInput ComputerInput;
	double ComputerInputTime = -100.0;

	// Following
	TArray<FBCVehicleMove> Track;
	double ClockOffset = 0.0;
	bool bClockSet = false;
	/** Seconds by which the slower packets come after the quickest ones, and how far in the past the car is shown because of it. */
	double Unsteady = 0.0;
	double ShownDelay = 0.0;
	FVector ErrorOffset = FVector::ZeroVector;
	FQuat ErrorRotation = FQuat::Identity;
	bool bErrorShown = false;

	// Publishing and checking
	float PublishTimer = 0.f;
	uint8 LocalEpoch = 0;
	bool bEpochKnown = false;
	double LastMoveTime = -100.0;
	bool bMovesThisEpoch = false;
	float Allowance = 0.f;
	int32 Strikes = 0;
	double ShoveUntil = 0.0;

	// History for rewinding
	TArray<FHistory> History;
	int32 HistoryHead = 0;

	// Parking
	float RestTimer = 0.f;
	bool bSettled = false;
	float ModeTimer = 0.f;
	/** Seconds with nobody in it and nothing going on. */
	float QuietFor = 0.f;
	/** Left and right running board, seconds of too much pull. */
	float BoardStrain[2] = { 0.f, 0.f };
	double BoardsYaw = 0.0;
	double BoardsAt = 0.0;
	double NextBoardWarning = 0.0;

	// Server truth behind Condition
	float Health = 100.f;
	float EngineHealth = 1.f;
	float Fuel = 0.7f;
	float Heat = 0.25f;
	float Dirt = 0.25f;
	float FireSeconds = 0.f;
	float SmokeFor = 0.f;
	/** Second of the fire in which it blows up. 0: it burns out. */
	float BlowsAt = 0.f;
	float CrankSeconds = 0.f;
	/** Server. */
	FName LastDriver;
	float HotWireSeconds = 3.f;
	/** Somebody has chosen the lights by hand: they do not follow the dark any more. */
	bool bLightsByHand = false;
	double BoostEnds = 0.0;
	bool bProtected = false;
	/** civilian, police or player. Guests need it too: the button says whether getting in is theft. */
	UPROPERTY(Replicated) FName OwnerKind;
	/** Who is to blame when it burns or blows up. Forgotten after a minute, unless it already burns because of them. */
	TWeakObjectPtr<AActor> LastAttacker;
	double AttackedAt = -1000.0;
	int32 NextHole = 0;
	int32 NextDent = 0;
	float UpkeepTimer = 0.f;
	float GroundTimer = 0.f;
	float CrashTimer = 0.f;
	FVector CrashVelocity = FVector::ZeroVector;
	bool bCrashValid = false;
	float WetnessNow = 0.f;
	float IceGrip = 1.f;
	float WeatherTimer = 0.f;
	uint32 CrashStamp = 0;
	TMap<TWeakObjectPtr<AActor>, double> RecentlyHit;
	/** Seconds that the engine has run with nobody in the car. */
	float IdleFor = 0.f;
	bool bOverheatTold = false;
	bool bFuelTold = false;
};
