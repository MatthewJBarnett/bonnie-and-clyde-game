#include "CoreMinimal.h"

// BC.Look.Faces: stand before somebody in the shade and type it. Six seconds, four pictures in Saved/Faces: the face without and with the light beside the camera,
// a quick turn with the blur of before and with the one of now. The log says whether the ray settings have arrived.

#if !UE_BUILD_SHIPPING

#include "BCLog.h"
#include "Components/SkeletalMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

namespace BCBeforeAfter
{
	struct FRun
	{
		TWeakObjectPtr<UWorld> World;
		FRotator Sight = FRotator::ZeroRotator;
		float Blur = 0.5f;
		float Clock = 0.f;
		int32 Step = 0;
	};
	FRun Run;
	bool bRunning = false;

	void Fill(UWorld& World, float Value)
	{
		int32 Count = 0;
		for (TObjectIterator<USkeletalMeshComponent> It; It; ++It)
		{
			if (It->GetWorld() != &World || !It->IsRegistered())
			{
				continue;
			}
			for (int32 Index = 0; Index < It->GetNumMaterials(); ++Index)
			{
				const UMaterialInterface* Skin = It->GetMaterial(Index);
				float Before = 0.f;
				// Only skin and eyes have this number.
				if (Skin && Skin->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("FaceFill"))), Before))
				{
					if (UMaterialInstanceDynamic* Own = It->CreateDynamicMaterialInstance(Index))
					{
						Own->SetScalarParameterValue(TEXT("FaceFill"), Value);
						++Count;
					}
				}
			}
		}
		if (Count == 0)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Look.Faces: nobody here has skin with FaceFill: the materials are older than the program"));
		}
	}

	void Number(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, static_cast<EConsoleVariableFlags>(static_cast<uint32>(Variable->GetFlags()) & static_cast<uint32>(ECVF_SetByMask)));
		}
	}

	float Read(const TCHAR* Name)
	{
		const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		return Variable ? Variable->GetFloat() : -1.f;
	}

	void Shoot(const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Faces") / Name), false, false);
	}

	bool Tick(float DeltaSeconds)
	{
		UWorld* World = Run.World.Get();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player)
		{
			Number(TEXT("r.MotionBlur.Scale"), Run.Blur);
			bRunning = false;
			return false;
		}
		Run.Clock += DeltaSeconds;
		// What is done, and after how many seconds.
		constexpr float Times[] = { 0.f, 1.2f, 1.4f, 2.6f, 2.8f, 3.4f, 3.6f, 4.2f, 4.5f };
		const bool bDue = Run.Step < UE_ARRAY_COUNT(Times) && Run.Clock >= Times[Run.Step];
		const int32 Step = bDue ? Run.Step++ : INDEX_NONE;
		switch (Step)
		{
		case 0: Fill(*World, 0.f); break;
		case 1: Shoot(TEXT("face_before.png")); break;
		case 2: Fill(*World, 1.f); break;
		case 3: Shoot(TEXT("face_after.png")); break;
		// The amount is a third of what it was, so three times the scale shows the blur of before.
		case 4: Number(TEXT("r.MotionBlur.Scale"), Run.Blur * 3.f); Number(TEXT("r.MotionBlur.Max"), 4.f); break;
		case 5: Shoot(TEXT("turn_before.png")); break;
		case 6: Number(TEXT("r.MotionBlur.Scale"), Run.Blur); Number(TEXT("r.MotionBlur.Max"), -1.f); break;
		case 7: Shoot(TEXT("turn_after.png")); break;
		case 8:
			Player->SetControlRotation(Run.Sight);
			UE_LOG(LogBC, Display, TEXT("FACES result: four pictures in Saved/Faces. Rays: radius %.0f, angle %.0f, land %.1f (wanted 12000, 2 and 0.2 on High and Ultra)"), Read(TEXT("r.RayTracing.Culling.Radius")), Read(TEXT("r.RayTracing.Culling.Angle")), Read(TEXT("r.RayTracing.Geometry.Landscape.FractionalLODUpdateThreshold")));
			bRunning = false;
			return false;
		default: break;
		}
		if (Run.Step >= 5)
		{
			// As quickly as somebody who looks for a noise: 150 degrees a second.
			Player->SetControlRotation(Player->GetControlRotation() + FRotator(0.0, 150.0 * DeltaSeconds, 0.0));
		}
		return true;
	}

	void Start(UWorld* World)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || bRunning)
		{
			return;
		}
		bRunning = true;
		Run = FRun();
		Run.World = World;
		Run.Sight = Player->GetControlRotation();
		Run.Blur = Read(TEXT("r.MotionBlur.Scale"));
		IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("Faces")), true);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
	}

	FAutoConsoleCommandWithWorld FacesCommand(TEXT("BC.Look.Faces"), TEXT("BC.Look.Faces: stand before somebody in the shade. Four pictures in Saved/Faces: the face and a quick turn, before and after."), FConsoleCommandWithWorldDelegate::CreateStatic(&Start));
}

#endif
