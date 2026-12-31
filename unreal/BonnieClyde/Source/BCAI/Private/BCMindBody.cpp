#include "BCMindSubsystem.h"

#include "BCGameFramework.h"
#include "BCGangSubsystem.h"
#include "BCLaneGraph.h"
#include "BCMindUtil.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "TimerManager.h"

// Three levels of one mind. Far away: BCMind::FCore, hours and places. Within 450 m of a player: the same trip, along the real road. Within 140 m: a body that walks it and does the thing.
// The plan is always the core's. A body never decides anything; it holds the clock back (FCore::Hold) while it is on its way, and hands over (FCore::Hurry) when it is done.

namespace
{
	constexpr double EmbodyRadius = 14000.0;
	constexpr double ReleaseRadius = 17500.0;
	constexpr double RoadRadius = 45000.0;
	constexpr int32 MostBodies = 22;
	const FName Lent(TEXT("mind"));

	bool IsShaken(EBCAIBehavior Behavior)
	{
		return Behavior == EBCAIBehavior::Flee || Behavior == EBCAIBehavior::Cower || Behavior == EBCAIBehavior::Surrender || Behavior == EBCAIBehavior::Held || Behavior == EBCAIBehavior::Combat || Behavior == EBCAIBehavior::Down;
	}
}

FVector UBCMindSubsystem::Position(const BCMind::FMind& Mind)
{
	const double Now = Core.GetNow();
	double X = 0.0;
	double Z = 0.0;
	Core.Where(Mind, Now, X, Z);
	const FVector Straight(-Z * 100.0, X * 100.0, 0.0);
	if (Now >= Mind.Arrive || Mind.Arrive <= Mind.Start || NearestPlayer(Straight) > RoadRadius)
	{
		return Straight;
	}
	// On the way and not far from somebody: the same share of the way, but along the road.
	FRoad& Road = Roads.FindOrAdd(Mind.Id);
	if (Road.Start != Mind.Start)
	{
		if (RoutesLeft <= 0)
		{
			return Straight;
		}
		--RoutesLeft;
		Road.Start = Mind.Start;
		Road.Points.Reset();
		Road.Length = 0.0;
		const FVector From(-Mind.FromZ * 100.0, Mind.FromX * 100.0, 0.0);
		const FVector To(-Mind.PZ * 100.0, Mind.PX * 100.0, 0.0);
		IBCAIService* People = IBCAIService::Get(this);
		if (!People || !People->FindRoadRoute(From, To, Road.Points))
		{
			Road.Points = {From, To};
		}
		for (int32 Index = 1; Index < Road.Points.Num(); ++Index)
		{
			Road.Length += FVector::Dist2D(Road.Points[Index - 1], Road.Points[Index]);
		}
	}
	double Left = Road.Length * (Now - Mind.Start) / (Mind.Arrive - Mind.Start);
	for (int32 Index = 1; Index < Road.Points.Num(); ++Index)
	{
		const double Piece = FVector::Dist2D(Road.Points[Index - 1], Road.Points[Index]);
		if (Left <= Piece)
		{
			return FMath::Lerp(Road.Points[Index - 1], Road.Points[Index], Piece > 0.0 ? Left / Piece : 0.0);
		}
		Left -= Piece;
	}
	return Road.Points.Num() ? Road.Points.Last() : Straight;
}

FVector UBCMindSubsystem::SpotAt(const BCMind::FMind& Mind, const BCMind::FMethod* Doing, int32 Place, float& OutYaw) const
{
	OutYaw = 0.f;
	if (Place < 0)
	{
		return FVector(-Mind.Z * 100.0, Mind.X * 100.0, 0.0);
	}
	const FVector Middle = PlacePosition(Place);
	const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	const FBCBuildingInfo* Building = Buildings ? Buildings->FindBuilding(Core.GetPlaces()[Place].Id) : nullptr;
	if (!Building)
	{
		return Middle + FRotator(0.0, Mind.Seed % 360u, 0.0).Vector() * 500.0;
	}
	const FName Look = Doing ? Doing->Look : FName();
	const FVector Door = Building->Entrance.GetLocation();
	const FVector Out = -Building->Entrance.GetUnitAxis(EAxis::X);
	const FVector Along = FVector::CrossProduct(FVector::UpVector, Out);
	const double Side = (Mind.Seed & 1u) ? 1.0 : -1.0;
	OutYaw = static_cast<float>((-Out).Rotation().Yaw);
	if (Look == TEXT("watch") || Look == TEXT("sneak"))
	{
		// Across the street, where one can see the door.
		return Door + Out * 1100.0 + Along * Side * 350.0;
	}
	if (Look == TEXT("rob") || Look == TEXT("count") || Look == TEXT("buy") || Look == TEXT("write") || Look == TEXT("drink") || Look == TEXT("sing"))
	{
		// Where customers stand, when the building knows such a spot.
		TArray<FBCBuildingMarker> Markers;
		Buildings->GetMarkers(Core.GetPlaces()[Place].Id, TEXT("stand"), Markers);
		if (Markers.Num() && Building->bEnterable)
		{
			const FTransform& Spot = Markers[Mind.Seed % static_cast<uint32>(Markers.Num())].Transform;
			OutYaw = static_cast<float>(Spot.Rotator().Yaw);
			return Spot.GetLocation();
		}
	}
	return Door + Out * 220.0 + Along * Side * (160.0 + Mind.Seed % 180u);
}

void UBCMindSubsystem::StepBodies()
{
	const double Now = Core.GetNow();
	// ---- those who have one
	for (int32 Index = Bodies.Num() - 1; Index >= 0; --Index)
	{
		FBCMindBody& Body = Bodies[Index];
		const BCMind::FMind* Mind = Core.Find(Body.Mind);
		const ABCNPCCharacter* Person = Body.Body.Get();
		const bool bOver = !Mind || !Person || Mind->State != BCMind::EState::Free || !Person->IsAliveAndUp();
		// A lent resident goes back when the errand is over.
		const bool bErrandOver = Body.bLent && Mind && !Core.DoingNow(*Mind) && Body.Phase != FBCMindBody::EPhase::Talking;
		if (bOver || bErrandOver || (NearestPlayer(Person->GetActorLocation()) > ReleaseRadius && !IsWatched(Person->GetActorLocation(), 5000.f, Person, Body.Car.Get())))
		{
			LetGo(Body);
			Bodies.RemoveAt(Index);
			continue;
		}
		StepBody(Body, *Mind);
	}
	// ---- those who need one: one new body a step
	if (Bodies.Num() < MostBodies)
	{
		const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
		const BCMind::FMind* Best = nullptr;
		double Nearest = EmbodyRadius;
		FVector Where = FVector::ZeroVector;
		for (const TUniquePtr<BCMind::FMind>& Entry : Core.GetMinds())
		{
			const BCMind::FMind& Mind = *Entry;
			// Strangers out of the crowd have their body in the crowd; residents are shown by BCLife except on errands of their own.
			if (Mind.State != BCMind::EState::Free || Mind.Made == 2 || Mind.Made == 3 || (Mind.bResident && (!Core.DoingNow(Mind) || (Core.DoingNow(Mind)->Gives.T == BCMind::EWant::Cash && Core.DoingNow(Mind)->Wrong <= 0.0) || Mind.At < 0 || Mind.At == Mind.Job)))
			{
				continue;
			}
			// At home behind a closed door there is nobody to see.
			if (Mind.At < 0 && Now >= Mind.Arrive)
			{
				continue;
			}
			const double Distance = NearestPlayer(Position(Mind));
			if (Distance < Nearest && !Bodies.ContainsByPredicate([&Mind](const FBCMindBody& Body) { return Body.Mind == Mind.Id; }))
			{
				Nearest = Distance;
				Best = &Mind;
				Where = Position(Mind);
			}
		}
		if (Best && People && People->HasRoom())
		{
			Embody(*Best, Where);
		}
	}
	Police();
}

void UBCMindSubsystem::Embody(const BCMind::FMind& Mind, const FVector& Where)
{
	IBCAIService* People = IBCAIService::Get(this);
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const BCMind::FMethod* Doing = Core.DoingNow(Mind);
	const bool bThere = Core.GetNow() >= Mind.Arrive;
	float Yaw = 0.f;
	FVector At = bThere ? SpotAt(Mind, Doing, Mind.At, Yaw) : Where;
	if (!People || IsWatched(At, 9000.f))
	{
		return;
	}
	if (!bThere && Graph && !Graph->SnapToGround(At))
	{
		return;
	}
	FBCMindBody New;
	New.Mind = Mind.Id;
	New.Since = Seconds();
	New.Phase = FBCMindBody::EPhase::Walking;
	if (Mind.bResident)
	{
		IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		New.Body = Life ? Cast<ABCNPCCharacter>(Life->BorrowResident(Mind.Id, Lent, FTransform(FRotator(0.0, Yaw, 0.0), At))) : nullptr;
		New.bLent = true;
	}
	else
	{
		if (const UBCPeopleSubsystem* Crowd = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
		{
			// One instance, ever.
			New.Body = Crowd->FindById(Mind.Id);
			Leavers.RemoveAll([&New](const FLeaver& Leaver) { return Leaver.Person == New.Body; });
		}
		if (!New.Body.IsValid())
		{
			const bool bCrook = Mind.Side == BCMind::ESide::Crook;
			FBCAISpawn Spawn;
			Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), At);
			Spawn.Id = Mind.Id;
			Spawn.Name = Mind.Name;
			Spawn.Age = static_cast<float>(Mind.Age);
			Spawn.Seed = static_cast<int32>(Mind.Seed & 0x7FFFFFFF);
			Spawn.Look = Mind.Look == TEXT("drifter") || Mind.Look == TEXT("hobo") ? FName(TEXT("worker")) : Mind.Look;
			Spawn.Faction = bCrook && Mind.Heat > 1.0 ? EBCAIFaction::Criminal : EBCAIFaction::Civilian;
			Spawn.Weapon = !(Mind.Has & BCMind::Gun) ? FName(NAME_None) : !bCrook && Mind.Look == TEXT("farmer") ? FName(TEXT("lever_rifle")) : FName(TEXT("revolver"));
			Spawn.Bravery = static_cast<float>(Mind.T[BCMind::Nerve]);
			Spawn.Skill = static_cast<float>(Mind.S[BCMind::Guns]) * 0.8f;
			Spawn.bPersistent = true;
			const bool bDriving = !bThere && (Mind.Has & (BCMind::Car | BCMind::Motor | BCMind::Truck)) && FVector::Dist2D(FVector(-Mind.FromZ, Mind.FromX, 0.0), FVector(-Mind.PZ, Mind.PX, 0.0)) > 320.0;
			FTransform Road;
			if (bDriving && People->FindRoadPoint(At, 4000.f, Road) && !IsWatched(Road.GetLocation(), 6000.f))
			{
				const FName Model = (Mind.Has & BCMind::Truck) ? TEXT("truck_moonshine") : (Mind.Has & BCMind::Motor) ? TEXT("chevrolet_confederate") : TEXT("ford_model_t");
				Spawn.Transform = Road;
				New.Car = People->SpawnDrivenVehicle(Model, Road, Spawn);
				const UBCPeopleSubsystem* Crowd = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
				New.Body = New.Car.IsValid() && Crowd ? Crowd->FindById(Mind.Id) : nullptr;
				if (New.Body.IsValid())
				{
					New.Phase = FBCMindBody::EPhase::Driving;
					People->DriveTo(New.Car.Get(), Mind.At >= 0 ? PlacePosition(Mind.At) : FVector(-Mind.Z * 100.0, Mind.X * 100.0, 0.0), nullptr, 1050.f, false);
				}
				else if (New.Car.IsValid())
				{
					New.Car->Destroy();
				}
			}
			if (!New.Body.IsValid())
			{
				Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), At);
				New.Body = Cast<ABCNPCCharacter>(People->SpawnNPC(Spawn));
			}
		}
	}
	if (New.Body.IsValid())
	{
		Core.SetLive(Mind.Id, true);
		New.NextMurmur = Seconds() + 6.0 + Mind.Seed % 9u;
		Bodies.Add(New);
	}
}

void UBCMindSubsystem::LetGo(FBCMindBody& Body, bool bNow)
{
	Core.SetLive(Body.Mind, false);
	ABCNPCCharacter* Person = Body.Body.Get();
	if (Body.bLent)
	{
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			Life->ReturnResident(Body.Mind, Lent);
		}
		return;
	}
	if (Person && Person->IsAliveAndUp() && !Person->GetHeldBy() && Person->GetFaction() != EBCAIFaction::Gang)
	{
		if (!bNow && IsWatched(Person->GetActorLocation(), 2500.f, Person, Body.Car.Get()))
		{
			StartLeaving(Person, Body.Car.Get());
			return;
		}
		if (Body.Car.IsValid() && Person->GetRide() == Body.Car.Get())
		{
			Person->SetVehicle(nullptr, INDEX_NONE);
			Body.Car->Destroy();
		}
		Person->Destroy();
	}
}

void UBCMindSubsystem::Go(FBCMindBody& Body, const FVector& To, bool bRun)
{
	const ABCNPCCharacter* Person = Body.Body.Get();
	Body.Route.Reset();
	Body.Waypoint = 0;
	Body.Fails = 0;
	Body.bMoving = false;
	const FVector From = Person ? Person->GetActorLocation() : To;
	IBCAIService* People = IBCAIService::Get(this);
	TArray<FVector> Road;
	if (People && FVector::DistSquared2D(From, To) > FMath::Square(4000.0) && People->FindRoadRoute(From, To, Road))
	{
		// Corners 28 m apart: navigation exists only around people.
		FVector Last = From;
		for (const FVector& Point : Road)
		{
			if (FVector::DistSquared2D(Last, Point) > FMath::Square(2800.0) && FVector::DistSquared2D(Point, To) > FMath::Square(1500.0))
			{
				// Beside the carriageway.
				const FVector Way = (Point - Last).GetSafeNormal2D();
				Body.Route.Add(Point + FVector(-Way.Y, Way.X, 0.0) * 420.0);
				Last = Point;
			}
		}
	}
	Body.Route.Add(To);
	WalkOn(Body, bRun);
}

void UBCMindSubsystem::WalkOn(FBCMindBody& Body, bool bRun)
{
	ABCNPCCharacter* Person = Body.Body.Get();
	if (!Person || !Body.Route.IsValidIndex(Body.Waypoint))
	{
		return;
	}
	FVector To = Body.Route[Body.Waypoint];
	if (To.Z == 0.0)
	{
		To.Z = Person->GetActorLocation().Z;
		if (const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>())
		{
			Graph->SnapToGround(To);
		}
	}
	const uint32 Serial = ++Body.Serial;
	const FName Id = Body.Mind;
	Body.bMoving = true;
	const TWeakObjectPtr<UBCMindSubsystem> Weak(this);
	Person->CommandMove(To, bRun, [Weak, Id, Serial](bool bArrived)
	{
		UBCMindSubsystem* Minds = Weak.Get();
		FBCMindBody* Walker = Minds ? Minds->FindBody(Id) : nullptr;
		if (Walker && Walker->Serial == Serial)
		{
			Walker->bMoving = false;
			Walker->Fails = bArrived ? 0 : Walker->Fails + 1;
			Walker->Waypoint += bArrived || Walker->Fails > 3 ? 1 : 0;
		}
	});
	// Shots on the way end the errand.
	Person->SetCommandSoft();
}

/** At the place: do what it looks like. */
void UBCMindSubsystem::Settle(FBCMindBody& Body, const BCMind::FMind& Mind)
{
	ABCNPCCharacter* Person = Body.Body.Get();
	const BCMind::FMethod* Doing = Core.DoingNow(Mind);
	float Yaw = 0.f;
	SpotAt(Mind, Doing, Mind.At, Yaw);
	Person->SetActorRotation(FRotator(0.0, Yaw, 0.0));
	Body.Phase = FBCMindBody::EPhase::There;
	Body.Since = Seconds();
	const FName Look = Doing ? Doing->Look : FName();
	if (Doing && (Doing->Do == BCMind::EDo::Rob) && Doing->Skill == BCMind::Guns)
	{
		if (!Mind.Ally.IsNone() && Core.GetNow() < Mind.AllyUntil)
		{
			// Waits for the player who said yes.
			Body.Phase = FBCMindBody::EPhase::Partner;
			Body.Place = Mind.At;
			Person->CommandBehavior(EBCAIBehavior::Watch, nullptr);
			return;
		}
		Body.Phase = FBCMindBody::EPhase::Robbing;
		Body.Place = Mind.At;
		Person->ReleaseCommand();
		Person->SetAimingPose(true);
		Person->Say(Line(TEXT("say:cut"), Mind.Rolls));
		// Whoever stands behind the counter puts the hands up.
		TArray<ABCNPCCharacter*> Near;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Person->GetActorLocation(), 1100.f, Near);
		for (ABCNPCCharacter* Other : Near)
		{
			if (Other != Person && Other->GetAIRole() == EBCAIRole::Clerk && Other->IsAliveAndUp())
			{
				Other->CommandBehavior(EBCAIBehavior::Surrender, Person);
				Other->SetCommandSoft();
				break;
			}
		}
		return;
	}
	const EBCAIBehavior Behavior = Look == TEXT("write") || Look == TEXT("count") || Look == TEXT("work") || Look == TEXT("wrench") ? EBCAIBehavior::Work : Look == TEXT("watch") || Look == TEXT("sneak") || Look == TEXT("patrol") ? EBCAIBehavior::Watch
		: Look == TEXT("drink") ? EBCAIBehavior::Sit : EBCAIBehavior::Idle;
	Person->CommandBehavior(Behavior, nullptr);
	Person->SetCommandSoft();
	// Words without a movement of their own show nothing.
	Person->ShowAct(Look);
}

void UBCMindSubsystem::StepBody(FBCMindBody& Body, const BCMind::FMind& Mind)
{
	ABCNPCCharacter* Person = Body.Body.Get();
	IBCAIService* People = IBCAIService::Get(this);
	const double Time = Seconds();
	const double Now = Core.GetNow();
	const BCMind::FMethod* Doing = Core.DoingNow(Mind);
	const int32 Method = Doing ? Mind.Plan[0].Method : INDEX_NONE;
	const auto Set = [&Body, Time](FBCMindBody::EPhase Phase) { Body.Phase = Phase; Body.Since = Time; };

	if (Body.Phase != FBCMindBody::EPhase::Robbing && Body.Phase != FBCMindBody::EPhase::Partner && Body.Phase != FBCMindBody::EPhase::Fleeing && IsShaken(Person->GetBehavior()))
	{
		// The street has other plans. Afterwards they pick up where they were.
		Core.Hold(Mind.Id, Now + .3);
		Set(FBCMindBody::EPhase::Shaken);
		return;
	}
	switch (Body.Phase)
	{
	case FBCMindBody::EPhase::Shaken:
		if (Time - Body.Since > 14.0)
		{
			Body.Method = INDEX_NONE - 1;
			Set(FBCMindBody::EPhase::There);
		}
		return;
	case FBCMindBody::EPhase::Talking:
		if (Time - Body.Since > 45.0 || !Talks.Contains(Body.Player))
		{
			Person->ReleaseCommand();
			Body.Method = INDEX_NONE - 1;
			Set(FBCMindBody::EPhase::There);
		}
		Core.Hold(Mind.Id, FMath::Max(Mind.Until, Now + .1));
		return;
	case FBCMindBody::EPhase::Fleeing:
		if (!Body.bMoving && Body.Route.IsValidIndex(Body.Waypoint) && Time - Body.Since > 1.0)
		{
			WalkOn(Body, true);
		}
		else if (Time - Body.Since < 0.6)
		{
			// Away from the door and from whoever is nearest, along the street.
			const FVector Here = Person->GetActorLocation();
			FBCAIPlayer Player;
			const FVector Away = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Here, Player) ? (Here - Player.Position).GetSafeNormal2D() : FVector::ForwardVector;
			Go(Body, Here + Away * 14000.0, true);
		}
		Core.Hold(Mind.Id, Now + .5);
		if (Time - Body.Since > 50.0)
		{
			Core.Hurry(Mind.Id);
			Set(FBCMindBody::EPhase::There);
		}
		return;
	case FBCMindBody::EPhase::Robbing:
		Core.Hold(Mind.Id, Now + .5);
		if (Time - Body.Since > 11.0)
		{
			// The core settles what is in the drawer; OnRobbery makes them run.
			Core.Hurry(Mind.Id);
			Core.Run(Now, 6);
			if (FBCMindBody* Still = FindBody(Mind.Id))
			{
				if (Still->Phase == FBCMindBody::EPhase::Robbing)
				{
					Person->SetAimingPose(false);
					Still->Phase = FBCMindBody::EPhase::Fleeing;
					Still->Since = Time;
				}
			}
		}
		return;
	case FBCMindBody::EPhase::Partner:
	{
		const FBCMindPlayer* Ally = FindPlayer(Mind.Ally);
		Core.Hold(Mind.Id, FMath::Min(Now + .5, Mind.AllyUntil));
		UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
		if (Ally && Gang && Person->GetFaction() != EBCAIFaction::Gang && FVector::DistSquared(Ally->Position, Person->GetActorLocation()) < FMath::Square(700.0) && !Body.bMoving)
		{
			Body.bMoving = true;
			Person->ReleaseCommand();
			Person->Say(Fill(Line(TEXT("say:join_yes"), Mind.Rolls), &Mind, Core.GetPlaces()[FMath::Max(0, Body.Place)].Id, NAME_None, 0));
			// For this one job they do as the leader does.
			Gang->Join(Person, Ally->Pawn);
			Person->CommandBehavior(EBCAIBehavior::Follow, Ally->Pawn);
		}
		if (Now >= Mind.AllyUntil)
		{
			if (Gang)
			{
				Gang->Dismiss(Mind.Id);
			}
			Set(FBCMindBody::EPhase::There);
		}
		return;
	}
	case FBCMindBody::EPhase::Approach:
	{
		const FBCMindPlayer* Player = FindPlayer(Body.Player);
		Core.Hold(Mind.Id, Now + .4);
		if (!Player || Player->bInCar || Player->bBusy || Time - Body.Since > 40.0)
		{
			Person->ReleaseCommand();
			Body.Method = INDEX_NONE - 1;
			Set(FBCMindBody::EPhase::There);
			return;
		}
		const double Distance = FVector::Dist2D(Player->Position, Person->GetActorLocation());
		// In Grapevine nobody shoots at a player over something that happened out of sight. They come and say it.
		const bool bOnlyWords = BCTestMap::IsTownGame(GetWorld()) && (Body.Purpose == TEXT("ambush") || Body.Purpose == TEXT("beat"));
		if (Distance > (Body.Purpose == TEXT("ambush") && !bOnlyWords ? 900.0 : 320.0))
		{
			if (!Body.bMoving)
			{
				Body.Route = {Player->Position};
				Body.Waypoint = 0;
				WalkOn(Body, false);
			}
			return;
		}
		if (bOnlyWords)
		{
			Person->CommandBehavior(EBCAIBehavior::Talk, Player->Pawn);
			Person->Say(Line(TEXT("say:grudge"), Mind.Rolls));
			Set(FBCMindBody::EPhase::Shaken);
			return;
		}
		if (Body.Purpose == TEXT("ambush") || Body.Purpose == TEXT("beat"))
		{
			Person->Say(Line(Body.Purpose == TEXT("ambush") ? TEXT("say:ambush") : TEXT("say:grudge"), Mind.Rolls));
			Person->ReleaseCommand();
			Person->SetEnemy(Player->Pawn);
			Set(FBCMindBody::EPhase::Shaken);
			return;
		}
		if (Body.Purpose == TEXT("warn"))
		{
			Person->CommandBehavior(EBCAIBehavior::Talk, Player->Pawn);
			Person->Say(Line(TEXT("say:warned_you"), Mind.Rolls));
			Set(FBCMindBody::EPhase::Shaken);
			return;
		}
		// A proposal: the conversation opens with it.
		APawn* Pawn = Player->Pawn;
		TalkTo(Person, Pawn, 1);
		return;
	}
	case FBCMindBody::EPhase::Driving:
	{
		APawn* Car = Body.Car.Get();
		if (!Car || Person->GetRide() != Car)
		{
			Set(FBCMindBody::EPhase::Shaken);
			return;
		}
		Core.Hold(Mind.Id, FMath::Max(Mind.Until, Now + (Doing ? Doing->Hours : 1.0)));
		const FVector To = Mind.At >= 0 ? PlacePosition(Mind.At) : FVector(-Mind.Z * 100.0, Mind.X * 100.0, 0.0);
		if (FVector::Dist2D(Car->GetActorLocation(), To) < 3000.0 || Time - Body.Since > 240.0)
		{
			if (People)
			{
				People->StopDriving(Car);
			}
			if (Car->GetVelocity().Size() < 250.0 || Time - Body.Since > 260.0)
			{
				Person->SetVehicle(nullptr, INDEX_NONE);
				Body.Method = INDEX_NONE - 1;
				Set(FBCMindBody::EPhase::There);
			}
		}
		return;
	}
	default: break;
	}
	// ---- walking and being there: follow the plan
	if (Method != Body.Method || (Mind.At != Body.Place && Body.Phase == FBCMindBody::EPhase::There))
	{
		Body.Method = Method;
		Body.Place = Mind.At;
		float Yaw = 0.f;
		const FVector To = SpotAt(Mind, Doing, Mind.At, Yaw);
		Set(FBCMindBody::EPhase::Walking);
		Go(Body, To, false);
		return;
	}
	if (Body.Phase == FBCMindBody::EPhase::Walking)
	{
		// The clock waits for the legs.
		Core.Hold(Mind.Id, FMath::Max(Mind.Until, Now + (Doing ? FMath::Min(Doing->Hours, 2.0) : .5)));
		if (!Body.bMoving)
		{
			if (Body.Route.IsValidIndex(Body.Waypoint))
			{
				WalkOn(Body, false);
			}
			else
			{
				Settle(Body, Mind);
			}
		}
	}
	Murmur(Body, Mind);
}

/** Somebody with a plan says a thing now and then, and two who share one talk about it. Only where a player can hear. */
void UBCMindSubsystem::Murmur(FBCMindBody& Body, const BCMind::FMind& Mind)
{
	ABCNPCCharacter* Person = Body.Body.Get();
	const double Time = Seconds();
	const BCMind::FMethod* Doing = Core.DoingNow(Mind);
	if (Time < Body.NextMurmur || !Doing || NearestPlayer(Person->GetActorLocation()) > 1300.0)
	{
		return;
	}
	Body.NextMurmur = Time + 28.0 + Mind.Rolls % 23u;
	const FString Id = Doing->Id.ToString();
	for (const FBCMindBody& Other : Bodies)
	{
		ABCNPCCharacter* Friend = Other.Body.Get();
		if (!Friend || Friend == Person || FVector::DistSquared(Friend->GetActorLocation(), Person->GetActorLocation()) > FMath::Square(700.0))
		{
			continue;
		}
		const bool bMates = Mind.Crew.Contains(Other.Mind);
		FString Talk = Line(FName(*(TEXT("hear:") + (bMates ? Id : Core.AmbitionOf(Mind).Id.ToString()))), Mind.Rolls);
		const BCMind::FBelief* Job = Mind.Known.FindByPredicate([](const BCMind::FBelief& B) { return B.K == BCMind::EKnow::Job && B.Who != TEXT("me"); });
		if (Talk.IsEmpty() && Job)
		{
			Talk = Fill(Line(TEXT("hear:any"), Mind.Rolls), &Mind, Job->About, Job->Who, 0);
		}
		TArray<FString> Turns;
		Talk.ParseIntoArray(Turns, TEXT(" / "));
		if (Turns.Num() < 2)
		{
			continue;
		}
		for (int32 Turn = 0; Turn < Turns.Num(); ++Turn)
		{
			const TWeakObjectPtr<ABCNPCCharacter> Speaker(Turn % 2 ? Friend : Person);
			const FString Said = Turns[Turn];
			FTimerHandle Handle;
			GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [Speaker, Said]()
			{
				if (Speaker.IsValid() && Speaker->IsAliveAndUp())
				{
					Speaker->Say(Said);
				}
			}), 0.1f + Turn * 2.8f, false);
		}
		return;
	}
	// Alone: what one says to oneself. Those with something to hide keep their mouths shut, and are seen looking.
	if (Doing->Wrong < .5 && (Mind.Rolls % 3u) != 0)
	{
		Person->Say(Line(FName(*(TEXT("say:") + Id)), Mind.Rolls));
		// The same sentence every half minute is a parrot.
		Body.NextMurmur = Time + 240.0 + Mind.Rolls % 180u;
	}
}

/** Officers near somebody they have a name for, or whom they have just seen run out of a bank. */
void UBCMindSubsystem::Police()
{
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	UBCPerceptionSubsystem* Eyes = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	for (const FBCMindBody& Body : Bodies)
	{
		ABCNPCCharacter* Person = Body.Body.Get();
		const BCMind::FMind* Mind = Core.Find(Body.Mind);
		if (!Person || !Mind || !People || !Eyes || Mind->bResident || Person->GetFaction() == EBCAIFaction::Gang || !(Body.Phase == FBCMindBody::EPhase::Fleeing || Body.Phase == FBCMindBody::EPhase::Robbing || (Mind->bNamed && Mind->Heat > 1.6)))
		{
			continue;
		}
		TArray<ABCNPCCharacter*> Near;
		People->FindNear(Person->GetActorLocation(), 3500.f, Near);
		for (ABCNPCCharacter* Officer : Near)
		{
			if (Officer->GetFaction() == EBCAIFaction::Police && !Officer->GetEnemyActor() && Eyes->CanSee(Officer, Person, 3500.f, 0.2f))
			{
				Officer->SetEnemy(Person);
				Person->SetEnemy(Officer);
			}
		}
	}
}
