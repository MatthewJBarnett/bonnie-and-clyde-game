#include "BCPreparing.h"

#include "BCFrameKeeper.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "Algo/Sort.h"
#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "ShaderPipelineCache.h"
#include "UObject/UObjectGlobals.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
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
	for (int32 Quarter = 0; Quarter < 4; ++Quarter)
	{
		Views.Add(FTransform(FRotator(-4.0, Quarter * 90.0, 0.0), Middle + FVector(0.0, 0.0, 140.0)));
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

void FBCPreparing::Show()
{
	if (ACameraActor* Lens = Camera.Get())
	{
		Lens->SetActorTransform(Views[At]);
	}
}

bool FBCPreparing::Step(APlayerController& Player)
{
	// The whole of it, and one place at most: whatever hangs must not keep anybody from playing.
	constexpr double Longest = 480.0;
	constexpr double LongestHere = 45.0;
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
		OnShow().Broadcast(*Player.GetWorld(), Views[0], Shown);
		Since = Restless = Now;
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
	const int32 Left = Views.Num() - At;
	const double Each = (Now - Began) / (At + 1);
	const double Seconds = FMath::Min(Each * Left, Longest - (Now - Began));
	const FString Time = At < 2 ? FString() : Seconds > 90.0 ? FString::Printf(TEXT(", %d minutes left"), FMath::CeilToInt32(Seconds / 60.0)) : Seconds > 25.0 ? FString(TEXT(", about a minute left")) : FString(TEXT(", nearly done"));
	Text = TEXT("Preparing the town") + Time;
	if (Now - Began > Longest)
	{
		UE_LOG(LogBC, Warning, TEXT("Preparing: stopped after %.0f s at place %d of %d, still to do: %s"), Now - Began, At + 1, Views.Num(), *Pending.Describe());
		return true;
	}
	if ((Now - Since > 0.5 && Now - Restless > 0.4) || Now - Since > LongestHere)
	{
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
