#include "BCPreparing.h"

#include "BCFrameKeeper.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "Algo/Sort.h"
#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "ShaderPipelineCache.h"
#include "UObject/UObjectGlobals.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "Materials/MaterialInterface.h"
#include "ShaderCompiler.h"
#endif

FBCPending FBCPending::Now(const UWorld* World)
{
	FBCPending Out;
	Out.Shaders = static_cast<int32>(FShaderPipelineCache::NumPrecompilesRemaining());
#if WITH_EDITOR
	Out.Shaders += GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
	// Shaders are counted there as well.
	Out.Assets = FMath::Max(0, FAssetCompilingManager::Get().GetNumRemainingAssets() - Out.Shaders);
#endif
	Out.Files = GetNumAsyncPackages();
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	Out.Plants = Map ? Map->GetPlantsWaiting() : 0;
	return Out;
}

FString FBCPending::Describe() const
{
	FString Out;
	const auto Add = [&Out](int32 Count, const TCHAR* What)
	{
		if (Count > 0)
		{
			Out += FString::Printf(TEXT("%s%d %s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), Count, What);
		}
	};
	Add(Shaders, TEXT("shaders"));
	Add(Assets, TEXT("models and pictures"));
	Add(Files, TEXT("files"));
	Add(Plants, TEXT("squares of plants"));
	return Out;
}

FString FBCPending::DescribeMachine()
{
	const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
	int32 Editors = 0;
	int32 Workers = 0;
	int32 Others = 0;
	FPlatformProcess::FProcEnumerator Programs;
	while (Programs.MoveNext())
	{
		const FString Program = Programs.GetCurrent().GetName();
		Editors += Program.StartsWith(TEXT("UnrealEditor")) ? 1 : 0;
		Workers += Program.StartsWith(TEXT("ShaderCompile")) ? 1 : 0;
		Others += Program.StartsWith(TEXT("Blender")) || Program.StartsWith(TEXT("blender")) || Program.StartsWith(TEXT("clang")) ? 1 : 0;
	}
	return FString::Printf(TEXT("%s, %u GB of memory, %.1f GB used by the game; picture level %d, %s; running on this computer: %d Unreal, %d shader compilers, %d Blender or compiler"), *FPlatformMisc::GetCPUBrand(),
		FPlatformMemory::GetConstants().TotalPhysicalGB, static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / 1073741824.0, Settings ? static_cast<int32>(Settings->GetPreset()) : -1, *BCFrameKeeper::Describe(),
		Editors, Workers, Others);
}

FBCShowOnce& FBCPreparing::OnShow()
{
	static FBCShowOnce Event;
	return Event;
}

bool FBCPreparing::IsPictureLost()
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
	else if (bLost && ((Which.IsEmpty() && (Jobs == 0 || Now - WholeSince > 15.0)) || Now - LostSince > 120.0))
	{
		// Sky and ground are back, and the houses have had their time. Shaders that come in all the time keep nobody behind the curtain. After the third time it stays up.
		bLost = false;
		bGaveUp = !Which.IsEmpty() || ++Times >= 3;
		UE_LOG(LogBC, Warning, TEXT("Picture: %s after %.0f s"), Which.IsEmpty() ? TEXT("whole again") : TEXT("still not whole, shown all the same,"), Now - LostSince);
	}
	return bLost;
#else
	return false;
#endif
}

void FBCPreparing::ChooseRooms(const UWorld* World, const FVector& Middle)
{
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(World);
	if (!Houses)
	{
		return;
	}
	TArray<const FBCPlace*> Rooms;
	Houses->GetPlacesNear(Middle, 45000.f, Rooms);
	Rooms.RemoveAll([World](const FBCPlace* Place) { return !Place->bEnter || Place->bBoarded || !BCTestMap::IsSpotHere(World, Place->Transform.GetLocation()); });
	Algo::Sort(Rooms, [&Middle](const FBCPlace* A, const FBCPlace* B)
	{
		const bool bBankA = A->Use == TEXT("bank");
		const bool bBankB = B->Use == TEXT("bank");
		return bBankA != bBankB ? bBankA : FVector::DistSquared2D(A->Transform.GetLocation(), Middle) < FVector::DistSquared2D(B->Transform.GetLocation(), Middle);
	});
	for (int32 Index = 0; Index < FMath::Min(Rooms.Num(), 5); ++Index)
	{
		const FBCPlace& Place = *Rooms[Index];
		const double Yaw = Place.Transform.Rotator().Yaw;
		Views.Add(FTransform(FRotator(-6.0, Yaw + 180.0, 0.0), Place.Transform.TransformPositionNoScale(FVector(Place.HalfSize.X * 0.75, 0.0, 165.0))));
		Views.Add(FTransform(FRotator(-6.0, Yaw, 0.0), Place.Transform.TransformPositionNoScale(FVector(Place.HalfSize.X * -0.5, 0.0, 165.0))));
	}
}

void FBCPreparing::Choose(const APlayerController& Player)
{
	FVector Eye;
	FRotator Sight;
	Player.GetPlayerViewPoint(Eye, Sight);
	const APawn* Pawn = Player.GetPawn();
	const FVector Middle = Pawn ? Pawn->GetActorLocation() : Eye;
	// First to the side with the most room: the people and cars that are only shown stand there.
	const FVector Lens = Middle + FVector(0.0, 0.0, 140.0);
	const FCollisionQueryParams Room(SCENE_QUERY_STAT(BCPreparing), false, Pawn);
	double Widest = 0.0;
	int32 Best = 0;
	for (int32 Quarter = 0; Quarter < 4; ++Quarter)
	{
		FHitResult Wall;
		const bool bWall = Player.GetWorld()->LineTraceSingleByChannel(Wall, Lens, Lens + FRotator(0.0, Quarter * 90.0, 0.0).Vector() * 1600.0, ECC_Visibility, Room);
		const double Free = bWall ? Wall.Distance : 1600.0;
		if (Free > Widest)
		{
			Widest = Free;
			Best = Quarter;
		}
	}
	for (int32 Quarter = 0; Quarter < 4; ++Quarter)
	{
		Views.Add(FTransform(FRotator(-4.0, (Best + Quarter) * 90.0, 0.0), Lens));
	}
	ChooseRooms(Player.GetWorld(), Middle);
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(Player.GetWorld());
	if (!Map || !Map->IsReady())
	{
		return;
	}
	TArray<const FBCLot*> Near;
	for (const FBCLot& Lot : Map->GetLots())
	{
		if (FVector::DistSquared2D(Lot.Front, Middle) < FMath::Square(45000.0) && BCTestMap::IsSpotHere(Player.GetWorld(), Lot.Front))
		{
			Near.Add(&Lot);
		}
	}
	Near.Sort([&Middle](const FBCLot& A, const FBCLot& B) { return FVector::DistSquared2D(A.Front, Middle) < FVector::DistSquared2D(B.Front, Middle); });
	TArray<FVector> Taken = { Middle };
	for (const FBCLot* Lot : Near)
	{
		if (Taken.Num() > 9)
		{
			break;
		}
		if (Taken.ContainsByPredicate([Lot](const FVector& Other) { return FVector::DistSquared2D(Other, Lot->Front) < FMath::Square(5000.0); }))
		{
			continue;
		}
		Taken.Add(Lot->Front);
		FVector Place = Lot->Front + FRotator(0.0, Lot->Yaw, 0.0).Vector() * 600.0;
		Place.Z = Map->GetGroundHeight(Place.X, Place.Y) + 230.0;
		// Along the street both ways, and at the house.
		for (const double Turn : { 80.0, -80.0, 180.0 })
		{
			Views.Add(FTransform(FRotator(-3.0, Lot->Yaw + Turn, 0.0), Place));
		}
	}
}

void FBCPreparing::ShowTown(UWorld& World)
{
	const FVector Eye = Views[0].GetLocation();
	const double Yaw = Views[0].Rotator().Yaw;
	const FVector Ahead = FRotator(0.0, Yaw, 0.0).Vector();
	const FVector Side(-Ahead.Y, Ahead.X, 0.0);
	// The eye is 140 cm above the middle of the player.
	const FVector Ground = Eye - FVector(0.0, 0.0, 232.0);
	if (IBCAIService* People = IBCAIService::Get(&World))
	{
		static const TCHAR* const Looks[] = { TEXT("man_town"), TEXT("woman_town"), TEXT("worker"), TEXT("clerk"), TEXT("banker"), TEXT("farmer"), TEXT("guard"), TEXT("deputy"), TEXT("police"), TEXT("sheriff") };
		int32 Place = 0;
		for (const TCHAR* Look : Looks)
		{
			FBCAISpawn One;
			One.Look = Look;
			One.Seed = 8100 + Place;
			One.Transform = FTransform(FRotator(0.0, Yaw + 180.0, 0.0), Ground + Ahead * 460.0 + Side * ((Place - 4.5) * 80.0));
			if (APawn* Person = People->SpawnNPC(One))
			{
				Shown.Add(Person);
			}
			++Place;
		}
	}
	if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(&World))
	{
		static const TCHAR* const Models[] = { TEXT("ford_police"), TEXT("ford_model_a"), TEXT("ford_v8_sedan") };
		int32 Place = 0;
		for (const TCHAR* Model : Models)
		{
			FBCVehicleSpawn Car;
			Car.Model = Model;
			Car.Seed = 8100 + Place;
			Car.Transform = FTransform(FRotator(0.0, Yaw + 90.0, 0.0), Ground + Ahead * 950.0 + Side * ((Place - 1) * 520.0) + FVector(0.0, 0.0, 30.0));
			if (APawn* Whole = Vehicles->SpawnVehicle(Car))
			{
				Shown.Add(Whole);
			}
			++Place;
		}
	}
}

void FBCPreparing::Show()
{
	if (ACameraActor* Lens = Camera.Get())
	{
		Lens->SetActorTransform(Views[At]);
	}
}

bool FBCPreparing::Step(APlayerController& Player)
{
	// Until everything is there, or people stand in the street in grey. In the app the shaders are made already.
#if WITH_EDITOR
	constexpr double Longest = 1500.0;
#else
	constexpr double Longest = 300.0;
#endif
	// Whatever hangs must not keep anybody from playing: so long without anything getting done.
	constexpr double LongestStill = 60.0;
	const double Now = FPlatformTime::Seconds();
	if (At == INDEX_NONE)
	{
		Began = Last = Now;
		Text = TEXT("Preparing the town");
		Choose(Player);
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags |= RF_Transient;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Camera = Player.GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Views[0], Spawn);
		if (!Camera.IsValid())
		{
			return true;
		}
		Player.SetViewTarget(Camera.Get());
		At = 0;
		ShowTown(*Player.GetWorld());
		OnShow().Broadcast(*Player.GetWorld(), Views[0], Shown);
		Since = Restless = Moved = Now;
		return false;
	}
	const FBCPending Pending = FBCPending::Now(Player.GetWorld());
	// A new view is asked for one frame before it is drawn, and what it needs is known some frames later.
	if (Pending.Sum() > 0 || Now - Last > 0.12)
	{
		Restless = Now;
		bHadWork |= Pending.Shaders + Pending.Assets > 0;
	}
	Last = Now;
	if (Pending.Sum() != Rest)
	{
		Rest = Pending.Sum();
		Moved = Now;
	}
	const int32 ToMake = Pending.Shaders + Pending.Assets;
	Made += FMath::Max(0, Waiting - ToMake);
	Waiting = ToMake;
	Text = TEXT("Preparing the town");
	if (Made + Waiting > 0)
	{
		Text += FString::Printf(TEXT(": %s of %s"), *FText::AsNumber(Made).ToString(), *FText::AsNumber(Made + Waiting).ToString());
	}
	// The places that are done, and at the present one the part that is made. The first place has most of it, so it counts for half.
	const float Here = Made + Waiting > 0 ? static_cast<float>(Made) / (Made + Waiting) : 0.f;
	Share = FMath::Max(Share, At == 0 ? 0.5f * Here : 0.5f + 0.5f * (At - 1 + FMath::Min(Here, 0.9f)) / FMath::Max(1, Views.Num() - 1));
	if (Made > 50 && Now - Began > 15.0 && Now - Said > 5.0)
	{
		Said = Now;
		Left = (Now - Began) * (1.0 - Share) / FMath::Max(Share, 0.02f);
	}
	if (Said > 0.0)
	{
		const int32 Minutes = FMath::CeilToInt32(Left / 60.0);
		Text = FString(TEXT("Preparing the town")) + (Left < 50.0 ? FString(TEXT(", less than a minute")) : FString::Printf(TEXT(", about %d minute%s"), Minutes, Minutes == 1 ? TEXT("") : TEXT("s")));
	}
	if (Now - Began > Longest)
	{
		UE_LOG(LogBC, Warning, TEXT("Preparing: stopped after %.0f s at place %d of %d, still to do: %s"), Now - Began, At + 1, Views.Num(), *Pending.Describe());
		return true;
	}
	const bool bStill = Now - FMath::Max(Since, Moved) > LongestStill;
	if ((Now - Since > 0.5 && Now - Restless > 0.4) || bStill)
	{
		if (bStill)
		{
			++Hung;
			UE_LOG(LogBC, Warning, TEXT("Preparing: nothing was made for %.0f s at place %d of %d, still to do: %s"), LongestStill, At + 1, Views.Num(), *Pending.Describe());
		}
		// Nothing had to be made at the first places: this has been done before.
		if (++At >= Views.Num() || (At >= 4 && !bHadWork))
		{
			UE_LOG(LogBC, Log, TEXT("Preparing: %.0f s, %d of %d places"), Now - Began, At, Views.Num());
			return true;
		}
		Since = Restless = Now;
		Show();
	}
	return false;
}

void FBCPreparing::Finish(APlayerController* Player)
{
	if (ACameraActor* Lens = Camera.Get())
	{
		if (Player && Player->GetViewTarget() == Lens)
		{
			AActor* Back = Player->GetPawn() ? static_cast<AActor*>(Player->GetPawn()) : static_cast<AActor*>(Player);
			Player->SetViewTarget(Back);
		}
		Lens->Destroy();
	}
	Camera.Reset();
	for (const TWeakObjectPtr<AActor>& Thing : Shown)
	{
		if (AActor* Actor = Thing.Get())
		{
			Actor->Destroy();
		}
	}
	Shown.Reset();
	if (GEngine && At != INDEX_NONE)
	{
		// Still behind the curtain: what the start has left over is thrown away now, and not in the first minutes of play.
		GEngine->ForceGarbageCollection(true);
	}
}
