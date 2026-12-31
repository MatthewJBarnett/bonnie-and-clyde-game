#include "BCStandIns.h"

#include "BCLog.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectIterator.h"

TArray<FString> BCStandIns::Find(const UWorld* World, double Metres)
{
	struct FFault
	{
		double Nearest = UE_DOUBLE_BIG_NUMBER;
		int32 Count = 0;
	};
	TMap<FString, FFault> Faults;
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->PlayerCameraManager)
	{
		return { TEXT("no camera to look from") };
	}
	const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();
	for (TObjectIterator<UMeshComponent> It; It; ++It)
	{
		const UMeshComponent* Mesh = *It;
		const AActor* Owner = Mesh->GetOwner();
		if (Mesh->GetWorld() != World || !Mesh->IsRegistered() || !Owner || Owner->IsHidden() || Mesh->bHiddenInGame || !Mesh->IsVisible())
		{
			continue;
		}
		const double Distance = FMath::Sqrt(Mesh->Bounds.GetBox().ComputeSquaredDistanceToPoint(Eye)) / 100.0;
		if (Distance > Metres)
		{
			continue;
		}
		FString Model;
		int32 Slots = 0;
		if (const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Mesh))
		{
			const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Mesh);
			if (!Static->GetStaticMesh() || (Many && Many->GetInstanceCount() == 0))
			{
				continue;
			}
			Model = Static->GetStaticMesh()->GetPathName();
			Slots = Static->GetNumMaterials();
		}
		else if (const USkeletalMeshComponent* Skinned = Cast<USkeletalMeshComponent>(Mesh))
		{
			if (!Skinned->GetSkeletalMeshAsset())
			{
				continue;
			}
			Model = Skinned->GetSkeletalMeshAsset()->GetPathName();
			Slots = Skinned->GetNumMaterials();
		}
		else
		{
			continue;
		}
		FString Fault = Model.StartsWith(TEXT("/Engine/Tutorial")) ? FString(TEXT("the engine's dummy")) : FString();
		for (int32 Slot = 0; Slot < Slots && Fault.IsEmpty(); ++Slot)
		{
			const UMaterialInterface* Surface = Mesh->GetMaterial(Slot);
			const FString Path = Surface ? Surface->GetPathName() : FString();
			// Simple shapes of the engine are allowed when they wear a surface of ours: signs, beams, flat pictures.
			if (Path.IsEmpty() || Path.StartsWith(TEXT("/Engine/")) || Path.Contains(TEXT("StandIn")))
			{
				Fault = FString::Printf(TEXT("%s, surface %d is %s"), Model.StartsWith(TEXT("/Engine/")) ? TEXT("a stand-in") : TEXT("no material"), Slot, Path.IsEmpty() ? TEXT("empty") : *Path);
			}
			else if (const UMaterialInterface* Base = Surface->GetMaterial(); !Base || Base->GetPathName().StartsWith(TEXT("/Engine/")))
			{
				// A changed copy made at run time hides whose child it is.
				Fault = FString::Printf(TEXT("%s, surface %d comes from %s"), Model.StartsWith(TEXT("/Engine/")) ? TEXT("a stand-in") : TEXT("no material"), Slot, Base ? *Base->GetPathName() : TEXT("nothing"));
			}
		}
		if (!Fault.IsEmpty())
		{
			FFault& Entry = Faults.FindOrAdd(FString::Printf(TEXT("%s of %s (%s): %s"), *Mesh->GetName(), *Owner->GetClass()->GetName(), *Model, *Fault));
			Entry.Nearest = FMath::Min(Entry.Nearest, Distance);
			++Entry.Count;
		}
	}
	Faults.ValueSort([](const FFault& A, const FFault& B) { return A.Nearest < B.Nearest; });
	TArray<FString> Lines;
	for (const TPair<FString, FFault>& Pair : Faults)
	{
		Lines.Add(FString::Printf(TEXT("%.0f m, %d times: %s"), Pair.Value.Nearest, Pair.Value.Count, *Pair.Key));
	}
	return Lines;
}

namespace
{
	void Report(const TArray<FString>& Arguments, UWorld* World)
	{
		const double Metres = Arguments.Num() > 0 ? FMath::Max(1.0, FCString::Atod(*Arguments[0])) : 100.0;
		const TArray<FString> Lines = BCStandIns::Find(World, Metres);
		for (const FString& Line : Lines)
		{
			UE_LOG(LogBC, Error, TEXT("BC.StandIns: %s"), *Line);
		}
		UE_LOG(LogBC, Display, TEXT("BC.StandIns: %d kinds of faults within %.0f m"), Lines.Num(), Metres);
	}

	FAutoConsoleCommandWithWorldAndArgs StandInsCommand(TEXT("BC.StandIns"), TEXT("BC.StandIns <metres, 100>: lists every box that stands in for a model and every surface without a material of ours around the camera."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Report));
}

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Looks once a second for 40 seconds: the worst moment is while things are still loading. */
	class FBCStandInsWatch : public IAutomationLatentCommand
	{
	public:
		explicit FBCStandInsWatch(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			const double Now = FPlatformTime::Seconds();
			Began = Began == 0.0 ? Now : Began;
			UWorld* World = nullptr;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				World = Context.World() && Context.World()->IsGameWorld() && Context.World()->GetFirstPlayerController() ? Context.World() : World;
			}
			if (World && Now > Next)
			{
				Next = Now + 1.0;
				++Looks;
				for (const FString& Line : BCStandIns::Find(World))
				{
					FString When;
					FString What;
					Line.Split(TEXT(": "), &When, &What);
					if (!Said.Contains(What))
					{
						Said.Add(What);
						Test->AddError(FString::Printf(TEXT("%.0f s: %s"), Now - Began, *Line));
					}
				}
			}
			if (Now - Began < 40.0)
			{
				return false;
			}
			Test->TestTrue(TEXT("there was a game to look at"), Looks > 0);
			return true;
		}

	private:
		FAutomationTestBase* Test;
		TSet<FString> Said;
		double Began = 0.0;
		double Next = 0.0;
		int32 Looks = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCStandInsTest, "BC.Look.StandIns", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCStandInsTest::RunTest(const FString&)
{
	AddCommand(new FBCStandInsWatch(this));
	return true;
}

#endif
