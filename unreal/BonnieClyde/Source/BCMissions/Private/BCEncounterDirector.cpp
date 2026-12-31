#include "BCEncounterDirector.h"

#include "BCDataSubsystem.h"
#include "BCTestMap.h"
#include "BCGameFramework.h"
#include "BCMissionRun.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace
{
	/** An encounter tied to a place happens when players are this close to it. */
	constexpr double NearReach = 35000.0;

	FName WeatherName(EBCWeather Kind)
	{
		static const FName Names[] = { TEXT("clear"), TEXT("cloudy"), TEXT("rain"), TEXT("storm"), TEXT("fog"), TEXT("duststorm"), TEXT("heat"), TEXT("snow") };
		const int32 Index = static_cast<int32>(Kind);
		return Index < UE_ARRAY_COUNT(Names) ? Names[Index] : Names[0];
	}

	double RandomWait()
	{
		const UBCMissionSettings& Settings = UBCMissionSettings::Get();
		return 60.0 * FMath::FRandRange(static_cast<double>(Settings.EncounterMinMinutes), static_cast<double>(FMath::Max(Settings.EncounterMinMinutes, Settings.EncounterMaxMinutes)));
	}

	bool IsCampType(FName Type)
	{
		return Type == TEXT("camp") || Type == TEXT("hooverville") || Type == TEXT("hideout") || Type == TEXT("safehouse") || Type == TEXT("tourist_court");
	}
}

void FBCEncounterDirector::FindGroups(TArray<FGroup>& Out) const
{
	const UWorld* World = Owner.GetWorld();
	const AGameStateBase* State = World->GetGameState();
	TArray<TPair<APlayerState*, APawn*>> People;
	for (APlayerState* Player : State->PlayerArray)
	{
		APawn* Person = Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr;
		if (Person)
		{
			People.Emplace(Player, Person);
		}
	}
	// Chains of friends: anybody close to somebody of the group belongs to it.
	const double Reach = FMath::Square(UBCMissionSettings::Get().GroupDistance * 100.0);
	while (People.Num() > 0)
	{
		TArray<TPair<APlayerState*, APawn*>> Chain;
		Chain.Add(People.Pop());
		for (int32 Index = 0; Index < Chain.Num(); ++Index)
		{
			for (int32 Other = People.Num() - 1; Other >= 0; --Other)
			{
				if (FVector::DistSquared2D(Chain[Index].Value->GetActorLocation(), People[Other].Value->GetActorLocation()) < Reach)
				{
					Chain.Add(People[Other]);
					People.RemoveAt(Other);
				}
			}
		}
		FGroup& Group = Out.AddDefaulted_GetRef();
		for (const TPair<APlayerState*, APawn*>& Member : Chain)
		{
			Group.Players.Add(Member.Key);
			Group.Centre += Member.Value->GetActorLocation() / Chain.Num();
			if (const APawn* Car = BCMissionWorld::VehicleOf(Member.Value))
			{
				if (BCMissionWorld::SpeedOf(Car) > 600.f)
				{
					Group.bDriving = true;
					Group.Heading = Car->GetVelocity().GetSafeNormal2D();
				}
			}
		}
		if (!Group.bDriving)
		{
			Group.Heading = Chain[0].Value->GetActorForwardVector().GetSafeNormal2D();
		}

		Group.Kind = TEXT("wild");
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
		if (Data)
		{
			const FBCLocation* Town = Data->FindNearestLocation(Group.Centre, TEXT("town"));
			const FBCLocation* Near = Data->FindNearestLocation(Group.Centre);
			if (Town && FVector::Dist2D(Town->Position, Group.Centre) < Town->Radius)
			{
				Group.Kind = TEXT("town");
			}
			else if (Near && IsCampType(Near->Type) && FVector::Dist2D(Near->Position, Group.Centre) < 9000.0)
			{
				Group.Kind = TEXT("camp");
			}
		}
		if (Group.bDriving && Group.Kind != TEXT("town"))
		{
			Group.Kind = TEXT("road");
		}
		else if (Group.Kind == TEXT("wild"))
		{
			FBCRoadPoint Road;
			const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
			if (Map && Map->IsReady() && Map->FindNearestRoad(Group.Centre, 2500.f, Road))
			{
				Group.Kind = TEXT("road");
			}
		}
	}
}

void FBCEncounterDirector::Rest(APlayerState* Player, double Seconds)
{
	const double Now = Owner.GetWorld()->GetTimeSeconds();
	double& Due = NextFor.FindOrAdd(TWeakObjectPtr<APlayerState>(Player), Now + RandomWait() * 0.6);
	Due = FMath::Max(Due, Now + Seconds);
}

bool FBCEncounterDirector::IsCalm(const FGroup& Group) const
{
	const IBCMinigameService* Games = IBCMinigameService::Get(Owner.GetWorld());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Owner.GetWorld());
	for (const APlayerState* Player : Group.Players)
	{
		if (Owner.FindRunOf(Player) || BCMissionWorld::HeatOf(Player) >= 1.f || !BCMissionWorld::IsAtLarge(Player) || !BCMissionWorld::IsAble(BCMissionWorld::PersonOf(Player)) || (Games && Games->FindSessionOf(Player)))
		{
			return false;
		}
		if (Economy)
		{
			for (const FBCRobberyView& Robbery : Economy->GetRobberies())
			{
				if (Robbery.Crew.ContainsByPredicate([Player](const FBCHeistMember& Member) { return Member.Player == Player; }))
				{
					return false;
				}
			}
		}
	}
	return true;
}

bool FBCEncounterDirector::Fits(const FBCMissionDef& Def, const FGroup& Group) const
{
	const UWorld* World = Owner.GetWorld();
	if (BCTestMap::IsSlice(World) && (!BCTestMap::IsOfferedHere(World, Def.Id) || !Owner.IsWorldOpen()))
	{
		return false;
	}
	const ABCGameState* State = World->GetGameState<ABCGameState>();
	if (!State || (Def.Where.Near.IsEmpty() && !Def.Where.Kind.IsNone() && Def.Where.Kind != Group.Kind) || State->GetDateDay() < Def.AfterDay)
	{
		return false;
	}
	if (const double* Before = Last.Find(Def.Id))
	{
		if (*Before < 0.0 || State->GetTotalHours() - *Before < Def.CooldownHours)
		{
			return false;
		}
	}
	if (Def.Where.Night >= 0 && BCMissionWorld::IsNight(World) != (Def.Where.Night == 1))
	{
		return false;
	}
	if (Def.Where.FromHour >= 0.f)
	{
		const float From = Def.Where.FromHour;
		const float To = Def.Where.ToHour;
		if (From <= To ? State->Hour < From || State->Hour >= To : State->Hour < From && State->Hour >= To)
		{
			return false;
		}
	}
	if (Def.Where.Months.Num() > 0 && !Def.Where.Months.Contains(State->GetDate().GetMonth()))
	{
		return false;
	}
	if (Def.Where.Near.Num() > 0 && !Def.Where.Near.ContainsByPredicate([&](FName Id)
	{
		return FVector::Dist2D(BCMissionWorld::PlaceToWorld(World, FBCPlaceDef{ FBCPlaceDef::EKind::Location, Id }, FVector(1.0e9, 0.0, 0.0)), Group.Centre) < NearReach;
	}))
	{
		return false;
	}
	const IBCEnvironmentInterface* Environment = Def.Where.Weather.Num() > 0 ? IBCEnvironmentInterface::Get(World) : nullptr;
	if (Environment && !Def.Where.Weather.Contains(WeatherName(Environment->SampleWeather(Group.Centre).Kind)))
	{
		return false;
	}
	if (Def.Where.Regions.Num() > 0 && !Def.Where.Regions.Contains(BCMissionWorld::RegionAt(World, Group.Centre)))
	{
		return false;
	}
	if (!Def.Where.Surface.IsNone())
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		if (Map && Map->IsReady())
		{
			const EBCGround Ground = Map->GetGround(Group.Centre.X, Group.Centre.Y);
			static const TMap<FName, EBCGround> Names = {
				{ TEXT("grass"), EBCGround::Grass }, { TEXT("dirt"), EBCGround::Dirt }, { TEXT("mud"), EBCGround::Mud }, { TEXT("sand"), EBCGround::Sand },
				{ TEXT("gravel"), EBCGround::Gravel }, { TEXT("rock"), EBCGround::Rock }, { TEXT("asphalt"), EBCGround::Asphalt } };
			const EBCGround* Wanted = Names.Find(Def.Where.Surface);
			if (Wanted && *Wanted != Ground)
			{
				return false;
			}
		}
	}
	FString Refusal;
	return Owner.IsAvailable(Def, Group.Players[0], Refusal) && Refusal.IsEmpty();
}

bool FBCEncounterDirector::FindAnchor(const FBCMissionDef& Def, const FGroup& Group, FVector& Out) const
{
	const UWorld* World = Owner.GetWorld();
	const UBCMissionSettings& Settings = UBCMissionSettings::Get();
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (Def.Where.Near.Num() > 0)
	{
		// Somebody who is only believable there: at one of these places, around the corner from the players.
		TArray<FVector> Doors;
		for (const FName Id : Def.Where.Near)
		{
			const FVector Door = BCMissionWorld::PlaceToWorld(World, FBCPlaceDef{ FBCPlaceDef::EKind::Location, Id }, Group.Centre);
			if (FVector::Dist2D(Door, Group.Centre) < NearReach)
			{
				Doors.Add(Door);
			}
		}
		for (int32 Try = 0; Doors.Num() > 0 && Try < 14; ++Try)
		{
			FVector Point = Doors[Try % Doors.Num()] + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(300.0, 1500.0 + Try * 350.0);
			float Yaw = 0.f;
			BCMissionWorld::Ground(World, Point, EBCPlaceSlot::Open, Yaw, false);
			const double Distance = FVector::Dist2D(Point, Group.Centre);
			if (Distance > 2000.0 && (Distance > 12000.0 || !BCMissionWorld::IsSeen(World, Point)))
			{
				Out = Point;
				return true;
			}
		}
		return false;
	}
	for (int32 Try = 0; Try < 14; ++Try)
	{
		// Mostly ahead: people meet things, they do not turn round for them.
		const double Spread = Group.bDriving ? 25.0 : 80.0 + Try * 8.0;
		const FVector Direction = FRotator(0.0, FMath::FRandRange(-Spread, Spread), 0.0).RotateVector(Group.Heading.IsNearlyZero() ? FVector::ForwardVector : Group.Heading);
		const double Near = Settings.EncounterNear * 100.0 * (Group.bDriving ? 1.9 : 1.0) * (Group.Kind == TEXT("town") ? 0.55 : 1.0);
		const double Far = FMath::Max(Near + 1000.0, Settings.EncounterFar * 100.0 * (Group.bDriving ? 1.5 : 0.7));
		FVector Point = Group.Centre + Direction * FMath::FRandRange(Near, Far);
		const EBCPlaceSlot Slot = Group.Kind == TEXT("road") || Group.Kind == TEXT("town") ? EBCPlaceSlot::Road : EBCPlaceSlot::Open;
		if (Map && Map->IsReady())
		{
			FBCWaterSample Water;
			if (!Map->IsInPlayfield(Point) || Map->GetWater(Point, Water))
			{
				continue;
			}
		}
		float Yaw = 0.f;
		BCMissionWorld::Ground(World, Point, Slot, Yaw, true);
		if (FVector::Dist2D(Point, Group.Centre) < Near * 0.8 || BCMissionWorld::IsSeen(World, Point))
		{
			continue;
		}
		if (BCMissionWorld::DistanceToPlayers(World, Point) > 60000.0)
		{
			continue;
		}
		Out = Point;
		return true;
	}
	return false;
}

ABCMissionRun* FBCEncounterDirector::Force(const FBCMissionDef& Def, APlayerState* Player)
{
	TArray<FGroup> Groups;
	FindGroups(Groups);
	for (const FGroup& Group : Groups)
	{
		if (Group.Players.Contains(Player))
		{
			FVector Anchor = Group.Centre + Group.Heading * 4000.0;
			FindAnchor(Def, Group, Anchor);
			return Owner.StartRun(Def, Player, Group.Players, Anchor);
		}
	}
	return nullptr;
}

void FBCEncounterDirector::UpdateRunning()
{
	const double Now = Owner.GetWorld()->GetTimeSeconds();
	const AGameStateBase* State = Owner.GetWorld()->GetGameState();
	for (ABCMissionRun* Run : Owner.GetRuns())
	{
		const FBCMissionDef* Def = Run ? Run->GetDef() : nullptr;
		if (!Def || !Def->bEncounter || Run->IsOver())
		{
			continue;
		}
		double& Seen = LastNear.FindOrAdd(Run->Serial, Now);
		double Nearest = TNumericLimits<double>::Max();
		for (APlayerState* Player : State->PlayerArray)
		{
			const APawn* Person = Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr;
			if (!Person)
			{
				continue;
			}
			// To the place itself or to whatever the task points at.
			double Distance = FVector::Dist2D(Person->GetActorLocation(), Run->GetAnchor());
			for (const FBCMissionMarker& Marker : Run->Markers)
			{
				Distance = FMath::Min(Distance, FVector::Dist2D(Person->GetActorLocation(), Marker.Position));
			}
			if (Run->IsMember(Player))
			{
				Nearest = FMath::Min(Nearest, Distance);
			}
			else if (Distance < 5000.0 && !Owner.FindRunOf(Player))
			{
				// Friends who come along are part of it.
				Run->AddMember(Player);
				Nearest = FMath::Min(Nearest, Distance);
			}
		}
		if (Nearest < 25000.0)
		{
			Seen = Run->StageIndex > 0 || Nearest < 6000.0 ? Now : Seen;
		}
		const double Patience = Nearest > 60000.0 ? 15.0 : UBCMissionSettings::Get().EncounterIdleSeconds;
		if (Now - Seen > Patience)
		{
			Run->GiveUp();
		}
	}
}

void FBCEncounterDirector::Update()
{
	UpdateRunning();
	const TArray<TSharedPtr<FBCMissionDef>>& All = Owner.GetLibrary().GetEncounters();
	if (All.IsEmpty())
	{
		return;
	}
	const double Now = Owner.GetWorld()->GetTimeSeconds();
	for (auto It = NextFor.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	TArray<FGroup> Groups;
	FindGroups(Groups);
	for (const FGroup& Group : Groups)
	{
		double Due = 0.0;
		for (APlayerState* Player : Group.Players)
		{
			Due = FMath::Max(Due, NextFor.FindOrAdd(TWeakObjectPtr<APlayerState>(Player), Now + RandomWait() * 0.6));
		}
		if (Now < Due)
		{
			continue;
		}
		if (!IsCalm(Group))
		{
			// Not now, but soon after things have settled.
			for (APlayerState* Player : Group.Players)
			{
				NextFor.Add(TWeakObjectPtr<APlayerState>(Player), Now + 45.0);
			}
			continue;
		}
		TArray<const FBCMissionDef*> Choices;
		float Total = 0.f;
		for (const TSharedPtr<FBCMissionDef>& Def : All)
		{
			if (Fits(*Def, Group))
			{
				Choices.Add(Def.Get());
				Total += Def->Weight;
			}
		}
		FVector Anchor;
		const FBCMissionDef* Chosen = nullptr;
		if (Total > 0.f)
		{
			float Pick = FMath::FRandRange(0.f, Total);
			for (const FBCMissionDef* Def : Choices)
			{
				Chosen = Def;
				Pick -= Def->Weight;
				if (Pick <= 0.f)
				{
					break;
				}
			}
		}
		// Something that comes back to the crew is not left to chance.
		bool bRipple = false;
		for (const FBCMissionDef* Def : Choices)
		{
			for (const TPair<FName, FString>& Need : Def->NeedFlags)
			{
				if (!bRipple && Need.Key.ToString().StartsWith(TEXT("rip_")))
				{
					bRipple = true;
					Chosen = Def;
				}
			}
		}
		if (Chosen && !FindAnchor(*Chosen, Group, Anchor))
		{
			Chosen = nullptr;
		}
		const double Wait = Chosen ? RandomWait() * (bRipple ? 0.3 : 1.0) : 30.0;
		for (APlayerState* Player : Group.Players)
		{
			NextFor.Add(TWeakObjectPtr<APlayerState>(Player), Now + Wait);
		}
		if (Chosen)
		{
			Owner.StartRun(*Chosen, Group.Players[0], Group.Players, Anchor);
		}
	}
}

void FBCEncounterDirector::OnOver(const ABCMissionRun& Run, bool bPassed)
{
	const FBCMissionDef* Def = Run.GetDef();
	const ABCGameState* State = Owner.GetWorld()->GetGameState<ABCGameState>();
	if (!Def || !State)
	{
		return;
	}
	LastNear.Remove(Run.Serial);
	Last.Add(Def->Id, bPassed && Def->bOnce ? -1.0 : State->GetTotalHours());
}
