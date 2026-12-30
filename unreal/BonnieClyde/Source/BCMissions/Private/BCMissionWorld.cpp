#include "BCMissionWorld.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace
{
	constexpr double PersonRadius = 36.0;
	constexpr double PersonHalfHeight = 88.0;

	/** The first surface somebody can stand on between two heights. Goes through ceilings and other things that are too steep. */
	bool FindFloor(const UWorld* World, const FVector& Point, double From, double To, FVector& Out)
	{
		FCollisionObjectQueryParams Objects(ECC_WorldStatic);
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMissionGround), true);
		double Top = From;
		for (int32 Step = 0; Step < 10 && Top > To; ++Step)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByObjectType(Hit, FVector(Point.X, Point.Y, Top), FVector(Point.X, Point.Y, To), Objects, Query))
			{
				return false;
			}
			if (!Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.65)
			{
				Out = Hit.ImpactPoint;
				return true;
			}
			Top = Hit.bStartPenetrating ? Top - 40.0 : Hit.ImpactPoint.Z - 8.0;
		}
		return false;
	}

	FVector2D BuildingLocal(const FBCBuildingInfo& Building, const FVector& Point)
	{
		const FVector Local = Building.Transform.InverseTransformPositionNoScale(Point);
		return FVector2D(Local.X, Local.Y);
	}

	bool IsInFootprint(const FBCBuildingInfo& Building, const FVector& Point, double Margin)
	{
		const FVector2D Local = BuildingLocal(Building, Point);
		return FMath::Abs(Local.X) < Building.Size.X * 0.5 + Margin && FMath::Abs(Local.Y) < Building.Size.Y * 0.5 + Margin;
	}

	const FBCBuildingInfo* FindFootprint(const UWorld* World, const FVector& Point, double Reach)
	{
		const UBCBuildingService* Buildings = UBCBuildingService::Get(World);
		if (!Buildings)
		{
			return nullptr;
		}
		TArray<const FBCBuildingInfo*> Near;
		Buildings->GetBuildingsNear(Point, static_cast<float>(4000.0 + Reach), Near);
		const FBCBuildingInfo* Best = nullptr;
		double BestDistance = Reach;
		for (const FBCBuildingInfo* Building : Near)
		{
			const FVector2D Local = BuildingLocal(*Building, Point);
			const double Outside = FMath::Max3(FMath::Abs(Local.X) - Building->Size.X * 0.5, FMath::Abs(Local.Y) - Building->Size.Y * 0.5, 0.0);
			if (Outside <= BestDistance)
			{
				Best = Building;
				BestDistance = Outside;
			}
		}
		return Best;
	}
}

float BCMissionWorld::HoursApart(float From, float To)
{
	return FMath::Fmod(FMath::Fmod(To - From, 24.f) + 36.f, 24.f) - 12.f;
}

FString BCMissionWorld::HourText(float Hour)
{
	static const TCHAR* const Numbers[] = { TEXT("twelve"), TEXT("one"), TEXT("two"), TEXT("three"), TEXT("four"), TEXT("five"), TEXT("six"), TEXT("seven"), TEXT("eight"), TEXT("nine"), TEXT("ten"), TEXT("eleven") };
	const int32 Whole = ((FMath::RoundToInt32(Hour) % 24) + 24) % 24;
	if (Whole == 0 || Whole == 12)
	{
		return Whole == 0 ? TEXT("midnight") : TEXT("noon");
	}
	return FString::Printf(TEXT("%s %s"), Numbers[Whole % 12], Whole < 12 ? TEXT("in the morning") : Whole < 18 ? TEXT("in the afternoon") : TEXT("in the evening"));
}

void BCMissionWorld::PassTimeTo(UWorld* World, float Hour)
{
	ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	if (IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
	{
		Environment->SkipToHour(Hour);
	}
	else if (State)
	{
		State->SetClock(State->Day + (Hour <= State->Hour ? 1 : 0), Hour);
	}
}

int32 BCMissionWorld::CountPlayers(const UWorld* World)
{
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	int32 Count = 0;
	if (State)
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			Count += Player && !Player->IsInactive() && PersonOf(Player) ? 1 : 0;
		}
	}
	return Count;
}

APawn* BCMissionWorld::PersonOf(const APlayerState* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	if (const IBCPlayerInterface* Controller = Cast<IBCPlayerInterface>(Player->GetPlayerController()))
	{
		if (APawn* Person = Controller->GetPlayerCharacter())
		{
			return Person;
		}
	}
	return Player->GetPawn();
}

const APlayerState* BCMissionWorld::PlayerOf(const AActor* Person)
{
	const UWorld* World = Person ? Person->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	if (State)
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			if (Player && !Player->IsInactive() && (PersonOf(Player) == Person || Player->GetPawn() == Person))
			{
				return Player;
			}
		}
	}
	return nullptr;
}

APawn* BCMissionWorld::VehicleOf(const AActor* Person)
{
	if (!IsValid(Person))
	{
		return nullptr;
	}
	if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
	{
		return Cast<APawn>(Character->GetSeat().Vehicle);
	}
	if (const IBCAITarget* Target = Cast<IBCAITarget>(Person))
	{
		return Target->GetCurrentVehicle();
	}
	return nullptr;
}

bool BCMissionWorld::IsDriving(const AActor* Person)
{
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(VehicleOf(Person));
	return Vehicle && Vehicle->FindSeatOf(Cast<APawn>(Person)) == 0;
}

float BCMissionWorld::SpeedOf(const AActor* Actor)
{
	if (const AActor* Vehicle = VehicleOf(Actor))
	{
		Actor = Vehicle;
	}
	if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Actor))
	{
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		return FMath::Abs(Readout.Speed);
	}
	return Actor ? static_cast<float>(Actor->GetVelocity().Size()) : 0.f;
}

float BCMissionWorld::VehicleHealth(const AActor* Actor)
{
	if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Actor))
	{
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		return Readout.bWrecked ? 0.f : FMath::Clamp(Readout.Health, 0.f, 1.f);
	}
	return IsValid(Actor) ? 1.f : 0.f;
}

bool BCMissionWorld::IsWrecked(const AActor* Actor)
{
	return VehicleHealth(Actor) <= 0.f;
}

EBCCondition BCMissionWorld::ConditionOf(const AActor* Person)
{
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
	return Combatant ? Combatant->GetCondition() : EBCCondition::Able;
}

bool BCMissionWorld::IsDead(const AActor* Person)
{
	return !IsValid(Person) || ConditionOf(Person) == EBCCondition::Dead;
}

bool BCMissionWorld::IsOut(const AActor* Person)
{
	if (!IsAble(Person))
	{
		return true;
	}
	if (const IBCAIPerson* Mind = Cast<IBCAIPerson>(Person))
	{
		const EBCAIBehavior Behavior = Mind->GetBehavior();
		return Behavior == EBCAIBehavior::Surrender || Behavior == EBCAIBehavior::Held || Behavior == EBCAIBehavior::Dead || Behavior == EBCAIBehavior::Down;
	}
	return false;
}

bool BCMissionWorld::IsAble(const AActor* Person)
{
	return IsValid(Person) && ConditionOf(Person) == EBCCondition::Able;
}

void BCMissionWorld::GetPartners(const UWorld* World, TArray<APawn*>& Out)
{
	if (!World)
	{
		return;
	}
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(*It);
		const IBCAIPerson* Mind = Cast<IBCAIPerson>(*It);
		const bool bOurs = (Character && Character->IsPlayerSide()) || (Mind && Mind->GetFaction() == EBCAIFaction::Gang);
		if (bOurs && !PlayerOf(*It))
		{
			Out.Add(*It);
		}
	}
}

FVector BCMissionWorld::PlaceToWorld(const UWorld* World, const FBCPlaceDef& Place, const FVector& Anchor)
{
	switch (Place.Kind)
	{
	case FBCPlaceDef::EKind::Point:
		return Place.Offset;

	case FBCPlaceDef::EKind::Location:
	{
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
		const FBCLocation* Location = Data ? Data->FindLocation(Place.Id) : nullptr;
		if (!Location)
		{
			return Anchor;
		}
		const UBCBuildingService* Buildings = UBCBuildingService::Get(World);
		const FBCBuildingInfo* Building = Buildings && Location->Radius <= 0.f ? Buildings->FindBuilding(Place.Id) : nullptr;
		if (Building && FVector2D(Place.Offset.X, Place.Offset.Y).IsNearlyZero(1.0))
		{
			// The place itself: its doorstep, or the middle of the floor.
			const FVector Base = Place.Slot == EBCPlaceSlot::Open ? Building->Entrance.GetLocation() : Building->Transform.GetLocation();
			return Base + FVector(0.0, 0.0, Place.Offset.Z);
		}
		FVector Base = Building ? Building->Transform.GetLocation() : Location->Position;
		Base.Z = Building ? Base.Z : 0.0;
		return Base + Place.Offset;
	}

	case FBCPlaceDef::EKind::Anchor:
		return Anchor + Place.Offset;

	default:
		return Anchor;
	}
}

bool BCMissionWorld::Ground(const UWorld* World, FVector& InOut, EBCPlaceSlot Slot, float& Yaw, bool bSetYaw)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	const bool bMap = Map && Map->IsReady();
	const UBCBuildingService* Buildings = UBCBuildingService::Get(World);

	if (Slot == EBCPlaceSlot::Road)
	{
		FBCRoadPoint Road;
		FTransform Lane;
		if (bMap && Map->FindNearestRoad(InOut, 3000.f, Road))
		{
			const FVector Along = Road.Direction.GetSafeNormal2D();
			const FVector Right(-Along.Y, Along.X, 0.0);
			// Keep the side of the road the data asks for, but stay on the surface.
			const double Limit = FMath::Max(0.0, Road.HalfWidth - 120.0);
			const double Side = FMath::Clamp(FVector::DotProduct(InOut - Road.Position, Right), -Limit, Limit);
			InOut = Road.Position + Right * Side;
			if (bSetYaw)
			{
				Yaw = static_cast<float>((Side >= 0.0 ? Along : -Along).Rotation().Yaw);
			}
		}
		else if (const IBCAIService* AI = IBCAIService::Get(World))
		{
			if (AI->FindRoadPoint(InOut, 3000.f, Lane))
			{
				InOut = Lane.GetLocation();
				if (bSetYaw)
				{
					Yaw = static_cast<float>(Lane.Rotator().Yaw);
				}
			}
		}
	}
	else if (Slot == EBCPlaceSlot::Below)
	{
		double Best = FMath::Square(6000.0);
		bool bFound = false;
		FVector Floor = InOut;
		if (bMap)
		{
			for (const FBCTunnel& Tunnel : Map->GetTunnels())
			{
				for (const FVector& Point : Tunnel.Points)
				{
					const double Distance = FVector::DistSquared2D(Point, InOut);
					if (Distance < Best)
					{
						Best = Distance;
						Floor = Point;
						bFound = true;
					}
				}
			}
		}
		if (const FBCBuildingInfo* Building = FindFootprint(World, InOut, FMath::Min(2500.0, FMath::Sqrt(Best))))
		{
			for (const FBCBuildingRoom& Room : Building->Rooms)
			{
				if (Room.Level < 0 && Room.Bounds.IsValid)
				{
					FVector Local = Building->Transform.InverseTransformPositionNoScale(InOut);
					Local.X = FMath::Clamp(Local.X, Room.Bounds.Min.X + FMath::Min(80.0, Room.Bounds.GetExtent().X), Room.Bounds.Max.X - FMath::Min(80.0, Room.Bounds.GetExtent().X));
					Local.Y = FMath::Clamp(Local.Y, Room.Bounds.Min.Y + FMath::Min(80.0, Room.Bounds.GetExtent().Y), Room.Bounds.Max.Y - FMath::Min(80.0, Room.Bounds.GetExtent().Y));
					Local.Z = Room.Bounds.Min.Z;
					Floor = Building->Transform.TransformPositionNoScale(Local);
					bFound = true;
					break;
				}
			}
		}
		if (bFound)
		{
			InOut = Floor;
			FVector Hit;
			if (FindFloor(World, InOut, InOut.Z + 120.0, InOut.Z - 250.0, Hit))
			{
				InOut = Hit;
				return true;
			}
			return false;
		}
	}
	else if (Slot == EBCPlaceSlot::Inside || Slot == EBCPlaceSlot::Roof)
	{
		// The data was measured on an older town plan: a point just outside the walls means the building beside it.
		if (const FBCBuildingInfo* Building = FindFootprint(World, InOut, 1800.0))
		{
			FVector Local = Building->Transform.InverseTransformPositionNoScale(InOut);
			const double X = FMath::Max(0.0, Building->Size.X * 0.5 - 110.0);
			const double Y = FMath::Max(0.0, Building->Size.Y * 0.5 - 110.0);
			Local.X = FMath::Clamp(Local.X, -X, X);
			Local.Y = FMath::Clamp(Local.Y, -Y, Y);
			Local.Z = Slot == EBCPlaceSlot::Roof ? Building->Size.Z : 0.0;
			InOut = Building->Transform.TransformPositionNoScale(Local);
			FVector Hit;
			const double Above = Slot == EBCPlaceSlot::Roof ? 400.0 : 130.0;
			const double Below = Slot == EBCPlaceSlot::Roof ? 1200.0 : 200.0;
			if (FindFloor(World, InOut, InOut.Z + Above, InOut.Z - Below, Hit))
			{
				InOut = Hit;
				return true;
			}
			return false;
		}
	}
	else if (const FBCBuildingInfo* Building = FindFootprint(World, InOut, 0.0))
	{
		// Open air: out through the nearest wall.
		FVector Local = Building->Transform.InverseTransformPositionNoScale(InOut);
		const double X = Building->Size.X * 0.5;
		const double Y = Building->Size.Y * 0.5;
		if (X - FMath::Abs(Local.X) < Y - FMath::Abs(Local.Y))
		{
			Local.X = (Local.X >= 0.0 ? 1.0 : -1.0) * (X + 160.0);
		}
		else
		{
			Local.Y = (Local.Y >= 0.0 ? 1.0 : -1.0) * (Y + 160.0);
		}
		InOut = Building->Transform.TransformPositionNoScale(Local);
	}

	if (bMap)
	{
		InOut.Z = Map->GetGroundHeight(InOut.X, InOut.Y);
	}
	FVector Hit;
	const double High = bMap ? InOut.Z + 220.0 : 60000.0;
	const double Low = bMap ? InOut.Z - 300.0 : -60000.0;
	if (FindFloor(World, InOut, High, Low, Hit))
	{
		InOut = Hit;
		return true;
	}
	// A bridge deck is far above the land under it.
	if (bMap && Slot == EBCPlaceSlot::Road && FindFloor(World, InOut, InOut.Z + 2500.0, InOut.Z - 300.0, Hit))
	{
		InOut = Hit;
		return true;
	}
	return false;
}

bool BCMissionWorld::HasFloor(const UWorld* World, FVector& InOut)
{
	FVector Hit;
	if (FindFloor(World, InOut, InOut.Z + 120.0, InOut.Z - 260.0, Hit))
	{
		InOut = Hit;
		return true;
	}
	return false;
}

FVector BCMissionWorld::FreeSpot(const UWorld* World, const FVector& Ground, const AActor* Ignore)
{
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(static_cast<float>(PersonRadius), static_cast<float>(PersonHalfHeight));
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMissionFree), false, Ignore);
	const FVector Lift(0.0, 0.0, PersonHalfHeight + 6.0);
	if (!World->OverlapBlockingTestByChannel(Ground + Lift, FQuat::Identity, ECC_Pawn, Shape, Query))
	{
		return Ground;
	}
	for (int32 Step = 0; Step < 24; ++Step)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Step / 8.0 + (Step / 8) * 0.4;
		const double Distance = 90.0 * (1 + Step / 8);
		FVector Point = Ground + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Distance;
		FVector Floor;
		if (FindFloor(World, Point, Ground.Z + 110.0, Ground.Z - 160.0, Floor) && !World->OverlapBlockingTestByChannel(Floor + Lift, FQuat::Identity, ECC_Pawn, Shape, Query)
			&& !World->LineTraceTestByChannel(Ground + Lift, Floor + Lift, ECC_WorldStatic, Query))
		{
			return Floor;
		}
	}
	return Ground;
}

bool BCMissionWorld::IsSeen(const UWorld* World, const FVector& Location)
{
	if (!World)
	{
		return false;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		if (!Player)
		{
			continue;
		}
		FVector Eye;
		FRotator View;
		Player->GetPlayerViewPoint(Eye, View);
		const FVector To = Location + FVector(0.0, 0.0, 100.0) - Eye;
		const double Distance = To.Size();
		if (Distance < 1500.0)
		{
			return true;
		}
		if (Distance < 25000.0 && FVector::DotProduct(View.Vector(), To / Distance) > 0.5)
		{
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMissionSeen), false, Player->GetPawn());
			if (!World->LineTraceTestByChannel(Eye, Location + FVector(0.0, 0.0, 100.0), ECC_WorldStatic, Query))
			{
				return true;
			}
		}
	}
	return false;
}

double BCMissionWorld::DistanceToPlayers(const UWorld* World, const FVector& Location)
{
	double Best = TNumericLimits<double>::Max();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	if (State)
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			if (const APawn* Person = Player && !Player->IsInactive() ? PersonOf(Player) : nullptr)
			{
				Best = FMath::Min(Best, FVector::Dist2D(Person->GetActorLocation(), Location));
			}
		}
	}
	return Best;
}

bool BCMissionWorld::FindRoute(const UWorld* World, const FVector& From, const FVector& To, TArray<FVector>& Out)
{
	if (const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World))
	{
		if (Vehicles->FindRoute(From, To, Out) && Out.Num() > 1)
		{
			return true;
		}
	}
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (Map && Map->IsReady() && Map->FindRoute(From, To, Out) && Out.Num() > 1)
	{
		return true;
	}
	const IBCAIService* AI = IBCAIService::Get(World);
	return AI && AI->FindRoadRoute(From, To, Out) && Out.Num() > 1;
}

bool BCMissionWorld::IsNight(const UWorld* World)
{
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
	{
		return Environment->IsNight();
	}
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	return State && (State->Hour < 5.75f || State->Hour > 20.25f);
}

FName BCMissionWorld::RegionAt(const UWorld* World, const FVector& Location)
{
	if (const IBCLawInterface* Law = IBCLawInterface::Get(World))
	{
		const FName Region = Law->GetRegion(Location);
		if (!Region.IsNone())
		{
			return Region;
		}
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
	const FBCLocation* Nearest = Data ? Data->FindNearestLocation(Location) : nullptr;
	return Nearest ? Nearest->Region : NAME_None;
}

float BCMissionWorld::HeatOf(const APlayerState* Player)
{
	const IBCLawInterface* Law = IBCLawInterface::Get(Player);
	return Law && Player ? Law->GetHeat(Player) : 0.f;
}

void BCMissionWorld::SetHeat(const APlayerState* Player, float Stars)
{
	if (IBCLawInterface* Law = IBCLawInterface::Get(Player))
	{
		if (Stars <= 0.f)
		{
			Law->ClearHeat(Player);
		}
		else
		{
			Law->SetHeat(Player, FMath::Min(Stars, 5.f));
		}
	}
}

void BCMissionWorld::SetWeather(const UWorld* World, FName Weather, const FVector& Place, bool bInstant)
{
	IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World);
	if (!Environment)
	{
		return;
	}
	EBCWeather Kind = EBCWeather::Clear;
	if (Weather == TEXT("cloudy")) { Kind = EBCWeather::Cloudy; }
	else if (Weather == TEXT("rain")) { Kind = EBCWeather::Rain; }
	else if (Weather == TEXT("storm")) { Kind = EBCWeather::Storm; }
	else if (Weather == TEXT("fog")) { Kind = EBCWeather::Fog; }
	else if (Weather == TEXT("duststorm")) { Kind = EBCWeather::DustStorm; }
	else if (Weather == TEXT("heat")) { Kind = EBCWeather::Heat; }
	else if (Weather == TEXT("snow")) { Kind = EBCWeather::Snow; }
	Environment->SetWeather(Kind, 0.f, Place, bInstant);
}

void BCMissionWorld::ReleaseWeather(const UWorld* World)
{
	if (IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
	{
		Environment->ClearWeather();
	}
}

int32 BCMissionWorld::CountItem(const APlayerState* Player, FName Item)
{
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Player);
	return Economy && Player ? Economy->CountItem(Player, Item) : 0;
}

bool BCMissionWorld::ChangeItem(APlayerState* Player, FName Item, int32 Count)
{
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Player);
	if (!Economy || !Player || Count == 0)
	{
		return false;
	}
	return Count > 0 ? Economy->GiveItem(Player, Item, Count) : Economy->TakeItem(Player, Item, -Count);
}

FString BCMissionWorld::ItemName(const UWorld* World, FName Item)
{
	FBCItemInfo Info;
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	return Economy && Economy->GetItemInfo(Item, Info) && !Info.Name.IsEmpty() ? Info.Name : NiceName(Item);
}

void BCMissionWorld::ChangePlace(const UWorld* World, FName Place, const TMap<FName, float>& Change)
{
	IBCLifeInterface* Life = IBCLifeInterface::Get(World);
	if (!Life)
	{
		return;
	}
	// The residents module lets places recover; a mission's mark stays for about three weeks.
	constexpr float Hours = 500.f;
	for (const TPair<FName, float>& Pair : Change)
	{
		const bool bOn = Pair.Value > 0.f;
		if (Pair.Key == TEXT("guarded"))
		{
			Life->GuardPlace(Place, bOn ? Hours : 0.f);
		}
		else if (Pair.Key == TEXT("boarded"))
		{
			Life->BoardPlace(Place, bOn ? Hours : 0.f);
		}
		else if (Pair.Key == TEXT("burnt"))
		{
			Life->BurnPlace(Place, bOn ? Hours : 0.f);
		}
		else if (Pair.Key == TEXT("priceFactor"))
		{
			Life->SetPriceFactor(Place, FMath::Clamp(Pair.Value, 0.25f, 3.f));
		}
		else if (Pair.Key == TEXT("open"))
		{
			if (bOn)
			{
				Life->RestorePlace(Place);
			}
			else
			{
				Life->ShutPlace(Place, Hours);
			}
		}
	}
}

bool BCMissionWorld::IsWeapon(FName Id)
{
	static const TSet<FName> Weapons = {
		TEXT("fists"), TEXT("knife"), TEXT("bat"), TEXT("revolver"), TEXT("colt45"), TEXT("sawed_off"), TEXT("shotgun"), TEXT("rifle"), TEXT("bar"), TEXT("thompson"),
		TEXT("dynamite"), TEXT("molotov"), TEXT("tear_gas") };
	return Weapons.Contains(Id);
}

FString BCMissionWorld::NiceName(FName Id)
{
	FString Text = Id.IsNone() ? FString() : Id.ToString().Replace(TEXT("_"), TEXT(" "));
	bool bStart = true;
	for (TCHAR& Letter : Text)
	{
		Letter = bStart ? FChar::ToUpper(Letter) : Letter;
		bStart = Letter == TEXT(' ');
	}
	return Text;
}
