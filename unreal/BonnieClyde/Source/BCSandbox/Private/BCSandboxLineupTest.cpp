// Needs the real characters and cars; it is left out while they are not in the source.
#if WITH_DEV_AUTOMATION_TESTS && __has_include("BCCharacter.h")

#include "BCCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

/** All ten playable characters in a row: does each have its own body, and what do they cost together. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCSandboxLineupTest, "BC.Sandbox.Lineup", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FBCSandboxLineupTest::RunTest(const FString&)
{
	struct FState
	{
		double Started = -1.;
		TArray<ABCCharacter*> People;
		ABCCharacter* Player = nullptr;
		ACameraActor* Camera = nullptr;
		double Frame = 0., Gpu = 0.;
		int32 Frames = 0;
	};
	static const TCHAR* Names[] = { TEXT("clyde"), TEXT("bonnie"), TEXT("buck"), TEXT("blanche"), TEXT("dillinger"), TEXT("floyd"), TEXT("nelson"), TEXT("kelly"), TEXT("ma_barker"), TEXT("st_clair") };
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto For = [State](double Seconds, TFunction<void(bool bFirst)> Tick, TFunction<bool()> Ready = nullptr)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Seconds, Tick, Ready]
		{
			const double Now = FPlatformTime::Seconds();
			const bool bFirst = State->Started < 0.;
			if (bFirst) { State->Started = Now; }
			if (Tick) { Tick(bFirst); }
			const bool bOver = Now - State->Started >= Seconds;
			if (Ready ? !Ready() && !bOver : !bOver) { return false; }
			State->Started = -1.;
			return true;
		}));
	};
	const auto Look = [State](const FVector& Eye, const FVector& At, float Fov)
	{
		State->Camera->SetActorLocationAndRotation(Eye, (At - Eye).Rotation());
		State->Camera->GetCameraComponent()->SetFieldOfView(Fov);
	};
	const auto Shot = [For](const FString& Name) { For(0.4, [Name](bool bFirst) { if (bFirst) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Lineup_%s.png"), *Name), false, false); } }); };

	For(0., [](bool) { GEngine->Exec(AutomationCommon::GetAnyGameWorld(), TEXT("Open /Game/Generated/Sandbox/L_Sandbox?game=/Script/BCOnline.BCOnlineGameMode")); });
	For(60., nullptr, [State]
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		State->Player = Player ? Cast<ABCCharacter>(Player->GetPawn()) : nullptr;
		return State->Player && World->GetName() == TEXT("L_Sandbox") && State->Player->GetMesh()->GetSkeletalMeshAsset();
	});
	// Open ground, everybody looking along -X with the sun on them.
	const FVector Middle(-6000.f, -4000.f, 0.f);
	For(2., [this, State, Middle, Look](bool bFirst)
	{
		if (!bFirst) { return; }
		UWorld* World = State->Player->GetWorld();
		GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			FActorSpawnParameters Spawn;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ABCCharacter* Person = World->SpawnActor<ABCCharacter>(State->Player->GetClass(), Middle + FVector(0.f, (Index - 4.5f) * 85.f, 99.f), FRotator(0.f, 180.f, 0.f), Spawn);
			if (!Person) { AddError(FString::Printf(TEXT("Could not place %s"), Names[Index])); continue; }
			Person->GetCharacterMovement()->bRunPhysicsWithNoController = true;
			Person->SetCast(Names[Index]);
			State->People.Add(Person);
		}
		State->Camera = World->SpawnActor<ACameraActor>();
		State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		World->GetFirstPlayerController()->SetViewTarget(State->Camera);
		Look(Middle + FVector(-900.f, 0.f, 130.f), Middle + FVector(0.f, 0.f, 88.f), 56.f);
	});
	For(40., nullptr, [State]
	{
		for (int32 Index = 0; Index < State->People.Num(); ++Index)
		{
			const USkeletalMesh* Mesh = State->People[Index]->GetMesh()->GetSkeletalMeshAsset();
			if (!Mesh || !Mesh->GetPathName().Contains(FString::Printf(TEXT("/%s/"), Names[Index]))) { return false; }
		}
		return true;
	});
	For(4., nullptr);
	Shot(TEXT("All"));
	For(0., [this, State](bool)
	{
		for (int32 Index = 0; Index < State->People.Num(); ++Index)
		{
			ABCCharacter* Person = State->People[Index];
			const USkeletalMesh* Mesh = Person->GetMesh()->GetSkeletalMeshAsset();
			TArray<USkeletalMeshComponent*> Parts;
			Person->GetComponents(Parts);
			int32 Worn = 0, Triangles = 0, Lods = 0;
			for (const USkeletalMeshComponent* Part : Parts)
			{
				const USkeletalMesh* Piece = Part->GetSkeletalMeshAsset();
				const FSkeletalMeshRenderData* Data = Piece ? Piece->GetResourceForRendering() : nullptr;
				if (!Data) { continue; }
				++Worn;
				Lods = FMath::Max(Lods, Data->LODRenderData.Num());
				for (const FSkelMeshRenderSection& Section : Data->LODRenderData[0].RenderSections) { Triangles += Section.NumTriangles; }
			}
			TArray<UStaticMeshComponent*> Fixed;
			Person->GetComponents(Fixed);
			FString Hat;
			for (const UStaticMeshComponent* One : Fixed) { if (One->GetStaticMesh() && One->GetStaticMesh()->GetName().Contains(TEXT("hat"))) { Hat = One->GetStaticMesh()->GetName(); } }
			const float Floor = Person->GetActorLocation().Z - Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const FVector Head = Person->GetMesh()->GetSocketLocation(TEXT("head"));
			AddInfo(FString::Printf(TEXT("LINEUP %s: mesh %s, %d parts, %d triangles, %d levels, hat %s, head bone %.0f cm up, floor %.1f"), Names[Index], Mesh ? *Mesh->GetPathName() : TEXT("NONE"), Worn, Triangles, Lods, Hat.IsEmpty() ? TEXT("none") : *Hat, Head.Z - Floor, Floor));
			TestTrue(FString::Printf(TEXT("%s has their own body"), Names[Index]), Mesh && Mesh->GetPathName().Contains(FString::Printf(TEXT("/%s/"), Names[Index])));
		}
	});
	IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	For(0., [MaxFPS](bool) { MaxFPS->Set(0.f, ECVF_SetByCode); });
	for (int32 Turn = 0; Turn < 4; ++Turn)
	{
		const bool bShown = Turn % 2 == 0;
		For(1., [State, bShown](bool bFirst) { if (bFirst) { for (ABCCharacter* Person : State->People) { Person->SetActorHiddenInGame(!bShown); } } });
		For(3., [State](bool bFirst)
		{
			if (bFirst) { State->Frames = 0; State->Frame = State->Gpu = 0.; return; }
			++State->Frames; State->Frame += FApp::GetDeltaTime() * 1000.; State->Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
		});
		For(0., [this, State, bShown](bool) { const double N = FMath::Max(1, State->Frames); AddInfo(FString::Printf(TEXT("LINEUP cost, all ten %s: frame %.2f ms, GPU %.2f"), bShown ? TEXT("shown") : TEXT("hidden"), State->Frame / N, State->Gpu / N)); });
	}
	For(0.2, [State, MaxFPS](bool bFirst) { if (bFirst) { MaxFPS->Set(60.f, ECVF_SetByCode); for (ABCCharacter* Person : State->People) { Person->SetActorHiddenInGame(false); } } });
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
	{
		For(0.9, [State, Index, Look](bool bFirst)
		{
			if (!bFirst || !State->People.IsValidIndex(Index)) { return; }
			for (ABCCharacter* Person : State->People) { Person->SetActorHiddenInGame(Person != State->People[Index]); }
			const FVector Head = State->People[Index]->GetMesh()->GetSocketLocation(TEXT("head")) + FVector(0.f, 0.f, 7.f);
			Look(Head + FVector(-95.f, -28.f, 0.f), Head, 26.f);
		});
		Shot(FString::Printf(TEXT("%s_face"), Names[Index]));
		For(0.5, [State, Index, Look](bool bFirst)
		{
			if (!bFirst || !State->People.IsValidIndex(Index)) { return; }
			const FVector Hips(State->People[Index]->GetActorLocation().X, State->People[Index]->GetActorLocation().Y, 90.f);
			Look(Hips + FVector(-330.f, -120.f, 40.f), Hips, 34.f);
		});
		Shot(FString::Printf(TEXT("%s_full"), Names[Index]));
	}
	return true;
}

#endif
