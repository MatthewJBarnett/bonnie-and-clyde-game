// The step "talk" of Scripts/check_next.sh: one conversation of each kind, from E to the end. Every line and what the screen showed: Saved/CheckNext/talk.txt.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "BCMissionRun.h"
#include "BCMissionsComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Layout/Children.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace BCTalkCheck
{
	const TCHAR* const Kinds[] = { TEXT("a resident"), TEXT("a passer-by"), TEXT("the marshal"), TEXT("the partner"), TEXT("a job") };
	const FName LawReason(TEXT("next_check_talk"));
	const FName Job(TEXT("bk_grapevine"));
	/** From 8 to 18 o'clock they stand in the street (UBCLifeSubsystem::Plan). */
	const FName Named[] = { TEXT("cora_pritchard"), TEXT("royce_caldwell") };

	void Collect(const TSharedRef<SWidget>& From, TArray<FString>& Out, int32 Depth)
	{
		if (!From->GetVisibility().IsVisible())
		{
			return;
		}
		if (From->GetTypeAsString() == TEXT("STextBlock"))
		{
			const FString Text = StaticCastSharedRef<STextBlock>(From)->GetText().ToString();
			if (!Text.IsEmpty())
			{
				Out.Add(Text);
			}
			return;
		}
		FChildren* Children = Depth < 80 ? From->GetChildren() : nullptr;
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			Collect(Children->GetChildAt(Index), Out, Depth + 1);
		}
	}

	/** Everything written on the open page, one after another. */
	FString PageText()
	{
		TArray<FString> Words;
		const TSharedPtr<SWindow> Window = FSlateApplication::IsInitialized() && GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (Window.IsValid())
		{
			Collect(Window.ToSharedRef(), Words, 0);
		}
		return FString::Join(Words, TEXT(" | "));
	}

	void Press(const FKey& Which)
	{
		if (FSlateApplication::IsInitialized())
		{
			const FKeyEvent Event(Which, FModifierKeysState(), 0, false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}

	/** What is said now, as the instruments have it: the last line of a story, or of somebody near. */
	FString Spoken(const UBCUIServiceBase& Screen)
	{
		TArray<FString> All;
		Screen.GetOnScreen(All);
		for (int32 Index = All.Num() - 1; Index >= 0; --Index)
		{
			FString Line = All[Index];
			if (Line.RemoveFromStart(TEXT("words ")))
			{
				return Line;
			}
		}
		return FString();
	}
}

void FBCNextCheck::Tell(const FString& Line) const
{
	UE_LOG(LogBC, Display, TEXT("CHECK TALK %s"), *Line);
	FFileHelper::SaveStringToFile(Line + TEXT("\n"), *(FPaths::ProjectSavedDir() / TEXT("CheckNext/talk.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void FBCNextCheck::TalkFault(const FString& What)
{
	const FString Whole = FString(BCTalkCheck::Kinds[FMath::Clamp(TalkKind, 0, 4)]) + TEXT(": ") + What;
	Tell(TEXT("  FAULT ") + What);
	TalkFaults += (TalkFaults.IsEmpty() ? TEXT("") : TEXT("; ")) + Whole;
}

FString FBCNextCheck::MissingNamed() const
{
	FString Missing;
	for (const FName Id : BCTalkCheck::Named)
	{
		bool bThere = false;
		for (TActorIterator<APawn> It(World()); It && !bThere; ++It)
		{
			const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
			bThere = Person && Person->IsAliveAndUp() && Person->GetPersonId() == Id;
		}
		if (!bThere)
		{
			Missing += (Missing.IsEmpty() ? TEXT("") : TEXT(" and ")) + Id.ToString();
		}
	}
	return Missing;
}

APawn* FBCNextCheck::FindSpeaker() const
{
	const IBCLifeInterface* Life = IBCLifeInterface::Get(World());
	APawn* Best = nullptr;
	double Near = 60000.0;
	for (TActorIterator<APawn> It(World()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		TArray<FName> Actions;
		if (!Person || !Person->IsAliveAndUp() || *It == Me() || TalkTried.Contains(TWeakObjectPtr<APawn>(*It)))
		{
			continue;
		}
		if (TalkKind != 4 && (Person->GetPersonId() == TEXT("knuckles_doyle") || Person->GetPersonName().Contains(TEXT("Doyle"))))
		{
			// E at him begins the job, and then his words are on the screen in every talk after it.
			continue;
		}
		const bool bResident = Life && Life->IsResident(Person->GetPersonId());
		const bool bRight = TalkKind == 0 ? bResident && Person->GetAIRole() != EBCAIRole::Police : TalkKind == 1 ? !bResident && Person->GetAIRole() == EBCAIRole::Civilian && Person->GetFaction() == EBCAIFaction::Civilian
			: TalkKind == 2 ? Person->GetAIRole() == EBCAIRole::Police : TalkKind == 3 ? Person->GetAIRole() == EBCAIRole::Companion : Person->GetPersonName().Contains(TEXT("Doyle"));
		// The named ones of the street first: the storekeeper has "Shop" and no talk.
		const bool bNamed = TalkKind == 0 && MakeArrayView(BCTalkCheck::Named).Contains(Person->GetPersonId());
		const double Away = FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation()) * (bNamed ? 0.01 : 1.0);
		// Whoever is afraid or fights has no button, and that is right.
		const EBCAIBehavior Does = Person->GetBehavior();
		const bool bTalks = TalkKind == 4 || (Does != EBCAIBehavior::Combat && Does != EBCAIBehavior::Flee && Does != EBCAIBehavior::Cower && Does != EBCAIBehavior::Phone && Does != EBCAIBehavior::Surrender);
		if (bRight && bTalks && Away < Near)
		{
			Near = Away;
			Best = *It;
		}
	}
	return Best;
}

void FBCNextCheck::NextTalk()
{
	AllUp();
	++TalkKind;
	TalkTimes = 0;
	TalkSkips = 0;
	TalkTried.Reset();
	TalkLine.Reset();
	Talker.Reset();
	Part = 0;
	PartSince = FPlatformTime::Seconds();
}

FBCNextCheck::EResult FBCNextCheck::Talk()
{
	using namespace BCTalkCheck;
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	IBCAIService* People = IBCAIService::Get(World());
	IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me());
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	APlayerState* Mine = Player()->PlayerState;
	if (!Screen || !People || !Arms || !Mine)
	{
		return EResult::Going;
	}
	const bool bPage = Screen->GetPage() == EBCUIPage::Choice;
	if (TalkKind >= static_cast<int32>(UE_ARRAY_COUNT(Kinds)))
	{
		if (Law)
		{
			Law->SetSuppressed(LawReason, false, Cast<ABCPlayerState>(Mine));
		}
		Note = TalkFaults.IsEmpty() ? FString(TEXT("five conversations from E to the end. Every line: talk.txt")) : TalkFaults;
		return TalkFaults.IsEmpty() ? EResult::Yes : EResult::No;
	}
	APawn* Other = Talker.Get();
	IBCAIPerson* Person = Cast<IBCAIPerson>(Other);
	if (Part > 0 && Part < 20 && (!Person || !Person->IsAliveAndUp()))
	{
		TalkFault(TEXT("they went away in the middle of it"));
		Screen->ClosePage(EBCUIPage::Choice);
		NextTalk();
		return EResult::Going;
	}
	if (Part > 0 && Part < 4 && Other)
	{
		LookAt(Other->GetActorLocation() + FVector(0.0, 0.0, 55.0));
	}
	UBCMissionsComponent* Work = UBCMissionsComponent::Get(World());
	ABCMissionRun* Run = Work ? Work->FindRunOf(Mine) : nullptr;

	if (Part == 0 && Screen->GetPage() != EBCUIPage::None)
	{
		// Whatever is still open would cover everything after it.
		if (T() > 0.5)
		{
			Press(EKeys::Escape);
			PartSince = FPlatformTime::Seconds();
		}
		return EResult::Going;
	}
	if (Part == 2 && Screen->GetPage() != EBCUIPage::None && !bPage)
	{
		Key(EKeys::E, false);
		Tell(FString::Printf(TEXT("  E at %s opens page %d and not a talk: somebody else"), *Person->GetPersonName(), static_cast<int32>(Screen->GetPage())));
		if (++TalkSkips > 8)
		{
			TalkFault(TEXT("everybody of this kind opens a page"));
			NextTalk();
			return EResult::Going;
		}
		TalkTried.Add(Talker);
		Talker.Reset();
		Part = 0;
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	if (Part == 0)
	{
		if (TalkKind < 4 && Work && Run)
		{
			// A job goes on that nobody wanted. Its words would lie over those of the others.
			Work->RunUIAction(Player(), TEXT("mission.quit"), Run->MissionId, 0);
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (TalkTimes == 0 && T() < 0.2)
		{
			Arms->SetHolstered(true);
			if (Law)
			{
				Law->ClearHeat(Cast<ABCPlayerState>(Mine));
				Law->SetSuppressed(LawReason, true, Cast<ABCPlayerState>(Mine));
			}
			if (ABCGameState* Clock = World()->GetGameState<ABCGameState>(); Clock && (Clock->Hour < 9.f || Clock->Hour > 16.f))
			{
				Clock->SetClock(Clock->Day, 10.f);
			}
		}
		if (TalkTimes == 0 && T() > 1.0)
		{
			TalkTimes = 1;
			Tell(FString::Printf(TEXT("== %s"), Kinds[TalkKind]));
			if (TalkKind == 1)
			{
				TArray<APawn*> Real;
				People->PromoteCrowdInRadius(Me()->GetActorLocation(), 6000.f, 6, Real);
			}
			else if (TalkKind == 3 && !FindSpeaker())
			{
				FBCAISpawn Friend;
				Friend.Role = EBCAIRole::Companion;
				Friend.Faction = EBCAIFaction::Gang;
				Friend.Look = TEXT("worker");
				Friend.Id = TEXT("wd_jones");
				Friend.Name = TEXT("W. D. Jones");
				Friend.Leader = Me();
				Friend.Transform = FTransform(FRotator::ZeroRotator, Me()->GetActorLocation() + Me()->GetActorForwardVector() * 200.0);
				People->SpawnNPC(Friend);
			}
		}
		const FString Gone = TalkKind == 0 && T() > 2.0 ? MissingNamed() : FString();
		if (!Gone.IsEmpty() && T() < 20.0)
		{
			// They come when nobody looks.
			return EResult::Going;
		}
		if (T() > 2.0)
		{
			if (!Gone.IsEmpty() && !TalkFaults.Contains(Gone))
			{
				TalkFault(FString::Printf(TEXT("%s not in the street"), *Gone));
			}
			Other = FindSpeaker();
			if (Other)
			{
				Talker = Other;
				Put(Other->GetActorLocation() + Other->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Other->GetActorLocation());
				if (TalkKind == 4)
				{
					TalkLine.Reset();
					TalkTimes = 1;
					Part = 19;
				}
				Next();
			}
			else if (TalkKind == 4 && TalkTimes == 1 && T() > 8.0)
			{
				// Too far away to have been made.
				TalkTimes = 2;
				GEngine->Exec(World(), *(TEXT("BC.Mission.Start ") + Job.ToString()));
			}
			else if (T() > 25.0)
			{
				TalkFault(TEXT("nobody of this kind is in Grapevine"));
				NextTalk();
			}
		}
	}
	else if (Part == 1 && T() > 0.8)
	{
		TalkLine = Person->GetLastLine();
		TArray<FName> Actions;
		Person->GetActions(Me(), Actions);
		const IBCPromptInterface* Hands = BCInteract::Find<IBCPromptInterface>(Player());
		const FBCPromptView* Seen = Hands ? &Hands->GetPrompt() : nullptr;
		const bool bSells = Seen && Seen->Target.Actor.Get() == Other && !Seen->Options.IsEmpty() && Seen->Options[0].Action == TEXT("eco_shop");
		if (!bSells && !Actions.Contains(FName(TEXT("talk"))) && T() < 4.0)
		{
			// The button is away while they finish a sentence, three seconds at most.
			return EResult::Going;
		}
		if (bSells || !Actions.Contains(FName(TEXT("talk"))))
		{
			TalkTried.Add(Talker);
			Tell(FString::Printf(TEXT("  %s has no button now (doing %d): somebody else"), *Person->GetPersonName(), static_cast<int32>(Person->GetBehavior())));
			Talker = FindSpeaker();
			if (!Talker.IsValid() || ++TalkSkips > 8)
			{
				TalkFault(TEXT("nobody of this kind has the button"));
				NextTalk();
				return EResult::Going;
			}
			Put(Talker->GetActorLocation() + Talker->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Talker->GetActorLocation());
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Key(EKeys::E, true);
		Next();
	}
	else if (Part == 2)
	{
		if (T() > 0.15)
		{
			Key(EKeys::E, false);
		}
		if (T() > 0.2 && (bPage || Person->GetLastLine() != TalkLine))
		{
			TalkLine = Person->GetLastLine();
			Next();
		}
		else if (T() > 4.0)
		{
			// From ten on it is the second talk with a stranger, and that has three tries of its own.
			++TalkTimes;
			if (TalkTimes == 4 || TalkTimes > 12)
			{
				TalkFault(TEXT("E gets no answer, tried three times"));
				NextTalk();
			}
			else
			{
				// People walk on. Before them again.
				Put(Other->GetActorLocation() + Other->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Other->GetActorLocation());
				Part = 1;
				PartSince = FPlatformTime::Seconds();
			}
		}
	}
	else if (Part == 3 && T() > 0.7)
	{
		Moment();
		const FString Page = bPage ? PageText() : FString();
		const FString Words = Spoken(*Screen);
		const FVector To = (Me()->GetActorLocation() - Other->GetActorLocation()).GetSafeNormal2D();
		const double Looks = FVector::DotProduct(Other->GetActorForwardVector(), To);
		Tell(FString::Printf(TEXT("  E. %s: \"%s\", voice %s. Screen: %s. They look at the player: %.0f of 100"), *Person->GetPersonName(), *TalkLine, *Person->GetLastVoice().ToString(), bPage ? *Page : *(TEXT("words: ") + Words), Looks * 100.0));
		if (TalkLine.IsEmpty())
		{
			TalkFault(TEXT("they say nothing"));
		}
		else if (FApp::CanEverRender() && !(bPage ? Page : Words).Contains(TalkLine.Left(24)))
		{
			TalkFault(TEXT("the screen does not show what they say"));
		}
		if (Looks < 0.4 && Person->GetBehavior() != EBCAIBehavior::Sit)
		{
			TalkFault(TEXT("they do not turn to the player"));
		}
		if (Person->GetPersonName().IsEmpty())
		{
			TalkFault(TEXT("they have no name"));
		}
		if (bPage)
		{
			// By its number, as the page says.
			Press(EKeys::One);
			Next();
		}
		else
		{
			Part = 6;
			PartSince = FPlatformTime::Seconds();
		}
	}
	else if (Part == 4)
	{
		if (Person->GetLastLine() != TalkLine || !bPage)
		{
			TalkLine = Person->GetLastLine();
			Tell(FString::Printf(TEXT("  answer 1. \"%s\". Screen: %s"), *TalkLine, bPage ? *PageText() : TEXT("no page")));
			Next();
		}
		else if (T() > 3.0)
		{
			TalkFault(TEXT("the number of an answer does nothing"));
			Next();
		}
	}
	else if (Part == 5 && T() > 1.0)
	{
		if (bPage)
		{
			Press(EKeys::Escape);
		}
		Next();
	}
	else if (Part == 6 && T() > 2.0)
	{
		if (T() < 2.1 && Person->GetLastLine() != TalkLine)
		{
			TalkLine = Person->GetLastLine();
			Tell(FString::Printf(TEXT("  goodbye. \"%s\""), *TalkLine));
		}
		if (bPage)
		{
			TalkFault(TEXT("the page stays after Esc"));
			Screen->ClosePage(EBCUIPage::Choice);
			NextTalk();
		}
		else if (Spoken(*Screen) != TalkLine || T() > 12.0)
		{
			if (T() > 12.0)
			{
				TalkFault(TEXT("the words stay on the screen"));
			}
			From = Me()->GetActorLocation();
			Key(EKeys::S, true);
			Next();
		}
	}
	else if (Part == 7 && T() > 0.8)
	{
		AllUp();
		TArray<FString> Rest;
		Screen->GetOnScreen(Rest);
		Rest.RemoveAll([](const FString& One) { return One.StartsWith(TEXT("words ")) || One.StartsWith(TEXT("hint ")) || One.StartsWith(TEXT("title ")); });
		if (FVector::Dist2D(Me()->GetActorLocation(), From) < 15.0)
		{
			TalkFault(TEXT("cannot walk afterwards"));
		}
		if (!Rest.IsEmpty())
		{
			TalkFault(TEXT("left on the screen: ") + FString::Join(Rest, TEXT(", ")));
		}
		if (FString Wrong; !StandsWell(*World(), *Player(), Wrong))
		{
			TalkFault(Wrong);
		}
		Tell(TEXT("  over, and free to walk"));
		if (TalkKind == 1 && TalkTimes < 10)
		{
			// The second time a stranger has more to say.
			TalkTimes = 10;
			Put(Other->GetActorLocation() + Other->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 90.0), Other->GetActorLocation());
			Part = 1;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		NextTalk();
	}
	// ---- a job: its first talk, line by line with Space, then the next question
	else if (Part == 20)
	{
		if (Run && Held.Contains(EKeys::E))
		{
			Key(EKeys::E, false);
		}
		if (!Run)
		{
			// The way a player begins it.
			if (Other)
			{
				LookAt(Other->GetActorLocation() + FVector(0.0, 0.0, 55.0));
			}
			const bool bPress = T() > 0.8 && T() < 1.0;
			if (bPress != Held.Contains(EKeys::E))
			{
				Key(EKeys::E, bPress);
			}
			if (T() > 8.0)
			{
				TalkFault(TEXT("the job did not begin"));
				NextTalk();
			}
			return EResult::Going;
		}
		const FString Words = Run->Speech.Text;
		if (!Words.IsEmpty() && Words != TalkLine)
		{
			TalkLine = Words;
			TalkSince = FPlatformTime::Seconds();
			++TalkTimes;
		}
		else if (!TalkLine.IsEmpty() && TalkSince > 0.0 && FPlatformTime::Seconds() - TalkSince > 0.8)
		{
			const FString Shown = Spoken(*Screen);
			Tell(FString::Printf(TEXT("  %s: \"%s\" (%.1f s, %s). Screen: %s"), *Run->Speech.Name, *TalkLine, Run->Speech.Duration, Run->Speech.bVoiced ? TEXT("recorded") : TEXT("murmur"), *Shown));
			if (Shown != TalkLine)
			{
				TalkFault(TEXT("the screen does not show the line"));
			}
			TalkSince = 0.0;
			// The next one with Space.
			Key(EKeys::SpaceBar, true);
		}
		else if (Held.Contains(EKeys::SpaceBar))
		{
			Key(EKeys::SpaceBar, false);
		}
		if (Run->StageIndex > 0)
		{
			AllUp();
			Tell(FString::Printf(TEXT("  the talk is over after %d lines"), TalkTimes - 1));
			Next();
		}
		else if (T() > 40.0)
		{
			TalkFault(TalkTimes < 2 ? TEXT("nobody begins to speak") : TEXT("Space does not go on, the talk does not end"));
			Next();
		}
	}
	else if (Part == 21)
	{
		if (BCTestMap::IsTownGame(World()))
		{
			// The job of the short game asks nothing.
			Part = 23;
			PartSince = FPlatformTime::Seconds();
		}
		else if (bPage)
		{
			const FString Page = PageText();
			Tell(TEXT("  question. Screen: ") + Page);
			if (Run && FApp::CanEverRender() && !Page.Contains(Run->Ballot.Question.Left(24)))
			{
				TalkFault(TEXT("the page does not show the question"));
			}
			Next();
		}
		else if (T() > 25.0)
		{
			TalkFault(TEXT("the question does not open"));
			Part = 23;
			PartSince = FPlatformTime::Seconds();
		}
		else if (Run && Run->GetStage() && Run->GetStage()->Type != EBCStageType::Choice && FPlatformTime::Seconds() - TalkSince > 1.5)
		{
			TalkSince = FPlatformTime::Seconds();
			GEngine->Exec(World(), TEXT("BC.Mission.Next"));
		}
	}
	else if (Part == 22)
	{
		if (T() > 0.8 && TalkTimes < 100)
		{
			TalkTimes = 100;
			// The last answer, with its number.
			const int32 Last = Run ? Run->Ballot.Options.Num() : 1;
			Press(Last == 2 ? EKeys::Two : Last == 3 ? EKeys::Three : EKeys::One);
		}
		if (T() > 1.2 && !bPage)
		{
			Tell(TEXT("  answered, the page is gone"));
			Next();
		}
		else if (T() > 5.0)
		{
			TalkFault(TEXT("the answer does not close the question"));
			Screen->ClosePage(EBCUIPage::Choice);
			Next();
		}
	}
	else if (Part == 23)
	{
		if (Work && Run)
		{
			Work->RunUIAction(Player(), TEXT("mission.quit"), Run->MissionId, 0);
		}
		NextTalk();
	}
	return EResult::Going;
}

#endif
