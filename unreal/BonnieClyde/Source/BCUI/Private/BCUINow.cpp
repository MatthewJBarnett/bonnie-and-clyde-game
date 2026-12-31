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

namespace
{
	constexpr uint8 SideFoot = 1;
	constexpr uint8 SideGun = 2;
	constexpr uint8 SideWheel = 4;
	constexpr uint8 SideGuest = 8;

	struct FSideKey
	{
		const TCHAR* What;
		/** Bindings of BCInputSubsystem.cpp, with a space between them. */
		const TCHAR* Bindings;
		uint8 When;
	};

	// What a player has to know and no more, as on the page of the keys (BCPageKeys.cpp). At most eleven at the same time.
	const FSideKey SideKeys[] = {
		{ TEXT("Walk"), TEXT("Move.Forward Move.Left Move.Back Move.Right"), SideFoot | SideGun },
		{ TEXT("Drive"), TEXT("Throttle Steer.Left Brake Steer.Right"), SideWheel },
		{ TEXT("Look around"), TEXT("Look"), SideFoot | SideGun | SideWheel | SideGuest },
		{ TEXT("Talk, doors, take, use, get in"), TEXT("Interact"), SideFoot | SideGun },
		{ TEXT("Run"), TEXT("Sprint"), SideFoot },
		{ TEXT("Jump"), TEXT("Jump"), SideFoot },
		{ TEXT("Crouch"), TEXT("Crouch"), SideFoot },
		{ TEXT("Aim"), TEXT("Aim"), SideGun | SideGuest },
		{ TEXT("Shoot"), TEXT("Fire"), SideGun | SideGuest },
		{ TEXT("Reload"), TEXT("Reload"), SideGun },
		{ TEXT("Take your gun out, put it away"), TEXT("Weapon1"), SideFoot | SideGun },
		{ TEXT("Handbrake"), TEXT("Handbrake"), SideWheel },
		{ TEXT("Horn"), TEXT("Horn"), SideWheel },
		{ TEXT("Get out"), TEXT("ExitVehicle"), SideWheel | SideGuest },
		{ TEXT("Map"), TEXT("Map"), SideFoot | SideWheel | SideGuest },
		{ TEXT("Menu, settings"), TEXT("Menu"), SideFoot | SideWheel | SideGuest } };

	FName UsedName(const FString& Binding)
	{
		return FName(*(TEXT("used_") + Binding));
	}

	/** "120 yards ahead of you" */
	FString WayTo(const FVector& From, float ViewYaw, const FVector& To)
	{
		const FVector D = To - From;
		const double Far = D.Size2D();
		if (Far < 400.0)
		{
			return TEXT("right here");
		}
		const float Side = FMath::FindDeltaAngleDegrees(ViewYaw, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))));
		const FString Where = FMath::Abs(Side) < 40.f ? TEXT(" ahead of you") : FMath::Abs(Side) > 140.f ? TEXT(" behind you") : Side > 0.f ? TEXT(" to your right") : TEXT(" to your left");
		return BCStyle::Distance(Far) + Where;
	}
}

// ---------------------------------------------------------------- what to do now

void UBCUISubsystem::SayNow()
{
	Hud.Now.Reset();
	Hud.Way.Reset();
	const FBCUIMarker* Goal = nullptr;
	const FBCUIMarker* Work = nullptr;
	const FVector Here = Hud.Place;
	const auto IsNearer = [Here](const FBCUIMarker& A, const FBCUIMarker& B) { return FVector::DistSquared2D(A.Position, Here) < FVector::DistSquared2D(B.Position, Here); };
	for (const FBCUIMarker& Marker : Hud.Markers)
	{
		if (Marker.Id.ToString().StartsWith(TEXT("run")) && Marker.Kind != TEXT("danger") && (!Goal || IsNearer(Marker, *Goal)))
		{
			Goal = &Marker;
		}
		// The one that was chosen, then whatever is nearest.
		if (!Marker.Card.Title.IsEmpty() && (!Work || (Marker.bEdge && !Work->bEdge) || (Marker.bEdge == Work->bEdge && IsNearer(Marker, *Work))))
		{
			Work = &Marker;
		}
	}
	// The same place as on the strip, the maps and in the world.
	Goal = Hud.Markers.IsValidIndex(Hud.GoalOf) ? &Hud.Markers[Hud.GoalOf] : Goal;
	if (Hud.bObjective)
	{
		if (bChoice && Choice.bStopsTheGame && ChoicePutAway == Choice.Id)
		{
			// The job waits for an answer, and the page of the question has been closed.
			Hud.Way = FString::Printf(TEXT("Press [%s] and choose Answer the question."), *GetKeyLabel(BCInput::Menu));
			return;
		}
		Hud.Way = Goal ? FString(TEXT("It is ")) + WayTo(Here, Hud.ViewYaw, Goal->Position) : FString();
		return;
	}
	if (Hud.Condition != EBCCondition::Able)
	{
		// The words in the middle of the screen say it.
		return;
	}
	if (Hud.Custody == EBCCustody::Jailed)
	{
		Hud.Now = TEXT("You are in jail. Pay the fine, or wait: they let you out when your time is over.");
	}
	else if (Hud.Custody == EBCCustody::Held)
	{
		Hud.Now = TEXT("You have been arrested. Choose what to do, or wait for the car to the jail.");
	}
	else if (Hud.Hunt > 0)
	{
		Hud.Now = Hud.Hunt == 1 ? TEXT("Get away from the police. Get out of their sight, then keep going.") : TEXT("Stay out of sight until the police give up. The marked area on the map is where they look.");
	}
	else if (Work)
	{
		const FBCUIJobCard& Card = Work->Card;
		const double Near = FVector::Dist2D(Work->Position, Here);
		const FString Who = Card.Giver.IsEmpty() ? FString(TEXT("the mark")) : Card.Where.IsEmpty() ? Card.Giver : Card.Giver + TEXT(" ") + Card.Where;
		Hud.Now = FString::Printf(TEXT("Go to %s. %s (%s)"), *Who, Card.Giver == TEXT("Knuckles Doyle") ? TEXT("He has a job for you.") : TEXT("There is a job for you."), *WayTo(Here, Hud.ViewYaw, Work->Position));
		if (NowJob != Work->Id || Near < NowNear - 500.0)
		{
			NowJob = Work->Id;
			NowNear = Near;
			NowSince = GetPlayWorld()->GetTimeSeconds();
		}
		if (GetPlayWorld()->GetTimeSeconds() - NowSince > 30.0)
		{
			Hud.Now += TEXT("\n") + (Near < 600.0 ? FillKeys(Card.How) : FString(TEXT("Follow the red line on the small map. It leads to the mark.")));
		}
	}
	else
	{
		Hud.Now = FString::Printf(TEXT("Do what you like: walk about, take a car, or rob a store. [%s] opens the map."), *GetKeyLabel(BCInput::Map));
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
		KeyList = Hud.KeyLines.IsEmpty() ? EKeyList::All : EKeyList::Off;
		ListKeys();
		PlaySound(TEXT("ui_hover"));
	}
}

void UBCUISubsystem::ListKeys()
{
	Hud.KeyLines.Reset();
	if (KeyList == EKeyList::Off || !Hud.bPlaying)
	{
		return;
	}
	const bool bGun = !Hud.bHolstered && !Hud.Weapon.IsNone() && BCWeapons::HasRounds(Hud.Weapon);
	const uint8 When = Hud.bDriving ? SideWheel : Hud.bInCar ? SideGuest : bGun ? SideGun : SideFoot;
	const UBCUISettings* Settings = UBCUISettings::Get();
	const bool bTrackpad = !bGamepad && FMath::RoundToInt32(GetSetting(TEXT("input.play"), 0.f)) == 1;
	for (const FSideKey& Row : SideKeys)
	{
		TArray<FString> Names;
		FString(Row.Bindings).ParseIntoArray(Names, TEXT(" "), true);
		if ((Row.When & When) == 0 || (KeyList != EKeyList::All && Settings->WasHintSeen(UsedName(Names[0]))))
		{
			continue;
		}
		FBCKeyLine& Line = Hud.KeyLines.AddDefaulted_GetRef();
		Line.What = Row.What;
		for (const FString& Name : Names)
		{
			FString Base;
			FString Direction;
			if (bTrackpad && Name == TEXT("Look"))
			{
				Line.Keys.Add(TEXT("Trackpad"));
			}
			else if (bGamepad && Name.Split(TEXT("."), &Base, &Direction))
			{
				// A stick is one thing, four keys are four.
				Line.Keys.AddUnique(GetKeyLabel(FName(*Base)));
			}
			else
			{
				Line.Keys.Add(GetKeyLabel(FName(*Name)));
			}
		}
	}
	if (Hud.KeyLines.Num() > 0)
	{
		FBCKeyLine& Last = Hud.KeyLines.AddDefaulted_GetRef();
		Last.What = TEXT("Hide this list, or show it again");
		Last.Keys.Add(GetKeyLabel(BCInput::Help));
	}
}

void UBCUISubsystem::WatchKeys(float DeltaTime)
{
	const APlayerController* Controller = GetController();
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(GetPlayWorld());
	const float Turned = FMath::Abs(FMath::FindDeltaAngleDegrees(LastYaw, Hud.ViewYaw));
	LastYaw = Hud.ViewYaw;
	if (!Controller || !Keys || !CanUseGameKeys() || Hud.Condition != EBCCondition::Able)
	{
		return;
	}
	UBCUISettings* Settings = UBCUISettings::Get();
	for (const FSideKey& Row : SideKeys)
	{
		TArray<FString> Names;
		FString(Row.Bindings).ParseIntoArray(Names, TEXT(" "), true);
		const FName Used = UsedName(Names[0]);
		if (Settings->WasHintSeen(Used))
		{
			continue;
		}
		bool bDown = false;
		if (Names[0] == TEXT("Look"))
		{
			bDown = Turned > 0.2f;
		}
		else if (Names[0] == TEXT("Aim"))
		{
			bDown = Hud.bAiming;
		}
		else if (Names[0] == TEXT("Fire"))
		{
			// The gun says it best: a click on a page is no shot.
			bDown = SinceWeaponChange < 0.1f && !Hud.bReloading && !Hud.bHolstered;
		}
		else
		{
			for (const FString& Name : Names)
			{
				const FKey Key = Keys->GetKey(FName(*Name), false);
				const FKey Pad = Keys->GetKey(FName(*Name), true);
				bDown |= (Key.IsValid() && Controller->IsInputKeyDown(Key)) || (Pad.IsValid() && Controller->IsInputKeyDown(Pad));
			}
		}
		FKeyUse& Use = KeyUse.FindOrAdd(Used);
		Use.Presses += bDown && !Use.bDown ? 1 : 0;
		Use.Held += bDown ? DeltaTime : 0.f;
		Use.bDown = bDown;
		// Known: done three times, or for a good while.
		if (!bDown && (Use.Presses >= 3 || Use.Held > 4.f))
		{
			Settings->MarkHintSeen(Used);
		}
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

	BlackUnasked = FadeTarget > 0.5f && Hiders.IsEmpty() && Curtain <= 0.f && !bPreparing ? BlackUnasked + Step : 0.f;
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
		if (GetSetting(TEXT("hud.map"), 1.f) < 0.5f || !Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(TEXT("turned off, or covered by a scene or a page")) : Words;
			return BCReady::EAnswer::NotNow;
		}
		const bool bPainted = MapPaintedAt > 0.0 && FPlatformTime::Seconds() - MapPaintedAt < 1.0;
		Words = FString(bPainted ? TEXT("painted") : TEXT("not painted")) + (Map.IsValid() ? TEXT(", its data is there") : TEXT(", its data never came"));
		return bPainted && Map.IsValid() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("compass"), this, [this, CanPaint](FString& Words)
	{
		if (!Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(TEXT("covered by a scene or a page")) : Words;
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
		if (Where == 2 ? !bEver || Age > 1.0 : !Hud.bPlaying || Hud.bHidden || Hud.Letterbox > 0.f || !CanPaint(Words))
		{
			Words = Words.IsEmpty() ? FString(Where == 2 ? TEXT("the big map is not open") : TEXT("covered by a scene or a page")) : Words;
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
