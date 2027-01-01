#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCVehicleTypes.generated.h"

class APawn;
class UPhysicalMaterial;

DECLARE_LOG_CATEGORY_EXTERN(LogBCVehicles, Log, All);

/** The parts every model may have, in the order of their bits. Names are the node names of docs/BLENDER.md. */
enum class EBCPart : uint8
{
	Body, DoorFL, DoorFR, DoorRL, DoorRR, Hood, Trunk, SteeringWheel,
	GlassFront, GlassRear, GlassL, GlassR, LampL, LampR, TailL, TailR,
	Plate, WheelFL, WheelFR, WheelRL, WheelRR, BumperF, BumperR, Spare,
	FenderFL, FenderFR, FenderRL, FenderRR, Interior, Cargo, Roof, Other, Count
};

namespace BCVehicles
{
	constexpr int32 MaxSeats = 12;
	/** The car of 23 May 1934 had more than a hundred. */
	constexpr int32 MaxHoles = 128;
	/** So many of the newest go into a saved game. */
	constexpr int32 SavedHoles = 64;
	constexpr int32 MaxDents = 6;
	constexpr int32 NumParts = static_cast<int32>(EBCPart::Count);

	/** Bullet holes are stored in eighths of a centimetre. */
	constexpr double HoleScale = 8.0;

	inline uint8 ToByte(float Fraction) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Fraction, 0.f, 1.f) * 255.f)); }
	constexpr uint32 Bit(EBCPart Part) { return 1u << static_cast<uint32>(Part); }
	inline bool IsWheel(EBCPart Part) { return Part >= EBCPart::WheelFL && Part <= EBCPart::WheelRR; }
	inline bool IsDoor(EBCPart Part) { return Part >= EBCPart::DoorFL && Part <= EBCPart::DoorRR; }
	inline bool IsGlass(EBCPart Part) { return Part >= EBCPart::GlassFront && Part <= EBCPart::GlassR; }

	BCVEHICLES_API EBCPart PartFromName(const FString& Name);
	BCVEHICLES_API FName PartName(EBCPart Part);

	/** How a surface treats a tyre. */
	struct FSurface
	{
		FName Name;
		/** Friction coefficient of a sound bias-ply tyre, dry. */
		float Grip = 0.8f;
		/** Rolling resistance as a share of the load. */
		float Roll = 0.02f;
		/** Height of the bumps: 0 smooth, 1 ploughed field. */
		float Rough = 0.1f;
		/** Share of the grip lost when soaked. */
		float WetLoss = 0.25f;
		/** 0 leaves nothing, 1 dust in every dry step. */
		float Dust = 0.f;
		/** Leaves ruts and dirties the car. */
		float Mud = 0.f;
	};
	BCVEHICLES_API const FSurface& FindSurface(const UPhysicalMaterial* Material);
	BCVEHICLES_API const FSurface& FindSurface(FName Name);
	BCVEHICLES_API uint8 SurfaceIndex(const FSurface& Surface);
	BCVEHICLES_API const FSurface& SurfaceAt(uint8 Index);
}

/** One seat of a model. Vehicle space, centimetres: X forward, Y right, Z up, origin on the ground. */
struct FBCSeatSpec
{
	FVector Hip = FVector::ZeroVector;
	/** Yaw the person faces. */
	float Yaw = 0.f;
	EBCSeatRole Role = EBCSeatRole::Passenger;
	/** -1 left, 1 right. */
	int8 Side = -1;
	EBCPart Door = EBCPart::Body;
};

/** A side door as measured in the model, closed. Vehicle space, but Y from the middle outwards, for both sides. */
struct FBCDoorSpec
{
	FVector Hinge = FVector::ZeroVector;
	FVector Handle = FVector::ZeroVector;
	/** Where the free edge is along the car. */
	double EdgeX = 0.0;

	bool IsKnown() const { return Handle.Z > 0.0; }
	bool IsRearHinged() const { return EdgeX > Hinge.X; }
	double Width() const { return FMath::Abs(EdgeX - Hinge.X); }
	/**
	 * Along the car: where somebody stands whom the door does not meet when it opens (66 degrees; cos 66 = 0.407), with the handle before them. HipX is the seat.
	 * With the hinge at the back they stand before its free edge, towards the front of the car.
	 */
	double StandX(double HipX) const
	{
		return IsRearHinged() ? Hinge.X + Width() * 0.407 + 20.0 : FMath::Min(HipX + 12.0, FMath::Max(Hinge.X - Width() * 0.407 - 22.0, Handle.X + 14.0));
	}
	/** From the middle of the car: near enough for the arm, farther from a wide door. Half is the half width of the box that stops people. */
	double StandY(double Half) const { return FMath::Max(Handle.Y + 52.0 + FMath::Clamp((Width() - 75.0) * 0.5, 0.0, 12.0), Half + 35.0); }
};

/** Everything fixed about a model. The table is in BCVehicleSpecs.cpp. */
struct FBCVehicleSpec
{
	FName Id;
	FString Name;
	/** tee four six v8 eight twin tractor */
	FName Engine;
	/** fast common luxury police truck service bank bus bike farm */
	FName Class;
	int32 Value = 0;

	float Mass = 1200.f;
	/** Nm */
	float MaxTorque = 176.f;
	float IdleRpm = 500.f;
	float MaxRpm = 3800.f;
	float PeakRpm = 1800.f;
	/** cm/s */
	float TopSpeed = 3300.f;
	float Grip = 1.f;
	/** m/s2 the brakes can manage on a good road. */
	float Braking = 5.5f;
	TArray<float> Gears;
	float ReverseGear = 3.f;
	float FinalRatio = 4.f;
	float SteerDegrees = 34.f;
	/** Hertz of the springs. */
	float RideFrequency = 1.5f;
	/** 1 thin steel; more stops bullets. */
	float Armor = 1.f;
	/** Litres. */
	float Tank = 45.f;
	/** Litres per 100 km at an ordinary pace. */
	float Thirst = 17.f;
	bool bBike = false;
	bool bTractor = false;
	bool bSiren = false;
	bool bPolice = false;
	bool bFuelCargo = false;
	bool bOpenTop = false;
	bool bHandCrank = false;
	/** Drawn by a team: no engine noise, smoke, heat, lamps, horn or tyres. "Engine" on means that the team is hitched and willing. */
	bool bHorse = false;

	/** Hub of the steering wheel, vehicle space. Zero: not measured, somewhere in front of the driver. */
	FVector SteerHub = FVector::ZeroVector;
	/** How far the column leans to the driver, degrees from upright, and the radius of the rim. */
	float SteerTilt = 45.f;
	float SteerRim = 21.f;
	/** The driver sits upright with his feet down: Mack, tractor, wagon. Follows from the height of the seat. */
	bool bHighSeat = false;

	/** FL FR RL RR; the motorcycle has two: front, rear. */
	TArray<FVector> Wheels;
	float RadiusF = 37.f;
	float RadiusR = 37.f;
	float WheelWidth = 13.f;
	FBox Chassis = FBox(ForceInit);
	FBox Cabin = FBox(ForceInit);
	/** Along the car, from its origin. */
	float CentreOfMassX = 0.f;
	float CentreOfMass = 56.f;
	int32 NumDoors = 2;
	/** Front and back, BCVehicleDoors.inl. */
	FBCDoorSpec Doors[2];
	TArray<FBCSeatSpec> Seats;
	FVector LampOffset = FVector(146, 36, 85);
	FVector Exhaust = FVector(-165, 44, 27);
	FVector Engine3D = FVector(110, 0, 80);
	TArray<FColor> Paints;
	/** Alpha 0: same as the body. */
	FColor Fender = FColor::Black;

	int32 NumWheels() const { return Wheels.Num(); }
	float Wheelbase() const { return static_cast<float>(FMath::Abs(Wheels[0].X - Wheels.Last().X)); }
	bool IsFront(int32 Wheel) const { return bBike ? Wheel == 0 : Wheel < 2; }
	float Radius(int32 Wheel) const { return IsFront(Wheel) ? RadiusF : RadiusR; }
	/** Null when it is no side door or nobody has measured it. */
	const FBCDoorSpec* FindDoor(EBCPart Part) const
	{
		const bool bBack = Part == EBCPart::DoorRL || Part == EBCPart::DoorRR;
		const FBCDoorSpec& Door = Doors[bBack ? 1 : 0];
		return (bBack || Part == EBCPart::DoorFL || Part == EBCPart::DoorFR) && Door.IsKnown() ? &Door : nullptr;
	}

	static BCVEHICLES_API const TArray<FBCVehicleSpec>& All();
	/** Unknown ids give the Ford V8 B-400. */
	static BCVEHICLES_API const FBCVehicleSpec& Find(FName Id);
	static BCVEHICLES_API bool Exists(FName Id);
};

/** One step of movement as the machine that simulates the car sends it. About 40 bytes. Only plain and engine-quantized types, so both net drivers handle it. */
USTRUCT()
struct FBCVehicleMove
{
	GENERATED_BODY()

	/** Sender's clock in milliseconds. */
	UPROPERTY() uint32 Time = 0;
	UPROPERTY() FVector_NetQuantize10 Location = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() uint16 Pitch = 0;
	UPROPERTY() uint16 Yaw = 0;
	UPROPERTY() uint16 Roll = 0;
	UPROPERTY() FVector_NetQuantize Velocity = FVector_NetQuantize(ForceInitToZero);
	/** Thousandths of a radian per second. */
	UPROPERTY() int16 SpinX = 0;
	UPROPERTY() int16 SpinY = 0;
	UPROPERTY() int16 SpinZ = 0;
	/** Hundredths. */
	UPROPERTY() int8 Steer = 0;
	UPROPERTY() int8 Throttle = 0;
	UPROPERTY() uint8 Brake = 0;
	UPROPERTY() int8 Gear = 0;
	/** Of the highest engine speed. */
	UPROPERTY() uint8 Rpm = 0;
	UPROPERTY() uint8 Skid = 0;
	/** Index into the surface table. */
	UPROPERTY() uint8 Surface = 0;
	/** Bit 0 handbrake, bit 1 at rest, bit 2 Time is the driver's clock and not the server's. */
	UPROPERTY() uint8 Bits = 0;
	/** Counts the times the car changed hands or was put right by the server. Moves of an older one are ignored. */
	UPROPERTY() uint8 Epoch = 0;

	FQuat GetRotation() const { return FRotator(FRotator::DecompressAxisFromShort(Pitch), FRotator::DecompressAxisFromShort(Yaw), FRotator::DecompressAxisFromShort(Roll)).Quaternion(); }
	void SetRotation(const FQuat& Rotation)
	{
		const FRotator R = Rotation.Rotator();
		Pitch = FRotator::CompressAxisToShort(R.Pitch);
		Yaw = FRotator::CompressAxisToShort(R.Yaw);
		Roll = FRotator::CompressAxisToShort(R.Roll);
	}
	FVector GetSpin() const { return FVector(SpinX, SpinY, SpinZ) * 0.001; }
	void SetSpin(const FVector& Spin)
	{
		SpinX = static_cast<int16>(FMath::Clamp(Spin.X * 1000.0, -32000.0, 32000.0));
		SpinY = static_cast<int16>(FMath::Clamp(Spin.Y * 1000.0, -32000.0, 32000.0));
		SpinZ = static_cast<int16>(FMath::Clamp(Spin.Z * 1000.0, -32000.0, 32000.0));
	}
	bool IsResting() const { return (Bits & 2) != 0; }
};

namespace BCVehicleFlag
{
	constexpr uint16 Engine = 1 << 0;
	constexpr uint16 Lights = 1 << 1;
	constexpr uint16 Horn = 1 << 2;
	constexpr uint16 Siren = 1 << 3;
	constexpr uint16 Locked = 1 << 4;
	constexpr uint16 HotWired = 1 << 5;
	constexpr uint16 Burning = 1 << 6;
	constexpr uint16 Wrecked = 1 << 7;
	constexpr uint16 FuelLeak = 1 << 8;
	constexpr uint16 WaterLeak = 1 << 9;
	constexpr uint16 Keys = 1 << 10;
	constexpr uint16 Stolen = 1 << 11;
	constexpr uint16 Boosted = 1 << 12;
	constexpr uint16 Cranking = 1 << 13;
}

/** What is wrong with the car, and which switches are on. Fractions are 0 to 255. */
USTRUCT()
struct FBCVehicleCondition
{
	GENERATED_BODY()

	UPROPERTY() uint8 Health = 255;
	UPROPERTY() uint8 Engine = 255;
	UPROPERTY() uint8 Fuel = 180;
	UPROPERTY() uint8 Heat = 60;
	UPROPERTY() uint8 Dirt = 60;
	UPROPERTY() uint8 Burn = 0;
	/** One bit per wheel. */
	UPROPERTY() uint8 Flat = 0;
	/** Bits: lamp left, lamp right, tail left, tail right. */
	UPROPERTY() uint8 LampsOut = 0;
	/** Two bits per pane (front rear left right): 0 whole, 1 cracked, 2 gone. */
	UPROPERTY() uint8 Glass = 0;
	/** EBCPart bits. */
	UPROPERTY() uint32 Missing = 0;
	/** EBCPart bits: doors, hood and trunk standing open. */
	UPROPERTY() uint32 Open = 0;
	/** BCVehicleFlag */
	UPROPERTY() uint16 Flags = 0;

	bool Has(uint16 Flag) const { return (Flags & Flag) != 0; }
	int32 GlassState(int32 Pane) const { return (Glass >> (Pane * 2)) & 3; }
	bool operator==(const FBCVehicleCondition& O) const
	{
		return Health == O.Health && Engine == O.Engine && Fuel == O.Fuel && Heat == O.Heat && Dirt == O.Dirt && Burn == O.Burn && Flat == O.Flat
			&& LampsOut == O.LampsOut && Glass == O.Glass && Missing == O.Missing && Open == O.Open && Flags == O.Flags;
	}
};

/** Which car it is. */
USTRUCT()
struct FBCVehicleLook
{
	GENERATED_BODY()

	UPROPERTY() FName Model;
	UPROPERTY() FColor Paint = FColor::Black;
	UPROPERTY() FColor Fender = FColor::Black;
	UPROPERTY() FString Plate;
	UPROPERTY() int32 Seed = 0;
};

USTRUCT()
struct FBCSeatState
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<APawn> Occupant = nullptr;
	UPROPERTY() EBCSeatPhase Phase = EBCSeatPhase::Free;
	/** Server world time at which the phase began. */
	UPROPERTY() float Since = 0.f;
};

/** What a bullet hole looks like. Three bits. */
enum class EBCHoleKind : uint8 { Entry, Pellet, Graze, Exit, Wood, Tyre, Glass };

/** Eighths of a centimetre in the space of the part. */
USTRUCT()
struct FBCBulletHole
{
	GENERATED_BODY()

	UPROPERTY() int16 X = 0;
	UPROPERTY() int16 Y = 0;
	UPROPERTY() int16 Z = 0;
	/** Normal, -100 to 100. */
	UPROPERTY() int8 NX = 0;
	UPROPERTY() int8 NY = 0;
	UPROPERTY() int8 NZ = 100;
	/** EBCPart in the lower five bits, EBCHoleKind in the upper three. */
	UPROPERTY() uint8 Part = 0;
	/** Tenths of a centimetre across. */
	UPROPERTY() uint8 Size = 40;
	/** Turned about the normal, 256 steps to a circle. A graze lies along its shot. */
	UPROPERTY() uint8 Turn = 0;

	int32 GetPart() const { return Part & 31; }
	EBCHoleKind GetKind() const { return static_cast<EBCHoleKind>(Part >> 5); }
	void Set(EBCPart InPart, EBCHoleKind Kind) { Part = static_cast<uint8>((static_cast<uint8>(InPart) & 31) | (static_cast<uint8>(Kind) << 5)); }
};

/** Vehicle space, centimetres. */
USTRUCT()
struct FBCDent
{
	GENERATED_BODY()

	UPROPERTY() int16 X = 0;
	UPROPERTY() int16 Y = 0;
	UPROPERTY() int16 Z = 0;
	/** Centimetres pushed in. */
	UPROPERTY() uint8 Depth = 0;
	/** Centimetres. */
	UPROPERTY() uint8 Radius = 0;
};

/** Tuning. Project settings, Game, Bonnie and Clyde Vehicles; saved in DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Bonnie and Clyde Vehicles"))
class BCVEHICLES_API UBCVehicleSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	static const UBCVehicleSettings& Get() { return *GetDefault<UBCVehicleSettings>(); }

	// Handling
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float GripScale = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float TorqueScale = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float BrakeScale = 1.f;
	/** Multiplies the spring rate worked out from mass and frequency. */
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float SpringScale = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float Damping = 0.42f;
	/** Per 300 kg on the wheel. 1000 is a modern sports tyre; the tall soft ones of the time slide at about twice the angle. */
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float CorneringStiffness = 450.f;
	/** 0 a billiard table, 1 the roads of 1932. */
	UPROPERTY(Config, EditAnywhere, Category = "Handling") float RoadShake = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Handling") bool bAutomaticGears = true;

	// Upkeep
	/** Fuel is used this many times faster than in life: the map is a compressed one. */
	UPROPERTY(Config, EditAnywhere, Category = "Upkeep") float FuelScale = 22.f;
	UPROPERTY(Config, EditAnywhere, Category = "Upkeep") float HeatScale = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Upkeep") float HotWireSeconds = 0.8f;
	UPROPERTY(Config, EditAnywhere, Category = "Upkeep") float DamageScale = 1.f;

	// Fire
	/** Seconds of thickening smoke before the first flame. One can still drive. */
	UPROPERTY(Config, EditAnywhere, Category = "Fire") float SmokeSeconds = 16.f;
	/** Seconds of small flames under the hood, with the warning on the screen, before it burns inside. */
	UPROPERTY(Config, EditAnywhere, Category = "Fire") float SmallFireSeconds = 14.f;
	/** Never sooner than this after the first flame, */
	UPROPERTY(Config, EditAnywhere, Category = "Fire") float BlowUpAfter = 25.f;
	/** and only this share of the burning cars. Twice as many with a leaking tank, and a tank truck always. */
	UPROPERTY(Config, EditAnywhere, Category = "Fire") float BlowUpShare = 0.3f;
	/** The others have burnt out after this. Longer than BlowUpAfter + 8. */
	UPROPERTY(Config, EditAnywhere, Category = "Fire") float BurnOutSeconds = 45.f;

	// Getting in and out
	/** For who has no clip of their own; with one BCCarClips.h says when what happens. */
	UPROPERTY(Config, EditAnywhere, Category = "Seats") float EnterSeconds = 1.2f;
	UPROPERTY(Config, EditAnywhere, Category = "Seats") float LeaveSeconds = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Seats") float ReachDistance = 260.f;
	UPROPERTY(Config, EditAnywhere, Category = "Seats") FName HotWireClip = TEXT("hotwire");

	// Network
	UPROPERTY(Config, EditAnywhere, Category = "Network") float MovesPerSecond = 30.f;
	/** Other people's cars are shown this far in the past. */
	UPROPERTY(Config, EditAnywhere, Category = "Network") float InterpolationDelay = 0.1f;
	UPROPERTY(Config, EditAnywhere, Category = "Network") float MaxExtrapolation = 0.25f;
	/** The server drives on by itself when the driver has been silent for this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Network") float DriverTimeout = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Network") float CullDistance = 45000.f;
	/** Cars without a driver stop being simulated when every player is further away. */
	UPROPERTY(Config, EditAnywhere, Category = "Network") float FreezeDistance = 18000.f;

	// Tidying up: long evenings leave cars behind. Only what stands empty, is in no mission, holds no sack and is out of sight.
	/** Minutes a burnt or broken car lies there, and how many of them at once. */
	UPROPERTY(Config, EditAnywhere, Category = "Tidying") float WreckMinutes = 8.f;
	UPROPERTY(Config, EditAnywhere, Category = "Tidying") int32 MostWrecks = 10;
	/** The same for cars of strangers that nobody of the crew needs any more. */
	UPROPERTY(Config, EditAnywhere, Category = "Tidying") float LeftMinutes = 15.f;
	UPROPERTY(Config, EditAnywhere, Category = "Tidying") int32 MostLeft = 24;
	/** Each player's last cars stay, however long ago. Cars that belong to the crew stay as long as they drive. */
	UPROPERTY(Config, EditAnywhere, Category = "Tidying") int32 LastCarsKept = 2;

	// Trains
	UPROPERTY(Config, EditAnywhere, Category = "Trains") int32 TrainCars = 7;
	UPROPERTY(Config, EditAnywhere, Category = "Trains") float TrainSpeed = 1350.f;
	UPROPERTY(Config, EditAnywhere, Category = "Trains") float StationSeconds = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Trains") bool bRunTrains = true;

	/** Finds rivers and lakes; the class must implement IBCWaterProviderInterface. */
	UPROPERTY(Config, EditAnywhere, Category = "World") FSoftClassPath WaterProviderClass = FSoftClassPath(TEXT("/Script/BCWorldGen.BCWaterSubsystem"));
	UPROPERTY(Config, EditAnywhere, Category = "World") FString AssetFolder = TEXT("/Game/Generated/Vehicles");
};
