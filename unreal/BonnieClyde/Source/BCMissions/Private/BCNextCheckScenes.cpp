// The step "scenes" of Scripts/check_next.sh: every scene and every talk of the jobs in Grapevine one after the other, in four ways, and the town must be there all the time.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "BCMissionRun.h"
#include "BCMissionsComponent.h"
#include "BCMissionWorld.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"

namespace BCSceneCheck
{
	struct FJob
	{
		const TCHAR* Id;
		/** Who is shot before it, the fourth time. */
		const TCHAR* Who;
	};
	const FJob Jobs[] = { { TEXT("gv_opening"), TEXT("knuckles_doyle") }, { TEXT("bk_grapevine"), TEXT("knuckles_doyle") }, { TEXT("sm_bounty_dead_only"), TEXT("opal_reeves") } };
	const TCHAR* const Ways[] = { TEXT("whole"), TEXT("skipped at the start"), TEXT("skipped in the middle"), TEXT("with somebody shot before") };
	constexpr int32 Whole = 0;
	constexpr int32 AtOnce = 1;
	constexpr int32 Halfway = 2;
	/** Not "Shot": that is a step of FBCNextCheck, and its own names come first. */
	constexpr int32 OneDead = 3;
	constexpr int32 JobCount = UE_ARRAY_COUNT(Jobs);
	constexpr int32 WayCount = UE_ARRAY_COUNT(Ways);

	/** The sky over an open street is drawn, and the ground has a material of ours. */
	bool IsPainted(const UWorld& World, const APlayerController& Player, const APawn& Me, FString& OutWhat)
	{
		if (!FApp::CanEverRender() || !Player.PlayerCameraManager)
		{
			return true;
		}
		const FVector Eye = Player.PlayerCameraManager->GetCameraLocation();
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSceneCheck), false, &Me);
		FHitResult Hit;
		if (!World.LineTraceSingleByChannel(Hit, Eye, Eye + FVector(0.0, 0.0, 4000.0), ECC_Visibility, Query))
		{
			bool bSky = false;
			for (TActorIterator<AActor> It(&World); It; ++It)
			{
				if (It->GetClass()->GetFName() != TEXT("BCEnvironmentRig"))
				{
					continue;
				}
				TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
				for (const UPrimitiveComponent* Part : Parts)
				{
					bSky |= Part->GetFName() == TEXT("Dome") && Part->IsVisible() && Part->WasRecentlyRendered(1.f);
				}
			}
			if (!bSky)
			{
				OutWhat = TEXT("the sky is not drawn");
				return false;
			}
		}
		if (World.LineTraceSingleByChannel(Hit, Me.GetActorLocation(), Me.GetActorLocation() - FVector(0.0, 0.0, 300.0), ECC_WorldStatic, Query) && Hit.GetComponent())
		{
			const UMaterialInterface* Ground = Hit.GetComponent()->GetMaterial(0);
			if (Ground && Ground->GetPathName().StartsWith(TEXT("/Engine/")))
			{
				OutWhat = TEXT("the ground has the plain material of the engine");
				return false;
			}
		}
		return true;
	}
}

// Count is which job in which way. Parts: 0 makes ready, 1 goes through it, 2 looks round afterwards.
FBCNextCheck::EResult FBCNextCheck::Scenes()
{
	using namespace BCSceneCheck;
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(World());
	APlayerState* Mine = Player()->PlayerState;
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	IBCLifeInterface* Life = IBCLifeInterface::Get(World());
	if (!Work || !Mine || !Arms)
	{
		return EResult::Going;
	}
	if (Count >= JobCount * WayCount)
	{
		Note = TalkFaults.IsEmpty() ? FString::Printf(TEXT("%d scenes and talks, each whole, skipped at the start, skipped in the middle and with somebody shot before: the town and the sky were always there"), TalkTimes) : TalkFaults;
		return TalkFaults.IsEmpty() ? EResult::Yes : EResult::No;
	}
	const FJob& Job = Jobs[Count % JobCount];
	const int32 Way = Count / JobCount;
	const FName Id(Job.Id);
	const FName Who(Job.Who);
	ABCMissionRun* Run = Work->FindRunOf(Mine);
	const FString Name = FString(Job.Id) + TEXT(" ") + Ways[Way];
	// What stood in the log last, should the program end here.
	Note = FString::Printf(TEXT("%s, stage %d"), *Name, Run ? static_cast<int32>(Run->StageIndex) : -1);
	const auto Fault = [this, &Name](const FString& What)
	{
		const FString All = Name + TEXT(": ") + What;
		if (!TalkFaults.Contains(All))
		{
			TalkFaults += (TalkFaults.IsEmpty() ? TEXT("") : TEXT("; ")) + All;
			Tell(TEXT("  FAULT ") + All);
		}
	};

	// All the time, also while a camera of the scene is on. A second is allowed: for the cut, and for somebody who is being put elsewhere.
	FString Wrong;
	const bool bWell = StandsWell(*World(), *Player(), Wrong) && IsPainted(*World(), *Player(), *Me(), Wrong);
	if (bWell)
	{
		TalkSince = FPlatformTime::Seconds();
	}
	else if (FPlatformTime::Seconds() - TalkSince > 1.0 && Part > 0)
	{
		Fault(FString::Printf(TEXT("%s (stage %d)"), *Wrong, Run ? static_cast<int32>(Run->StageIndex) : -1));
		Moment();
		TalkSince = FPlatformTime::Seconds();
	}

	if (Part == 0)
	{
		if (Run)
		{
			Work->RunUIAction(Player(), TEXT("mission.quit"), Run->MissionId, 0);
			return EResult::Going;
		}
		if (T() < 0.3)
		{
			Arms->SetHolstered(true);
			Arms->RestoreHealth(Arms->GetMaxHealth());
			if (Life && Life->IsResidentDead(Who) && Way != OneDead)
			{
				Life->BringBack(Who);
			}
			if (const FVector& Known = SceneSpot[FMath::Max(1, Count % JobCount)]; Way == OneDead && !Known.IsZero() && FVector::Dist2D(Known, Me()->GetActorLocation()) > 1500.0)
			{
				// People of the town have a body only where somebody is near.
				Put(Known + FVector(400.0, 0.0, 0.0), Known);
			}
			return EResult::Going;
		}
		if (Way == OneDead && !(Life && Life->IsResidentDead(Who)))
		{
			for (TActorIterator<APawn> It(World()); It; ++It)
			{
				const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
				if (Person && Person->GetPersonId() == Who && Person->IsAliveAndUp())
				{
					if (IBCCombatantInterface* Body = IBCCombatantInterface::Get(*It))
					{
						Body->Kill(nullptr);
					}
					break;
				}
			}
			if (T() < 12.0)
			{
				return EResult::Going;
			}
			Fault(Who.ToString() + TEXT(" cannot be shot before it: not there, or still alive"));
		}
		if (T() < 2.0)
		{
			return EResult::Going;
		}
		Tell(TEXT("== ") + Name);
		GEngine->Exec(World(), *FString::Printf(TEXT("BC.Mission.Start %s"), Job.Id));
		JobStage = INDEX_NONE;
		JobMoved = 0.0;
		TalkSince = FPlatformTime::Seconds();
		Next();
		return EResult::Going;
	}

	if (Part == 1)
	{
		const bool bOurs = Run && Run->MissionId == Id;
		if (!bOurs || Run->Phase != EBCRunPhase::Playing)
		{
			if (!bOurs && JobStage == INDEX_NONE && T() < 3.0)
			{
				return EResult::Going;
			}
			if (JobStage == INDEX_NONE && !(bOurs && Way == OneDead))
			{
				Fault(TEXT("does not begin"));
			}
			else if (bOurs && Run->Phase == EBCRunPhase::Failed && Way != OneDead)
			{
				Fault(FString(TEXT("fails: ")) + Run->Result.Text);
			}
			if (bOurs)
			{
				// The pictures at the end of a job are not what is looked at here.
				Run->GiveUp();
			}
			AllUp();
			Next();
			return EResult::Going;
		}
		const double Now = FPlatformTime::Seconds();
		if (Run->StageIndex != JobStage)
		{
			AllUp();
			JobStage = Run->StageIndex;
			JobSince = Now;
			JobMoved = 0.0;
			TalkSkips = 0;
		}
		const FBCStageDef* Stage = Run->GetStage();
		const double In = Now - JobSince;
		if (!Stage)
		{
			if (In > 10.0)
			{
				Fault(TEXT("waits for something before its first stage"));
				Run->GiveUp();
			}
			return EResult::Going;
		}
		const bool bScene = Stage->Type == EBCStageType::Cutscene;
		if (!bScene && Stage->Type != EBCStageType::Dialogue)
		{
			// What one does in between has tests of its own.
			if (In > 1.0)
			{
				Run->DebugCompleteStage(0);
			}
			return EResult::Going;
		}
		const bool bGoing = bScene ? Run->Scene.Serial != 0 && Run->GetServerTime() >= Run->Scene.Start : Run->IsListening();
		if (!bGoing)
		{
			if (AActor* With = bScene ? nullptr : Run->FindActor(Stage->With); With && Now - JobMoved > 4.0)
			{
				JobMoved = Now;
				SceneSpot[Count % JobCount] = With->GetActorLocation() - FVector(0.0, 0.0, 90.0);
				Put(With->GetActorLocation() + With->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), With->GetActorLocation());
			}
			if (In > 30.0 && TalkSkips == 0)
			{
				Fault(FString::Printf(TEXT("the %s of stage %d does not begin"), bScene ? TEXT("scene") : TEXT("talk"), JobStage));
				Run->DebugCompleteStage(0);
				JobSince = Now;
			}
			return EResult::Going;
		}
		if (TalkSkips == 0)
		{
			TalkSkips = 1;
			JobSince = Now;
			TalkTimes += Way == Whole ? 1 : 0;
			return EResult::Going;
		}
		if (const APlayerCameraManager* Lens = Player()->PlayerCameraManager; !bScene && Lens && Lens->bEnableFading && Lens->FadeAmount > 0.5f)
		{
			Fault(FString::Printf(TEXT("the screen goes dark in the talk of stage %d"), JobStage));
		}
		const double Wait = Way == AtOnce ? 0.3 : Way == Halfway ? (bScene ? Run->Scene.GetLength() * 0.5 : 5.0) : 1000.0;
		if (In > Wait)
		{
			// A scene is skipped by holding the key, a talk line by line: both of it in turn.
			Key(EKeys::SpaceBar, FMath::Fmod(In - Wait, bScene ? 1.2 : 0.5) < (bScene ? 0.8 : 0.2));
		}
		if (In > (Way == Whole || Way == OneDead ? 120.0 : Wait + 15.0))
		{
			Fault(FString::Printf(TEXT("stage %d does not end"), JobStage));
			Run->GiveUp();
		}
		return EResult::Going;
	}

	if (T() > 2.0)
	{
		Work->RunUIAction(Player(), TEXT("mission.quit"), Id, 0);
		++Count;
		Next();
		Part = 0;
	}
	return EResult::Going;
}

#endif
