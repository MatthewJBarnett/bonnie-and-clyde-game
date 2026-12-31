// Where the residents are: their day, their ways through the map, and the one body each of them has while a player is near.

#include "BCCarYears.h"
#include "BCTestMap.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLegendBook.h"
#include "BCLegendStateComponent.h"
#include "BCLifeData.h"
#include "BCLifeScenes.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace
{
	const FName AtHome(TEXT("home"));
	const FName AtWork(TEXT("work"));
	const FName DoSleep(TEXT("sleep"));
	const FName DoWalk(TEXT("walk"));
	const FName DoPorch(TEXT("porch"));

	/** Real centimetres per game hour of somebody on foot, at sixty game seconds a second. */
	constexpr float WalkPerHour = 8400.f;
	/** The body's origin above the ground. */
	constexpr double BodyHeight = 92.0;

	bool IsCalm(EBCAIBehavior Behavior)
	{
		switch (Behavior)
		{
		case EBCAIBehavior::Idle:
		case EBCAIBehavior::Stroll:
		case EBCAIBehavior::Work:
		case EBCAIBehavior::Sit:
		case EBCAIBehavior::Talk:
		case EBCAIBehavior::Gawk:
		case EBCAIBehavior::Watch:
		case EBCAIBehavior::Guard:
		case EBCAIBehavior::MoveTo:
			return true;
		default:
			return false;
		}
	}

	float LengthOf(const TArray<FVector>& Route)
	{
		double Sum = 0.0;
		for (int32 Index = 1; Index < Route.Num(); ++Index)
		{
			Sum += FVector::Dist(Route[Index - 1], Route[Index]);
		}
		return static_cast<float>(Sum);
	}

	FVector PointAlong(const TArray<FVector>& Route, float Distance, int32& OutNext)
	{
		double Left = Distance;
		for (int32 Index = 1; Index < Route.Num(); ++Index)
		{
			const double Piece = FVector::Dist(Route[Index - 1], Route[Index]);
			if (Left < Piece)
			{
				OutNext = Index;
				return FMath::Lerp(Route[Index - 1], Route[Index], Left / Piece);
			}
			Left -= Piece;
		}
		OutNext = FMath::Max(0, Route.Num() - 1);
		return Route.Num() > 0 ? Route.Last() : FVector::ZeroVector;
	}
}

// ---------------------------------------------------------------- the day

bool UBCLifeSubsystem::IsOpen(const FBCGate& Gate) const
{
	const ABCGameState* Calendar = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
	return Gate.IsOpen(Calendar ? Calendar->GetDateDay() : 0, MissionsDone);
}

bool UBCLifeSubsystem::IsHere(const FBCResidentState& Resident) const
{
	// In 1930 all are here who came without a date. Their secrets, rumours and favours belong to 1932 and stay shut.
	return !LifeOf(Resident).bOffstage && IsOpen(Resident.Data->Arrives);
}

const FBCResidentLife& UBCLifeSubsystem::LifeOf(const FBCResidentState& Resident) const
{
	const FBCResidentLife* Later = Resident.Stage.IsNone() ? nullptr : Resident.Data->After.Find(Resident.Stage);
	return Later ? *Later : Resident.Data->Life;
}

const FBCRoutineRow* UBCLifeSubsystem::RowFor(const FBCResidentState& Resident, int32 Weekday, float Hour) const
{
	const FBCRoutineRow* Found = nullptr;
	for (const FBCRoutineRow& Row : LifeOf(Resident).Routine)
	{
		// Later rows win.
		if ((Row.Days & (1 << Weekday)) != 0 && Hour >= Row.From && Hour < Row.To)
		{
			Found = &Row;
		}
	}
	return Found;
}

void UBCLifeSubsystem::Plan(FBCResidentState& Resident, bool bJump)
{
	const ABCGameState* GameState = GetWorld()->GetGameState<ABCGameState>();
	const FBCResidentLife& Life = LifeOf(Resident);
	if (!GameState || !Resident.IsAlive() || !IsHere(Resident) || !Resident.BorrowedBy.IsNone())
	{
		return;
	}
	// Nobody keeps time to the second: each is up to a quarter of an hour late, always by the same amount.
	const uint32 Seed = Resident.Data->Seed;
	const double Total = FMath::Max(0.0, GameState->GetTotalHours() - 0.25 * BCLife::Hash01(Seed, 3));
	const int32 Day = FMath::FloorToInt32(Total / 24.0);
	const float Hour = static_cast<float>(Total - Day * 24.0);
	const int32 Weekday = GameState->GetWeekdayOf(Day);
	const FBCRoutineRow* Row = RowFor(Resident, Weekday, Hour);

	FName At = Row ? Row->At : AtHome;
	FName Do = Row ? Row->Do : DoSleep;
	const float Time = Now();
	// Somebody who wants something is not always where they belong.
	if (const IBCMindInterface* Wishes = IBCMindInterface::Get(this))
	{
		FName Where;
		FName What;
		float Until = 0.f;
		if (Wishes->GetErrand(Resident.Data->Id, Where, What, Until) && Until > Time && !Where.IsNone())
		{
			At = Where;
			Do = What;
		}
	}
	if (Hour >= 6.f && Hour < 21.f && BCTestMap::IsTownGame(GetWorld()) && Life.Work.GetId() == TEXT("grapevine_store"))
	{
		// The small game begins on a Monday at nine, when he would talk in the bank until ten: whoever goes to the store finds him there.
		At = AtWork;
		Do = TEXT("serve");
	}
	if (Hour >= 8.f && Hour < 18.f && BCTestMap::IsTownGame(GetWorld()))
	{
		// Their farm and their gin are not in the small game, and besides the storekeeper nobody else of the residents would be met by day.
		const bool bCora = Resident.Data->Id == TEXT("cora_pritchard");
		if (bCora || (Resident.Data->Id == TEXT("royce_caldwell") && At == AtWork))
		{
			// The drugstore opposite, by the name of its house: the town itself is no place in locations.json, and nobody can be put there.
			At = bCora ? TEXT("grapevine_store") : TEXT("grapevine_main_street_013");
			// Out of doors, and in one spot: whoever walks looks for a new corner every ten seconds of play.
			Do = TEXT("smoke");
			// Unseen they are simply there, and do not come by car from outside the town.
			bJump |= !Resident.Body.IsValid();
		}
	}
	if (Do == DoSleep && Resident.AwakeUntil > Time)
	{
		Do = DoPorch;
	}
	if (Resident.Fate == EBCFate::Hurt || !Resident.AwayWhy.IsNone())
	{
		// Laid up, or packing.
		At = AtHome;
		Do = TEXT("rest");
	}
	for (const TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		if (Pair.Value.HiddenBy == Resident.Data->Id && !Resident.At.IsNone())
		{
			// Keeps watch in front while somebody hides behind the flour sacks.
			At = Resident.At;
			Do = DoPorch;
		}
	}
	// To be buried with their friends around them, on the second morning.
	for (const TSharedPtr<FBCResidentState>& Other : People)
	{
		if (Other->Fate == EBCFate::Dead && Time - Other->FateUntil > 20.f && Time - Other->FateUntil < 50.f && Hour >= 10.f && Hour < 12.f
			&& (Resident.Data->Feels(Other->Data->Id) >= 40.f || Other->Data->Feels(Resident.Data->Id) >= 60.f))
		{
			const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
			const FBCLocation* Church = Files ? Files->FindNearestLocation(DoorOf(Other->Data->Life.Home.GetId()), TEXT("church")) : nullptr;
			const int32 DeathDay = FMath::FloorToInt32(Other->FateUntil / 24.f);
			if (Church && Day == DeathDay + 2)
			{
				At = Church->Id;
				Do = TEXT("pray");
			}
		}
	}

	FName Place = At == AtHome ? Life.Home.GetId() : At == AtWork ? Life.Work.GetId() : At;
	const bool bMine = Place == Life.Work.GetId();
	if (const FBCPlaceRecord* Record = Places.Find(Place))
	{
		if (Record->BurntUntil > Time)
		{
			const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
			const FBCLocation* Shelter = Place == Life.Home.GetId() && Files ? Files->FindNearestLocation(DoorOf(Place), TEXT("church")) : nullptr;
			// Burnt out of house and home: the church takes them in. A burnt shop is swept out by its owner.
			Place = Shelter ? Shelter->Id : bMine ? Place : Life.Home.GetId();
			Do = Shelter ? Do : bMine ? FName(TEXT("dig")) : DoPorch;
		}
		else if (Record->ShutUntil > Time)
		{
			Do = bMine ? FName(TEXT("sweep")) : DoPorch;
			Place = bMine ? Place : Life.Home.GetId();
		}
	}
	const FBCWeatherSample Weather = WeatherAt(Resident.Position);
	if ((Weather.Dust > 0.55f || Weather.Storm > 0.7f) && (Do == DoWalk || Do == DoPorch || Do == TEXT("plow") || Do == TEXT("beg") || Do == TEXT("fish")))
	{
		Place = Life.Home.GetId();
		Do = TEXT("sit");
	}
	if (Place.IsNone())
	{
		return;
	}

	// Those who walk about look for a new corner every ten minutes, those who shop or sweep every twenty.
	int32 Slot = 0;
	if (Do == DoWalk || Do == TEXT("beg"))
	{
		Slot = 1 + FMath::FloorToInt32(Total * 6.0);
	}
	else if (Do == TEXT("shop") || Do == TEXT("sweep") || Do == TEXT("haul") || Do == TEXT("load"))
	{
		Slot = 1 + FMath::FloorToInt32(Total * 3.0);
	}
	const int32 Key = static_cast<int32>(BCLife::Hash(BCLife::HashName(Place), BCLife::Hash(BCLife::HashName(Do), static_cast<uint32>(Slot))) & 0x7FFFFFFF);
	if (Key == Resident.PlanKey)
	{
		return;
	}

	FTransform Spot;
	bool bInside = false;
	const uint32 SpotSeed = Slot == 0 ? Seed : BCLife::Hash(Seed, static_cast<uint32>(Slot));
	if (!FindSpot(Place, Do, SpotSeed, Spot, bInside))
	{
		Resident.PlanKey = Key;
		return;
	}
	const bool bFirst = Resident.At.IsNone();
	const bool bFarRoute = !bJump && !bFirst && FVector::DistSquared2D(Resident.Position, Spot.GetLocation()) > FMath::Square(6000.0);
	if (bFarRoute && RoutesLeft <= 0)
	{
		// Next time: only one long way is looked up in a frame.
		return;
	}
	Resident.PlanKey = Key;
	const FName Before = Resident.At;
	const bool bWasInside = Resident.bTargetInside;
	Resident.At = Place;
	Resident.Do = Do;

	// Out of the old door, along the roads, in at the new one.
	Resident.Route.Reset();
	if (!bJump && !bFirst)
	{
		const FVector From = Resident.Body.IsValid() ? Resident.Body->GetActorLocation() - FVector(0.0, 0.0, BodyHeight) : Resident.Position;
		Resident.Route.Add(From);
		if (Before != Place || bFarRoute)
		{
			if (bWasInside && Before != Place)
			{
				Resident.Route.Add(DoorOf(Before));
			}
			if (bFarRoute)
			{
				--RoutesLeft;
				TArray<FVector> Road;
				const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
				if (Map && Map->IsReady())
				{
					Map->FindRoute(From, Spot.GetLocation(), Road);
				}
				// A point every 28 m is enough for people, and is within reach of the paths that are built around each body.
				for (int32 Index = 3; Index < Road.Num() - 3; Index += 7)
				{
					const FVector Along = (Road[Index + 1] - Road[Index - 1]).GetSafeNormal2D();
					// Beside the road, on the right.
					FVector Point = Road[Index] + FVector(-Along.Y, Along.X, 0.0) * 480.0;
					Point.Z = Map->GetGroundHeight(Point.X, Point.Y);
					Resident.Route.Add(Point);
				}
			}
			if (bInside)
			{
				Resident.Route.Add(DoorOf(Place));
			}
		}
		Resident.Route.Add(Spot.GetLocation());
	}
	SetOff(Resident, Spot, bInside, bJump || bFirst);
}

void UBCLifeSubsystem::SetOff(FBCResidentState& Resident, const FTransform& To, bool bInside, bool bJump)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	Resident.Target = To.GetLocation();
	Resident.TargetYaw = static_cast<float>(To.Rotator().Yaw);
	Resident.bTargetInside = bInside;
	Resident.RouteDone = 0.f;
	Resident.RouteLength = LengthOf(Resident.Route);
	Resident.Waypoint = 1;
	Resident.Fails = 0;
	if (Resident.Body.IsValid())
	{
		// The body goes there on its own feet, however far the hour has jumped.
		if (Resident.Route.Num() < 2)
		{
			Resident.Route = { Resident.Body->GetActorLocation() - FVector(0.0, 0.0, BodyHeight), Resident.Target };
			Resident.RouteLength = LengthOf(Resident.Route);
		}
		Resident.Motion = EBCMotion::Walking;
		ReserveSpot(Resident);
		if (Resident.Mode == EBCBodyMode::Busy || Resident.Mode == EBCBodyMode::Moving || Resident.Mode == EBCBodyMode::Settling)
		{
			SetMode(Resident, EBCBodyMode::Moving);
		}
		return;
	}
	if (bJump || Resident.RouteLength < 50.f)
	{
		Resident.Motion = EBCMotion::There;
		Resident.Position = Resident.Target;
		Resident.Route.Reset();
		return;
	}
	Resident.Motion = Resident.RouteLength > Settings.DriveFrom && Resident.Data->HasCar() ? EBCMotion::Driving : EBCMotion::Walking;
	const float Hours = FMath::Clamp(Resident.RouteLength / WalkPerHour, 0.02f, Settings.AbstractTripHours * (Resident.Motion == EBCMotion::Driving ? 0.6f : 1.f));
	Resident.RouteSpeed = Resident.RouteLength / Hours;
}

void UBCLifeSubsystem::StepFar(FBCResidentState& Resident, float DeltaHours)
{
	if (Resident.Motion == EBCMotion::There || Resident.Route.Num() < 2)
	{
		return;
	}
	Resident.RouteDone += Resident.RouteSpeed * DeltaHours;
	if (Resident.RouteDone >= Resident.RouteLength)
	{
		Resident.Motion = EBCMotion::There;
		Resident.Position = Resident.Target;
		Resident.Route.Reset();
		return;
	}
	Resident.Position = PointAlong(Resident.Route, Resident.RouteDone, Resident.Waypoint);
}

void UBCLifeSubsystem::StepPeople(float DeltaTime)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const ABCGameState* GameState = GetWorld()->GetGameState<ABCGameState>();
	const float Hours = DeltaTime * (GameState ? GameState->TimeScale : 60.f) / 3600.f;
	StateComponent->PrepareHouses();
	// After sleeping or loading, people are simply where they should be by now.
	static constexpr float JumpHours = 0.75f;
	const float Time = Now();
	const bool bJump = FMath::Abs(Time - LastPlanHours) > JumpHours;
	LastPlanHours = Time;

	struct FCandidate
	{
		FBCResidentState* Resident;
		float Distance;
	};
	TArray<FCandidate> Wishes;
	int32 Bodies = 0;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (Resident.Fate == EBCFate::Hurt && Resident.FateUntil < Time)
		{
			Resident.Fate = EBCFate::Fine;
			Resident.PlanKey = -1;
		}
		if (!Resident.IsAlive())
		{
			continue;
		}
		if (!IsHere(Resident) && Resident.BorrowedBy.IsNone())
		{
			if (Resident.Body.IsValid() && !IsWatched(Resident.Body->GetActorLocation(), 3000.f))
			{
				Release(Resident);
			}
			continue;
		}
		Plan(Resident, bJump);
		if (!Resident.Body.IsExplicitlyNull() && !Resident.Body.IsValid())
		{
			// Something else removed the body: a kill volume, a level that was unloaded. They walk in again later.
			Resident.Body.Reset();
			Resident.bWalking = false;
			++Resident.MoveSerial;
			Resident.NextTry = Seconds() + 15.0;
		}
		if (Resident.Body.IsValid())
		{
			++Bodies;
			Resident.Position = Resident.Body->GetActorLocation() - FVector(0.0, 0.0, BodyHeight);
			const float Distance = NearestPlayer(Resident.Position);
			const IBCAIPerson* Person = Cast<IBCAIPerson>(Resident.Body.Get());
			const bool bHeld = Person && Person->GetBehavior() == EBCAIBehavior::Held;
			const bool bInTalk = Resident.Mode == EBCBodyMode::Talking;
			if (Resident.BorrowedBy.IsNone() && !bHeld && !bInTalk && (Distance > Settings.ReleaseRadius || (!WantsBody(Resident, Distance) && !IsWatched(Resident.Position, 1500.f))))
			{
				Release(Resident);
				--Bodies;
			}
			else if (Resident.BorrowedBy.IsNone())
			{
				StepBody(Resident);
			}
			continue;
		}
		StepFar(Resident, Hours);
		if (Resident.At.IsNone() || !Resident.BorrowedBy.IsNone())
		{
			continue;
		}
		const float Distance = NearestPlayer(Resident.Position);
		if (Distance < Settings.EmbodyRadius && Seconds() > Resident.NextTry && WantsBody(Resident, Distance))
		{
			Wishes.Add({ &Resident, Distance });
		}
	}

	// A parked car stays until nobody is there to miss it.
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		APawn* Car = Entry->Car.Get();
		if (!Car || Entry->Mode == EBCBodyMode::Riding)
		{
			continue;
		}
		const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
		TArray<APawn*> Occupants;
		if (Vehicle)
		{
			Vehicle->GetVehicleOccupants(Occupants);
		}
		if (Vehicle && (Vehicle->IsVehicleStolen() || Occupants.Num() > 0))
		{
			// Somebody else's now.
			Entry->Car.Reset();
		}
		else if (NearestPlayer(Car->GetActorLocation()) > Settings.ReleaseRadius && !IsWatched(Car->GetActorLocation(), 5000.f))
		{
			Car->Destroy();
			Entry->Car.Reset();
		}
	}

	if (Wishes.Num() == 0 || Bodies >= Settings.BodiesTotal || Bodies >= Settings.BodiesPerPlayer * FMath::Max(1, Players.Num()))
	{
		return;
	}
	// One new body a step, the nearest first.
	Wishes.Sort([](const FCandidate& A, const FCandidate& B) { return A.Distance < B.Distance; });
	int32 Tries = 6;
	for (const FCandidate& Wish : Wishes)
	{
		if (--Tries < 0)
		{
			break;
		}
		if (IsWatched(Wish.Resident->Position, 1200.f))
		{
			continue;
		}
		Embody(*Wish.Resident);
		break;
	}
}

bool UBCLifeSubsystem::WantsBody(const FBCResidentState& Resident, float Distance) const
{
	// Asleep behind drawn curtains. Whoever stands in the bedroom finds them there.
	return Resident.Do != DoSleep || Resident.Motion != EBCMotion::There || Distance < 900.f;
}

// ---------------------------------------------------------------- bodies

APawn* UBCLifeSubsystem::FindBodyInWorld(FName Id) const
{
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		if (Person && Person->GetPersonId() == Id && Person->GetBehavior() != EBCAIBehavior::Dead)
		{
			return *It;
		}
	}
	return nullptr;
}

void UBCLifeSubsystem::Embody(FBCResidentState& Resident)
{
	IBCAIService* Minds = AI();
	const FBCResidentData& Person = *Resident.Data;
	Resident.NextTry = Seconds() + 2.0;
	if (!Minds)
	{
		return;
	}
	// One instance, ever: if somebody else has made this person, that is the one.
	if (APawn* Existing = FindBodyInWorld(Person.Id))
	{
		Resident.Body = Existing;
		Protect(Resident);
		SetMode(Resident, EBCBodyMode::Settling);
		Resident.PlanKey = -1;
		return;
	}

	FBCAISpawn Spawn;
	Spawn.Id = Person.Id;
	Spawn.Name = NameOf(Resident);
	Spawn.Seed = Resident.Generation > 0 ? Resident.StandSeed : static_cast<int32>(Person.Seed);
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const FName* Dress = Settings.Looks.Find(Person.Id);
	Dress = Dress ? Dress : Settings.Looks.Find(Person.Preset);
	Spawn.Look = Dress ? *Dress : Person.Preset == TEXT("drifter") ? FName(TEXT("hobo")) : Person.Preset == TEXT("hamer") ? FName(TEXT("ranger")) : Person.Preset;
	Spawn.Age = Resident.Generation > 0 ? 0.f : static_cast<float>(Person.Age);
	Spawn.bEssential = Person.bEssential;
	Spawn.bPersistent = true;
	Spawn.Bravery = Person.Traits.Brave;
	Spawn.Skill = 0.35f;
	const bool bAtWork = Resident.At == LifeOf(Resident).Work.GetId();
	static const TSet<FName> CounterWork = { TEXT("serve"), TEXT("sell"), TEXT("write"), TEXT("barber"), TEXT("cook"), TEXT("sweep"), TEXT("wrench") };
	if (Person.IsLawman())
	{
		// Friends among the police look away, and an officer who looks away is only a man in a coat.
		float Best = -100.f;
		for (const FBCLifePlayer& Player : Players)
		{
			Best = FMath::Max(Best, OpinionOf(Resident, Player.CastId));
		}
		const bool bOnDuty = Best < Settings.HideAt && Resident.Do != DoPorch;
		Spawn.Role = bOnDuty ? EBCAIRole::Police : EBCAIRole::Civilian;
		Spawn.Faction = bOnDuty ? EBCAIFaction::Police : EBCAIFaction::Civilian;
		Spawn.Weapon = TEXT("revolver");
		Spawn.Skill = 0.55f;
	}
	else if (Person.Preset == TEXT("guard"))
	{
		Spawn.Role = EBCAIRole::Guard;
		Spawn.Faction = EBCAIFaction::Guard;
		Spawn.Weapon = TEXT("shotgun");
	}
	else if (Person.Preset == TEXT("gangster"))
	{
		Spawn.Weapon = TEXT("colt45");
	}
	else if (bAtWork && Resident.bTargetInside && CounterWork.Contains(Resident.Do))
	{
		Spawn.Role = EBCAIRole::Clerk;
	}

	if (Resident.Motion == EBCMotion::Driving)
	{
		FTransform Road;
		const bool bPoor = Person.Traits.Need > 0.4f;
		const ABCGameState* Dates = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
		const FName Model = Person.bRich ? BCCarYears::Fit(TEXT("packard"), Dates ? Dates->GetDateDay() : 0) : bPoor ? FName(TEXT("ford_model_t")) : Person.Preset == TEXT("farmer") || Person.Preset == TEXT("worker") ? FName(TEXT("truck_flatbed")) : FName(TEXT("ford_model_a"));
		if (!Minds->FindRoadPoint(Resident.Position, 4000.f, Road) || IsWatched(Road.GetLocation(), 6000.f))
		{
			return;
		}
		// Facing the way they are going.
		const FVector Ahead = Resident.Route.IsValidIndex(Resident.Waypoint) ? Resident.Route[Resident.Waypoint] - Resident.Position : Resident.Target - Resident.Position;
		if (FVector::DotProduct(Road.GetUnitAxis(EAxis::X), Ahead) < 0.0)
		{
			FTransform Other;
			const FVector Across = Road.GetLocation() - FVector::CrossProduct(FVector::UpVector, Road.GetUnitAxis(EAxis::X)) * 700.0;
			if (Minds->FindRoadPoint(Across, 1500.f, Other) && FVector::DotProduct(Other.GetUnitAxis(EAxis::X), Ahead) > 0.0)
			{
				Road = Other;
			}
		}
		Spawn.Transform = Road;
		APawn* Car = Minds->SpawnDrivenVehicle(Model, Road, Spawn);
		APawn* Driver = Car ? FindBodyInWorld(Person.Id) : nullptr;
		if (!Driver)
		{
			// No driver, no trip by car: go on foot the next time.
			if (Car)
			{
				Car->Destroy();
			}
			Resident.Motion = EBCMotion::Walking;
			return;
		}
		Resident.Car = Car;
		Resident.Body = Driver;
		Protect(Resident);
		SetMode(Resident, EBCBodyMode::Riding);
		Minds->DriveTo(Car, DoorOf(Resident.At), nullptr, 1050.f, false);
		return;
	}

	FVector Place = Resident.Position;
	if (!(Resident.bTargetInside && Resident.Motion == EBCMotion::There) && !Ground(Place))
	{
		// The ground has not been loaded here yet.
		return;
	}
	const FVector Facing = Resident.Motion != EBCMotion::There && Resident.Route.IsValidIndex(Resident.Waypoint) ? Resident.Route[Resident.Waypoint] - Resident.Position : FVector::ZeroVector;
	Spawn.Transform = FTransform(FRotator(0.0, Facing.IsNearlyZero() ? Resident.TargetYaw : Facing.Rotation().Yaw, 0.0), Place);
	APawn* Body = Minds->SpawnNPC(Spawn);
	if (!Body)
	{
		return;
	}
	Resident.Body = Body;
	Protect(Resident);
	Resident.Fails = 0;
	Resident.NextTry = 0.0;
	Resident.bWalking = false;
	SetMode(Resident, Resident.Motion == EBCMotion::There ? EBCBodyMode::Busy : EBCBodyMode::Moving);
	ReserveSpot(Resident);
	if (Resident.Do == DoSleep && Resident.Motion == EBCMotion::There)
	{
		// There is somebody in the house.
		Resident.AwakeUntil = Now() + 0.6f;
		SayAloud(Resident, Line(Resident, TEXT("night")));
	}
}

void UBCLifeSubsystem::Release(FBCResidentState& Resident)
{
	APawn* Body = Resident.Body.Get();
	APawn* Car = Resident.Car.Get();
	++Resident.MoveSerial;
	Resident.bWalking = false;
	if (Body)
	{
		Resident.Position = Body->GetActorLocation() - FVector(0.0, 0.0, BodyHeight);
		if (Resident.Mode == EBCBodyMode::Riding && Car)
		{
			if (IBCAIService* Minds = AI())
			{
				Minds->StopDriving(Car);
			}
			if (IBCAIPerson* Person = Cast<IBCAIPerson>(Body))
			{
				Person->SetVehicle(nullptr, INDEX_NONE);
			}
			Car->Destroy();
			Resident.Car.Reset();
		}
		Body->Destroy();
	}
	Resident.Body.Reset();
	Resident.Mode = EBCBodyMode::Settling;
	// Go on from here in the abstract.
	const double Left = FVector::Dist(Resident.Position, Resident.Target);
	if (Left > 200.0)
	{
		Resident.PlanKey = -1;
		Resident.Motion = EBCMotion::Walking;
		Resident.Route = { Resident.Position, Resident.Target };
		Resident.RouteLength = static_cast<float>(Left);
		Resident.RouteDone = 0.f;
		Resident.RouteSpeed = Resident.RouteLength / FMath::Max(0.02f, UBCLifeSettings::Get().AbstractTripHours * 0.5f);
	}
	else
	{
		Resident.Motion = EBCMotion::There;
		Resident.Position = Resident.Target;
	}
}

void UBCLifeSubsystem::ReserveSpot(const FBCResidentState& Resident) const
{
	UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	if (!Buildings || !Resident.bTargetInside || !Resident.Body.IsValid())
	{
		return;
	}
	for (const TCHAR* Kind : { TEXT("seat"), TEXT("work"), TEXT("bed"), TEXT("stove"), TEXT("stand") })
	{
		FBCBuildingMarker Marker;
		if (Buildings->FindNearestMarker(Resident.Target, FName(Kind), 80.f, Marker))
		{
			// Freed by itself when the body goes.
			Buildings->ReserveMarker(Marker.Id, Resident.Body.Get());
			return;
		}
	}
}

void UBCLifeSubsystem::SetMode(FBCResidentState& Resident, EBCBodyMode Mode)
{
	if (Resident.Mode != Mode)
	{
		Resident.Mode = Mode;
		Resident.ModeSince = Seconds();
	}
	if (Mode != EBCBodyMode::Moving)
	{
		// Whatever the last command still has to say is about something else.
		++Resident.MoveSerial;
		Resident.bWalking = false;
	}
	if (IBCAIPerson* Person = Cast<IBCAIPerson>(Resident.Body.Get()))
	{
		// What the day says they do is what one sees them do.
		Person->ShowAct(Mode == EBCBodyMode::Busy ? Resident.Do : NAME_None);
	}
}

void UBCLifeSubsystem::StepBody(FBCResidentState& Resident)
{
	APawn* Body = Resident.Body.Get();
	IBCAIPerson* Person = Cast<IBCAIPerson>(Body);
	if (!Person || !Person->IsAliveAndUp())
	{
		return;
	}
	if (IBCCombatantInterface* Wounded = Resident.Data->bEssential && Resident.Fate == EBCFate::Hurt ? IBCCombatantInterface::Get(Body) : nullptr)
	{
		// On their feet again: from here on they can be hurt like before, and fall again like before.
		Wounded->SetDamageTakenScale(TEXT("life_wounded"), 1.f);
	}
	const double Time = Seconds();
	const EBCAIBehavior Behavior = Person->GetBehavior();
	const IBCAITarget* Seen = Cast<IBCAITarget>(Body);
	APawn* InCar = Seen ? Seen->GetCurrentVehicle() : nullptr;

	if (Resident.Mode == EBCBodyMode::Riding)
	{
		APawn* Car = Resident.Car.Get();
		if (!Car || !InCar)
		{
			// Pulled out, or the car is gone.
			Resident.Car.Reset();
			SetMode(Resident, EBCBodyMode::Scared);
			return;
		}
		const double Left = FVector::Dist2D(Car->GetActorLocation(), DoorOf(Resident.At));
		if (Left < 2200.0 || Time - Resident.ModeSince > 240.0)
		{
			if (Car->GetVelocity().Size() > 250.0 && Time - Resident.ModeSince < 260.0)
			{
				return;
			}
			if (IBCAIService* Minds = AI())
			{
				Minds->StopDriving(Car);
			}
			Person->SetVehicle(nullptr, INDEX_NONE);
			Resident.Route = { Body->GetActorLocation() - FVector(0.0, 0.0, BodyHeight), DoorOf(Resident.At), Resident.Target };
			Resident.Waypoint = 1;
			Resident.Fails = 0;
			SetMode(Resident, EBCBodyMode::Moving);
		}
		return;
	}
	if (Resident.Mode == EBCBodyMode::Talking)
	{
		return;
	}
	if (!IsCalm(Behavior))
	{
		SetMode(Resident, EBCBodyMode::Scared);
		Resident.ModeSince = Time;
		return;
	}
	if (Resident.Mode == EBCBodyMode::Scared)
	{
		if (Time - Resident.ModeSince < 14.0)
		{
			return;
		}
		if (BCTestMap::IsTownGame(GetWorld()) && !Resident.At.IsNone() && FVector::DistSquared2D(Resident.Position, Resident.Target) > FMath::Square(1500.0) && !IsWatched(Resident.Position, 1500.f))
		{
			// Ran off, and nobody sees them now: back at their place without the long walk, or the counter stays empty for two minutes. Embody waits until nobody looks there either.
			Release(Resident);
			Resident.Position = Resident.Target;
			Resident.Motion = EBCMotion::There;
			Resident.NextTry = Time + 5.0;
			return;
		}
		SetMode(Resident, EBCBodyMode::Settling);
	}
	if (Resident.Mode == EBCBodyMode::Settling || (Resident.Mode == EBCBodyMode::Busy && FVector::DistSquared2D(Resident.Position, Resident.Target) > FMath::Square(700.0) && Time - Resident.ModeSince > 20.0))
	{
		if (FVector::DistSquared2D(Resident.Position, Resident.Target) > FMath::Square(6000.0))
		{
			// Far from it: planned anew, along the roads.
			Resident.PlanKey = -1;
			Resident.Mode = EBCBodyMode::Settling;
			return;
		}
		// Back to where the day wants them.
		Resident.Route = { Resident.Position, Resident.Target };
		if (Resident.bTargetInside && FVector::DistSquared2D(Resident.Position, Resident.Target) > FMath::Square(1200.0))
		{
			Resident.Route.Insert(DoorOf(Resident.At), 1);
		}
		Resident.Waypoint = 1;
		Resident.Fails = 0;
		SetMode(Resident, EBCBodyMode::Moving);
	}
	if (Resident.Mode == EBCBodyMode::Moving)
	{
		// The next corner is given a little before this one, so that nobody stops at each of them.
		if (Resident.bWalking && Resident.Waypoint < Resident.Route.Num() - 1 && !(BringsKey(Resident) && Resident.Waypoint == Resident.Route.Num() - 2) && FVector::DistSquared2D(Resident.Position, Resident.Route[Resident.Waypoint]) < FMath::Square(260.0))
		{
			++Resident.Waypoint;
			Resident.Fails = 0;
			Resident.bWalking = false;
		}
		if (!Resident.bWalking && Time > Resident.NextTry)
		{
			WalkOn(Resident);
		}
	}
}

bool UBCLifeSubsystem::BringsKey(const FBCResidentState& Resident) const
{
	const double Total = Now();
	const double Hour = FMath::Fmod(Total, 24.0);
	return Resident.bTargetInside && Hour > 5.0 && Hour < 11.0 && Resident.KeyDay != FMath::FloorToInt32(Total / 24.0) && Resident.At == Resident.Data->Life.Work.GetId();
}

void UBCLifeSubsystem::WalkOn(FBCResidentState& Resident)
{
	APawn* Body = Resident.Body.Get();
	IBCAIPerson* Person = Cast<IBCAIPerson>(Body);
	if (!Person)
	{
		return;
	}
	const bool bLast = !Resident.Route.IsValidIndex(Resident.Waypoint);
	if (!bLast && Resident.Fails >= 3 && !IsWatched(Resident.Position, 2500.f) && !IsWatched(Resident.Route[Resident.Waypoint], 2500.f))
	{
		// A locked door or a gap in the paths, and nobody is looking.
		if (Body->TeleportTo(Resident.Route[Resident.Waypoint] + FVector(0.0, 0.0, BodyHeight), Body->GetActorRotation()))
		{
			++Resident.Waypoint;
			Resident.Fails = 0;
			return;
		}
	}
	if (bLast || Resident.Fails >= 6)
	{
		SetMode(Resident, EBCBodyMode::Busy);
		Resident.Motion = EBCMotion::There;
		// Released people look after themselves: they work at the spot they stand on, find a chair, and run from guns.
		Person->ReleaseCommand();
		Person->ShowAct(Resident.Do);
		if (bLast)
		{
			Body->SetActorRotation(FRotator(0.0, Resident.TargetYaw, 0.0));
			// Otherwise a keeper turns round again to where he looked when he was made, on the way here, and has his back to the customers.
			Person->SetPostYaw(Resident.TargetYaw);
		}
		return;
	}
	if (BringsKey(Resident) && Resident.Waypoint == Resident.Route.Num() - 1 && FVector::DistSquared2D(Resident.Position, DoorOf(Resident.At)) < FMath::Square(200.0))
	{
		Resident.KeyDay = FMath::FloorToInt32(Now() / 24.0);
		Person->ReleaseCommand();
		Body->SetActorRotation(FRotator(0.0, (Resident.Route.Last() - Resident.Position).Rotation().Yaw, 0.0));
		Person->ShowAct(TEXT("unlock"));
		Resident.NextTry = Seconds() + 2.7;
		return;
	}
	const uint32 Serial = ++Resident.MoveSerial;
	const FName Id = Resident.Data->Id;
	Resident.bWalking = true;
	const TWeakObjectPtr<UBCLifeSubsystem> Weak(this);
	Person->CommandMove(Resident.Route[Resident.Waypoint], false, [Weak, Id, Serial](bool bArrived)
	{
		UBCLifeSubsystem* Life = Weak.Get();
		FBCResidentState* Walker = Life ? Life->Find(Id) : nullptr;
		if (!Walker || Walker->MoveSerial != Serial)
		{
			return;
		}
		Walker->bWalking = false;
		if (bArrived)
		{
			++Walker->Waypoint;
			Walker->Fails = 0;
		}
		else
		{
			++Walker->Fails;
			Walker->NextTry = Life->Seconds() + 1.5;
		}
	});
	// Shots on the way end the errand.
	Person->SetCommandSoft();
}

void UBCLifeSubsystem::Alarm(const FVector& Where, float Radius)
{
	if (Scenes.IsValid())
	{
		Scenes->Alarm(Where, Radius);
	}
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		IBCAIPerson* Person = Cast<IBCAIPerson>(Resident.Body.Get());
		if (!Person || !Resident.BorrowedBy.IsNone() || Resident.Mode == EBCBodyMode::Riding || FVector::DistSquared(Resident.Body->GetActorLocation(), Where) > FMath::Square(static_cast<double>(Radius)))
		{
			continue;
		}
		// A talk does not end by itself. Let go of them, and their own fear decides.
		if (Resident.Mode == EBCBodyMode::Moving || Resident.Mode == EBCBodyMode::Talking)
		{
			for (TPair<FName, FBCLifeDealings>& Pair : Dealings)
			{
				if (Pair.Value.Talk.Resident == Resident.Data->Id)
				{
					EndTalk(Pair.Key, false);
				}
			}
			SetMode(Resident, EBCBodyMode::Scared);
			Person->ReleaseCommand();
		}
		Resident.Mode = EBCBodyMode::Scared;
		Resident.ModeSince = Seconds();
	}
}

void UBCLifeSubsystem::Die(FBCResidentState& Resident, AActor* By)
{
	if (!Resident.IsAlive())
	{
		return;
	}
	if (Resident.Data->bEssential)
	{
		// The story needs them: badly hurt, and two days in bed.
		Resident.Fate = EBCFate::Hurt;
		Resident.FateUntil = Now() + 48.f;
		Resident.PlanKey = -1;
		return;
	}
	const FName Id = Resident.Data->Id;
	AActor* Body = Resident.Body.Get();
	Resident.Fate = EBCFate::Dead;
	Resident.AwayWhy = NAME_None;
	Resident.bAwayByMind = false;
	Resident.FateUntil = Now();
	Resident.BorrowedBy = NAME_None;
	// The body lies where it fell; BCAI clears it away.
	Resident.Body.Reset();
	Resident.Known.Reset();
	Resident.Seen.Reset();
	Tips.RemoveAll([Id](const FBCTip& Tip) { return Tip.Resident == Id; });
	const FBCResidentLife& Life = LifeOf(Resident);
	for (const FName Place : { Life.Work.GetId(), Life.Home.GetId() })
	{
		if (!Place.IsNone())
		{
			Places.FindOrAdd(Place).MourningUntil = Now() + 72.f;
		}
	}
	if (!Life.Work.GetId().IsNone() && KeeperOf(Life.Work.GetId()).IsNone())
	{
		FBCPlaceRecord& Record = Places.FindOrAdd(Life.Work.GetId());
		// Somebody else stands behind the counter then.
		Record.ShutUntil = FMath::Max(Record.ShutUntil, ShutUntilAfter(60.f));
		Record.KeeperDied = Now();
	}
	PublishDead();
	PublishPlaces();
	Raise(TEXT("BC.Event.Life.Died"), By, Body, Resident.Position, Id);
}

void UBCLifeSubsystem::Protect(FBCResidentState& Resident) const
{
	IBCCombatantInterface* Body = Resident.Data->bEssential ? IBCCombatantInterface::Get(Resident.Body.Get()) : nullptr;
	if (Body && Body->GetMaxHealth() < 1000.f)
	{
		// No single bullet or blast takes all of it. What an ordinary person dies of puts them on the ground: OnCombat.
		Body->SetMaxHealth(1000.f, true);
	}
}

void UBCLifeSubsystem::StepSingers()
{
	static const TSet<FName> Trades = { TEXT("sing"), TEXT("sax"), TEXT("play") };
	TArray<FString> Verses;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (!Resident.Body.IsValid() || Resident.Mode != EBCBodyMode::Busy || !Trades.Contains(Resident.Do) || Seconds() < NextVerse || NearestPlayer(Resident.Position) > 1800.f)
		{
			continue;
		}
		if (Verses.IsEmpty())
		{
			LegendState()->GetBallad(Verses);
		}
		if (Verses.IsEmpty())
		{
			return;
		}
		// One verse, a breath, and the next. Everybody in the room hears the same.
		SayAloud(Resident, Verses[VerseIndex % Verses.Num()].Replace(TEXT("\n"), TEXT(" / ")));
		VerseIndex = (VerseIndex + 1) % Verses.Num();
		NextVerse = Seconds() + (VerseIndex == 0 ? 240.0 : 14.0);
		return;
	}
}

void UBCLifeSubsystem::BringBack(FName Id)
{
	FBCResidentState* Resident = Find(Id);
	if (Resident && Resident->Fate == EBCFate::Dead)
	{
		// The body that lies there is no longer theirs.
		Resident->Fate = EBCFate::Fine;
		Resident->FateUntil = 0.f;
		Resident->BorrowedBy = NAME_None;
		Resident->Body.Reset();
		Resident->PlanKey = -1;
		PublishDead();
	}
}

void UBCLifeSubsystem::PublishDead()
{
	// Whoever has a successor is still dead.
	TArray<FName> Dead;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		if (Entry->Fate == EBCFate::Dead || Entry->Generation > 0)
		{
			Dead.Add(Entry->Data->Id);
		}
	}
	StateComponent->SetDead(Dead);
}

FString UBCLifeSubsystem::NameOf(const FBCResidentState& Resident) const
{
	return Resident.Generation > 0 && !Resident.StandName.IsEmpty() ? Resident.StandName : Resident.Data->Name;
}

FString UBCLifeSubsystem::SuccessorLine(FBCResidentState& Resident) const
{
	static const FName Hello(TEXT("successor"));
	if (!Resident.StandLine.IsEmpty() && !Resident.SaidAbout.Contains(Hello))
	{
		Resident.SaidAbout.Add(Hello);
		return Resident.StandLine;
	}
	// Nothing of what the dead one used to say.
	static const TCHAR* const Lines[] = { TEXT("I'm new here, so I'm still learning where everything is."), TEXT("I just took over this place. What can I get you?"), TEXT("That's the old owner's hat on the hook. I don't want to move it."), TEXT("People tell me they did things differently here before. I'm doing my best."), TEXT("Hello. I'm new here. How can I help you?") };
	Resident.LastLine = (Resident.LastLine + 1 + UE_ARRAY_COUNT(Lines)) % UE_ARRAY_COUNT(Lines);
	return Lines[Resident.LastLine];
}

void UBCLifeSubsystem::StepSuccessors()
{
	const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
	bool bChanged = false;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		FBCStandIn Next;
		if (!Ripples || Resident.Fate != EBCFate::Dead || !Ripples->GetStandIn(Resident.Data->Id, Next) || !Next.bHere || Next.Generation <= Resident.Generation)
		{
			continue;
		}
		// Another person, who has never seen any of them.
		Resident.Generation = Next.Generation;
		Resident.StandName = Next.Name;
		Resident.StandLine = Next.Line;
		Resident.StandSeed = Next.Seed;
		Resident.Fate = EBCFate::Fine;
		Resident.FateUntil = 0.f;
		Resident.Opinion.Reset();
		Resident.Known.Reset();
		Resident.Seen.Reset();
		Resident.Met.Reset();
		Resident.SaidAbout.Reset();
		Resident.SilentUntil = 0.f;
		Resident.Favour = EBCFavourStage::Done;
		Resident.FavourBy = NAME_None;
		Resident.LastLine = INDEX_NONE;
		Resident.Body.Reset();
		Resident.PlanKey = -1;
		bChanged = true;
	}
	if (bChanged)
	{
		PublishDead();
	}
}

// ---------------------------------------------------------------- lent to missions

bool UBCLifeSubsystem::SetAway(FName Id, float Hours, FName Why, bool bByMind)
{
	FBCResidentState* Resident = Find(Id);
	if (!Resident || Resident->Fate == EBCFate::Dead)
	{
		return false;
	}
	if (Hours < 0.f)
	{
		if (Resident->Fate == EBCFate::Away)
		{
			ComeBack(*Resident);
		}
		Resident->AwayWhy = NAME_None;
		Resident->PlanKey = -1;
		return true;
	}
	if (Resident->Data->bEssential)
	{
		return false;
	}
	Resident->AwayWhy = Why.IsNone() ? FName(TEXT("visit")) : Why;
	Resident->AwayFor = Hours;
	Resident->bAwayByMind = bByMind;
	Resident->PlanKey = -1;
	if (Resident->Fate == EBCFate::Away)
	{
		// Already gone: only the reason or the length is new.
		Resident->FateUntil = Hours > 0.f ? Now() + Hours : 0.f;
	}
	return true;
}

void UBCLifeSubsystem::GoAway(FBCResidentState& Resident)
{
	const FName Id = Resident.Data->Id;
	for (TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		if (Pair.Value.Talk.Resident == Id)
		{
			EndTalk(Pair.Key, false);
		}
	}
	if (Resident.Body.IsValid())
	{
		Release(Resident);
	}
	const FName Work = LifeOf(Resident).Work.GetId();
	Resident.Fate = EBCFate::Away;
	Resident.FateUntil = Resident.AwayFor > 0.f ? Now() + Resident.AwayFor : 0.f;
	Resident.Motion = EBCMotion::There;
	Resident.Route.Reset();
	Resident.bTargetInside = false;
	Tips.RemoveAll([Id](const FBCTip& Tip) { return Tip.Resident == Id; });
	if (!Work.IsNone() && KeeperOf(Work).IsNone())
	{
		// A day with a card in the door, and then somebody has been found who can work the till.
		FBCPlaceRecord& Record = Places.FindOrAdd(Work);
		Record.ShutUntil = FMath::Max(Record.ShutUntil, Now() + (Resident.AwayWhy == TEXT("visit") ? 4.f : 24.f));
		Record.KeeperDied = Now();
		PublishPlaces();
	}
	const IBCMindInterface* Minds = IBCMindInterface::Get(this);
	FBCMindView Mind;
	const bool bCrook = Minds && Minds->GetMind(Id, Mind) && Mind.bCrook;
	PrintAway(Resident, Resident.AwayWhy == TEXT("jail") ? (bCrook ? TEXT("crook") : TEXT("jail")) : Resident.AwayWhy == TEXT("left") ? TEXT("left") : TEXT("visit"));
}

void UBCLifeSubsystem::ComeBack(FBCResidentState& Resident)
{
	const FName Why = Resident.AwayWhy;
	Resident.Fate = EBCFate::Fine;
	Resident.FateUntil = 0.f;
	Resident.AwayWhy = NAME_None;
	Resident.bAwayByMind = false;
	Resident.At = NAME_None;
	Resident.PlanKey = -1;
	Resident.Seen.Reset();
	const FName Work = LifeOf(Resident).Work.GetId();
	FBCPlaceRecord* Record = Work.IsNone() ? nullptr : Places.Find(Work);
	if (Record && Record->KeeperDied > 0.f)
	{
		// Unless the other one behind that counter is dead: then the shop had a new keeper before, and has one still.
		const bool bOther = People.ContainsByPredicate([&](const TSharedPtr<FBCResidentState>& Other) { return Other.Get() != &Resident && !Other->IsAlive() && LifeOf(*Other).Work.GetId() == Work; });
		Record->KeeperDied = bOther ? Record->KeeperDied : 0.f;
		PublishPlaces();
	}
	if (Why != TEXT("visit"))
	{
		PrintAway(Resident, Why == TEXT("jail") ? TEXT("released") : TEXT("back"));
	}
}

void UBCLifeSubsystem::PrintAway(const FBCResidentState& Resident, const TCHAR* What)
{
	const FString Name = NameOf(Resident);
	for (const TPair<int32, FBCLifeFact>& Pair : Facts)
	{
		const FBCPublicFact& Told = Pair.Value.Public;
		if (Told.Deed == EBCDeed::Story && Now() - Told.Hours < 48.f && (Told.Headline.Contains(Name) || Told.Body.Contains(Name)))
		{
			return;
		}
	}
	FString Headline;
	FString Body;
	if (!LegendState() || !LegendState()->GetBook().Pick(FString(TEXT("away/")) + What, BCLife::HashName(Resident.Data->Id)).Split(TEXT("\n"), &Headline, &Body))
	{
		return;
	}
	const FBCResidentLife& Life = LifeOf(Resident);
	FString Place = BCLife::PlaceText(this, Life.Work.GetId().IsNone() ? Life.Home.GetId() : Life.Work.GetId());
	Place = Place.IsEmpty() ? FString(TEXT("this town")) : Place;
	const BCLife::EVoice Voice = Resident.Data->bFemale ? BCLife::EVoice::She : BCLife::EVoice::He;
	BCLife::Speak(Headline, Voice);
	BCLife::Speak(Body, Voice);
	BCLegend::Put(Headline, TEXT("{who}"), Name.ToUpper());
	BCLegend::Put(Body, TEXT("{who}"), Name);
	BCLegend::Put(Body, TEXT("{place}"), Place);
	Publish(Headline, Body, BCLife::PaperTownAt(this, DoorOf(Life.Home.GetId())), 28);
}

void UBCLifeSubsystem::StepAway()
{
	const float Time = Now();
	const IBCMindInterface* Minds = IBCMindInterface::Get(this);
	static const FName Jail(TEXT("jail"));
	static const FName Gone(TEXT("gone"));
	static const FName Free(TEXT("free"));
	// Twelve minds a second: everybody within ten seconds.
	for (int32 Turn = 0; Minds && Turn < FMath::Min(12, People.Num()); ++Turn)
	{
		AwayLook = (AwayLook + 1) % People.Num();
		FBCResidentState& Resident = *People[AwayLook];
		FBCMindView Mind;
		if (Resident.Fate == EBCFate::Dead || !IsHere(Resident) || !Minds->GetMind(Resident.Data->Id, Mind))
		{
			continue;
		}
		if ((Mind.State == Jail || Mind.State == Gone) && Resident.AwayWhy.IsNone())
		{
			SetAway(Resident.Data->Id, 0.f, Mind.State == Jail ? Jail : FName(TEXT("left")), true);
		}
		else if (Mind.State == Free && Resident.bAwayByMind && !Resident.AwayWhy.IsNone())
		{
			SetAway(Resident.Data->Id, -1.f, NAME_None);
		}
	}
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (Resident.Fate == EBCFate::Away)
		{
			if (Resident.FateUntil > 0.f && Resident.FateUntil < Time)
			{
				ComeBack(Resident);
			}
			continue;
		}
		if (Resident.AwayWhy.IsNone() || Resident.Fate == EBCFate::Dead || !Resident.BorrowedBy.IsNone())
		{
			continue;
		}
		bool bHides = false;
		for (const TPair<FName, FBCLifeDealings>& Pair : Dealings)
		{
			// Not with somebody behind the flour sacks.
			bHides |= Pair.Value.HiddenBy == Resident.Data->Id;
		}
		if (!bHides && (!Resident.Body.IsValid() || !IsWatched(Resident.Body->GetActorLocation(), 3000.f)))
		{
			GoAway(Resident);
		}
	}
}

APawn* UBCLifeSubsystem::Borrow(FName Id, FName Reason, const FTransform& At)
{
	FBCResidentState* Resident = Find(Id);
	IBCAIService* Minds = AI();
	if (!Resident || !Resident->IsAlive() || !Minds || Reason.IsNone() || (!Resident->BorrowedBy.IsNone() && Resident->BorrowedBy != Reason))
	{
		return nullptr;
	}
	for (TPair<FName, FBCLifeDealings>& Pair : Dealings)
	{
		if (Pair.Value.Talk.Resident == Id)
		{
			EndTalk(Pair.Key, false);
		}
	}
	if (!Resident->Body.IsValid())
	{
		Resident->Body = FindBodyInWorld(Id);
	}
	if (Resident->Body.IsValid() && FVector::DistSquared(Resident->Body->GetActorLocation(), At.GetLocation()) > FMath::Square(6000.0) && !IsWatched(Resident->Body->GetActorLocation(), 2000.f))
	{
		// Too far off to walk to the scene, and nobody sees them go.
		Release(*Resident);
	}
	if (!Resident->Body.IsValid())
	{
		Resident->Motion = EBCMotion::There;
		Resident->Position = At.GetLocation();
		Resident->Target = At.GetLocation();
		Resident->TargetYaw = static_cast<float>(At.Rotator().Yaw);
		const bool bWasInside = Resident->bTargetInside;
		// The mission has chosen the spot; it may be indoors.
		Resident->bTargetInside = true;
		Embody(*Resident);
		Resident->bTargetInside = bWasInside;
	}
	if (!Resident->Body.IsValid())
	{
		return nullptr;
	}
	SetMode(*Resident, EBCBodyMode::Settling);
	if (IBCAIPerson* Person = Cast<IBCAIPerson>(Resident->Body.Get()))
	{
		Person->ReleaseCommand();
	}
	Resident->BorrowedBy = Reason;
	return Resident->Body.Get();
}

void UBCLifeSubsystem::Return(FName Id, FName Reason)
{
	FBCResidentState* Resident = Find(Id);
	if (!Resident || Resident->BorrowedBy != Reason)
	{
		return;
	}
	Resident->BorrowedBy = NAME_None;
	Resident->PlanKey = -1;
	if (IBCAIPerson* Person = Cast<IBCAIPerson>(Resident->Body.Get()))
	{
		Person->ReleaseCommand();
		SetMode(*Resident, EBCBodyMode::Settling);
	}
}

bool UBCLifeSubsystem::Knock(FName Building, APawn* By)
{
	const FBCLifePlayer* Player = FindPlayer(By);
	if (!Player)
	{
		return false;
	}
	FBCResidentState* Best = nullptr;
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		FBCResidentState& Resident = *Entry;
		if (Resident.IsAlive() && Resident.BorrowedBy.IsNone() && Resident.At == Building && Resident.Motion == EBCMotion::There && LifeOf(Resident).Home.GetId() == Building
			&& (!Best || OpinionOf(Resident, Player->CastId) > OpinionOf(*Best, Player->CastId)))
		{
			Best = &Resident;
		}
	}
	if (!Best)
	{
		return false;
	}
	const bool bNight = Best->Do == DoSleep;
	Best->AwakeUntil = Now() + 0.75f;
	Best->PlanKey = -1;
	RoutesLeft = 1;
	if (OpinionOf(*Best, Player->CastId) < -30.f)
	{
		// A light goes on behind the curtain. Nobody opens, and somebody lifts the receiver.
		if (Player->Heat >= 1.f)
		{
			Best->Seen.Add(Player->CastId, FBCSighting{ Building, Player->Position, Now() });
			TryBetray(*Best, *Player, false);
		}
		return false;
	}
	if (!Best->Body.IsValid())
	{
		// Comes to the door from inside.
		Best->Position = DoorOf(Building);
		Best->Target = Best->Position;
		Best->TargetYaw = static_cast<float>((Player->Position - Best->Position).Rotation().Yaw);
		Best->bTargetInside = false;
		Best->Motion = EBCMotion::There;
		Embody(*Best);
	}
	if (Best->Body.IsValid())
	{
		SayAloud(*Best, bNight ? Line(*Best, TEXT("night")) : Greeting(*Best, *Player));
	}
	return true;
}

FName UBCLifeSubsystem::KeeperOf(FName Place) const
{
	for (const TSharedPtr<FBCResidentState>& Resident : People)
	{
		if (Resident->IsAlive() && LifeOf(*Resident).Work.GetId() == Place && IsHere(*Resident))
		{
			return Resident->Data->Id;
		}
	}
	return NAME_None;
}

FString UBCLifeSubsystem::Describe(FName Id) const
{
	const FBCResidentState* Resident = Find(Id);
	if (!Resident)
	{
		return FString::Printf(TEXT("%s: nobody of that name"), *Id.ToString());
	}
	const TCHAR* Fate = Resident->Fate == EBCFate::Dead ? TEXT("dead") : Resident->Fate == EBCFate::Hurt ? TEXT("hurt") : Resident->Fate == EBCFate::Away ? TEXT("away") : TEXT("well");
	const TCHAR* Motion = Resident->Motion == EBCMotion::There ? TEXT("there") : Resident->Motion == EBCMotion::Walking ? TEXT("walking") : TEXT("driving");
	return FString::Printf(TEXT("%s: %s, %s at %s (%s), body %s, mode %d, knows %d things, position %s"), *Id.ToString(), Fate, *Resident->Do.ToString(), *Resident->At.ToString(), Motion,
		Resident->Body.IsValid() ? *Resident->Body->GetName() : TEXT("none"), static_cast<int32>(Resident->Mode), Resident->Known.Num(), *Resident->Position.ToCompactString());
}
