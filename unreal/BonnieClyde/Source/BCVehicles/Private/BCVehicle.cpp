#include "BCVehicle.h"

#include "BCCsv.h"
#include "BCEventSubsystem.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleMovementComponent.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleUserComponent.h"
#include "BCVehicleVisualsComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Misc/Base64.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Plates looked different in every state; the first letters keep them apart. */
	FString MakePlate(FName Region, int32 Seed)
	{
		FRandomStream Random(Seed * 7919 + 17);
		if (Region == TEXT("oklahoma"))
		{
			return FString::Printf(TEXT("%d-%04d"), Random.RandRange(1, 77), Random.RandRange(100, 9999));
		}
		if (Region == TEXT("missouri"))
		{
			return FString::Printf(TEXT("%03d-%03d"), Random.RandRange(100, 999), Random.RandRange(0, 999));
		}
		if (Region == TEXT("arkansas"))
		{
			return FString::Printf(TEXT("%d-%03d"), Random.RandRange(10, 199), Random.RandRange(100, 999));
		}
		if (Region == TEXT("louisiana"))
		{
			return FString::Printf(TEXT("%03d %03d"), Random.RandRange(100, 399), Random.RandRange(0, 999));
		}
		return FString::Printf(TEXT("%c%d-%03d"), static_cast<TCHAR>(TEXT('A') + Random.RandRange(0, 25)), Random.RandRange(10, 99), Random.RandRange(100, 999));
	}
}

ABCVehicle::ABCVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	bReplicates = true;
	// The moves below replace the engine's own movement replication.
	SetReplicatingMovement(false);
	bAlwaysRelevant = false;
	SetNetUpdateFrequency(30.f);
	SetMinNetUpdateFrequency(4.f);
	NetPriority = 2.4f;
	AutoPossessAI = EAutoPossessAI::Disabled;
	bUseControllerRotationYaw = false;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Hull = CreateDefaultSubobject<UBCVehicleHullComponent>(TEXT("Hull"));
	SetRootComponent(Hull);

	auto MakeShell = [this](const TCHAR* Name)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetupAttachment(Hull);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionObjectType(ECC_WorldDynamic);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetGenerateOverlapEvents(false);
		Box->SetCanEverAffectNavigation(false);
		Box->CanCharacterStepUpOn = ECB_Yes;
		Box->SetHiddenInGame(true);
		return Box;
	};
	ShellLow = MakeShell(TEXT("ShellLow"));
	ShellCabin = MakeShell(TEXT("ShellCabin"));

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(Hull);

	Movement = CreateDefaultSubobject<UBCVehicleMovementComponent>(TEXT("Movement"));
	Visuals = CreateDefaultSubobject<UBCVehicleVisualsComponent>(TEXT("Visuals"));
}

void ABCVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, Look, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, NetState, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, Condition, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, Seats, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, Holes, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, Dents, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, BoostFactors, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCVehicle, OwnerKind, Params);
}

void ABCVehicle::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SetNetCullDistanceSquared(FMath::Square(UBCVehicleSettings::Get().CullDistance));
}

void ABCVehicle::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (Look.Model.IsNone())
		{
			// Placed in a map or spawned by class alone.
			InitVehicle(FBCVehicleSpawn());
		}
		FillMove(NetState);
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	}
	if (!Look.Model.IsNone())
	{
		ApplyModel();
	}
	if (UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		Service->Register(this);
	}
	if (HasAuthority() && bModelReady)
	{
		// Puts it on its wheels. An empty one stays asleep; with a driver physics begins as soon as somebody sits in it (SetSeatOccupant).
		UpdateMode();
	}
}

void ABCVehicle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		EjectAll();
	}
	if (UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		Service->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ABCVehicle::InitVehicle(const FBCVehicleSpawn& Spawn)
{
	if (!HasAuthority())
	{
		return;
	}
	const FVector At = Spawn.Transform.GetLocation().IsZero() ? GetActorLocation() : Spawn.Transform.GetLocation();
	const int32 Seed = Spawn.Seed != 0 ? Spawn.Seed : static_cast<int32>(GetTypeHash(FIntVector(At)) & 0x7fffffff);
	ChooseLook(Spawn.Model, Seed, Spawn.Paint, Spawn.Plate);

	OwnerKind = Spawn.Owner;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, OwnerKind, this);
	Fuel = FMath::Clamp(Spawn.Fuel, 0.f, 1.f);
	Dirt = FMath::Clamp(Spawn.Dirt, 0.f, 1.f);
	const float Worn = FMath::Clamp(Spawn.Damage, 0.f, 1.f);
	Health = 100.f - Worn * 85.f;
	EngineHealth = 1.f - Worn * 0.7f;
	Condition.Flags = 0;
	SetFlag(BCVehicleFlag::Keys, Spawn.bKeys);
	SetFlag(BCVehicleFlag::Locked, Spawn.bLocked);
	if (Worn > 0.35f)
	{
		const FBCVehicleSpec& Spec = GetSpec();
		FRandomStream Random(Seed);
		for (int32 i = 0; i < FMath::RoundToInt32(Worn * 6.f); ++i)
		{
			AddDent(FVector(Random.FRandRange(static_cast<float>(Spec.Chassis.Min.X), static_cast<float>(Spec.Chassis.Max.X)), (Random.FRand() < 0.5f ? -1.f : 1.f) * Spec.Chassis.Max.Y, Random.FRandRange(45.f, 100.f)),
				Random.FRandRange(2.f, 3.f + Worn * 8.f), Random.FRandRange(25.f, 55.f));
		}
	}
	PushCondition();
	if (HasActorBegunPlay())
	{
		ApplyModel();
	}
}

void ABCVehicle::InitFromRecord(const FBCVehicleRecord& Record)
{
	if (!HasAuthority())
	{
		return;
	}
	ChooseLook(Record.Model, Record.Seed != 0 ? Record.Seed : 1, FColor(Record.Paint.R, Record.Paint.G, Record.Paint.B, 255), Record.Plate);
	Look.Fender = Record.Fender;
	OwnerKind = Record.Owner;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, OwnerKind, this);
	LastDriver = Record.LastDriver;
	Fuel = FMath::Clamp(Record.Fuel, 0.f, 1.f);
	Health = FMath::Clamp(Record.Health, 0.02f, 1.f) * 100.f;
	EngineHealth = FMath::Clamp(Record.EngineHealth, 0.f, 1.f);
	Dirt = FMath::Clamp(Record.Dirt, 0.f, 1.f);
	Condition.Flat = static_cast<uint8>(Record.FlatTyres);
	Condition.Glass = static_cast<uint8>(Record.Glass);
	Condition.Missing = static_cast<uint32>(Record.MissingParts);
	Condition.Flags = 0;
	UnpackMarks(Record.Marks);
	SetFlag(BCVehicleFlag::Keys, Record.bKeys);
	SetFlag(BCVehicleFlag::Locked, Record.bLocked);
	SetFlag(BCVehicleFlag::Stolen, Record.bStolen);
	PushCondition();
	if (HasActorBegunPlay())
	{
		ApplyModel();
	}
}

void ABCVehicle::WriteRecord(FBCVehicleRecord& Out) const
{
	Out.Model = Look.Model;
	Out.Transform = GetActorTransform();
	Out.Paint = Look.Paint;
	Out.Fender = Look.Fender;
	Out.Plate = Look.Plate;
	Out.Owner = OwnerKind;
	Out.Fuel = Fuel;
	Out.Health = Health / 100.f;
	Out.EngineHealth = EngineHealth;
	Out.Dirt = Dirt;
	Out.Seed = Look.Seed;
	Out.FlatTyres = Condition.Flat;
	Out.Glass = Condition.Glass;
	Out.MissingParts = static_cast<int32>(Condition.Missing);
	Out.bLocked = Condition.Has(BCVehicleFlag::Locked);
	Out.bKeys = Condition.Has(BCVehicleFlag::Keys) || Condition.Has(BCVehicleFlag::HotWired);
	Out.bStolen = Condition.Has(BCVehicleFlag::Stolen);
	Out.Marks = PackMarks();
	Out.LastDriver = LastDriver;
}

FString ABCVehicle::PackMarks() const
{
	if (Holes.IsEmpty() && Dents.IsEmpty() && Condition.LampsOut == 0)
	{
		return FString();
	}
	TArray<uint8> Bytes;
	const auto Short = [&Bytes](int16 Value)
	{
		Bytes.Add(static_cast<uint8>(static_cast<uint16>(Value) & 0xFF));
		Bytes.Add(static_cast<uint8>(static_cast<uint16>(Value) >> 8));
	};
	const int32 Kept = FMath::Min(Holes.Num(), BCVehicles::SavedHoles);
	Bytes.Add(1);
	Bytes.Add(Condition.LampsOut);
	Bytes.Add(static_cast<uint8>(Dents.Num()));
	Bytes.Add(static_cast<uint8>(Kept));
	for (const FBCDent& Dent : Dents)
	{
		Short(Dent.X);
		Short(Dent.Y);
		Short(Dent.Z);
		Bytes.Add(Dent.Depth);
		Bytes.Add(Dent.Radius);
	}
	// The newest. A full list is a ring, and the oldest entry is the next to be written over.
	const int32 Oldest = Holes.Num() >= BCVehicles::MaxHoles ? NextHole : 0;
	for (int32 i = Holes.Num() - Kept; i < Holes.Num(); ++i)
	{
		const FBCBulletHole& Hole = Holes[(Oldest + i) % Holes.Num()];
		Short(Hole.X);
		Short(Hole.Y);
		Short(Hole.Z);
		for (const uint8 Byte : { static_cast<uint8>(Hole.NX), static_cast<uint8>(Hole.NY), static_cast<uint8>(Hole.NZ), Hole.Part, Hole.Size, Hole.Turn })
		{
			Bytes.Add(Byte);
		}
	}
	return FBase64::Encode(Bytes);
}

void ABCVehicle::UnpackMarks(const FString& Text)
{
	Holes.Reset();
	Dents.Reset();
	NextHole = NextDent = 0;
	Condition.LampsOut = 0;
	TArray<uint8> Bytes;
	const bool bRead = !Text.IsEmpty() && FBase64::Decode(Text, Bytes) && Bytes.Num() >= 4 && Bytes[0] == 1;
	if (bRead && Bytes[2] <= BCVehicles::MaxDents && Bytes[3] <= BCVehicles::MaxHoles && Bytes.Num() == 4 + Bytes[2] * 8 + Bytes[3] * 12)
	{
		int32 At = 4;
		const auto Byte = [&Bytes, &At] { return Bytes[At++]; };
		const auto Short = [&Byte]
		{
			const uint16 Low = Byte();
			return static_cast<int16>(static_cast<uint16>(Low | (static_cast<uint16>(Byte()) << 8)));
		};
		Condition.LampsOut = Bytes[1];
		for (int32 i = 0; i < Bytes[2]; ++i)
		{
			FBCDent& Dent = Dents.AddDefaulted_GetRef();
			Dent.X = Short();
			Dent.Y = Short();
			Dent.Z = Short();
			Dent.Depth = Byte();
			Dent.Radius = Byte();
		}
		for (int32 i = 0; i < Bytes[3]; ++i)
		{
			FBCBulletHole& Hole = Holes.AddDefaulted_GetRef();
			Hole.X = Short();
			Hole.Y = Short();
			Hole.Z = Short();
			Hole.NX = static_cast<int8>(Byte());
			Hole.NY = static_cast<int8>(Byte());
			Hole.NZ = static_cast<int8>(Byte());
			Hole.Part = Byte();
			Hole.Size = Byte();
			Hole.Turn = Byte();
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Holes, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Dents, this);
}

void ABCVehicle::ChooseLook(FName Model, int32 Seed, FColor Paint, const FString& Plate)
{
	const FBCVehicleSpec& Spec = FBCVehicleSpec::Find(Model);
	if (!Model.IsNone() && Spec.Id != Model)
	{
		UE_LOG(LogBCVehicles, Warning, TEXT("No vehicle model '%s': using %s"), *Model.ToString(), *Spec.Id.ToString());
	}
	Look.Model = Spec.Id;
	Look.Seed = Seed;
	Look.Paint = Paint.A > 0 ? Paint : Spec.Paints[Seed % Spec.Paints.Num()];
	Look.Paint.A = 255;
	Look.Fender = Spec.Fender.A > 0 ? Spec.Fender : Look.Paint;
	if (Plate.IsEmpty())
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		Look.Plate = Spec.bPolice ? FString::Printf(TEXT("PD %03d"), Seed % 1000) : MakePlate(Law ? Law->GetRegion(GetActorLocation()) : FName(TEXT("texas")), Seed);
	}
	else
	{
		Look.Plate = Plate.Left(12);
	}
	Seats.SetNum(Spec.Seats.Num());
	Shows.SetNum(Seats.Num());
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Look, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Seats, this);
}

void ABCVehicle::ApplyModel()
{
	const FBCVehicleSpec& Spec = GetSpec();
	if (BuiltModel != Spec.Id)
	{
		const EBCVehicleMode Before = Mode;
		SetMode(EBCVehicleMode::Frozen);
		BuiltModel = Spec.Id;
		Hull->SetBoxes(Spec.Chassis, Spec.Cabin);
		ShellLow->SetBoxExtent(Spec.Chassis.GetExtent());
		ShellLow->SetRelativeLocation(Spec.Chassis.GetCenter());
		ShellCabin->SetBoxExtent(Spec.Cabin.GetExtent());
		ShellCabin->SetRelativeLocation(Spec.Cabin.GetCenter());
		Movement->Configure(Spec);
		Visuals->Build();
		bModelReady = true;
		// Other wheels: it has to be put on them.
		StoodAt = FVector(UE_BIG_NUMBER);
		SetMode(Before);
	}
	for (int32 i = 0; i < Spec.NumWheels(); ++i)
	{
		Movement->SetFlat(i, ((Condition.Flat >> i) & 1) != 0);
	}
	Visuals->Refresh();
}

const FBCVehicleSpec& ABCVehicle::GetSpec() const
{
	return FBCVehicleSpec::Find(Look.Model);
}

void ABCVehicle::OnRep_Look()
{
	if (HasActorBegunPlay())
	{
		ApplyModel();
	}
}

void ABCVehicle::OnRep_Condition()
{
	if (!bModelReady)
	{
		return;
	}
	for (int32 i = 0; i < GetSpec().NumWheels(); ++i)
	{
		Movement->SetFlat(i, ((Condition.Flat >> i) & 1) != 0);
	}
	Visuals->ConditionChanged();
}

void ABCVehicle::OnRep_Holes()
{
	if (bModelReady)
	{
		Visuals->RefreshHoles();
	}
}

void ABCVehicle::OnRep_Dents()
{
	if (bModelReady)
	{
		Visuals->RefreshDents();
	}
}

void ABCVehicle::Tick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT(BC, CarEach);
	Super::Tick(DeltaSeconds);
	if (!bModelReady)
	{
		return;
	}
	WeatherTimer -= DeltaSeconds;
	if (WeatherTimer <= 0.f)
	{
		WeatherTimer = FMath::FRandRange(0.6f, 0.9f);
		if (const IBCEnvironmentInterface* Weather = IBCEnvironmentInterface::Get(this))
		{
			const FBCWeatherSample Sample = Weather->SampleWeather(GetActorLocation());
			WetnessNow = Sample.Wetness;
			IceGrip = FMath::Clamp(Sample.IceGrip, 0.1f, 1.f);
		}
	}
	UpdateMode();
	WatchStart();
	if (Mode == EBCVehicleMode::Simulate)
	{
		TickSimulate(DeltaSeconds);
	}
	else if (Mode == EBCVehicleMode::Follow)
	{
		TickFollow(DeltaSeconds);
	}
	else
	{
		ShownThrottle = 0.f;
		ShownRpm = Condition.Has(BCVehicleFlag::Engine) ? GetSpec().IdleRpm / GetSpec().MaxRpm : 0.f;
		ShownSkid = 0.f;
	}

	if (bErrorShown)
	{
		const float Keep = FMath::Exp(-9.f * DeltaSeconds);
		ErrorOffset *= Keep;
		ErrorRotation = FQuat::Slerp(FQuat::Identity, ErrorRotation, Keep);
		if (ErrorOffset.SizeSquared() < 0.05 && ErrorRotation.GetAngle() < 0.001)
		{
			ErrorOffset = FVector::ZeroVector;
			ErrorRotation = FQuat::Identity;
			bErrorShown = false;
		}
		VisualRoot->SetRelativeLocationAndRotation(ErrorOffset, ErrorRotation);
	}

	if (HasAuthority())
	{
		TickSeats(DeltaSeconds);
		TickServer(DeltaSeconds);
		TickDormancy(DeltaSeconds);
	}
	RecordHistory();
	Visuals->TickVisuals(DeltaSeconds);
	if (HasAuthority())
	{
		// Most cars stand at the kerb, forty parts each: ten times a second is enough to notice that somebody gets in. PushCondition brings the full rate back for a door or a lid.
		const bool bBusy = Mode != EBCVehicleMode::Frozen || bErrorShown || HasOccupants() || Condition.Has(BCVehicleFlag::Engine | BCVehicleFlag::Cranking | BCVehicleFlag::Burning | BCVehicleFlag::Horn | BCVehicleFlag::Siren)
			|| Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Phase != EBCSeatPhase::Free; });
		QuietFor = bBusy ? 0.f : QuietFor + DeltaSeconds;
		SetActorTickInterval(QuietFor > 4.f ? 0.1f : 0.f);
	}
}

FVector ABCVehicle::GetVelocity() const
{
	return Mode == EBCVehicleMode::Simulate ? Hull->GetPhysicsLinearVelocity() : Mode == EBCVehicleMode::Follow ? FollowVelocity : FVector::ZeroVector;
}

float ABCVehicle::GetForwardSpeed() const
{
	return static_cast<float>(FVector::DotProduct(GetVelocity(), GetActorForwardVector()));
}

const BCVehicles::FSurface& ABCVehicle::GetShownSurface() const
{
	return BCVehicles::SurfaceAt(ShownSurface);
}

float ABCVehicle::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// Anything that does not know our interface arrives here.
	FBCDamageInfo Info;
	Info.Amount = DamageAmount;
	Info.Instigator = EventInstigator && EventInstigator->GetPawn() ? static_cast<AActor*>(EventInstigator->GetPawn()) : DamageCauser;
	Info.Kind = EBCDamageKind::Blunt;
	Info.Location = GetActorLocation();
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		Info.Kind = EBCDamageKind::Bullet;
		Info.Location = Point.HitInfo.ImpactPoint;
		Info.Normal = Point.HitInfo.ImpactNormal;
		Info.Direction = Point.ShotDirection;
		Info.Component = Point.HitInfo.GetComponent();
	}
	else if (DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
	{
		Info.Kind = EBCDamageKind::Explosion;
		Info.Location = static_cast<const FRadialDamageEvent&>(DamageEvent).Origin;
	}
	return ReceiveCombatDamage(Info);
}

void ABCVehicle::GetReadout(FBCVehicleReadout& Out) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	Out.Model = Look.Model;
	Out.Name = Spec.Name;
	Out.Engine = Spec.Engine;
	Out.Plate = Look.Plate;
	Out.Surface = GetShownSurface().Name;
	Out.Speed = GetForwardSpeed();
	Out.Rpm01 = ShownRpm;
	Out.Rpm = ShownRpm * Spec.MaxRpm;
	Out.Load01 = FMath::Abs(ShownThrottle);
	Out.Gear = ShownGear;
	Out.Skid = ShownSkid;
	Out.Fuel = Condition.Fuel / 255.f;
	Out.Heat = Condition.Heat / 255.f;
	Out.Health = Condition.Health / 255.f;
	Out.EngineHealth = Condition.Engine / 255.f;
	Out.Dirt = Condition.Dirt / 255.f;
	Out.bEngineOn = Condition.Has(BCVehicleFlag::Engine);
	Out.bCranking = Condition.Has(BCVehicleFlag::Cranking);
	Out.bLights = Condition.Has(BCVehicleFlag::Lights);
	const UBCVehicleUserComponent* User = IsLocallyDriven() ? UBCVehicleUserComponent::GetLocal(GetWorld()) : nullptr;
	// The driver hears their own hand at once.
	Out.bHorn = User ? User->IsHornHeld() && !IsWrecked() : Condition.Has(BCVehicleFlag::Horn);
	Out.bSiren = Condition.Has(BCVehicleFlag::Siren);
	Out.bBurning = Condition.Has(BCVehicleFlag::Burning);
	Out.Fire = Visuals ? Visuals->GetFire() : 0.f;
	Out.bLocked = Condition.Has(BCVehicleFlag::Locked);
	Out.bWrecked = IsWrecked();
}

void ABCVehicle::Announce(const TCHAR* Tag, AActor* Who, AActor* What, FName Name, float Amount) const
{
	UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr;
	if (!Events)
	{
		return;
	}
	FBCEvent Event;
	Event.Id = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	Event.Instigator = Who;
	Event.Target = What;
	Event.Position = GetActorLocation();
	Event.Name = Name;
	Event.Amount = Amount;
	if (Event.Id.IsValid())
	{
		Events->Broadcast(Event);
	}
}
