// The steps twice, leave, die and job of Scripts/check_next.sh: is everything there again afterwards? What is measured: BCReady.h.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCReady.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"

bool FBCNextCheck::OpenNewest()
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	TArray<FBCSavedGame> Games;
	if (Online)
	{
		Online->GetSavedGames(Games);
	}
	Games.Sort([](const FBCSavedGame& A, const FBCSavedGame& B) { return A.SavedAt > B.SavedAt; });
	if (Games.IsEmpty())
	{
		return false;
	}
	OldWorld = World();
	Online->StartGame(Games[0].Id, EBCJoinAccess::Solo);
	return true;
}

FBCNextCheck::EResult FBCNextCheck::Return(FName Step)
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(World());
	if (!Online)
	{
		return EResult::Going;
	}
	const bool bOpen = Online->GetState() == EBCOnlineState::Hosting || (Online->GetState() == EBCOnlineState::Offline && World()->GetNetMode() == NM_ListenServer);
	IBCMissionsInterface* Work = IBCMissionsInterface::Get(World());
	const FName Job = BCTestMap::GetSliceMission(World());
	const auto HasJob = [this, Work, Job]()
	{
		FBCMissionView View;
		return Work && Work->GetMissionView(Player()->PlayerState, View) && View.Id == Job;
	};

	// 100: a world has been asked for. 101: it is there, and scenes and pages are passed. 102: twenty quiet seconds, then the page.
	if (Part == 100)
	{
		Note = TEXT("no new world opens");
		if (World() != OldWorld.Get() && bOpen && Me() && World()->HasBegunPlay())
		{
			Next();
		}
		return EResult::Going;
	}
	if (Part == 101)
	{
		Note = TEXT("the world is there, but a page or a scene does not end");
		if (T() > 5.0 && IsReady())
		{
			Next();
		}
		return EResult::Going;
	}
	if (Part == 102)
	{
		if (T() < 22.0)
		{
			return EResult::Going;
		}
		TArray<BCReady::FLine> Lines;
		BCReady::Measure(Lines);
		BCReady::Write(FString::Printf(TEXT("for the check %s, %d"), *Step.ToString(), Count + 1));
		if (BCReady::HasNo(Lines))
		{
			Note = FString::Printf(TEXT("time %d: "), Count + 1) + BCReady::InOneLine(Lines, true);
			return EResult::No;
		}
		if (Step == TEXT("caught") && !HasJob())
		{
			Note = FString::Printf(TEXT("%s was running before the arrest and is not running after the arrest"), *Job.ToString());
			return EResult::No;
		}
		if (Step == TEXT("job") && !HasJob())
		{
			Note = FString::Printf(TEXT("%s was running when the game was saved, and is not running after loading"), *Job.ToString());
			return EResult::No;
		}
		if (Step == TEXT("twice") && ++Count < 2)
		{
			Part = 0;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Note = Step == TEXT("twice") ? TEXT("two new games, one after the other") : Step == TEXT("leave") ? TEXT("out to the first page and back into the saved game")
			: Step == TEXT("die") ? TEXT("died five times, stood up and walked each time") : Step == TEXT("caught") ? TEXT("arrested in the middle of the job, let go, \"Try again\", and the job goes on") : TEXT("the job goes on after loading");
		Note += FString::Printf(TEXT(", %d parts answer and none says no"), Lines.Num());
		return EResult::Yes;
	}
	if (!Me())
	{
		return EResult::Going;
	}

	if (Step == TEXT("twice"))
	{
		OldWorld = World();
		Online->StartGame(FString(), EBCJoinAccess::Solo);
		Part = 100;
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}

	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (Step == TEXT("leave"))
	{
		if (Part == 0)
		{
			// Something to come back to, also when this step runs alone.
			if (!Online->SaveGame() || !Screen)
			{
				Note = TEXT("the game cannot be saved");
				return EResult::No;
			}
			Screen->OpenPage(EBCUIPage::Pause);
			Next();
		}
		else if (Part == 1 && T() > 1.5)
		{
			OldWorld = World();
			if (!PressButton(TEXT("Save and quit")) && !PressButton(TEXT("Quit")))
			{
				Note = TEXT("there is no button to leave in the menu");
				return EResult::No;
			}
			Note = TEXT("the button to leave does nothing");
			Next();
		}
		else if (Part == 2 && World() == OldWorld.Get() && T() > 1.5 && Count == 0)
		{
			++Count;
			PressButton(TEXT("Sure?"));
		}
		else if (Part == 2 && World() != OldWorld.Get() && World()->HasBegunPlay() && T() > 10.0)
		{
			Count = 0;
			if (bOpen)
			{
				Note = TEXT("the game that was left is still open");
				return EResult::No;
			}
			OldWorld = World();
			// As a player does it. Without the first page (-BCSkipTitle) straight away.
			const bool bPage = Screen && Screen->GetPage() == EBCUIPage::Title;
			if (bPage && !PressButton(TEXT("Continue")))
			{
				Note = TEXT("the first page does not offer to continue");
				return EResult::No;
			}
			if (!bPage && !OpenNewest())
			{
				Note = TEXT("the saved game is not in the list");
				return EResult::No;
			}
			Part = 100;
			PartSince = FPlatformTime::Seconds();
		}
		return EResult::Going;
	}

	if (Step == TEXT("die"))
	{
		IBCCombatantInterface* Body = IBCCombatantInterface::Get(Me());
		if (Part == 0 && Body && T() > 1.0)
		{
			Note = FString::Printf(TEXT("death %d: nobody stands up again"), Count + 1);
			Body->Kill(nullptr);
			Next();
		}
		else if (Part == 1 && T() > 3.0)
		{
			if (Body && Body->GetCondition() == EBCCondition::Able && T() > 6.0 && IsReady())
			{
				From = Me()->GetActorLocation();
				Key(EKeys::W, true);
				Next();
			}
			else if (T() > 45.0)
			{
				return EResult::No;
			}
		}
		else if (Part == 2)
		{
			// Forward, and when there is a wall the other way.
			const double Way = FVector::Dist2D(Me()->GetActorLocation(), From);
			if (T() > 2.0 && Way < 60.0 && Measured[0] < 1.0)
			{
				Measured[0] = 1.0;
				Player()->SetControlRotation(FRotator(0.0, Player()->GetControlRotation().Yaw + 180.0, 0.0));
			}
			if (Way > 60.0)
			{
				AllUp();
				Measured[0] = 0.0;
				Part = ++Count < 5 ? 0 : 102;
				PartSince = FPlatformTime::Seconds();
			}
			else if (T() > 5.0)
			{
				Note = FString::Printf(TEXT("death %d: stands there and cannot walk"), Count + 1);
				return EResult::No;
			}
		}
		return EResult::Going;
	}

	// job and caught
	if (Part == 0)
	{
		OldWorld = World();
		Online->StartGame(FString(), EBCJoinAccess::Solo);
		Note = TEXT("no new world opens");
		Next();
	}
	else if (Part == 1 && World() != OldWorld.Get() && bOpen && T() > 5.0 && Work && IsReady())
	{
		Note = FString::Printf(TEXT("%s does not begin"), *Job.ToString());
		if (HasJob())
		{
			Next();
		}
		else if (Measured[0] <= 0.0)
		{
			Measured[0] = 1.0;
			Work->StartMission(Job, Player()->PlayerState);
		}
	}
	else if (Step == TEXT("caught") && Part >= 2)
	{
		IBCLawInterface* Law = IBCLawInterface::Get(World());
		IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Me());
		const APlayerState* Mine = Player()->PlayerState;
		if (!Law || !Hands)
		{
			return EResult::Going;
		}
		const EBCCustody Custody = Law->GetCustody(Mine);
		if (Part == 2 && T() > 5.0 && IsReady())
		{
			// IsReady keeps the police away; here they are wanted.
			Law->SetSuppressed(TEXT("next_check"), false, Mine);
			Law->SetHeat(Mine, 2.2f);
			Note = TEXT("nobody takes somebody who has the hands up during the job");
			Next();
		}
		else if (Part == 3 && T() > 2.0 && Count == 0)
		{
			Count = 1;
			Hands->RequestSurrender(true);
		}
		else if (Part == 3 && Custody != EBCCustody::Free)
		{
			Count = 0;
			Note = TEXT("in handcuffs, and never let go");
			Next();
		}
		else if (Part == 3 && Count == 1 && T() > 5.0 && Law->GetHeat(Mine) < 0.5f)
		{
			Note = FString::Printf(TEXT("nobody came: free to go after %.0f s with the hands up"), T());
			return EResult::No;
		}
		else if (Part == 4 && Custody == EBCCustody::Free && T() > 1.0 && Count == 0)
		{
			Note = TEXT("let go, but there is no button \"Try again\"");
			Count = PressButton(TEXT("Try again")) ? 1 : 0;
		}
		else if (Part == 4 && Count == 1 && Custody == EBCCustody::Free)
		{
			Count = 0;
			Law->ClearHeat(Mine);
			Part = 101;
			PartSince = FPlatformTime::Seconds();
		}
		return EResult::Going;
	}
	else if (Part == 2 && T() > 8.0 && IsReady())
	{
		if (!Online->SaveGame() || !OpenNewest())
		{
			Note = TEXT("the game cannot be saved in the middle of the job");
			return EResult::No;
		}
		Part = 100;
		PartSince = FPlatformTime::Seconds();
	}
	return EResult::Going;
}

#endif
