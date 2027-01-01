#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "BCVehiclesInterface.generated.h"

class AActor;
class APawn;

/**
 * Cars, trucks, the motorcycle, the tractor and trains, for other modules.
 * Spawn and find them with UBCVehicleServiceBase::Get(this). A vehicle actor also implements IBCDamageableInterface, IBCAIVehicle and IBCLawVehicleInterface.
 */

UENUM(BlueprintType)
enum class EBCSeatRole : uint8
{
	Driver,
	Passenger,
	/** Standing outside, holding on: free to shoot all round on that side, and easy to hit. */
	RunningBoard,
	/** Truck bed or rumble seat. */
	Cargo
};

/** What a hand finds on a door: the handle outside, the middle of the inner side, the free edge. */
enum class EBCDoorPoint : uint8
{
	Handle,
	Inside,
	Edge
};

UENUM(BlueprintType)
enum class EBCSeatPhase : uint8
{
	Free,
	Entering,
	/** In the driver's seat of a car without keys, working on the wires. */
	HotWiring,
	Seated,
	Leaving
};

/** Everything sound, the HUD and missions want to read. Valid on every machine. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCVehicleReadout
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") FName Model;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") FString Name;
	/** tee four six v8 eight twin tractor: which engine recording to use. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") FName Engine;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") FString Plate;
	/** What the wheels are on: asphalt, brick, gravel, dirt, mud... */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") FName Surface;
	/** Forward speed, cm/s. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Speed = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Rpm = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Rpm01 = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Load01 = 0.f;
	/** -1 reverse, 0 neutral. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") int32 Gear = 0;
	/** How much the tyres are sliding, 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Skid = 0.f;
	/** The rest are 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Fuel = 0.f;
	/** 0.5 is normal, 0.85 steams, 1 boils over. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Heat = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Health = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float EngineHealth = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Dirt = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bEngineOn = false;
	/** The starter turns and the engine does not run yet. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bCranking = false;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bLights = false;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bHorn = false;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bSiren = false;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bBurning = false;
	/** How large the fire on it is that one sees, 0 to 1, also on a wreck that is burning down. 0 on a server without a screen. */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") float Fire = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bLocked = false;
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle") bool bWrecked = false;
};

/** How to make a vehicle. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCVehicleSpawn
{
	GENERATED_BODY()

	/** A model id from docs/unreal/vehicles.md, for example ford_v8_b400. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") FName Model;
	/** On the ground, X forward. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") FTransform Transform;
	/** Alpha 0 picks one of the model's own colours from Seed. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") FColor Paint = FColor(0, 0, 0, 0);
	/** Empty makes one up for the state it stands in. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") FString Plate;
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") int32 Seed = 0;
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") float Fuel = 0.7f;
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") bool bLocked = false;
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") bool bKeys = true;
	/** civilian, police or player. None: free to take, no crime. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") FName Owner;
	/** 0 new to 1 nearly finished. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") float Damage = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") float Dirt = 0.25f;
	/** Never cleaned up when nobody is near. */
	UPROPERTY(BlueprintReadWrite, Category = "Vehicle") bool bPersistent = true;
};

/** One vehicle in a saved game or a garage. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCVehicleRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FName Model;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FTransform Transform;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FColor Paint = FColor::Black;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FColor Fender = FColor::Black;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FString Plate;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FName Owner;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") float Fuel = 1.f;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") float Health = 1.f;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") float EngineHealth = 1.f;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") float Dirt = 0.f;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") int32 Seed = 0;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") int32 FlatTyres = 0;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") int32 Glass = 0;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") int32 MissingParts = 0;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") bool bLocked = false;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") bool bKeys = true;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") bool bStolen = false;
	/** Dents, bullet holes and broken lamps, packed by BCVehicles. Empty for a sound car and in older saves. */
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FString Marks;
	/** Cast id of the player or partner who drove it last. */
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Vehicle") FName LastDriver;
};

/** Hips this far above the ground, in cm, and the floor lies so far below them that the driver sits upright with his feet down: clip drive_high instead of drive. */
inline constexpr double BCHighSeat = 112.0;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCVehicleInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented by every road vehicle. */
class IBCVehicleInterface
{
	GENERATED_BODY()

public:
	// ---- Readable everywhere
	virtual void GetReadout(FBCVehicleReadout& Out) const = 0;
	/** Server: cast id of the player or partner who drove it last, or none. */
	virtual FName GetLastDriver() const { return FName(); }
	virtual int32 GetNumSeats() const = 0;
	virtual EBCSeatRole GetSeatRole(int32 Seat) const = 0;
	virtual EBCSeatPhase GetSeatPhase(int32 Seat) const = 0;
	virtual APawn* GetOccupant(int32 Seat) const = 0;
	/** The seat of this person, or -1. */
	virtual int32 FindSeatOf(const APawn* Pawn) const = 0;
	/** The free seat whose door is nearest to Location, or -1. With bWantDriver the wheel comes first when it can be reached. */
	virtual int32 FindSeatNear(const FVector& Location, bool bWantDriver) const = 0;
	/** Hip point, X the way the person faces. */
	virtual FTransform GetSeatTransform(int32 Seat) const = 0;
	/** On the ground beside the door. */
	virtual FTransform GetDoorTransform(int32 Seat) const = 0;
	/** The door of this seat has its hinge at the back. */
	virtual bool IsRearHinged(int32 Seat) const { return false; }
	/** A place on the door of this seat, or on the one across from it, as the door is drawn now. World space. False when nobody has measured the door or it is gone. */
	virtual bool GetDoorPoint(int32 Seat, bool bLeftSide, EBCDoorPoint Point, FVector& Out) const { return false; }
	/** Which way this seat can shoot: middle of the arc and half its width in degrees, relative to the vehicle. False when it cannot (closed armoured car). */
	virtual bool GetFireArc(int32 Seat, float& OutYaw, float& OutHalfAngle) const = 0;
	/** The driver sits high above the floor, as on a tractor. */
	virtual bool HasHighSeat() const { return false; }
	/** Drawn by horses or mules: the driver sits on a bench and holds reins instead of a wheel. */
	virtual bool IsTeam() const
	{
		FTransform Hub;
		float Radius = 0.f;
		float Degrees = 0.f;
		return HasHighSeat() && !GetSteeringWheel(Hub, Radius, Degrees);
	}
	/** Where the driver's hands go. World space. */
	virtual FTransform GetWheelGrip(bool bLeft) const = 0;
	/** The steering wheel as it is drawn now, world space: the hub, Y to the right of the driver, Z to the upper edge of the rim; how far it is turned to the right. False for handlebars. */
	virtual bool GetSteeringWheel(FTransform& OutHub, float& OutRadius, float& OutDegrees) const { return false; }
	/** Where the vehicle was on this machine at an earlier world time, up to half a second back. For rewinding shots on the server. */
	virtual FTransform GetTransformAt(double WorldSeconds) const = 0;

	// ---- Server
	/** Walks through the whole routine: door, sitting down, wires when there are no keys. False when refused. */
	virtual bool TryEnter(APawn* Pawn, int32 Seat) = 0;
	/** bForce throws the person out at once, also from a moving car. */
	virtual bool TryExit(APawn* Pawn, bool bForce) = 0;
	virtual bool TrySwitchSeat(APawn* Pawn, int32 Seat) = 0;
	/** For whoever is put in or out by somebody else than the car: the door of this seat opens after OpenIn seconds and shuts after ShutIn. */
	virtual void SwingDoor(int32 Seat, float OpenIn, float ShutIn) {}
	/** The hot-wiring minigame reports its result here; without one the wires take a few seconds. */
	virtual void FinishHotWire(APawn* Pawn, bool bSuccess) = 0;
	virtual void SetEngineOn(bool bOn) = 0;
	virtual void SetLocked(bool bLocked) = 0;
	virtual void SetLights(bool bOn) = 0;
	virtual void SetHorn(bool bOn) = 0;
	virtual void SetPaint(FColor Body, FColor Fender) = 0;
	virtual void SetPlate(const FString& Plate) = 0;
	/** Fraction of a full tank; returns what went in. */
	virtual float AddFuel(float Fraction) = 0;
	virtual void AddWater() = 0;
	/** 0 to 1 of full health. bFull also mends glass, tyres, dents and lost parts. */
	virtual void Repair(float Amount, bool bFull) = 0;
	virtual void FixTyre(int32 Wheel) = 0;
	virtual void PopTyre(int32 Wheel, AActor* By) = 0;
	virtual void Wash() = 0;
	/** Server. An empty car that stands in somebody's way gives way, as if it had been pushed. cm/s. */
	virtual void PushAside(const FVector& Velocity) {}
	virtual void Explode(AActor* By) = 0;
	/** More power and grip for a while: "Floor It". 1 is no change. */
	virtual void Boost(float Power, float Grip, float Seconds) = 0;
	/** Cannot be damaged: scripted scenes. */
	virtual void SetProtected(bool bProtected) = 0;
	virtual void WriteRecord(FBCVehicleRecord& Out) const = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCTrainInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented by every train. People simply walk on it: it is moving ground. */
class IBCTrainInterface
{
	GENERATED_BODY()

public:
	/** cm/s along the line. */
	virtual float GetTrainSpeed() const = 0;
	virtual int32 GetNumCars() const = 0;
	/** boxcar, coach, mail_car... The locomotive is 0. */
	virtual FName GetCarModel(int32 Car) const = 0;
	/** On the rail, under the middle of the car, X towards the locomotive. */
	virtual FTransform GetCarTransform(int32 Car) const = 0;
	/** Inside, on the floor: where missions put guards, safes and loot. */
	virtual FTransform GetFloorTransform(int32 Car) const = 0;
	/** The car this person stands on, or -1. */
	virtual int32 FindCarOf(const AActor* Actor) const = 0;
	/** Seconds until the front reaches this point of the line, or a negative number. */
	virtual float GetSecondsTo(const FVector& Location) const = 0;

	// ---- Server
	/** Brakes to a stop and waits. Seconds 0 waits for Release. */
	virtual void Hold(float Seconds) = 0;
	virtual void Release() = 0;
	/** Someone at the controls: -1 full brake to 1 full steam. */
	virtual void SetRegulator(APawn* By, float Regulator) = 0;
	virtual void SetWhistle(bool bOn) = 0;
};

/** The one place to make and find vehicles. */
UCLASS(Abstract)
class BCCORE_API UBCVehicleServiceBase : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBCVehicleServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UBCVehicleServiceBase>() : nullptr;
	}

	/** Server. The result implements IBCVehicleInterface. */
	virtual APawn* SpawnVehicle(const FBCVehicleSpawn& Spawn) PURE_VIRTUAL(UBCVehicleServiceBase::SpawnVehicle, return nullptr;);
	/** Server. */
	virtual APawn* RestoreVehicle(const FBCVehicleRecord& Record) PURE_VIRTUAL(UBCVehicleServiceBase::RestoreVehicle, return nullptr;);
	/** Any machine. Nearest vehicle that can still be entered. */
	virtual APawn* FindVehicle(const FVector& Location, float Radius) const PURE_VIRTUAL(UBCVehicleServiceBase::FindVehicle, return nullptr;);
	/** Any machine. */
	virtual void GetVehicles(TArray<APawn*>& Out) const PURE_VIRTUAL(UBCVehicleServiceBase::GetVehicles, );
	/** Any machine. */
	virtual void GetTrains(TArray<AActor*>& Out) const PURE_VIRTUAL(UBCVehicleServiceBase::GetTrains, );
	virtual void GetModels(TArray<FName>& Out) const PURE_VIRTUAL(UBCVehicleServiceBase::GetModels, );
	/** Dollars, new. */
	virtual int32 GetValue(FName Model) const PURE_VIRTUAL(UBCVehicleServiceBase::GetValue, return 0;);
	/** Any machine. The shortest way along the roads. */
	virtual bool FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const PURE_VIRTUAL(UBCVehicleServiceBase::FindRoute, return false;);

	// ---- The local player asks the server, through a component on the player controller. Prompts and key bindings call these.
	virtual void RequestEnter(APawn* Vehicle, int32 Seat) PURE_VIRTUAL(UBCVehicleServiceBase::RequestEnter, );
	virtual void RequestExit() PURE_VIRTUAL(UBCVehicleServiceBase::RequestExit, );
	virtual void RequestSeat(int32 Seat) PURE_VIRTUAL(UBCVehicleServiceBase::RequestSeat, );
	/** Thought better of it on the way to a door or in it: walks off, or a second press of the key. */
	virtual void RequestBreakOff() {}
	/** Local driver: replaces keyboard and gamepad this frame. Throttle and Steer -1 to 1. */
	virtual void SetLocalDriveInput(float Throttle, float Brake, float Steer, bool bHandbrake) PURE_VIRTUAL(UBCVehicleServiceBase::SetLocalDriveInput, );
	/** Somebody standing in the cab: -1 full brake to 1 full steam. */
	virtual void RequestTrain(AActor* Train, float Regulator, bool bWhistle) PURE_VIRTUAL(UBCVehicleServiceBase::RequestTrain, );

	// ---- Server: a computer driver of this module, for scripted drives. Traffic and police have their own in BCAI.
	/** Follows Path (or the roads to its last point). Speed cm/s. The event BC.Event.Vehicle.Arrived follows. */
	virtual bool DriveAlong(APawn* Vehicle, const TArray<FVector>& Path, float Speed, bool bAggressive, bool bLoop) PURE_VIRTUAL(UBCVehicleServiceBase::DriveAlong, return false;);
	virtual bool Chase(APawn* Vehicle, AActor* Target, float Speed) PURE_VIRTUAL(UBCVehicleServiceBase::Chase, return false;);
	virtual void StopDriving(APawn* Vehicle) PURE_VIRTUAL(UBCVehicleServiceBase::StopDriving, );
};
