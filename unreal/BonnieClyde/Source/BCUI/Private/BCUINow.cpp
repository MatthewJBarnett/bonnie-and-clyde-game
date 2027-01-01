// Never in the dark: one sentence that says what to do now and where, the keys that count at this moment, and a guard over the instruments themselves.

#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCLog.h"
#include "BCReady.h"
#include "BCTestMap.h"
#include "BCUISettings.h"
#include "BCUIStyle.h"
#include "BCUISubsystem.h"
#include "BCUIWidgets.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "SBCHud.h"

// ---------------------------------------------------------------- what to do now

void UBCUISubsystem::SayNow()
{
	Hud.Now.Reset();
	Hud.Way.Reset();
	if (bChoice && Choice.bStopsTheGame && ChoicePutAway == Choice.Id)
	{
		// The job waits for an answer, and the page of the question has been closed.
		Hud.Now = FString::Printf(TEXT("Answer the *question*: [%s]"), *GetKeyLabel(BCInput::Menu));
		return;
	}
	if (Hud.bObjective || Hud.Condition != EBCCondition::Able || Hud.Custody != EBCCustody::Free)
	{
		// The job says it, or the words in the middle of the screen.
		return;
	}
	if (Hud.Hunt > 0)
	{
		Hud.Now = Hud.bCarKnown ? TEXT("Change *cars*.") : TEXT("Lose the *police*.");
		return;
	}
	const FBCUIMarker* Work = Hud.Markers.IsValidIndex(Hud.JobOf) ? &Hud.Markers[Hud.JobOf] : nullptr;
	// The same order as in ChooseGoal, or the words and the line would lead to two places.
	if (Hud.Markers.IsValidIndex(Hud.GoalOf) && Hud.Markers[Hud.GoalOf].Id == TEXT("run_store"))
	{
		Hud.Now = TEXT("Rob a *store*.");
	}
	else if (Work)
	{
		const FString Who = Work->Card.Giver.IsEmpty() ? FString(TEXT("the mark")) : Work->Card.Giver;
		Hud.Now = (FVector::Dist2D(Work->Position, Hud.Place) < 600.0 ? TEXT("Talk to *") : TEXT("Go to *")) + Who + TEXT("*.");
	}
}

void UBCUISubsystem::ShareScreen(float DeltaTime)
{
	constexpr float Large = 5.f;
	const bool bAnswer = !Hud.Now.IsEmpty();
	const FString Words = Hud.bObjective && !bAnswer ? Hud.Objective.Text : Hud.Now;
	if (Words != LastLine)
	{
		LastLine = Words;
		Hud.LineAge = 0.f;
		WayStuck = 0.f;
		WayBest = 1.0e9;
	}
	Hud.Line = Words;
	Hud.Line.RemoveFromEnd(TEXT("."));
	const bool bCounts = Hud.bObjective && !bAnswer && !Words.IsEmpty();
	if (bCounts && Hud.Objective.Needed > 1)
	{
		Hud.Line += FString::Printf(TEXT("  %d / %d"), Hud.Objective.Count, Hud.Objective.Needed);
	}
	// The last half minute stands there all the time.
	const bool bHurry = bCounts && Hud.Objective.TimeLeft >= 0.f && Hud.Objective.TimeLeft < 30.f;
	if (bCounts && Hud.Objective.TimeLeft >= 0.f)
	{
		Hud.Line += TEXT("  *") + BCStyle::Clock(Hud.Objective.TimeLeft) + TEXT("*");
	}
	// A minute without getting on: said once more, and the mark lights up. A job knows that itself.
	const double Away = Hud.bWay ? FVector::Dist2D(Hud.Way3, Hud.Place) : 0.0;
	const bool bNearer = Away < WayBest - 500.0;
	WayBest = bNearer ? Away : WayBest;
	WayStuck = Hud.bHidden || bNearer || Hud.bObjective ? 0.f : WayStuck + DeltaTime;
	const bool bNudge = Hud.bObjective && Hud.Objective.bNudge;
	if (WayStuck > 60.f || (bNudge && !bNudged))
	{
		WayStuck = 0.f;
		WayBest = Away;
		Hud.LineAge = 0.f;
		Hud.WayPulse = 1.f;
	}
	bNudged = bNudge;
	Hud.WayPulse = FMath::Max(0.f, Hud.WayPulse - DeltaTime / 1.5f);
	if (Hud.Hunter != LastHunter)
	{
		LastHunter = Hud.Hunter;
		if (Hud.Hunter >= 3)
		{
			ShowToast(TEXT("Frank Hamer is after you"), EBCUITone::Law, NAME_None, TEXT("hamer"));
		}
	}

	// At most three: what is said or what to do, a button or one word, and the box at the top left.
	const bool bMiddle = Hud.Condition != EBCCondition::Able || Hud.Custody != EBCCustody::Free || Hud.bBeingHeld;
	const bool bTalk = Subtitles.Num() > 0;
	const bool bTitle = Hud.TitleLife > 0.f;
	Hud.bLineShown = !Hud.Line.IsEmpty() && !bTalk && !bTitle && !bMiddle && (Hud.LineAge < Large || bHurry);
	Hud.LineAge += Hud.bHidden || bTalk || bTitle || bMiddle ? 0.f : DeltaTime;
	const bool bButton = (!Hud.Prompts.IsEmpty() || Hud.RefusalLife > 0.f) && !bMiddle;
	Hud.Pieces = (Hud.bLineShown ? 1 : 0) + (bTalk ? 1 : 0) + (bTitle ? 1 : 0) + (bMiddle || bButton ? 1 : 0);
	Hud.bHintShown = Hud.HintLife > 0.f && Hud.Pieces < 3 && !bMiddle;
	Hud.bNewsShown = Toasts.Num() > 0 && !Hud.bHintShown && Hud.Pieces < 3;
	Hud.Pieces += Hud.bHintShown || Hud.bNewsShown ? 1 : 0;
	// Advice that finds no room for a quarter of a minute is late.
	HintWaited = Hud.HintLife > 0.f && !Hud.bHintShown && !Hud.bHidden ? HintWaited + DeltaTime : 0.f;
	if (HintWaited > 15.f)
	{
		Hud.HintLife = 0.f;
	}
}

bool UBCUISubsystem::IsTownOpen() const
{
	const UWorld* World = GetPlayWorld();
	if (!BCTestMap::IsTownGame(World))
	{
		return true;
	}
	const FName Big = BCTestMap::GetSliceMission(World);
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World);
	// The host knows that it was turned down; a guest sees the other jobs on the map.
	return (Work && (Work->IsMissionDone(Big) || !Work->GetFlag(TEXT("town_open")).IsEmpty()))
		|| Hud.Markers.ContainsByPredicate([Big](const FBCUIMarker& Item) { return Item.Id != Big && !Item.Card.Title.IsEmpty(); });
}

// ---------------------------------------------------------------- the keys

void UBCUISubsystem::OnHelpKey()
{
	if (CanUseGameKeys())
	{
		// What was it I had to do?
		Hud.LineAge = 0.f;
		PlaySound(TEXT("ui_hover"));
	}
}

// ---------------------------------------------------------------- the guard

void UBCUISubsystem::DropOldHiders(float DeltaTime)
{
	const UWorld* World = GetPlayWorld();
	if (Hiders.IsEmpty() || !World || World->IsPaused())
	{
		return;
	}
	TArray<FName> Old;
	// One second, like everything else that lies on the screen.
	for (TPair<FName, float>& Pair : HiderAge)
	{
		// A long frame is no silence.
		Pair.Value += FMath::Min(DeltaTime, 0.1f);
		if (Pair.Value > 1.f)
		{
			Old.Add(Pair.Key);
		}
	}
	for (const FName Source : Old)
	{
		UE_LOG(LogBC, Warning, TEXT("UI: \"%s\" has hidden the instruments and is gone. They are back, and so are the keys."), *Source.ToString());
		SetHudHidden(Source, false, false);
		if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetController()))
		{
			Player->SetInputBlocked(Source, false);
		}
	}
}

void UBCUISubsystem::DropOrphans(float DeltaTime)
{
	const UWorld* World = GetPlayWorld();
	if (!World || World->IsPaused())
	{
		return;
	}
	// A long frame is no silence.
	const float Step = FMath::Min(DeltaTime, 0.1f);

	BlackUnasked = FadeTarget > 0.5f && Hiders.IsEmpty() && Curtain <= 0.f && !bPreparing && !bMending ? BlackUnasked + Step : 0.f;
	if (BlackUnasked > 1.f)
	{
		UE_LOG(LogBC, Warning, TEXT("UI: taken away: a black screen that nobody asks for any more."));
		SetFade(0.f, 0.5f);
	}

	bool bHeld = GetSetting(TEXT("input.wheel_toggle"), 0.f) > 0.5f;
	const APlayerController* Controller = GetController();
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(World);
	if (Hud.bWheel && !bHeld && Controller && Keys)
	{
		for (const TCHAR* Name : { TEXT("WeaponWheel"), TEXT("Ping"), TEXT("Ping.Mouse") })
		{
			const FKey Key = Keys->GetKey(FName(Name), false);
			const FKey Pad = Keys->GetKey(FName(Name), true);
			bHeld |= (Key.IsValid() && Controller->IsInputKeyDown(Key)) || (Pad.IsValid() && Controller->IsInputKeyDown(Pad));
		}
	}
	WheelAlone = Hud.bWheel && !bHeld ? WheelAlone + Step : 0.f;
	if (WheelAlone > 1.f)
	{
		UE_LOG(LogBC, Warning, TEXT("UI: taken away: the wheel, whose key nobody holds."));
		WheelAlone = 0.f;
		CloseWheel(false);
	}

	for (FBCSubtitleLine& Line : Subtitles)
	{
		// Stale: there was somebody, and now there is not. A line without a speaker never had one.
		if (Line.Actor.IsStale() && Line.Left > 1.f)
		{
			UE_LOG(LogBC, Display, TEXT("UI: taken away: words of somebody who is gone: %s"), *Line.Text);
			Line.Left = 1.f;
		}
	}
}

void UBCUISubsystem::GetOnScreen(TArray<FString>& Out) const
{
	Out.Reset();
	for (const FOpenPage& Open : Pages)
	{
		Out.Add(FString::Printf(TEXT("page %d"), static_cast<int32>(Open.Page)));
	}
	if (Hud.bWheel)
	{
		Out.Add(TEXT("wheel"));
	}
	if (FadeTarget > 0.5f || Hud.Fade > 0.3f)
	{
		Out.Add(TEXT("black"));
	}
	for (const TPair<FName, bool>& Hider : Hiders)
	{
		Out.Add(TEXT("hidden by ") + Hider.Key.ToString());
	}
	if (Hud.TitleLife > 0.f)
	{
		Out.Add(TEXT("title ") + Hud.TitleText);
	}
	if (Hud.HintLife > 0.f)
	{
		Out.Add(TEXT("hint ") + Hud.Hint);
	}
	for (const FBCSubtitleLine& Line : Subtitles)
	{
		Out.Add(TEXT("words ") + Line.Text);
	}
}

void UBCUISubsystem::WatchHud(float DeltaTime)
{
	const float Step = FMath::Min(DeltaTime, 0.1f);
	// One line each time something changes, so that a log can say why there was nothing to see.
	FString Why;
	if (!bTitleDone)
	{
		Why = TEXT("the first page is open");
	}
	else if (!Hud.bPlaying)
	{
		Why = TEXT("there is nobody to play yet");
	}
	else if (Hud.bHidden)
	{
		Why = Pages.IsEmpty() ? FString(TEXT("hidden by")) : FString::Printf(TEXT("under page %d"), static_cast<int32>(GetPage()));
		for (const TPair<FName, bool>& Hider : Hiders)
		{
			Why += TEXT(" ") + Hider.Key.ToString();
		}
	}
	else
	{
		Why = TEXT("shown");
	}
	if (Why != HudState)
	{
		HudState = Why;
		UE_LOG(LogBC, Display, TEXT("UI: instruments: %s"), *Why);
	}

	// The first page is gone and no game has begun: it would be a town without words and without a way in.
	TitleGone = !bTitleDone && bTitleShown && Pages.IsEmpty() ? TitleGone + Step : 0.f;
	if (TitleGone > 2.f)
	{
		UE_LOG(LogBC, Warning, TEXT("UI: the first page was closed without a game. Opening it again."));
		TitleGone = 0.f;
		bTitleShown = false;
	}

	const bool bCanSee = Layout && FApp::CanEverRender() && FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive();
	Unpainted = bCanSee && FPlatformTime::Seconds() - PaintedAt > 1.0 ? Unpainted + Step : 0.f;
	if (Unpainted > 3.f && HudRenewed < 3)
	{
		Unpainted = 0.f;
		++HudRenewed;
		UE_LOG(LogBC, Error, TEXT("UI: the instruments are not painted (%s). Putting them there again, try %d."), PaintedAt > 0.0 ? TEXT("they were before") : TEXT("they never were"), HudRenewed);
		Layout->RenewHud();
	}
}

void UBCUISubsystem::AnswerReady()
{
	const auto CanPaint = [](FString& Words)
	{
		if (FApp::CanEverRender() && FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive())
		{
			return true;
		}
		Words = TEXT("the window is not in front, or there is no screen");
		return false;
	};
	BCReady::Watch(TEXT("HUD painted"), this, [this, CanPaint](FString& Words)
	{
		const double Age = PaintedAt > 0.0 ? FPlatformTime::Seconds() - PaintedAt : -1.0;
		if (Age >= 0.0 && Age < 1.0)
		{
			Words = DescribeHud();
			// Painted, and empty on purpose: a scene, a page.
			return Hud.bPlaying && !Hud.bHidden ? BCReady::EAnswer::Yes : BCReady::EAnswer::NotNow;
		}
		if (!CanPaint(Words))
		{
			return BCReady::EAnswer::NotNow;
		}
		Words = (Age < 0.0 ? FString(TEXT("never painted, ")) : FString::Printf(TEXT("last painted %.0f s ago, "), Age)) + DescribeHud();
		return BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("small map"), this, [this, CanPaint](FString& Words)
	{
		if (GetSetting(TEXT("hud.map"), 1.f) < 0.5f || !Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead || Hud.Custody == EBCCustody::Held || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(TEXT("turned off, covered by a scene or a page, or the player is down")) : Words;
			return BCReady::EAnswer::NotNow;
		}
		const bool bPainted = MapPaintedAt > 0.0 && FPlatformTime::Seconds() - MapPaintedAt < 1.0;
		Words = FString(bPainted ? TEXT("painted") : TEXT("not painted")) + (Map.IsValid() ? TEXT(", its data is there") : TEXT(", its data never came"));
		return bPainted && Map.IsValid() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("compass"), this, [this, CanPaint](FString& Words)
	{
		if (!Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead || Hud.Custody == EBCCustody::Held || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(TEXT("covered by a scene or a page, or the player is down")) : Words;
			return BCReady::EAnswer::NotNow;
		}
		const bool bPainted = StripPaintedAt > 0.0 && FPlatformTime::Seconds() - StripPaintedAt < 1.0;
		Words = bPainted ? FString::Printf(TEXT("painted, %d marks on it"), Hud.Strip.Num()) : FString(TEXT("not painted"));
		return bPainted ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	const auto Goal = [this, CanPaint](int32 Where, FString& Words)
	{
		if (!Hud.Markers.IsValidIndex(Hud.GoalOf))
		{
			Words = TEXT("no job is running, or this step has no place");
			return BCReady::EAnswer::NotNow;
		}
		FVector At = FVector::ZeroVector;
		double Age = 0.0;
		const bool bEver = GetGoalPainted(Where, At, Age);
		// The big map is only painted while it is open.
		if (Where == 2 ? !bEver || Age > 1.0 : !Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead || Hud.Custody == EBCCustody::Held || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(Where == 2 ? TEXT("the big map is not open") : TEXT("covered by a scene or a page, or the player is down")) : Words;
			return BCReady::EAnswer::NotNow;
		}
		const double Off = FVector::Dist2D(At, Hud.Markers[Hud.GoalOf].Position) / 100.0;
		Words = !bEver || Age > 1.0 ? FString(TEXT("the mark of the job is not painted")) : FString::Printf(TEXT("the mark of the job is painted, %.0f m from its place"), Off);
		return bEver && Age < 1.0 && Off < 5.0 ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	};
	BCReady::Watch(TEXT("job on the compass"), this, [Goal](FString& Words) { return Goal(0, Words); });
	BCReady::Watch(TEXT("job on the small map"), this, [this, Goal](FString& Words)
	{
		if (GetSetting(TEXT("hud.map"), 1.f) < 0.5f)
		{
			Words = TEXT("the small map is turned off");
			return BCReady::EAnswer::NotNow;
		}
		return Goal(1, Words);
	});
	BCReady::Watch(TEXT("job on the big map"), this, [Goal](FString& Words) { return Goal(2, Words); });
	BCReady::Watch(TEXT("job in the world"), this, [Goal](FString& Words) { return Goal(3, Words); });
	BCReady::Watch(TEXT("letters"), this, [](FString& Words)
	{
		TArray<FString> Lost;
		for (const TCHAR* File : { TEXT("BCText.ttf"), TEXT("BCTextBold.ttf"), TEXT("BCHead.ttf") })
		{
			if (!IFileManager::Get().FileExists(*(FPaths::ProjectContentDir() / TEXT("Data/UI") / File)))
			{
				Lost.Add(File);
			}
		}
		Words = Lost.IsEmpty() ? FString(TEXT("three typefaces")) : TEXT("missing: ") + FString::Join(Lost, TEXT(", "));
		return Lost.IsEmpty() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("HUD sources"), this, [this](FString& Words)
	{
		TArray<FString> Names;
		for (const TWeakObjectPtr<UObject>& Item : Providers)
		{
			if (const UObject* Object = Item.Get())
			{
				Names.Add(Object->GetClass()->GetName());
			}
		}
		TArray<FString> Lost;
		for (const TCHAR* Name : { TEXT("BCMissionsComponent"), TEXT("BCLawStateComponent"), TEXT("BCInteractorComponent"), TEXT("BCVehicleUserComponent"), TEXT("BCWalletComponent") })
		{
			if (!Names.Contains(Name))
			{
				Lost.Add(Name);
			}
		}
		Words = FString::Printf(TEXT("%d tell the instruments something"), Names.Num()) + (Lost.IsEmpty() ? FString() : TEXT(". Missing: ") + FString::Join(Lost, TEXT(", ")));
		return Lost.IsEmpty() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
}

double UBCUISubsystem::GetPainted(TArray<FString>& OutWords, bool& bOutMap) const
{
	const double Now = FPlatformTime::Seconds();
	bWordsWanted = true;
	OutWords = PaintedWords;
	bOutMap = MapPaintedAt > 0.0 && Now - MapPaintedAt < 0.5;
	return PaintedAt > 0.0 ? Now - PaintedAt : -1.0;
}

bool UBCUISubsystem::GetGoalPainted(int32 Where, FVector& OutPlace, double& OutAge) const
{
	if (Where < 0 || Where > 3 || GoalPaintedAt[Where] <= 0.0)
	{
		return false;
	}
	OutPlace = GoalAt[Where];
	OutAge = FPlatformTime::Seconds() - GoalPaintedAt[Where];
	return true;
}
