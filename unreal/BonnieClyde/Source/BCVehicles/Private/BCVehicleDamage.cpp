// ABCVehicle: bullets, crashes, fire, fuel and heat, people in the way. Server only, except where noted.
#include "BCVehicle.h"

#include "BCFall.h"
#include "BCTestMap.h"
#include "BCGameFramework.h"

#include "BCGroundRescue.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleMovementComponent.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleVisualsComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	/** An empty car switches itself off. Long enough to run into a store and back. */
	constexpr float IdleSeconds = 60.f;
	/** Seconds between two looks at the ground under a car. Together with the way through the ground it stays under half a second. */
	constexpr float GGroundEvery = 0.1f;

	int16 ToShort(double Value)
	{
		return static_cast<int16>(FMath::Clamp(FMath::RoundToInt32(Value), -32000, 32000));
	}

	EBCPart PaneToPart(int32 Pane)
	{
		return static_cast<EBCPart>(static_cast<int32>(EBCPart::GlassFront) + Pane);
	}

	/** Thrown, knocked out or dead. The capsule of a townsperson who lies ignores cars, see ABCNPCCharacter::StartRagdoll; a player is a body that falls. */
	bool LiesDown(const APawn& Person)
	{
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(&Person);
		const EBCCondition State = Fighter ? Fighter->GetCondition() : EBCCondition::Able;
		const UPrimitiveComponent* Capsule = Cast<UPrimitiveComponent>(Person.GetRootComponent());
		const ACharacter* Walker = Cast<ACharacter>(&Person);
		return State == EBCCondition::Dead || State == EBCCondition::KnockedOut || State == EBCCondition::Down || (Capsule && Capsule->GetCollisionResponseToChannel(ECC_Vehicle) == ECR_Ignore)
			|| (Walker && Walker->GetMesh() && Walker->GetMesh()->IsSimulatingPhysics());
	}
}

AActor* ABCVehicle::DriverActor() const
{
	return GetOccupant(0);
}

void ABCVehicle::SetFlag(uint16 Flag, bool bOn)
{
	const uint16 New = static_cast<uint16>(bOn ? (Condition.Flags | Flag) : (Condition.Flags & ~Flag));
	if (New != Condition.Flags)
	{
		if (HasActorBegunPlay())
		{
			WakeNet();
		}
		Condition.Flags = New;
		PushCondition();
	}
}

void ABCVehicle::PushCondition()
{
	// Awake first: a change made while asleep may be missed.
	if (HasActorBegunPlay())
	{
		WakeNet();
	}
	Condition.Health = Health <= 0.f ? 0 : FMath::Max<uint8>(1, BCVehicles::ToByte(Health / 100.f));
	Condition.Engine = BCVehicles::ToByte(EngineHealth);
	Condition.Fuel = Fuel <= 0.f ? 0 : FMath::Max<uint8>(1, BCVehicles::ToByte(Fuel));
	Condition.Heat = BCVehicles::ToByte(Heat);
	Condition.Dirt = BCVehicles::ToByte(Dirt);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Condition, this);
	// A door or a lid swings in every frame, also on a car that has stood at the kerb for hours.
	QuietFor = 0.f;
	SetActorTickInterval(0.f);
	if (bModelReady)
	{
		// The machine that decides gets no OnRep.
		Visuals->ConditionChanged();
	}
}

// ---------------------------------------------------------------------------------------------------------------- switches

void ABCVehicle::SetEngineOn(bool bOn)
{
	// Off also stops a starter that is still turning.
	if (!HasAuthority() || bOn == Condition.Has(bOn ? BCVehicleFlag::Engine : BCVehicleFlag::Engine | BCVehicleFlag::Cranking))
	{
		return;
	}
	if (!bOn)
	{
		CrankSeconds = 0.f;
		SetFlag(BCVehicleFlag::Engine | BCVehicleFlag::Cranking, false);
		return;
	}
	if (IsWrecked() || Fuel <= 0.f || EngineHealth <= 0.02f || Condition.Has(BCVehicleFlag::Cranking))
	{
		return;
	}
	const APawn* Hand = GetOccupant(0);
	if (Hand && !Hand->IsPlayerControlled() && GetGameTimeSinceCreation() < 1.f)
	{
		// A car of the traffic that has just become real has been driving all the while: no starter, and no foot off the gas.
		SetFlag(BCVehicleFlag::Engine, true);
		return;
	}
	// The starter turns for a moment; a sick engine needs longer, a Model T is cranked by hand.
	CrankSeconds = 0.35f + (1.f - EngineHealth) * 1.8f + (GetSpec().bHandCrank ? 0.9f : 0.f);
	if (Hand && Hand->IsPlayerControlled())
	{
		// From the key to driving in less than three seconds, in every car.
		CrankSeconds = FMath::Min(CrankSeconds, 0.7f);
	}
	SetFlag(BCVehicleFlag::Cranking, true);
}

void ABCVehicle::SetLocked(bool bLocked)
{
	if (HasAuthority())
	{
		SetFlag(BCVehicleFlag::Locked, bLocked);
	}
}

void ABCVehicle::SetLights(bool bOn)
{
	if (HasAuthority() && !IsWrecked() && !GetSpec().bHorse)
	{
		SetFlag(BCVehicleFlag::Lights, bOn);
	}
}

void ABCVehicle::ChooseLights(bool bOn)
{
	bLightsByHand = true;
	SetLights(bOn);
}

void ABCVehicle::SetHorn(bool bOn)
{
	if (!HasAuthority() || bOn == Condition.Has(BCVehicleFlag::Horn) || (bOn && (IsWrecked() || GetSpec().bHorse)))
	{
		return;
	}
	SetFlag(BCVehicleFlag::Horn, bOn);
	if (bOn)
	{
		Announce(TEXT("BC.Event.Vehicle.Horn"), DriverActor(), this);
		if (IBCAIService* AI = IBCAIService::Get(this))
		{
			FBCAIStimulus Stimulus;
			Stimulus.Type = EBCAIStimulus::Horn;
			Stimulus.Position = GetActorLocation();
			Stimulus.Severity = 0.4f;
			Stimulus.Source = DriverActor();
			AI->ReportStimulus(Stimulus);
		}
	}
}

void ABCVehicle::SetSiren(bool bOn)
{
	if (HasAuthority() && GetSpec().bSiren && !IsWrecked())
	{
		const bool bNew = bOn && !Condition.Has(BCVehicleFlag::Siren);
		SetFlag(BCVehicleFlag::Siren, bOn);
		if (IBCAIService* AI = bNew ? IBCAIService::Get(this) : nullptr)
		{
			// A chase goes by: heads turn.
			FBCAIStimulus Stimulus;
			Stimulus.Type = EBCAIStimulus::Noise;
			Stimulus.Position = GetActorLocation();
			Stimulus.Radius = 4000.f;
			Stimulus.Severity = 0.4f;
			Stimulus.Source = this;
			AI->ReportStimulus(Stimulus);
		}
	}
}

void ABCVehicle::SetPaint(FColor Body, FColor Fender)
{
	if (!HasAuthority())
	{
		return;
	}
	Look.Paint = FColor(Body.R, Body.G, Body.B, 255);
	Look.Fender = Fender.A > 0 ? Fender : Look.Paint;
	WakeNet();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Look, this);
	OnRep_Look();
	Announce(TEXT("BC.Event.Vehicle.Painted"), nullptr, this);
}

void ABCVehicle::SetPlate(const FString& Plate)
{
	if (!HasAuthority())
	{
		return;
	}
	Look.Plate = Plate.Left(12).ToUpper();
	Condition.Missing &= ~BCVehicles::Bit(EBCPart::Plate);
	PushCondition();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Look, this);
	OnRep_Look();
	Announce(TEXT("BC.Event.Vehicle.Plate"), nullptr, this, FName(*Look.Plate));
}

float ABCVehicle::AddFuel(float Fraction)
{
	if (!HasAuthority() || IsWrecked())
	{
		return 0.f;
	}
	const float Added = FMath::Clamp(Fraction, 0.f, 1.f - Fuel);
	Fuel += Added;
	bFuelTold = false;
	PushCondition();
	return Added;
}

void ABCVehicle::AddWater()
{
	if (HasAuthority())
	{
		Heat = FMath::Min(Heat, 0.3f);
		bOverheatTold = false;
		PushCondition();
	}
}

void ABCVehicle::Repair(float Amount, bool bFull)
{
	if (!HasAuthority() || IsWrecked())
	{
		return;
	}
	Health = FMath::Min(100.f, Health + 100.f * FMath::Max(0.f, Amount));
	EngineHealth = FMath::Min(1.f, EngineHealth + FMath::Max(0.f, Amount));
	FireSeconds = 0.f;
	SmokeFor = 0.f;
	SetFlag(BCVehicleFlag::Burning | BCVehicleFlag::FuelLeak | BCVehicleFlag::WaterLeak, false);
	if (bFull)
	{
		Condition.Flat = 0;
		Condition.LampsOut = 0;
		Condition.Glass = 0;
		Condition.Missing = 0;
		Condition.Burn = 0;
		Condition.Open = 0;
		Holes.Reset();
		Dents.Reset();
		NextHole = NextDent = 0;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Holes, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Dents, this);
		OnRep_Holes();
		OnRep_Dents();
	}
	PushCondition();
	Announce(TEXT("BC.Event.Vehicle.Repaired"), nullptr, this, NAME_None, Amount);
}

void ABCVehicle::FixTyre(int32 Wheel)
{
	if (HasAuthority() && Wheel >= 0 && Wheel < GetSpec().NumWheels() && !IsWrecked())
	{
		Condition.Flat &= static_cast<uint8>(~(1 << Wheel));
		PushCondition();
	}
}

void ABCVehicle::Wash()
{
	if (HasAuthority())
	{
		Dirt = 0.f;
		PushCondition();
	}
}

void ABCVehicle::Boost(float Power, float Grip, float Seconds)
{
	if (!HasAuthority())
	{
		return;
	}
	BoostFactors = FVector2D(FMath::Clamp(Power, 0.5f, 2.f), FMath::Clamp(Grip, 0.5f, 2.f));
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, BoostFactors, this);
	BoostEnds = GetWorld()->GetTimeSeconds() + Seconds;
	SetFlag(BCVehicleFlag::Boosted, Seconds > 0.f);
}

void ABCVehicle::SetProtected(bool bInProtected)
{
	bProtected = bInProtected;
}

// ---------------------------------------------------------------------------------------------------------------- damage

int32 ABCVehicle::NearestWheel(const FVector& Local, float MaxDistance) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	int32 Best = INDEX_NONE;
	double BestDistance = FMath::Square(static_cast<double>(MaxDistance));
	for (int32 i = 0; i < Spec.NumWheels(); ++i)
	{
		const double Distance = FVector::DistSquared(Local, Spec.Wheels[i]);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = i;
		}
	}
	return Best;
}

void ABCVehicle::PopTyre(int32 Wheel, AActor* By)
{
	const FBCVehicleSpec& Spec = GetSpec();
	if (!HasAuthority() || bProtected || Spec.bTractor || Spec.bHorse || Wheel < 0 || Wheel >= Spec.NumWheels() || ((Condition.Flat >> Wheel) & 1))
	{
		return;
	}
	Condition.Flat |= static_cast<uint8>(1 << Wheel);
	Movement->SetFlat(Wheel, true);
	PushCondition();
	Announce(TEXT("BC.Event.Vehicle.Tyre"), By, this, NAME_None, static_cast<float>(Wheel));
}

void ABCVehicle::BurstTyreNear(const FVector& Point)
{
	PopTyre(NearestWheel(GetActorTransform().InverseTransformPosition(Point), 400.f), nullptr);
}

void ABCVehicle::AddHole(const FVector& World, const FVector& WorldNormal, EBCPart Part, float Size, EBCHoleKind Kind, const FVector& Along)
{
	const FTransform Space = Visuals->GetPartTransform(Part);
	const FVector Local = Space.InverseTransformPosition(World);
	const FVector Normal = Space.InverseTransformVectorNoScale(WorldNormal).GetSafeNormal() * 100.0;
	FBCBulletHole Hole;
	Hole.X = ToShort(Local.X * BCVehicles::HoleScale);
	Hole.Y = ToShort(Local.Y * BCVehicles::HoleScale);
	Hole.Z = ToShort(Local.Z * BCVehicles::HoleScale);
	Hole.NX = static_cast<int8>(Normal.X);
	Hole.NY = static_cast<int8>(Normal.Y);
	Hole.NZ = static_cast<int8>(Normal.Z);
	Hole.Set(Part, BCVehicles::IsGlass(Part) ? EBCHoleKind::Glass : GetSpec().bHorse && Kind != EBCHoleKind::Tyre ? EBCHoleKind::Wood : Kind);
	Hole.Turn = static_cast<uint8>((Hole.X * 7 + Hole.Y * 13 + Hole.Z * 29) & 255);
	if (!Along.IsNearlyZero())
	{
		// The long side of a graze is the Y axis of its mesh.
		const FQuat Flat = FRotationMatrix::MakeFromZ(Normal).ToQuat();
		const FVector Way = Flat.UnrotateVector(Space.InverseTransformVectorNoScale(Along));
		Hole.Turn = static_cast<uint8>(FMath::RoundToInt32(FMath::Atan2(-Way.X, Way.Y) / UE_TWO_PI * 256.0) & 255);
	}
	Hole.Size = static_cast<uint8>(FMath::Clamp(Size * 10.f, 8.f, 250.f));
	if (Holes.Num() < BCVehicles::MaxHoles)
	{
		Holes.Add(Hole);
	}
	else
	{
		// Overwriting one entry sends one entry.
		Holes[NextHole] = Hole;
		NextHole = (NextHole + 1) % BCVehicles::MaxHoles;
	}
	WakeNet();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Holes, this);
	OnRep_Holes();
}

void ABCVehicle::AddDent(const FVector& Local, float Depth, float Radius)
{
	FBCDent Dent;
	Dent.X = ToShort(Local.X);
	Dent.Y = ToShort(Local.Y);
	Dent.Z = ToShort(Local.Z);
	Dent.Depth = static_cast<uint8>(FMath::Clamp(Depth, 1.f, 38.f));
	Dent.Radius = static_cast<uint8>(FMath::Clamp(Radius, 8.f, 130.f));

	FBCDent* Target = nullptr;
	for (FBCDent& Old : Dents)
	{
		if (FVector::DistSquared(FVector(Old.X, Old.Y, Old.Z), Local) < FMath::Square(static_cast<double>(Old.Radius) * 0.6))
		{
			// The same corner again: deeper and wider.
			Old.Depth = static_cast<uint8>(FMath::Min(38, Old.Depth + Dent.Depth / 2));
			Old.Radius = static_cast<uint8>(FMath::Min(130, FMath::Max<int32>(Old.Radius, Dent.Radius) + 3));
			Target = &Old;
			break;
		}
	}
	if (!Target)
	{
		if (Dents.Num() < BCVehicles::MaxDents)
		{
			Dents.Add(Dent);
		}
		else
		{
			int32 Shallow = 0;
			for (int32 i = 1; i < Dents.Num(); ++i)
			{
				Shallow = Dents[i].Depth < Dents[Shallow].Depth ? i : Shallow;
			}
			if (Dents[Shallow].Depth > Dent.Depth)
			{
				return;
			}
			Dents[Shallow] = Dent;
		}
	}
	if (HasActorBegunPlay())
	{
		WakeNet();
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Dents, this);
	OnRep_Dents();
}

void ABCVehicle::BreakGlass(int32 Pane, bool bGone, bool bShot)
{
	if (Pane < 0 || Pane > 3)
	{
		return;
	}
	const int32 Now = Condition.GlassState(Pane);
	const int32 New = bGone ? 2 : FMath::Min(2, Now + 1);
	if (New <= Now)
	{
		return;
	}
	Condition.Glass = static_cast<uint8>((Condition.Glass & ~(3 << (Pane * 2))) | (New << (Pane * 2)));
	PushCondition();
	if (New == 1 && !bShot)
	{
		// Cracked by the jolt: a star somewhere near the middle of the pane.
		const FBCVehicleSpec& Spec = GetSpec();
		const FVector Extent = Spec.Cabin.GetExtent();
		const FVector Outward = Pane == 0 ? FVector(1, 0, 0) : Pane == 1 ? FVector(-1, 0, 0) : Pane == 2 ? FVector(0, -1, 0) : FVector(0, 1, 0);
		const FBox Glass = Visuals->GetPartBox(PaneToPart(Pane));
		const FVector Local = Glass.IsValid ? Glass.GetCenter() + FVector(0, 0, FMath::FRandRange(-6.f, 6.f)) : Spec.Cabin.GetCenter() + Outward * Extent;
		AddHole(GetActorTransform().TransformPosition(Local), GetActorTransform().TransformVectorNoScale(Outward), PaneToPart(Pane), 3.4f);
	}
}

void ABCVehicle::BreakLampsNear(const FVector& Local, float Radius)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FVector Lamp = Spec.LampOffset;
	const FVector Tail(Spec.Chassis.Min.X + 6.0, 58.0, 80.0);
	const FVector Points[4] = { FVector(Lamp.X, -Lamp.Y, Lamp.Z), Lamp, FVector(Tail.X, -Tail.Y, Tail.Z), Tail };
	uint8 Out = Condition.LampsOut;
	for (int32 i = 0; i < 4; ++i)
	{
		if (FVector::DistSquared(Points[i], Local) < FMath::Square(static_cast<double>(Radius)))
		{
			Out |= static_cast<uint8>(1 << i);
		}
	}
	if (Out != Condition.LampsOut)
	{
		Condition.LampsOut = Out;
		PushCondition();
	}
}

void ABCVehicle::DropPart(EBCPart Part)
{
	const uint32 Bit = BCVehicles::Bit(Part);
	if (Part == EBCPart::Body || (Condition.Missing & Bit) != 0 || !Visuals->HasPart(Part))
	{
		return;
	}
	Condition.Missing |= Bit;
	Condition.Open &= ~Bit;
	PushCondition();
}

void ABCVehicle::Hurt(float Points, AActor* By, bool bCanKill)
{
	if (bProtected || IsWrecked() || Points <= 0.f)
	{
		return;
	}
	NoteAttacker(By);
	Points *= UBCVehicleSettings::Get().DamageScale;
	if (Points >= Health && !bCanKill)
	{
		// First smoke, then fire: time to drive somewhere and to run.
		Health = 0.5f;
		StartSmoke(By);
		PushCondition();
		return;
	}
	Health = FMath::Max(0.f, Health - Points);
	PushCondition();
	if (Health <= 0.f)
	{
		Explode(By);
	}
}

void ABCVehicle::NoteAttacker(AActor* By)
{
	constexpr double Remembered = 60.0;
	if (FireSeconds > 0.f)
	{
		// Whoever set it alight stays to blame for what comes of it.
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (By)
	{
		LastAttacker = By;
		AttackedAt = Now;
	}
	else if (Now - AttackedAt > Remembered)
	{
		LastAttacker = nullptr;
	}
}

void ABCVehicle::StartSmoke(AActor* By)
{
	if (bProtected || SmokeFor > 0.f || Condition.Has(BCVehicleFlag::Burning) || IsWrecked() || GetSpec().bHorse)
	{
		return;
	}
	NoteAttacker(By);
	SmokeFor = 0.01f;
	// The smoke is drawn from the state of the engine: grey first, black at the end.
	EngineHealth = FMath::Min(EngineHealth, 0.2f);
}

void ABCVehicle::SetFire(AActor* By)
{
	if (bProtected || Condition.Has(BCVehicleFlag::Burning) || IsWrecked())
	{
		return;
	}
	NoteAttacker(By);
	SmokeFor = 0.f;
	FireSeconds = 0.01f;
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const float Share = GetSpec().bFuelCargo ? 1.f : Settings.BlowUpShare * (Condition.Has(BCVehicleFlag::FuelLeak) ? 2.f : 1.f);
	BlowsAt = FMath::FRand() < Share ? Settings.BlowUpAfter + FMath::FRandRange(0.f, 8.f) : 0.f;
	SetFlag(BCVehicleFlag::Burning, true);
	Announce(TEXT("BC.Event.Vehicle.Fire"), LastAttacker.Get(), this);
}

float ABCVehicle::ReceiveCombatDamage(const FBCDamageInfo& Info)
{
	if (!HasAuthority() || bProtected || IsWrecked() || !bModelReady)
	{
		return 0.f;
	}
	const FBCVehicleSpec& Spec = GetSpec();
	const float Before = Health;
	const FVector Local = GetActorTransform().InverseTransformPosition(Info.Location);
	switch (Info.Kind)
	{
	case EBCDamageKind::Bullet:
	case EBCDamageKind::Pellet:
		return TakeBullet(Info);

	case EBCDamageKind::Explosion:
	{
		const float Points = Info.Amount * 0.85f / FMath::Sqrt(Spec.Armor);
		if (Info.Amount > 15.f)
		{
			const FVector Side = Spec.Chassis.GetClosestPointTo(Local);
			AddDent(Side, FMath::Clamp(Info.Amount * 0.3f, 5.f, 22.f), 90.f);
			for (int32 Pane = 0; Pane < 4; ++Pane)
			{
				BreakGlass(Pane, Info.Amount > 40.f || FMath::FRand() < 0.5f);
			}
			if (Info.Amount > 55.f)
			{
				DropPart(Local.X > 0 ? EBCPart::Hood : EBCPart::Trunk);
				DropPart(Local.Y < 0 ? EBCPart::DoorFL : EBCPart::DoorFR);
			}
			BreakLampsNear(Side, 90.f);
			const FVector Kick = ((GetActorLocation() - Info.Location).GetSafeNormal() + FVector(0, 0, 0.7)) * Info.Amount * 6.0 * FMath::Min(1.0, 1200.0 / Spec.Mass);
			WakeNet();
			if (Mode == EBCVehicleMode::Follow)
			{
				Impose(FVector(NetState.Velocity) + Kick);
			}
			else
			{
				SetMode(EBCVehicleMode::Simulate);
				Hull->AddImpulse(Kick, NAME_None, true);
			}
		}
		Hurt(Points, Info.Instigator, true);
		break;
	}

	case EBCDamageKind::Fire:
		if (FMath::FRand() < 0.25f)
		{
			SetFire(Info.Instigator);
		}
		Hurt(Info.Amount * 0.5f, Info.Instigator, false);
		break;

	case EBCDamageKind::Gas:
	case EBCDamageKind::Fall:
		return 0.f;

	default:
	{
		// Fists, crowbars, boots: a pane when one is in reach, else a small dent.
		const EBCPart Part = Visuals->FindPart(Info.Component);
		const FVector OnBody = Spec.Chassis.GetClosestPointTo(Local);
		if (BCVehicles::IsGlass(Part))
		{
			BreakGlass(static_cast<int32>(Part) - static_cast<int32>(EBCPart::GlassFront), true);
		}
		else if (Local.Z > Spec.Chassis.Max.Z - 6.0)
		{
			BreakGlass(FMath::Abs(Local.Y) > 45.0 ? (Local.Y < 0 ? 2 : 3) : (Local.X > 0 ? 0 : 1), true);
		}
		else
		{
			AddDent(OnBody, 1.5f, 14.f);
			BreakLampsNear(OnBody, 24.f);
		}
		Hurt(Info.Amount * 0.1f, Info.Instigator, false);
		break;
	}
	}
	return FMath::Max(0.f, Before - Health);
}

float ABCVehicle::TakeBullet(const FBCDamageInfo& Info)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FTransform Pose = GetActorTransform();
	const float Before = Health;
	const bool bHeavy = Info.Amount > 38.f;
	FVector World = Info.Location;
	FVector Local = Pose.InverseTransformPosition(World);
	const FVector Direction = Info.Direction.IsNearlyZero() ? -Info.Normal : Info.Direction.GetSafeNormal();
	const FVector LocalDirection = Pose.InverseTransformVectorNoScale(Direction);

	// The shot was aimed at where the car was on the shooter's screen. Bring a hit that lies outside the body back onto it.
	const FBox Whole = (Spec.Chassis + Spec.Cabin).ExpandBy(25.0);
	if (!Whole.IsInside(Local))
	{
		Local = Whole.GetClosestPointTo(Local);
		World = Pose.TransformPosition(Local);
	}

	EBCPart Part = Visuals->FindPart(Info.Component);
	int32 Wheel = BCVehicles::IsWheel(Part) ? static_cast<int32>(Part) - static_cast<int32>(EBCPart::WheelFL) : INDEX_NONE;
	if (Spec.bBike && Wheel >= 2)
	{
		Wheel = 1;
	}
	if (Wheel == INDEX_NONE && Part == EBCPart::Other)
	{
		Wheel = NearestWheel(Local, Spec.RadiusR * 1.05f);
	}
	if (Wheel != INDEX_NONE)
	{
		const EBCPart Tyre = static_cast<EBCPart>(static_cast<int32>(EBCPart::WheelFL) + (Spec.bBike && Wheel == 1 ? 2 : Wheel));
		if (Visuals->HasPart(Tyre) && !Spec.bHorse)
		{
			AddHole(World, Info.Normal, Tyre, 1.9f, EBCHoleKind::Tyre);
		}
		if (FMath::FRand() < (Info.Kind == EBCDamageKind::Pellet ? 0.35f : 0.8f))
		{
			PopTyre(Wheel, Info.Instigator);
		}
		Hurt(Info.Amount * 0.03f, Info.Instigator, false);
		return Before - Health;
	}

	const bool bGlass = BCVehicles::IsGlass(Part) || (!Spec.bHorse && Part == EBCPart::Other && Spec.Cabin.IsInside(Local) && Local.Z > Spec.Cabin.Min.Z + 6.0);
	if (bGlass)
	{
		const int32 Pane = BCVehicles::IsGlass(Part) ? static_cast<int32>(Part) - static_cast<int32>(EBCPart::GlassFront)
			: FMath::Abs(LocalDirection.Y) > FMath::Abs(LocalDirection.X) ? (Local.Y < 0 ? 2 : 3) : (LocalDirection.X < 0 ? 0 : 1);
		BreakGlass(Pane, bHeavy && FMath::FRand() < 0.6f, true);
		if (Condition.GlassState(Pane) < 2)
		{
			AddHole(World, Info.Normal, PaneToPart(Pane), 2.2f);
		}
	}
	else
	{
		const bool bPellet = Info.Kind == EBCDamageKind::Pellet;
		// Flatter than twenty degrees it only ploughs a furrow.
		const bool bGraze = !bPellet && FMath::Abs(FVector::DotProduct(Direction, Info.Normal.GetSafeNormal())) < 0.34;
		AddHole(World, Info.Normal, Visuals->HasPart(Part) ? Part : EBCPart::Body, bPellet ? 0.9f : bHeavy ? 2.6f : 1.9f, bPellet ? EBCHoleKind::Pellet : bGraze ? EBCHoleKind::Graze : EBCHoleKind::Entry, bGraze ? Direction : FVector::ZeroVector);
		BreakLampsNear(Local, 15.f);
		const bool bEngineBay = Local.X > Spec.Engine3D.X - 45.0 && !Spec.bBike;
		if (Spec.bHorse)
		{
			// Boards: a hole and nothing behind it that leaks.
		}
		else if (bEngineBay)
		{
			// About thirty rounds of a revolver into the engine and it begins to smoke. At 0.0045 it took six, and the car burnt under whoever was shot at.
			EngineHealth = FMath::Max(0.f, EngineHealth - Info.Amount * 0.0008f / Spec.Armor);
			if (FMath::FRand() < 0.16f / Spec.Armor)
			{
				SetFlag(BCVehicleFlag::WaterLeak, true);
			}
		}
		else if (Local.X < Spec.Chassis.Min.X + 80.0 && Local.Z < Spec.Chassis.Min.Z + 55.0 && FMath::FRand() < 0.1f / Spec.Armor)
		{
			SetFlag(BCVehicleFlag::FuelLeak, true);
		}
		if (Spec.bFuelCargo && Local.X < -30.0 && FMath::FRand() < 0.07f)
		{
			SetFire(Info.Instigator);
		}
	}

	bool bStopped = false;
	// Rifle rounds go through sheet steel and find whoever sits behind it. Armour plate stops them.
	if (Spec.Armor <= 1.f)
	{
		IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld());
		for (int32 i = 0; i < Seats.Num() && Combat; ++i)
		{
			APawn* Pawn = GetOccupant(i);
			if (!Pawn || Pawn == Info.Instigator || Seats[i].Phase == EBCSeatPhase::Entering)
			{
				continue;
			}
			const FVector Chest = Spec.Seats[i].Hip + FVector(0, 0, 34);
			const FVector To = Chest - Local;
			const double Along = FVector::DotProduct(To, LocalDirection);
			if (Along < 0.0)
			{
				continue;
			}
			const FVector Miss = To - LocalDirection * Along;
			if (Miss.Size2D() < 23.0 && FMath::Abs(Miss.Z) < 42.0)
			{
				FBCDamageInfo Through = Info;
				Through.Amount = Info.Amount * (bGlass ? 0.92f : 0.58f);
				Through.Part = Miss.Z < -26.0 ? EBCBodyPart::Head : EBCBodyPart::Torso;
				Through.Location = Pose.TransformPosition(Local + LocalDirection * Along);
				Through.Normal = -Direction;
				Through.Component = nullptr;
				Combat->DealDamage(Pawn, Through);
				bStopped = true;
				break;
			}
		}
	}
	// What nobody has stopped leaves on the far side, a Thompson (21) included. Nothing that has flown so far that it is spent.
	if (!bStopped && Spec.Armor <= 1.f && Info.Kind == EBCDamageKind::Bullet && Info.Amount > 18.f && !Spec.bBike && FMath::FRand() < 0.75f)
	{
		FHitResult Exit;
		EBCPart Far = EBCPart::Body;
		if (Visuals->TraceBack(World + Direction * 700.0, World + Direction * 25.0, Exit, Far) && !BCVehicles::IsGlass(Far) && !BCVehicles::IsWheel(Far))
		{
			AddHole(Exit.ImpactPoint, Exit.ImpactNormal, Far == EBCPart::Other ? EBCPart::Body : Far, bHeavy ? 2.6f : 1.9f, EBCHoleKind::Exit);
		}
	}
	// Holes in sheet steel stop no car: some forty rounds of a revolver. It was seventeen.
	Hurt(Info.Amount * 0.06f / Spec.Armor, Info.Instigator, false);
	return Before - Health;
}

void ABCVehicle::Explode(AActor* By)
{
	BecomeWreck(By, true);
}

void ABCVehicle::BecomeWreck(AActor* By, bool bBlast)
{
	if (!HasAuthority() || IsWrecked() || bProtected || !bModelReady)
	{
		return;
	}
	const FBCVehicleSpec& Spec = GetSpec();
	NoteAttacker(By);
	AActor* Blame = By ? By : LastAttacker.Get();
	Health = 0.f;
	EngineHealth = 0.f;
	Fuel = 0.f;
	FireSeconds = 0.f;
	SmokeFor = 0.f;
	Condition.Flags = static_cast<uint16>((Condition.Flags & BCVehicleFlag::Stolen) | BCVehicleFlag::Wrecked);
	Condition.Burn = 255;
	Condition.Glass = 0xAA;
	Condition.LampsOut = 15;
	Condition.Flat = static_cast<uint8>((1 << Spec.NumWheels()) - 1);
	for (int32 i = 0; i < Spec.NumWheels(); ++i)
	{
		Movement->SetFlat(i, true);
	}
	EjectAll();
	for (const EBCPart Part : { EBCPart::Hood, EBCPart::Trunk, FMath::RandBool() ? EBCPart::DoorFL : EBCPart::DoorFR, EBCPart::DoorRL, EBCPart::BumperF, EBCPart::Spare })
	{
		if (bBlast && FMath::FRand() < 0.8f)
		{
			DropPart(Part);
		}
	}
	for (int32 i = 0; i < (bBlast ? 5 : 0); ++i)
	{
		const FVector Extent = Spec.Chassis.GetExtent();
		const FVector Direction = FMath::VRand();
		AddDent(Spec.Chassis.GetCenter() + FVector(Direction.X * Extent.X, FMath::Sign(Direction.Y) * Extent.Y, Direction.Z * Extent.Z * 0.6), FMath::FRandRange(9.f, 20.f), FMath::FRandRange(60.f, 110.f));
	}
	PushCondition();
	if (!bBlast)
	{
		// Burnt out where it stands. The flames on it are drawn for another 40 seconds, and it is still hot to stand on.
		Announce(TEXT("BC.Event.Vehicle.Destroyed"), Blame, this, Look.Model);
		if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
		{
			Combat->StartFire(GetActorLocation() + FVector(0, 0, 70), 150.f, 24.f, Blame);
		}
		return;
	}

	if (Mode == EBCVehicleMode::Follow || Mode == EBCVehicleMode::Frozen)
	{
		SetMode(EBCVehicleMode::Simulate);
	}
	Hull->AddImpulse(FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), FMath::Clamp(480000.f / Spec.Mass, 140.f, 460.f)), NAME_None, true);
	Hull->AddAngularImpulseInRadians(FMath::VRand() * 1.6, NAME_None, true);

	const FVector At = GetActorLocation() + FVector(0, 0, 70);
	const float Big = Spec.bFuelCargo ? 1.9f : 1.f;
	Announce(TEXT("BC.Event.Vehicle.Destroyed"), Blame, this, Look.Model);
	if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
	{
		Combat->Explode(At, 700.f * Big, 130.f * Big, Blame, TEXT("explosion"));
		Combat->StartFire(At, 260.f * Big, 24.f, Blame);
	}
	else
	{
		TArray<AActor*> Ignore;
		Ignore.Add(this);
		UGameplayStatics::ApplyRadialDamageWithFalloff(this, 130.f * Big, 10.f, At, 150.f * Big, 700.f * Big, 1.f, nullptr, Ignore, this, nullptr);
	}
}

// ---------------------------------------------------------------------------------------------------------------- crashes

void ABCVehicle::StruckByTrain(const FVector& DeltaVelocity, AActor* Train)
{
	if (!HasAuthority() || !bModelReady)
	{
		return;
	}
	NoteAttacker(Train);
	if (Mode == EBCVehicleMode::Follow)
	{
		Impose(FVector(NetState.Velocity) + DeltaVelocity + FVector(0, 0, 160));
	}
	else
	{
		SetMode(EBCVehicleMode::Simulate);
		Hull->SetPhysicsLinearVelocity(DeltaVelocity + FVector(0, 0, 160), true);
		Hull->AddAngularImpulseInRadians(FVector(0, 0, FMath::FRandRange(-2.f, 2.f)), NAME_None, true);
		WakeNet();
	}
	Crash(DeltaVelocity * 1.4);
	bCrashValid = false;
}

void ABCVehicle::WatchForCrash(float DeltaSeconds)
{
	// The driver's machine is never asked whether it crashed. A jump in the speed it reports is proof enough.
	CrashTimer += DeltaSeconds;
	if (CrashTimer < 0.1f)
	{
		return;
	}
	const FVector Velocity = Mode == EBCVehicleMode::Follow ? FVector(NetState.Velocity) : GetVelocity();
	if (bCrashValid && Mode != EBCVehicleMode::Frozen)
	{
		const FVector Change = Velocity - CrashVelocity;
		// Brakes, tyres and gravity can do this much by themselves.
		// After lost packets one move carries the braking of several, so count the driver's own time between them.
		const float Reported = Mode == EBCVehicleMode::Follow ? FMath::Clamp((NetState.Time - CrashStamp) * 0.001f, 0.f, 1.5f) : 0.f;
		const float Natural = 1500.f * FMath::Max(CrashTimer, Reported) + 160.f;
		const bool bLanding = Change.Z > 0.8 * Change.Size();
		const float Excess = static_cast<float>(Change.Size()) - Natural - (bLanding ? 420.f : 0.f);
		if (Excess > 0.f)
		{
			Crash(Change.GetSafeNormal() * (Excess + 150.f));
		}
	}
	CrashVelocity = Velocity;
	CrashStamp = NetState.Time;
	bCrashValid = true;
	CrashTimer = 0.f;
}

void ABCVehicle::Crash(const FVector& DeltaVelocity)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const float Meters = static_cast<float>(DeltaVelocity.Size()) / 100.f;
	const float Hard = FMath::Max(0.f, Meters - 1.5f);
	if (Hard <= 0.f || IsWrecked())
	{
		return;
	}

	// The obstacle lies against the change of speed. Support point of the chassis box in that direction, at bumper height.
	const FVector Towards = GetActorTransform().InverseTransformVectorNoScale(-DeltaVelocity).GetSafeNormal();
	const FVector Extent = Spec.Chassis.GetExtent();
	FVector Local = Spec.Chassis.GetCenter();
	const bool bEnd = FMath::Abs(Towards.X) * Extent.Y > FMath::Abs(Towards.Y) * Extent.X * 0.6;
	if (bEnd)
	{
		Local.X += FMath::Sign(Towards.X) * Extent.X;
		Local.Y += FMath::Clamp(Towards.Y * 2.2, -0.85, 0.85) * Extent.Y;
	}
	else
	{
		Local.Y += FMath::Sign(Towards.Y) * Extent.Y;
		Local.X += FMath::Clamp(Towards.X * 1.6, -0.8, 0.8) * Extent.X;
	}
	Local.Z = FMath::Clamp(62.0 + Towards.Z * 70.0, Spec.Chassis.Min.Z, Spec.Cabin.Max.Z);

	// Another car's driver is to blame for hitting us as much as we are for hitting him; remember who was there.
	AActor* Other = nullptr;
	const FVector World = GetActorTransform().TransformPosition(Local);
	if (const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		if (const ABCVehicle* Car = Service->FindOther(this, World, 420.f))
		{
			Other = Car->GetOccupant(0);
		}
	}

	// Cars forgive: a wall at 30 km/h takes a tenth of the car, not a sixth.
	const float Points = FMath::Pow(Hard, 1.3f) * 0.7f / FMath::Sqrt(Spec.Armor);
	if (Hard > 1.2f && !bProtected)
	{
		AddDent(Local, FMath::Clamp(Hard * 1.7f, 2.f, 26.f), FMath::Clamp(32.f + Hard * 4.f, 30.f, 105.f));
		BreakLampsNear(Local, 34.f + Hard * 5.f);
	}
	if (!bProtected)
	{
		const bool bFront = bEnd && Towards.X > 0;
		if (bFront)
		{
			EngineHealth = FMath::Max(0.f, EngineHealth - Points * 0.007f);
			if (Hard > 9.5f && FMath::FRand() < 0.45f)
			{
				SetFlag(BCVehicleFlag::WaterLeak, true);
			}
			if (Hard > 8.f)
			{
				Condition.Open |= BCVehicles::Bit(EBCPart::Hood);
				BreakGlass(0, Hard > 11.f);
			}
			if (Hard > 9.f)
			{
				DropPart(EBCPart::BumperF);
			}
			if (Hard > 14.f)
			{
				DropPart(EBCPart::Hood);
			}
		}
		else if (bEnd)
		{
			BreakGlass(1, Hard > 11.f && FMath::FRand() < 0.7f);
			if (Hard > 8.f)
			{
				DropPart(EBCPart::BumperR);
				DropPart(EBCPart::Spare);
				Condition.Open |= BCVehicles::Bit(EBCPart::Trunk);
			}
			if (Hard > 12.f && FMath::FRand() < 0.3f)
			{
				SetFlag(BCVehicleFlag::FuelLeak, true);
			}
		}
		else
		{
			const bool bLeft = Towards.Y < 0;
			if (Hard > 4.f)
			{
				BreakGlass(bLeft ? 2 : 3, Hard > 8.f);
			}
			if (Hard > 10.f)
			{
				DropPart(bLeft ? EBCPart::DoorFL : EBCPart::DoorFR);
			}
		}
		if (Hard > 11.f && FMath::FRand() < 0.25f)
		{
			PopTyre(NearestWheel(Local, 260.f), Other);
		}
	}
	Hurt(Points, Other, false);
	if (Hard > 14.f && Condition.Has(BCVehicleFlag::FuelLeak))
	{
		StartSmoke(Other);
	}
	Announce(TEXT("BC.Event.Vehicle.Crash"), DriverActor(), this, NAME_None, Meters);

	// People inside; seat belts are thirty years away.
	const float Threshold = Spec.bBike ? 6.f : 9.f;
	if (Meters > Threshold)
	{
		IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld());
		for (int32 i = 0; i < Seats.Num(); ++i)
		{
			APawn* Pawn = GetOccupant(i);
			if (!Pawn)
			{
				continue;
			}
			const EBCSeatRole Role = GetSeatRole(i);
			const bool bOutside = Role == EBCSeatRole::RunningBoard || Role == EBCSeatRole::Cargo;
			if (Combat && !bProtected)
			{
				FBCDamageInfo Hit;
				Hit.Amount = (Meters - Threshold) * (bOutside || Spec.bBike ? 4.2f : 2.7f);
				Hit.Kind = EBCDamageKind::Vehicle;
				Hit.Weapon = TEXT("crash");
				Hit.Location = Pawn->GetActorLocation();
				Hit.Direction = (-DeltaVelocity).GetSafeNormal();
				Hit.Instigator = Other;
				Combat->DealDamage(Pawn, Hit);
			}
			if ((bOutside && Meters > 7.f) || Spec.bBike)
			{
				TryExit(Pawn, true);
			}
		}
	}
}

bool ABCVehicle::MakeWay(APawn& Person, const FVector& Local, float DeltaSeconds) const
{
	const FBox& Chassis = GetSpec().Chassis;
	constexpr double Body = 36.0;
	// The shorter way out: to a side, or on ahead of the bumper.
	const double Sign = Local.Y >= Chassis.GetCenter().Y ? 1.0 : -1.0;
	const double Aside = (Sign > 0.0 ? Chassis.Max.Y : -Chassis.Min.Y) + Body - Local.Y * Sign;
	const double Ahead = Chassis.Max.X + Body - Local.X;
	const double Astern = Local.X - Chassis.Min.X + Body;
	const double Deep = FMath::Min3(Aside, Ahead, Astern);
	if (Deep <= 0.0)
	{
		// Clear of it already: found by an arm, or a frame early. Going on would pull them to the car.
		return true;
	}
	const FVector ToSide(0.0, Sign * Aside, 0.0);
	FVector Way = ToSide;
	if (Ahead < Aside && Ahead <= Astern)
	{
		Way = FVector(Ahead, 0.0, 0.0);
	}
	else if (Astern < Aside)
	{
		Way = FVector(-Astern, 0.0, 0.0);
	}
	const double Most = 260.0 * DeltaSeconds + GetVelocity().Size() * DeltaSeconds * 1.5 + 1.0;
	const FVector Here = Person.GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCMakeWay), false, this);
	Params.AddIgnoredActor(&Person);
	// Houses and other cars. A neighbour is no wall: the two make room for each other.
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_Vehicle);
	// With a wall behind them they slip out at the side.
	for (const FVector& Out : { Way, ToSide })
	{
		const FVector Move = GetActorTransform().TransformVectorNoScale(Out).GetClampedToMaxSize2D(Most) * FVector(1.0, 1.0, 0.0);
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByObjectType(Wall, Here, Here + Move + Move.GetSafeNormal() * 30.0, Solid, Params))
		{
			continue;
		}
		Person.SetActorLocation(Here + Move);
		const ACharacter* Walker = Person.IsPlayerControlled() ? nullptr : Cast<ACharacter>(&Person);
		UCharacterMovementComponent* Legs = Walker ? Walker->GetCharacterMovement() : nullptr;
		if (Legs && Legs->IsMovingOnGround())
		{
			// The feet go along. Whoever stands still does not look for the floor again, and would hang in the air on a slope.
			Legs->Velocity = Move.GetSafeNormal() * FMath::Min(Move.Size() / FMath::Max(DeltaSeconds, 0.005f), 200.0);
		}
		return true;
	}
	// A hand's breadth is nothing. More than that, and the car has them against the wall.
	return Deep < 14.0;
}

void ABCVehicle::RollOver(APawn& Person, const FVector& Velocity)
{
	const float Meters = static_cast<float>(Velocity.Size()) / 100.f;
	IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(&Person);
	IBCAIPerson* Townsman = Cast<IBCAIPerson>(&Person);
	AActor* Driver = DriverActor();
	const EBCCondition Before = Fighter ? Fighter->GetCondition() : EBCCondition::Able;
	if (Townsman)
	{
		// The body jerks. It is not thrown a second time.
		Townsman->KnockDown((Velocity * 0.0015 + FVector(0.0, 0.0, 0.8)) * 70.0, 2.5f);
	}
	if (Before != EBCCondition::Dead && Before != EBCCondition::Down)
	{
		Announce(TEXT("BC.Event.Vehicle.HitPerson"), Driver, &Person, Look.Model, Meters);
		FBCDamageInfo Info;
		Info.Amount = (10.f + FMath::Min(Meters, 20.f)) * FMath::Clamp(GetSpec().Mass / 1200.f, 0.45f, 1.5f);
		Info.Kind = EBCDamageKind::Vehicle;
		Info.Weapon = TEXT("vehicle");
		Info.Location = Person.GetActorLocation();
		Info.Direction = Velocity.GetSafeNormal();
		Info.Instigator = Driver;
		Info.bNonLethal = Townsman && Townsman->IsEssential();
		if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
		{
			Combat->DealDamage(&Person, Info);
		}
	}
	UE_LOG(LogBCVehicles, Log, TEXT("Rolled over somebody who lay there: %s by %s (%s), %.1f m/s, health now %.0f"), *Person.GetName(), *GetName(), *Look.Model.ToString(), Meters, Fighter ? Fighter->GetHealth() : -1.f);
}

void ABCVehicle::TickPeople(float DeltaSeconds)
{
	const FVector Velocity = Mode == EBCVehicleMode::Follow ? FVector(NetState.Velocity) : GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size());
	const FVector Here = GetActorLocation();
	const FVector Came = Here - PeopleFrom;
	PeopleFrom = Here;
	if (Speed < 20.f || Mode == EBCVehicleMode::Frozen)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = RecentlyHit.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Now - It.Value() > 1.2)
		{
			It.RemoveCurrent();
		}
	}
	if (Speed > 60.f && Now > NextPromote)
	{
		// Passers-by are only pictures until somebody comes close: whoever stands in the way becomes a person before the bumper is there.
		NextPromote = Now + 0.12;
		if (IBCAIService* People = IBCAIService::Get(this))
		{
			// Only the lane itself, whoever comes first: people on the pavement would use up the room for full persons, and then those before the bumper stay pictures.
			const FVector Eye = Here + FVector(0.0, 0.0, 60.0);
			const FVector Ahead = Velocity.GetSafeNormal2D() * (GetSpec().Chassis.GetExtent().X + 300.0 + Speed * 0.7);
			for (int32 Count = 0; Count < (HasPlayer() ? 3 : 1); ++Count)
			{
				if (!People->PromoteCrowdOnRay(Eye, Eye + Ahead, static_cast<float>(GetSpec().Chassis.GetExtent().Y) + 40.f))
				{
					break;
				}
			}
		}
	}

	const FBCVehicleSpec& Spec = GetSpec();
	// All of the way since the last time and that of the next frame: at 90 km/h and ten frames a second these are five metres.
	const double Behind = Came.SizeSquared() < FMath::Square(1500.0) ? Came.Size() : 0.0;
	const double Next = Speed * FMath::Min(DeltaSeconds, 0.2f);
	const FVector Way = Velocity / Speed;
	const FVector Extent = Spec.Chassis.GetExtent() + FVector(8.0 + (Behind + Next) * 0.5, 4.0, 25.0);
	const FVector Centre = GetActorTransform().TransformPosition(Spec.Chassis.GetCenter()) + Way * ((Next - Behind) * 0.5);
	TArray<FOverlapResult> Found;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCVehiclePeople), false, this);
	GetWorld()->OverlapMultiByObjectType(Found, Centre, GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(Extent), Params);
	TSet<APawn*> Done;
	for (const FOverlapResult& Result : Found)
	{
		APawn* Person = Cast<APawn>(Result.GetActor());
		if (!Person || Person == this || Done.Contains(Person) || Person->GetAttachParentActor() != nullptr || FindSeatOf(Person) != INDEX_NONE)
		{
			continue;
		}
		Done.Add(Person);
		const FVector Local = GetActorTransform().InverseTransformPosition(Person->GetActorLocation());
		if (LiesDown(*Person))
		{
			if (double* Last = RecentlyHit.Find(Person))
			{
				// Thrown just now and still at the bumper, or under the car: one and the same time for as long as it touches them.
				*Last = Now;
			}
			else if (Speed > 200.f && FMath::Abs(Local.X - Spec.Chassis.GetCenter().X) < Spec.Chassis.GetExtent().X && FMath::Abs(Local.Y - Spec.Chassis.GetCenter().Y) < Spec.Chassis.GetExtent().Y)
			{
				RecentlyHit.Add(Person, Now);
				RollOver(*Person, Velocity);
			}
			continue;
		}
		const FVector Was = Local + GetActorTransform().InverseTransformVectorNoScale(Behind > 0.0 ? Came : FVector::ZeroVector);
		const bool bBackwards = FVector::DotProduct(Velocity, GetActorForwardVector()) < 0.0;
		if (bBackwards ? Was.X > Spec.Chassis.Max.X : Was.X < Spec.Chassis.Min.X)
		{
			// The car goes away from them.
			continue;
		}
		if (Local.Z > Spec.Chassis.Max.Z + 60.0)
		{
			// Standing on it.
			continue;
		}
		if (RecentlyHit.Contains(Person))
		{
			continue;
		}
		IBCAIPerson* Townsman = Cast<IBCAIPerson>(Person);
		const FVector Relative = Velocity - Person->GetVelocity();
		const double Across = FMath::Abs(Local.Y - Spec.Chassis.GetCenter().Y);
		const double Half = Spec.Chassis.GetExtent().Y;
		// Along the flank it only brushes them. Whoever is before the bumper or already within its outline is hit, however they came there.
		const bool bFlank = Across > Half - 6.0 && (bBackwards ? Was.X > Spec.Chassis.Min.X + 30.0 : Was.X < Spec.Chassis.Max.X - 30.0);
		const float Meters = static_cast<float>(Relative.Size()) / 100.f * (Across > Half ? 0.6f : 1.f);
		// Whoever runs against a car that hardly rolls is not run over.
		if (Meters < 2.6f || Speed < 200.f || bFlank)
		{
			// A player beside the car minds their own feet; before the bumper they are pushed like everybody.
			if ((!Townsman && bFlank) || MakeWay(*Person, Local, DeltaSeconds) || Speed < 60.f)
			{
				continue;
			}
			// No way out between the car and a wall: they go down.
		}
		RecentlyHit.Add(Person, Now);
		AActor* Driver = DriverActor();

		// Loud before quiet: the law and the crowd hear of it before the victim may be gone.
		Announce(TEXT("BC.Event.Vehicle.HitPerson"), Driver, Person, Look.Model, Meters);
		// With the speed of the car, up over the hood, and out to the side on which they stood. 70 kg.
		const FVector Out = GetActorRightVector().GetSafeNormal2D() * (Local.Y >= Spec.Chassis.GetCenter().Y ? 1.0 : -1.0);
		const FVector Throw = BCFall::ThrownByCar(Relative.GetSafeNormal2D(), Out, Meters) * 70.0;
		const float Lies = FMath::Clamp(1.2f + Meters * 0.2f, 1.5f, 6.f);
		if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
		{
			Body->KnockDownAt(Throw, FMath::Min(Lies, 4.f), Person->GetActorLocation() - FVector(0.0, 0.0, 40.0), EBCFallHow::Car);
		}
		else if (Townsman)
		{
			Townsman->KnockDownAt(Throw, Lies, Person->GetActorLocation() - FVector(0.0, 0.0, 40.0), EBCFallHow::Car);
		}
		if (Mode == EBCVehicleMode::Simulate)
		{
			// What they gain the car loses.
			Hull->AddImpulse(Relative.GetSafeNormal() * (-70.0 * Meters * 100.0 * 0.8));
		}
		FBCDamageInfo Info;
		Info.Amount = FMath::Pow(FMath::Max(0.f, Meters - 2.5f), 1.45f) * 3.2f * FMath::Clamp(Spec.Mass / 1200.f, 0.45f, 1.5f);
		Info.Kind = EBCDamageKind::Vehicle;
		Info.Weapon = TEXT("vehicle");
		Info.Location = Person->GetActorLocation();
		Info.Direction = Relative.GetSafeNormal();
		Info.Normal = -Info.Direction;
		Info.Instigator = Driver;
		// The story needs them: badly hurt, but nobody loses them by a careless turn of the wheel.
		Info.bNonLethal = Townsman && Townsman->IsEssential();
		if (Info.Amount > 1.f)
		{
			if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
			{
				Combat->DealDamage(Person, Info);
			}
			else
			{
				UGameplayStatics::ApplyDamage(Person, Info.Amount, Driver ? Driver->GetInstigatorController() : nullptr, this, nullptr);
			}
		}
		if (Meters > 5.f && Across < Half + 10.0 && Local.X > 0)
		{
			AddDent(FVector(Spec.Chassis.Max.X - 20.0, FMath::Clamp(Local.Y, -Half + 12.0, Half - 12.0), Spec.Chassis.Max.Z - 8.0), FMath::Min(1.5f + Meters * 0.3f, 6.f), 34.f);
			if (Meters > 13.f)
			{
				BreakGlass(0, false);
			}
		}
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
		UE_LOG(LogBCVehicles, Log, TEXT("Hit a person: %s by %s (%s, driver %s), %.1f m/s at %.0f cm from the middle, damage %.0f, health now %.0f, %s"), *GetNameSafe(Person), *GetName(), *Look.Model.ToString(), *GetNameSafe(Driver), Meters, Across,
			Info.Amount, Fighter ? Fighter->GetHealth() : -1.f, Fighter && Fighter->GetCondition() == EBCCondition::Dead ? TEXT("dead") : TEXT("thrown down"));
	}
}

void ABCVehicle::TickFire(float DeltaSeconds)
{
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const float Before = FireSeconds;
	FireSeconds += DeltaSeconds;
	// Grows evenly from the first flame to the burnt-out wreck; the size of the flames, the soot and the sound follow it. 255 is the wreck.
	const uint8 Burn = static_cast<uint8>(FMath::Min(250.f, FireSeconds / Settings.BurnOutSeconds * 250.f));
	if (Burn > Condition.Burn + 4)
	{
		Condition.Burn = Burn;
		PushCondition();
	}
	if (FMath::FloorToInt32(Before) != FMath::FloorToInt32(FireSeconds))
	{
		const bool bBig = FireSeconds > Settings.SmallFireSeconds;
		IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld());
		for (int32 Seat = Seats.Num() - 1; Seat >= 0; --Seat)
		{
			APawn* Pawn = GetOccupant(Seat);
			if (!Pawn)
			{
				continue;
			}
			if (!Pawn->IsPlayerControlled() && FireSeconds > 2.5f && (bBig || GetVelocity().Size() < 400.0))
			{
				// Nobody waits in a burning car for a player to say so.
				TryExit(Pawn, true);
			}
			else if (bBig && Combat)
			{
				// The small flames under the hood only warn. Now it burns inside.
				FBCDamageInfo Info;
				Info.Amount = 14.f;
				Info.Kind = EBCDamageKind::Fire;
				Info.Weapon = TEXT("fire");
				Info.Location = Pawn->GetActorLocation();
				Info.Instigator = LastAttacker.Get();
				Combat->DealDamage(Pawn, Info);
			}
		}
	}
	if (BlowsAt > 0.f && FireSeconds > BlowsAt)
	{
		Explode(LastAttacker.Get());
	}
	else if (FireSeconds > Settings.BurnOutSeconds)
	{
		BecomeWreck(LastAttacker.Get(), false);
	}
}

// ---------------------------------------------------------------------------------------------------------------- every frame

void ABCVehicle::TickServer(float DeltaSeconds)
{
	WatchForCrash(DeltaSeconds);

	TickPeople(DeltaSeconds);

	if (CrankSeconds > 0.f)
	{
		CrankSeconds -= DeltaSeconds;
		if (CrankSeconds <= 0.f)
		{
			SetFlag(BCVehicleFlag::Cranking, false);
			SetFlag(BCVehicleFlag::Engine, Fuel > 0.f && !IsWrecked());
		}
	}

	if (SmokeFor > 0.f)
	{
		SmokeFor += DeltaSeconds;
		// From grey to black, evenly, while the engine still pulls.
		EngineHealth = FMath::Min(EngineHealth, FMath::Lerp(0.2f, 0.03f, FMath::Min(1.f, SmokeFor / UBCVehicleSettings::Get().SmokeSeconds)));
		if (SmokeFor > UBCVehicleSettings::Get().SmokeSeconds)
		{
			SetFire(nullptr);
		}
	}
	if (FireSeconds > 0.f)
	{
		TickFire(DeltaSeconds);
		if (IsWrecked())
		{
			return;
		}
	}

	GoodGround.Watch(DeltaSeconds);
	GroundTimer += DeltaSeconds;
	if (GroundTimer > GGroundEvery)
	{
		GroundTimer = 0.f;
		WatchGround();
	}

	const float RollOver = static_cast<float>(GetActorUpVector().Z);
	if (GetSpec().bBike && RollOver < 0.45f && HasOccupants() && Mode != EBCVehicleMode::Frozen)
	{
		EjectAll();
	}

	UpkeepTimer += DeltaSeconds;
	if (UpkeepTimer >= 0.5f)
	{
		TickUpkeep(UpkeepTimer);
		UpkeepTimer = 0.f;
	}
}

void ABCVehicle::WatchGround()
{
	const bool bComputer = HasOccupants() && !HasPlayer();
	if (bComputer && Mode == EBCVehicleMode::Simulate && !BCGroundRescue::IsSolid(GetWorld(), GetActorLocation(), 120.0, 400.0, this) && !BCGroundRescue::IsLoaded(GetWorld(), GetActorLocation()))
	{
		// The bridge under a driver of the computer was taken away: it stands where it is until the bridge is there again.
		SetMode(EBCVehicleMode::Frozen);
		return;
	}
	// Only cars that matter to a player: somebody sits in it, or drove it last.
	if (Mode == EBCVehicleMode::Frozen)
	{
		// Held because there is no road under it. When that does not come, it is a hole.
		NoGroundFor = HasOccupants() && !HasGround() ? NoGroundFor + GGroundEvery : 0.f;
		const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
		// Nobody sees a car of the computer leap to another place.
		if (NoGroundFor < 8.f || (bComputer && Service && (Service->IsPlayerWithin(GetActorLocation(), 25000.f) || Service->IsLookedAt(GetActorLocation()))))
		{
			return;
		}
	}
	else if ((!HasOccupants() && GetLastDriver().IsNone()) || !BCGroundRescue::IsLost(GetWorld(), GetActorLocation(), 60.0))
	{
		NoGroundFor = 0.f;
		if (HasOccupants() && GetActorUpVector().Z > 0.8 && BCGroundRescue::IsSolid(GetWorld(), GetActorLocation(), 40.0, 80.0, this))
		{
			GoodGround.Note(GetActorTransform(), GetWorld()->GetTimeSeconds());
		}
		return;
	}
	NoGroundFor = 0.f;
	PutBack();
}

bool ABCVehicle::PutBack()
{
	const FVector From = GetActorLocation();
	const FVector FromVelocity = GetVelocity();
	const float FromMode = ModeTimer;
	const EBCVehicleMode WasMode = Mode;
	FTransform Place;
	const TCHAR* Where = TEXT("");
	if (!BCGroundRescue::FindPlace(GetWorld(), From, GoodGround, 10000.0, true, Place, Where))
	{
		return false;
	}
	SetActorLocationAndRotation(Place.GetLocation() + FVector(0.0, 0.0, 40.0), Place.GetRotation(), false, nullptr, ETeleportType::ResetPhysics);
	FillMove(NetState);
	// A new epoch: the machine of the driver takes this place as well.
	Impose(FVector::ZeroVector);
	BCGroundRescue::Report(GetWorld(), FString::Printf(TEXT("%s (mode %d for %.1f s, speed %s, driver %s)"), *Look.Model.ToString(), static_cast<int32>(WasMode), FromMode, *FromVelocity.ToCompactString(), *GetNameSafe(GetOccupant(0))),
		From, Place.GetLocation(), Where, GoodGround);
	return true;
}

void ABCVehicle::FellOutOfWorld(const UDamageType& DamageType)
{
	// The engine would remove the car, with whoever sits in it.
	if (HasAuthority() && (HasOccupants() || !GetLastDriver().IsNone()) && PutBack())
	{
		return;
	}
	Super::FellOutOfWorld(DamageType);
}

void ABCVehicle::TickUpkeep(float DeltaSeconds)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const FBCVehicleCondition Old = Condition;
	const float Speed = static_cast<float>(FMath::Abs(GetForwardSpeed())) / 100.f;
	const bool bEngine = Condition.Has(BCVehicleFlag::Engine);
	if (!bEngine)
	{
		bLightsByHand = false;
	}
	else if (!bLightsByHand && (OwnerKind != TEXT("police") || Condition.Has(BCVehicleFlag::Stolen)) && !Spec.bHorse && !IsWrecked())
	{
		// Headlights come on by themselves in the dark. The police have orders of their own: some wait without light.
		// The same rule as for the pictures of the traffic, or lamps would go on and off where a picture becomes a car.
		const bool bDark = IsDark();
		if (bDark != Condition.Has(BCVehicleFlag::Lights))
		{
			SetLights(bDark);
		}
	}
	const float Load = bEngine ? FMath::Abs(NetState.Throttle) / 100.f : 0.f;
	const float Rpm = bEngine ? NetState.Rpm / 255.f : 0.f;

	if (Condition.Has(BCVehicleFlag::Boosted) && GetWorld()->GetTimeSeconds() > BoostEnds)
	{
		Condition.Flags &= static_cast<uint16>(~BCVehicleFlag::Boosted);
	}

	// A car that somebody left ran on until its tank was empty, a quarter of an hour and more. The pedal starts it again in a third of a second, also outside a bank.
	IdleFor = bEngine && !HasOccupants() ? IdleFor + DeltaSeconds : 0.f;
	if (IdleFor > IdleSeconds)
	{
		IdleFor = 0.f;
		Condition.Flags &= static_cast<uint16>(~(BCVehicleFlag::Engine | BCVehicleFlag::Lights));
	}

	// Fuel: litres an hour at a fast idle, and by work done. The small game does without it, and without engines that boil.
	const bool bSimple = BCTestMap::IsLeftOut(GetWorld(), TEXT("fuel"));
	if (bEngine && !IsWrecked() && !bSimple)
	{
		const float LitresPerSecond = Spec.Thirst / 100.f * 0.016f * (0.12f + 1.25f * Load * Rpm + 0.3f * Rpm);
		Fuel -= LitresPerSecond * DeltaSeconds * Settings.FuelScale / Spec.Tank;
	}
	if (Condition.Has(BCVehicleFlag::FuelLeak) && !bSimple)
	{
		Fuel -= DeltaSeconds * 0.0035f;
	}
	Fuel = FMath::Max(0.f, Fuel);
	if (Fuel <= 0.f && bEngine)
	{
		Condition.Flags &= static_cast<uint16>(~BCVehicleFlag::Engine);
		if (!bFuelTold)
		{
			bFuelTold = true;
			Announce(TEXT("BC.Event.Vehicle.OutOfFuel"), DriverActor(), this);
		}
	}

	// Heat: work and engine speed against the air through the radiator. Half is a healthy running temperature.
	const float Rest = 0.12f;
	float Target = Rest;
	if (bEngine && !Spec.bHorse)
	{
		const float Air = 0.35f + FMath::Min(1.f, Speed / 16.f);
		Target = 0.34f + 0.42f * (0.25f + Load) * (0.4f + 0.8f * Rpm) / Air * Settings.HeatScale;
		Target += (1.f - EngineHealth) * 0.18f + (Condition.Has(BCVehicleFlag::WaterLeak) ? 0.42f : 0.f);
	}
	Heat = FMath::Clamp(FMath::FInterpConstantTo(Heat, Target, DeltaSeconds, bEngine ? 0.012f + (Condition.Has(BCVehicleFlag::WaterLeak) ? 0.014f : 0.f) : 0.006f), 0.f, 1.f);
	if (bSimple)
	{
		Heat = FMath::Min(Heat, 0.6f);
	}
	if (bEngine && Heat > 0.94f)
	{
		EngineHealth = FMath::Max(0.f, EngineHealth - DeltaSeconds * 0.012f);
		if (!bOverheatTold)
		{
			bOverheatTold = true;
			Announce(TEXT("BC.Event.Vehicle.Overheated"), DriverActor(), this);
		}
	}
	else if (Heat < 0.7f)
	{
		bOverheatTold = false;
	}
	if (bEngine && EngineHealth < 0.06f)
	{
		StartSmoke(nullptr);
	}
	if (bEngine && (EngineHealth <= 0.02f || (Heat >= 0.995f && FMath::FRand() < 0.12f)))
	{
		Condition.Flags &= static_cast<uint16>(~BCVehicleFlag::Engine);
	}

	// Deep water drowns the engine.
	float SurfaceZ = 0.f;
	if (const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		const FVector EngineAt = GetActorTransform().TransformPosition(Spec.Engine3D);
		if (Service->GetWaterAt(EngineAt, SurfaceZ) && SurfaceZ > EngineAt.Z)
		{
			Condition.Flags &= static_cast<uint16>(~(BCVehicleFlag::Engine | BCVehicleFlag::Cranking | BCVehicleFlag::Burning | BCVehicleFlag::Lights));
			CrankSeconds = 0.f;
			FireSeconds = 0.f;
			SmokeFor = 0.f;
			EngineHealth = FMath::Max(0.f, EngineHealth - DeltaSeconds * 0.03f);
			Dirt = FMath::Max(0.f, Dirt - DeltaSeconds * 0.05f);
		}
	}

	// Dust and mud, washed off by rain.
	const BCVehicles::FSurface& Surface = GetShownSurface();
	const float Rain = WetnessNow;
	if (Speed > 1.f)
	{
		Dirt += DeltaSeconds * Speed * (Surface.Dust * (1.f - Rain) * 0.00022f + Surface.Mud * (0.3f + Rain) * 0.0016f);
	}
	Dirt = FMath::Clamp(Dirt - DeltaSeconds * Rain * 0.0012f, 0.f, 1.f);

	// Slow quantities are sent in steps of about two percent, not every half second.
	auto Moved = [](float Value, uint8 Sent) { return FMath::Abs(Value * 255.f - Sent) >= 5.f; };
	if (!(Condition == Old) || Moved(Fuel, Old.Fuel) || Moved(Heat, Old.Heat) || Moved(Dirt, Old.Dirt) || Moved(EngineHealth, Old.Engine) || (Fuel <= 0.f && Old.Fuel > 0))
	{
		PushCondition();
	}
}
