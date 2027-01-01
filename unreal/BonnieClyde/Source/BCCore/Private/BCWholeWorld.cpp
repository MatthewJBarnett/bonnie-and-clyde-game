#include "BCWholeWorld.h"

#include "BCGroundRescue.h"
#include "BCLog.h"
#include "BCPreparing.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/App.h"

#if WITH_EDITOR
#include "Materials/MaterialInterface.h"
#include "ShaderCompiler.h"
#endif

namespace
{
	/** Longest waits in seconds for what a town can do without. What it is made of is in AskHard and has none. */
	constexpr double MapSeconds = 10.0;
	constexpr double ShaderSeconds = 15.0;
	constexpr double PlantSeconds = 6.0;
	constexpr double PeopleSeconds = 5.0;
	constexpr double RestSeconds = 4.0;
	/** What a new house may take until it is drawn and solid. A part that is neither by then never is, a lamp without glass for instance, and does not count. */
	constexpr double NewHouseSeconds = 8.0;
	/** In play: shorter than this is no gap, and the picture stays at least so long. */
	constexpr double GapSeconds = 0.15;
	constexpr double ShortestCover = 0.8;
	/** After this it is asked for again, and after this the town is loaded anew. Shaders are made one after the other and may take longer. */
	constexpr double AgainSeconds = 8.0;
	constexpr double HelpSeconds = 20.0;
	constexpr double ShaderHelpSeconds = 130.0;
	/** Whole for so long after a town was loaded anew: then the next time may begin with that again. */
	constexpr double CalmSeconds = 180.0;
	/** cm. Smaller parts of a house are no wall. */
	constexpr double SmallestWall = 150.0;
	constexpr double PauseSeconds = 6.0;
	const FName WholeSource(TEXT("Whole"));

	struct FHousePart
	{
		TWeakObjectPtr<UPrimitiveComponent> Part;
		bool bDrawn = false;
		bool bSolid = false;
	};
	struct FHouse
	{
		TWeakObjectPtr<AActor> Actor;
		TArray<FHousePart> Parts;
		FVector Middle = FVector::ZeroVector;
		double Reach = 0.0;
		double Since = 0.0;
	};
	TArray<FHouse> Houses;

	struct FCover
	{
		TWeakObjectPtr<const UWorld> World;
		FString What;
		double Next = 0.0;
		double LackSince = 0.0;
		double Since = 0.0;
		/** Since when somebody waits for a part of the town, held or covered. 0: nobody. */
		double HardSince = 0.0;
		/** The wait that began then is counted in Waited and ShadersWaited. */
		double CountedFor = 0.0;
		double CountedAt = 0.0;
		/** Seconds in which the game really ran and something was missing. One long frame, as when a map opens, is half a second and not twenty. */
		double Waited = 0.0;
		/** Seconds in which shaders were missing and not one more was made. */
		double ShadersWaited = 0.0;
		int32 Jobs = 0;
		bool bAskedAgain = false;
		bool bHelped = false;
		bool bOn = false;
	};
	FCover Cover;
	EBCWholeHelp Wanted = EBCWholeHelp::None;
	/** These outlive the world. */
	int32 LoadedAnew = 0;
	int32 Helped = 0;
	double LoadedAnewAt = 0.0;
	TArray<FName> NeverBuilt;
}

FString FBCWholeWorld::Ask(const UWorld* World, const FVector& Place, EBCWhole How, double Waited, const AActor* Without, bool bPicture)
{
	if (!World)
	{
		return FString();
	}
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (How == EBCWhole::Arrive && Map && !Map->IsReady() && Waited < MapSeconds)
	{
		return TEXT("the map");
	}
	if (const FString Lacks = AskHard(*World, Place, How, Without, bPicture); !Lacks.IsEmpty() || !bPicture || !FApp::CanEverRender())
	{
		return Lacks;
	}
	if (How != EBCWhole::Arrive)
	{
		return FString();
	}
	const FBCPending Pending = FBCPending::Now(World);
	if ((Pending.Shaders > 0 && Waited < ShaderSeconds) || (Pending.Plants > 0 && Waited < PlantSeconds))
	{
		return Pending.Describe();
	}
	const IBCAIService* Town = IBCAIService::Get(World);
	if (Town && !Town->IsStreetFull() && Waited < PeopleSeconds)
	{
		return TEXT("the people of the street");
	}
	return Waited < RestSeconds ? FindUnsettled(*World, Place, 6000.0) : FString();
}

FString FBCWholeWorld::AskHard(const UWorld& World, const FVector& Place, EBCWhole How, const AActor* Without, bool bPicture)
{
	// Beside a road the rooms of the houses come late at full speed, and nobody drives through them: a car only needs what carries it.
	const bool bDrives = How == EBCWhole::Here && Cast<IBCVehicleInterface>(Without) != nullptr;
	if (!bDrives && !BCGroundRescue::IsLoaded(&World, Place))
	{
		return TEXT("the piece of the map at this place");
	}
	if (!HasGround(World, Place, Without))
	{
		return TEXT("the ground");
	}
	if (!bPicture || !FApp::CanEverRender())
	{
		return FString();
	}
	if (How == EBCWhole::Arrive && !BCGroundRescue::IsLoadedAround(&World, Place))
	{
		return TEXT("the pieces of the map around");
	}
	if (const FString House = FindBrokenHouse(World, Place, How == EBCWhole::Arrive ? 12000.0 : 6000.0); !House.IsEmpty())
	{
		return House;
	}
	return IsPictureLost() ? FString(TEXT("the shaders of the sky or the ground")) : FString();
}

void FBCWholeWorld::AskAgain(const UWorld& World, const FVector& Place)
{
	UE_LOG(LogBC, Warning, TEXT("World: asks again for what is missing at %s"), *Place.ToCompactString());
	for (const FHouse& House : Houses)
	{
		const AActor* Actor = House.Actor.Get();
		if (!Actor || Actor->GetWorld() != &World || FVector::DistSquared2D(House.Middle, Place) > FMath::Square(20000.0 + House.Reach))
		{
			continue;
		}
		for (const FHousePart& One : House.Parts)
		{
			UPrimitiveComponent* Part = One.Part.Get();
			if (Part && (!Part->IsRegistered() || (Part->IsVisible() && !Part->GetSceneProxy()) || (Part->IsCollisionEnabled() && !Part->IsPhysicsStateCreated())))
			{
				// Out of the world and in again: picture and walls are made anew.
				Part->ReregisterComponent();
			}
		}
	}
#if WITH_EDITOR
	for (const TCHAR* Path : { TEXT("/Game/Generated/Environment/M_Sky.M_Sky"), TEXT("/Game/Generated/Surfaces/MI_Landscape.MI_Landscape") })
	{
		UMaterialInterface* Material = FindObject<UMaterialInterface>(nullptr, Path);
		const bool bIdle = !GShaderCompilingManager || GShaderCompilingManager->GetNumRemainingJobs() == 0;
		if (Material && bIdle && !Material->IsComplete())
		{
			Material->EnsureIsComplete();
		}
	}
#endif
}

void FBCWholeWorld::Help(const UWorld& World, const FVector& Place)
{
	const double Now = FPlatformTime::Seconds();
	if (Cover.CountedFor != Cover.HardSince)
	{
		Cover.CountedFor = Cover.HardSince;
		Cover.CountedAt = Now;
		Cover.Waited = Cover.ShadersWaited = 0.0;
	}
	const double Step = FMath::Clamp(Now - Cover.CountedAt, 0.0, 0.5);
	Cover.CountedAt = Now;
	if (IsPictureLost())
	{
		int32 Jobs = 0;
#if WITH_EDITOR
		Jobs = GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
#endif
		// A slow computer that makes one after the other is not stuck, and to load the town anew would not make it faster.
		Cover.ShadersWaited = Jobs != Cover.Jobs ? 0.0 : Cover.ShadersWaited + Step;
		Cover.Jobs = Jobs;
	}
	else
	{
		// The time of the shaders does not count for a house that is missing after them.
		Cover.ShadersWaited = 0.0;
		Cover.Waited += Step;
	}
	if (FMath::Max(Cover.Waited, Cover.ShadersWaited) > AgainSeconds && !Cover.bAskedAgain)
	{
		Cover.bAskedAgain = true;
		AskAgain(World, Place);
	}
	if (Cover.bHelped || (Cover.Waited < HelpSeconds && Cover.ShadersWaited < ShaderHelpSeconds))
	{
		return;
	}
	Cover.bHelped = true;
	++Helped;
	Wanted = LoadedAnew == 0 ? EBCWholeHelp::LoadAnew : EBCWholeHelp::FirstPage;
	UE_LOG(LogBC, Error, TEXT("World: still not whole after %.0f s at %s. Missing: %s. %s"), Now - Cover.HardSince, *Place.ToCompactString(), *Cover.What,
		Wanted == EBCWholeHelp::LoadAnew ? TEXT("The town is loaded anew.") : TEXT("Back to the first page."));
	LoadedAnew = Wanted == EBCWholeHelp::LoadAnew ? 1 : 0;
	LoadedAnewAt = Now;
}

EBCWholeHelp FBCWholeWorld::TakeHelp()
{
	const EBCWholeHelp Now = Wanted;
	Wanted = EBCWholeHelp::None;
	return Now;
}

int32 FBCWholeWorld::CountHelp()
{
	return Helped;
}

void FBCWholeWorld::AddSky(UStaticMeshComponent& Dome)
{
	AActor* Rig = Dome.GetOwner();
	if (!Rig)
	{
		return;
	}
	Houses.RemoveAllSwap([Rig](const FHouse& One) { return !One.Actor.IsValid() || One.Actor.Get() == Rig; });
	FHouse& Made = Houses.AddDefaulted_GetRef();
	Made.Actor = Rig;
	Made.Since = FPlatformTime::Seconds();
	// It is over every place.
	Made.Reach = 1.0e9;
	Made.Parts.AddDefaulted_GetRef().Part = &Dome;
}

void FBCWholeWorld::SetNeverBuilt(const UWorld& World, int32 Expected, const TArray<FName>& Names)
{
	NeverBuilt = Names;
	if (Names.IsEmpty())
	{
		UE_LOG(LogBC, Log, TEXT("World: all %d houses of %s are there"), Expected, *World.GetName());
		return;
	}
	UE_LOG(LogBC, Error, TEXT("World: %d of the %d houses of %s were never built: %s"), Names.Num(), Expected, *World.GetName(), *FString::JoinBy(Names, TEXT(", "), [](const FName& Name) { return Name.ToString(); }));
}

const TArray<FName>& FBCWholeWorld::GetNeverBuilt()
{
	return NeverBuilt;
}

bool FBCWholeWorld::HasGround(const UWorld& World, const FVector& Place, const AActor* Without)
{
	if (BCGroundRescue::IsSolid(&World, Place, 60.0, 400.0, Without))
	{
		return true;
	}
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(&World);
	if (!Map || !Map->IsReady())
	{
		// A test yard: anything below, however far.
		return BCGroundRescue::IsSolid(&World, Place, 60000.0, 60000.0, Without);
	}
	// On a roof, in the air, over water or known only by the place on the map: then the land there has to answer.
	return BCGroundRescue::IsSolid(&World, FVector(Place.X, Place.Y, Map->GetGroundHeight(Place.X, Place.Y)), 250.0, 400.0, Without);
}

void FBCWholeWorld::AddHouse(AActor& House)
{
	FHouse& Made = Houses.AddDefaulted_GetRef();
	Made.Actor = &House;
	Made.Since = FPlatformTime::Seconds();
	const FBox Box = House.GetComponentsBoundingBox(true);
	Made.Middle = Box.IsValid ? Box.GetCenter() : House.GetActorLocation();
	Made.Reach = Box.IsValid ? Box.GetExtent().Size2D() : 0.0;
	TInlineComponentArray<UStaticMeshComponent*> Parts(&House);
	for (UStaticMeshComponent* Part : Parts)
	{
		// A sign, a lamp or a pane keeps nobody out, and what has no mesh is never drawn and never solid. The walls one sees have no body of their own far away: a plain unseen box
		// stands for them (near_only and hull in bc/world_buildings.py). Both are asked for.
		if (Part->GetStaticMesh() && (Part->IsCollisionEnabled() || Part->IsVisible()) && Part->Bounds.SphereRadius > SmallestWall)
		{
			Made.Parts.AddDefaulted_GetRef().Part = Part;
		}
	}
}

void FBCWholeWorld::RemoveHouse(AActor& House)
{
	Houses.RemoveAllSwap([&House](const FHouse& One) { return !One.Actor.IsValid() || One.Actor.Get() == &House; });
	const UWorld* World = House.GetWorld();
	if (World && House.IsActorBeingDestroyed() && !World->bIsTearingDown && !World->GetWorldPartition())
	{
		// Such a map is there as a whole. Nothing in the game may take a house out of it.
		UE_LOG(LogBC, Warning, TEXT("World: the house %s was taken out of the map while it was played."), *House.GetName());
	}
}

FString FBCWholeWorld::FindBrokenHouse(const UWorld& World, const FVector& Place, double Radius)
{
	const double Now = FPlatformTime::Seconds();
	for (FHouse& House : Houses)
	{
		const AActor* Actor = House.Actor.Get();
		if (!Actor || Actor->GetWorld() != &World || Actor->IsHidden() || FVector::DistSquared2D(House.Middle, Place) > FMath::Square(Radius + House.Reach))
		{
			continue;
		}
		const bool bNew = Now - House.Since < NewHouseSeconds;
		for (FHousePart& One : House.Parts)
		{
			UPrimitiveComponent* Part = One.Part.Get();
			const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Part);
			if (!Part || (Many && Many->GetInstanceCount() == 0))
			{
				continue;
			}
			// The plain walls that only stop bodies are never drawn.
			const bool bWantsPicture = Part->IsVisible();
			const bool bDrawn = Part->IsRegistered() && Part->GetSceneProxy() != nullptr;
			const bool bWantsBody = Part->IsCollisionEnabled();
			const bool bSolid = Part->IsRegistered() && Part->IsPhysicsStateCreated();
			if ((bWantsPicture && !bDrawn && (One.bDrawn || bNew)) || (bWantsBody && !bSolid && (One.bSolid || bNew)))
			{
				return FString::Printf(TEXT("the house %s, %s is not %s"), *Actor->GetName(), *Part->GetName(), bWantsPicture && !bDrawn ? TEXT("drawn") : TEXT("solid"));
			}
			One.bDrawn |= bDrawn;
			One.bSolid |= bSolid;
		}
	}
	return FString();
}

FString FBCWholeWorld::FindUnsettled(const UWorld& World, const FVector& Place, double Radius)
{
	for (TActorIterator<APawn> It(&World); It; ++It)
	{
		const APawn* One = *It;
		if (One->IsHidden() || FVector::DistSquared2D(One->GetActorLocation(), Place) > FMath::Square(Radius))
		{
			continue;
		}
		if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(One))
		{
			bool bSomebody = false;
			for (int32 Seat = 0; Seat < Car->GetNumSeats() && !bSomebody; ++Seat)
			{
				bSomebody = Car->GetOccupant(Seat) != nullptr;
			}
			if (!bSomebody && One->GetVelocity().SizeSquared() > FMath::Square(8.0))
			{
				return FString::Printf(TEXT("the car %s still moves"), *One->GetName());
			}
		}
		else if (const ACharacter* Person = Cast<ACharacter>(One); Person && Person->GetMesh() && !Person->GetMesh()->GetSkeletalMeshAsset())
		{
			return FString::Printf(TEXT("%s has no body yet"), *One->GetName());
		}
	}
	return FString();
}

bool FBCWholeWorld::IsCovered()
{
	return Cover.bOn;
}

bool FBCWholeWorld::MayPause()
{
	return Cover.bOn && FPlatformTime::Seconds() - Cover.Since < PauseSeconds;
}

bool FBCWholeWorld::Watch(APlayerController& Player, bool bPlaying)
{
	const UWorld* World = Player.GetWorld();
	const double Now = FPlatformTime::Seconds();
	if (Cover.World.Get() != World)
	{
		Cover = FCover();
		Cover.World = World;
	}
	IBCPlayerInterface* Hands = Cast<IBCPlayerInterface>(&Player);
	const APawn* Person = Hands ? Hands->GetPlayerCharacter() : nullptr;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	const auto Uncover = [Hands]()
	{
		Cover.bOn = Cover.bAskedAgain = Cover.bHelped = false;
		Cover.LackSince = Cover.HardSince = 0.0;
		if (Hands)
		{
			Hands->SetInputBlocked(WholeSource, false);
		}
	};
	if (!bPlaying || !World || !Body)
	{
		if (Cover.bOn || Cover.HardSince > 0.0)
		{
			Uncover();
		}
		return false;
	}
	if (Body->IsHeldForGround())
	{
		// Behind the picture already, and let go by the same questions. Only help has to come from here.
		if (Cover.bOn)
		{
			Uncover();
		}
		if (Now >= Cover.Next)
		{
			Cover.Next = Now + 0.2;
			const FVector Spot = Person->GetActorLocation();
			Cover.What = AskHard(*World, Spot, EBCWhole::Arrive, Person, true);
			if (Cover.What.IsEmpty())
			{
				Cover.HardSince = 0.0;
				Cover.bAskedAgain = Cover.bHelped = false;
			}
			else
			{
				Cover.HardSince = Cover.HardSince > 0.0 ? Cover.HardSince : Now;
				Help(*World, Spot);
			}
		}
		return false;
	}
	const AActor* Ride = Body->GetSeat().Vehicle;
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Ride);
	if (Cover.bOn)
	{
		// In every frame, or the controller gives the keys back.
		Hands->SetInputBlocked(WholeSource, true);
		UBCVehicleServiceBase* Cars = Car && Car->GetOccupant(0) == Person ? UBCVehicleServiceBase::Get(World) : nullptr;
		if (Cars)
		{
			// The brake of a car that stands is its reverse gear.
			const bool bRolls = Ride->GetVelocity().SizeSquared2D() > FMath::Square(150.0);
			Cars->SetLocalDriveInput(0.f, bRolls ? 1.f : 0.f, 0.f, !bRolls);
		}
	}
	if (Now < Cover.Next)
	{
		return Cover.bOn;
	}
	Cover.Next = Now + (Cover.bOn ? 0.1 : 0.2);

	const AActor& Mover = Car ? *Ride : *static_cast<const AActor*>(Person);
	const FVector Here = Mover.GetActorLocation();
	Cover.What = Ask(World, Here, EBCWhole::Here, 0.0, &Mover, true);
	if (Cover.What.IsEmpty() && Player.PlayerCameraManager)
	{
		// The camera of a scene can be at the other end of the town.
		const FVector Eye = Player.PlayerCameraManager->GetCameraLocation();
		Cover.What = FVector::DistSquared2D(Eye, Here) > FMath::Square(3000.0) ? FindBrokenHouse(*World, Eye, 6000.0) : FString();
	}
	const FVector Velocity = Mover.GetVelocity();
	if (Cover.What.IsEmpty() && Velocity.SizeSquared2D() > FMath::Square(200.0) && World->GetWorldPartition())
	{
		// A second ahead, and as far as a hard stop needs. Only a piece that is still coming counts: behind the edge of the land there is never any ground.
		const double Speed = Velocity.Size2D();
		for (const double Way : { Speed, Speed + Speed * Speed / 1400.0 })
		{
			const FVector Ahead = Here + Velocity.GetSafeNormal2D() * Way;
			if (!HasGround(*World, Ahead, &Mover) && !BCGroundRescue::IsLoaded(World, Ahead))
			{
				Cover.What = TEXT("the way ahead");
				break;
			}
		}
	}

	if (!Cover.What.IsEmpty())
	{
		Cover.LackSince = Cover.LackSince > 0.0 ? Cover.LackSince : Now;
		if (!Cover.bOn && Now - Cover.LackSince >= GapSeconds)
		{
			Cover.bOn = true;
			Cover.Since = Now;
			Cover.HardSince = Cover.HardSince > 0.0 ? Cover.HardSince : Now;
			UE_LOG(LogBC, Warning, TEXT("World: not whole at %s, covered. Missing: %s"), *Here.ToCompactString(), *Cover.What);
		}
		else if (Cover.bOn)
		{
			// Shown again only when it is whole: nobody sees a half town because the time is up.
			Help(*World, Here);
		}
	}
	else
	{
		Cover.LackSince = 0.0;
		LoadedAnew = Now - LoadedAnewAt > CalmSeconds ? 0 : LoadedAnew;
		if (!Cover.bOn)
		{
			Cover.HardSince = 0.0;
			Cover.bAskedAgain = Cover.bHelped = false;
		}
		if (Cover.bOn && Now - Cover.Since > ShortestCover)
		{
			UE_LOG(LogBC, Log, TEXT("World: whole again after %.1f s"), Now - Cover.Since);
			Uncover();
		}
	}
	return Cover.bOn;
}

bool FBCWholeWorld::IsPictureLost()
{
#if WITH_EDITOR
	struct FWatched
	{
		const TCHAR* Path;
		TWeakObjectPtr<UMaterialInterface> Material;
		/** It was whole once. What never is whole, by the count of the engine, says nothing. */
		bool bWhole = false;
	};
	static FWatched Watched[] = {
		{ TEXT("/Game/Generated/Environment/M_Sky.M_Sky") },
		{ TEXT("/Game/Generated/Surfaces/MI_Landscape.MI_Landscape") }
	};
	static bool bLost = false;
	static bool bGaveUp = false;
	static double Next = 0.0;
	static double LostSince = 0.0;
	static double MissedSince = 0.0;
	static double WholeSince = 0.0;
	static int32 Times = 0;
	const double Now = FPlatformTime::Seconds();
	if (GIsEditor || bGaveUp || Now < Next)
	{
		return bLost;
	}
	Next = Now + 0.1;
	FString Which;
	for (FWatched& One : Watched)
	{
		if (!One.Material.IsValid())
		{
			One.Material = FindObject<UMaterialInterface>(nullptr, One.Path);
			One.bWhole = false;
		}
		if (const UMaterialInterface* Material = One.Material.Get())
		{
			const bool bWhole = Material->IsComplete();
			Which += One.bWhole && !bWhole ? FString(TEXT(" ")) + Material->GetName() : FString();
			One.bWhole |= bWhole;
		}
	}
	const int32 Jobs = GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
	// A count that is off for a moment, or while nothing is being made, is no loss.
	MissedSince = Which.IsEmpty() || (!bLost && Jobs == 0) ? 0.0 : MissedSince > 0.0 ? MissedSince : Now;
	WholeSince = !Which.IsEmpty() ? 0.0 : WholeSince > 0.0 ? WholeSince : Now;
	if (!bLost && MissedSince > 0.0 && Now - MissedSince > 0.25)
	{
		bLost = true;
		LostSince = Now;
		UE_LOG(LogBC, Warning, TEXT("Picture: lost the shaders of%s in the middle of the game, %d to make"), *Which, Jobs);
	}
	else if (bLost && Which.IsEmpty() && (Jobs == 0 || Now - WholeSince > 15.0))
	{
		// Sky and ground are back, and the houses have had their time. Shaders that come in all the time keep nobody behind the curtain. After the third time it stays up.
		bLost = false;
		bGaveUp = ++Times >= 3;
		UE_LOG(LogBC, Warning, TEXT("Picture: whole again after %.0f s"), Now - LostSince);
	}
	return bLost;
#else
	return false;
#endif
}
