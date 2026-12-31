#include "BCNotes.h"

#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCPreparing.h"
#include "BCUISettings.h"
#include "BCUIStyle.h"
#include "BCUISubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "BCReady.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Internationalization/Regex.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "UObject/UObjectGlobals.h"

namespace BCNotes
{
	constexpr double Remembered = 30.0;
	constexpr double WriteEvery = 5.0;
	constexpr int32 MostMoments = 120;
	/** A minute at 120 a second. */
	constexpr int32 MostFrames = 7200;
	constexpr float LongFrame = 0.06f;
	/** Of the log that goes into a note, and into the file of every five seconds. A report has all of it. */
	constexpr int32 LinesOfNote = 40;
	/** What happens further away than this is not what the player did or saw. */
	constexpr double Near = 4000.0;

	FString ToText(const TSharedRef<FJsonObject>& Object)
	{
		FString Out;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
		FJsonSerializer::Serialize(Object, Writer);
		return Out;
	}

	TSharedPtr<FJsonObject> FromFile(const FString& File)
	{
		FString Text;
		TSharedPtr<FJsonObject> Out;
		if (FFileHelper::LoadFileToString(Text, *File))
		{
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
			FJsonSerializer::Deserialize(Reader, Out);
		}
		return Out;
	}

	bool ToFile(const FString& Text, const FString& File)
	{
		return FFileHelper::SaveStringToFile(Text, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	FString TextOf(const FJsonObject& From, const TCHAR* Field)
	{
		FString Out;
		From.TryGetStringField(Field, Out);
		return Out;
	}

	FString ForPage(FString Text)
	{
		Text.ReplaceInline(TEXT("&"), TEXT("&amp;"));
		Text.ReplaceInline(TEXT("<"), TEXT("&lt;"));
		Text.ReplaceInline(TEXT(">"), TEXT("&gt;"));
		Text.ReplaceInline(TEXT("\""), TEXT("&quot;"));
		return Text;
	}

	void SwapAll(FString& Text, const TCHAR* Pattern, const TCHAR* With)
	{
		const FRegexPattern Shape(Pattern);
		FRegexMatcher Matcher(Shape, Text);
		FString Out;
		int32 From = 0;
		while (Matcher.FindNext())
		{
			Out += Text.Mid(From, Matcher.GetMatchBeginning() - From);
			Out += With;
			From = Matcher.GetMatchEnding();
		}
		if (From > 0)
		{
			Text = Out + Text.Mid(From);
		}
	}
}

/** F8 and F9 everywhere, also while a page has the keys. */
class FBCNotesKey : public IInputProcessor
{
public:
	explicit FBCNotesKey(const TWeakPtr<FBCNotes>& InNotes) : Notes(InNotes) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		const bool bReport = InKeyEvent.GetKey() == EKeys::F9;
		if (!bReport && InKeyEvent.GetKey() != EKeys::F8)
		{
			return false;
		}
		const TSharedPtr<FBCNotes> Mine = Notes.Pin();
		if (Mine.IsValid() && !InKeyEvent.IsRepeat())
		{
			if (bReport)
			{
				Mine->Report();
			}
			else
			{
				Mine->Begin();
			}
		}
		return true;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		// The third button and those for the thumb, or the left one while the right one is down: no trackpad can do that. A wheel and the second button can come from two fingers.
		const FKey Button = MouseEvent.GetEffectingButton();
		const bool bBoth = Button == EKeys::LeftMouseButton && SlateApp.GetPressedMouseButtons().Contains(EKeys::RightMouseButton);
		const TSharedPtr<FBCNotes> Mine = bBoth || Button == EKeys::MiddleMouseButton || Button == EKeys::ThumbMouseButton || Button == EKeys::ThumbMouseButton2 ? Notes.Pin() : nullptr;
		if (Mine.IsValid())
		{
			Mine->NoteMouse();
		}
		return false;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("BCNotesKey"); }

private:
	TWeakPtr<FBCNotes> Notes;
};

// ---------------------------------------------------------------- the log

void FBCNotesLog::Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category)
{
	const FScopeLock Guard(&Lock);
	const FString Line = FOutputDeviceHelper::FormatLogLine(Verbosity, Category, Text).Left(400);
	if (Lines.Num() < Most)
	{
		Lines.Add(Line);
		return;
	}
	Lines[Next] = Line;
	Next = (Next + 1) % Most;
}

bool FBCNotesLog::Read(TArray<FString>& Out, bool bWait) const
{
	if (bWait)
	{
		Lock.Lock();
	}
	else if (!Lock.TryLock())
	{
		return false;
	}
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		Out.Add(Lines[(Next + Index) % Lines.Num()]);
	}
	Lock.Unlock();
	return true;
}

// ---------------------------------------------------------------- life

FBCNotes::FBCNotes(UBCUISubsystem& InOwner) : Owner(InOwner)
{
	if (GLog)
	{
		GLog->AddOutputDevice(&Log);
	}
	GarbageHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([this]() { LastGarbage = FPlatformTime::Seconds(); });
	Shot = LastFolder() / FString::Printf(TEXT("picture_%u.png"), FPlatformProcess::GetCurrentProcessId());
	// A test that is stopped from outside has not crashed.
	bWatchesRun = !GIsEditor && !FApp::IsUnattended() && !FParse::Param(FCommandLine::Get(), TEXT("BCGuest"));
	if (bWatchesRun)
	{
		FindCrash();
		LastFile = LastFolder() / FString::Printf(TEXT("run_%u.json"), FPlatformProcess::GetCurrentProcessId());
		CrashHandle = FCoreDelegates::OnHandleSystemError.AddLambda([this]() { WriteLast(true); });
	}
}

FBCNotes::~FBCNotes()
{
	if (GLog)
	{
		GLog->RemoveOutputDevice(&Log);
	}
	if (Key.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Key);
	}
	Watch(nullptr);
	FCoreUObjectDelegates::GetPostGarbageCollect().Remove(GarbageHandle);
	FCoreDelegates::OnHandleSystemError.Remove(CrashHandle);
	if (!LastFile.IsEmpty())
	{
		// Ended as it should: there is nothing to tell. The file is our own, by its number.
		IFileManager::Get().Delete(*LastFile, false, true, true);
	}
}

FString FBCNotes::LastFolder()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Notes"));
}

FString FBCNotes::NotesFolder()
{
	const FString Desktop = FString(FPlatformProcess::UserHomeDir()) / TEXT("Desktop");
	if (IFileManager::Get().DirectoryExists(*Desktop))
	{
		const FString Folder = Desktop / TEXT("Grapevine notes");
		const FString Probe = Folder / TEXT("read me.txt");
		IFileManager::Get().MakeDirectory(*Folder, true);
		// macOS may say no to files on the desktop.
		if (BCNotes::ToFile(TEXT("Open notes.html to read the notes. To pass them on, send this whole folder.\nThe game sends nothing by itself.\n"), Probe))
		{
			return Folder;
		}
	}
	const FString Instead = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Grapevine notes"));
	IFileManager::Get().MakeDirectory(*Instead, true);
	return Instead;
}

void FBCNotes::FindCrash()
{
	TArray<FString> Found;
	IFileManager::Get().FindFiles(Found, *(LastFolder() / TEXT("run_*.json")), true, false);
	for (const FString& Name : Found)
	{
		const int32 Number = FCString::Atoi(*Name.RightChop(4));
		// A second game on this computer is still running.
		if (Number > 0 && !FPlatformProcess::IsApplicationRunning(static_cast<uint32>(Number)))
		{
			Crashes.Add(LastFolder() / Name);
		}
	}
}

void FBCNotes::Watch(UWorld* World)
{
	if (Watched.Get() == World && (World || !EventHandle.IsValid()))
	{
		return;
	}
	const FGameplayTag All = FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false);
	if (UBCEventSubsystem* Old = Watched.IsValid() ? UBCEventSubsystem::Get(Watched.Get()) : nullptr)
	{
		Old->StopListening(All, EventHandle);
	}
	EventHandle.Reset();
	Watched = World;
	UBCEventSubsystem* Events = World ? UBCEventSubsystem::Get(World) : nullptr;
	if (Events && All.IsValid())
	{
		EventHandle = Events->Listen(All, FBCEventDelegate::FDelegate::CreateSP(this, &FBCNotes::OnGameEvent));
	}
}

// ---------------------------------------------------------------- what has just happened

void FBCNotes::Remember(const FString& What)
{
	const double Now = FPlatformTime::Seconds();
	for (int32 Index = Moments.Num() - 1; Index >= 0 && Now - Moments[Index].Time < 3.0; --Index)
	{
		if (Moments[Index].What == What)
		{
			++Moments[Index].Times;
			return;
		}
	}
	if (Moments.Num() >= BCNotes::MostMoments)
	{
		Moments.RemoveAt(0);
	}
	FMoment& One = Moments.AddDefaulted_GetRef();
	One.Time = Now;
	One.What = What;
}

void FBCNotes::OnGameEvent(const FBCEvent& Event)
{
	const APawn* Me = Owner.GetPerson();
	if (!Me)
	{
		return;
	}
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me);
	const AActor* Car = Body ? Cast<AActor>(Body->GetSeat().Vehicle.Get()) : nullptr;
	const auto IsMine = [Me, Car](const AActor* Actor) { return Actor && (Actor == Me || Actor == Car); };
	const bool bMine = IsMine(Event.Instigator);
	const bool bToMe = IsMine(Event.Target);
	if (!bMine && !bToMe && (Event.Position.IsZero() || FVector::DistSquared(Event.Position, Me->GetActorLocation()) > FMath::Square(BCNotes::Near)))
	{
		return;
	}
	FString What = Event.Id.ToString();
	What.RemoveFromStart(TEXT("BC.Event."));
	What = (bMine ? TEXT("you: ") : bToMe ? TEXT("to you: ") : TEXT("near you: ")) + What;
	if (!Event.Name.IsNone())
	{
		What += TEXT(" ") + Event.Name.ToString();
	}
	Remember(What);
}

FString FBCNotes::Clean(const FString& Text) const
{
	FString Out = Text;
	BCNotes::SwapAll(Out, TEXT("(/Users/|/home/|[A-Za-z]:[/\\\\]Users[/\\\\])[^/\\\\\\s\"']+"), TEXT("(home)"));
	BCNotes::SwapAll(Out, TEXT("[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}"), TEXT("(mail)"));
	BCNotes::SwapAll(Out, TEXT("\\b[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}(:[0-9]+)?\\b"), TEXT("(address)"));
	BCNotes::SwapAll(Out, TEXT("\\b[0-9A-Fa-f]{0,4}(:[0-9A-Fa-f]{1,4}){4,7}\\b"), TEXT("(address)"));
	BCNotes::SwapAll(Out, TEXT("\\b[0-9A-Fa-f]{8}-?[0-9A-Fa-f]{4}-?[0-9A-Fa-f]{4}-?[0-9A-Fa-f]{4}-?[0-9A-Fa-f]{12}\\b"), TEXT("(number)"));
	for (const FString& Name : People)
	{
		Out.ReplaceInline(*Name, TEXT("(name)"), ESearchCase::IgnoreCase);
	}
	return Out;
}

TSharedRef<FJsonObject> FBCNotes::Describe(bool bMayWait) const
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const FBCHudData& Hud = Owner.GetHud();
	const UBCOnlineServiceBase* Online = Owner.GetOnline();
	if (bMayWait)
	{
		// Who must not be in it. Longest first, so that a first name does not leave the rest of a whole one.
		TArray<FString> Names = { FPlatformProcess::UserName(false), FPlatformProcess::ComputerName(), Online ? Online->GetPlayerName() : FString() };
		Names.Add(Names[1].Replace(TEXT(".local"), TEXT("")));
		const UWorld* World = Owner.GetPlayWorld();
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		if (State)
		{
			for (const APlayerState* Player : State->PlayerArray)
			{
				Names.Add(Player ? Player->GetPlayerName() : FString());
			}
		}
		for (const FString& Name : Names)
		{
			if (Name.Len() >= 3)
			{
				People.AddUnique(Name);
			}
		}
		People.Sort([](const FString& A, const FString& B) { return A.Len() > B.Len(); });
	}

	Out->SetStringField(TEXT("version"), Online ? Clean(Online->GetVersionText()) : FString());
	Out->SetStringField(TEXT("written"), FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")));
	Out->SetStringField(TEXT("gameTime"), Hud.ClockText);
	Out->SetStringField(TEXT("place"), Hud.Street.IsEmpty() ? Hud.PlaceName : Hud.PlaceName.IsEmpty() ? Hud.Street : Hud.Street + TEXT(", ") + Hud.PlaceName);
	Out->SetStringField(TEXT("position"), FString::Printf(TEXT("%.0f %.0f %.0f, looking %.0f"), Hud.Place.X, Hud.Place.Y, Hud.Place.Z, Hud.ViewYaw));
	const UWorld* Here = Owner.GetPlayWorld();
	Out->SetStringField(TEXT("map"), Here ? Here->GetMapName() : FString());
	const ABCPlayerState* Mine = Cast<ABCPlayerState>(Owner.GetLocalState());
	Out->SetStringField(TEXT("character"), Mine ? Mine->CastId.ToString() : FString());
	Out->SetNumberField(TEXT("players"), Hud.Crew.Num());
	Out->SetStringField(TEXT("role"), !Here ? TEXT("") : Here->GetNetMode() == NM_Client ? TEXT("guest") : TEXT("host"));
	FBCMissionView Job;
	const IBCMissionsInterface* Missions = Here ? IBCMissionsInterface::Get(Here) : nullptr;
	if (Missions && Mine && Missions->GetMissionView(Mine, Job) && !Job.Id.IsNone())
	{
		Out->SetStringField(TEXT("mission"), Job.Id.ToString() + TEXT(" (") + Job.Title + TEXT(")"));
		Out->SetStringField(TEXT("stage"), Job.StageType.ToString() + (Job.bInCutscene ? TEXT(", in a scene: ") : TEXT(": ")) + Clean(Job.Objective));
	}
	else if (Hud.bObjective)
	{
		Out->SetStringField(TEXT("stage"), Clean(BCStyle::Plain(Hud.Objective.Text)));
	}
	FString Body = FString::Printf(TEXT("health %.0f%%, stars %.1f, %s"), Hud.Health * 100.f, Hud.Heat, Hud.Weapon.IsNone() || Hud.bHolstered ? TEXT("no gun in the hand") : *Hud.Weapon.ToString());
	Body += Hud.bDriving ? FString::Printf(TEXT(", at the wheel of %s"), *Hud.Car.Name) : Hud.bInCar ? FString(TEXT(", in a car")) : FString(TEXT(", on foot"));
	Out->SetStringField(TEXT("body"), Body);
	Out->SetNumberField(TEXT("page"), static_cast<int32>(Owner.GetPage()));

	float Sum = 0.f;
	float Worst = 0.f;
	int32 Count = 0;
	for (int32 Index = 0; Index < FrameTimes.Num() && Sum < 5.f; ++Index)
	{
		const float One = FrameTimes[(NextFrame - 1 - Index + FrameTimes.Num() * 2) % FrameTimes.Num()];
		Sum += One;
		Worst = FMath::Max(Worst, One);
		++Count;
	}
	Out->SetNumberField(TEXT("fps"), Sum > 0.f ? FMath::RoundToInt32(Count / Sum) : 0);
	Out->SetNumberField(TEXT("slowestFrameMs"), FMath::RoundToInt32(Worst * 1000.f));

	const double Now = FPlatformTime::Seconds();
	// Cleaned in one piece: line by line it would be hundreds of searches every few seconds, and the picture would halt.
	const auto AddLines = [this, &Out](const TCHAR* Field, const TArray<FString>& All)
	{
		TArray<FString> Clear;
		Clean(FString::Join(All, TEXT("\n"))).ParseIntoArray(Clear, TEXT("\n"), false);
		TArray<TSharedPtr<FJsonValue>> Values;
		for (const FString& Line : Clear)
		{
			Values.Add(MakeShared<FJsonValueString>(Line));
		}
		Out->SetArrayField(Field, Values);
	};
	TArray<FString> Before;
	for (const FMoment& One : Moments)
	{
		if (Now - One.Time <= BCNotes::Remembered)
		{
			Before.Add(FString::Printf(TEXT("%2.0f s before: %s%s"), Now - One.Time, *One.What, One.Times > 1 ? *FString::Printf(TEXT(" (%d times)"), One.Times) : TEXT("")));
		}
	}
	AddLines(TEXT("before"), Before);
	TArray<FString> Lines;
	Log.Read(Lines, bMayWait);
	if (Lines.Num() > BCNotes::LinesOfNote)
	{
		Lines.RemoveAt(0, Lines.Num() - BCNotes::LinesOfNote);
	}
	AddLines(TEXT("log"), Lines);
	return Out;
}

void FBCNotes::WriteLast(bool bBroken)
{
	if (LastFile.IsEmpty() || (bBroken && !IsInGameThread()))
	{
		// The file of a few seconds ago has to do.
		return;
	}
	const TSharedRef<FJsonObject> Now = Describe(!bBroken);
	Now->SetBoolField(TEXT("broken"), bBroken);
	BCNotes::ToFile(BCNotes::ToText(Now), LastFile);
}

// ---------------------------------------------------------------- a report

void FBCNotes::NoteLong(double Now, float Seconds)
{
	if (Long.Num() >= 200)
	{
		Long.RemoveAt(0, 50);
	}
	FLong& One = Long.AddDefaulted_GetRef();
	One.Time = Now;
	One.Ms = Seconds * 1000.f;
	One.Why = FBCPending::Now(Owner.GetPlayWorld()).Describe();
	if (Now - LastGarbage < Seconds + 0.05)
	{
		One.Why += One.Why.IsEmpty() ? TEXT("tidying of memory") : TEXT(", tidying of memory");
	}
	if (!FApp::HasFocus())
	{
		One.Why += One.Why.IsEmpty() ? TEXT("the window was not in front") : TEXT(", the window was not in front");
	}
}

void FBCNotes::NoteMouse()
{
	if (UBCUISettings::Get()->NoteRealMouse())
	{
		Owner.SettingsChanged();
	}
}

void FBCNotes::Report()
{
	const double Now = FPlatformTime::Seconds();
	// Also learns which names have to stay out.
	const TSharedRef<FJsonObject> Known = Describe(true);
	TArray<float> Times;
	float Sum = 0.f;
	for (int32 Index = 0; Index < FrameTimes.Num() && Sum < 60.f; ++Index)
	{
		const float One = FrameTimes[(NextFrame - 1 - Index + FrameTimes.Num() * 2) % FrameTimes.Num()];
		Sum += One;
		Times.Add(One * 1000.f);
	}
	Times.Sort();
	const auto Part = [&Times](double Share) { return Times.IsEmpty() ? 0.f : Times[FMath::Min(Times.Num() - 1, FMath::FloorToInt32(Times.Num() * Share))]; };
	FString Text = TEXT("Report of the last minute (F9)\n");
	const auto Add = [&Text](const TCHAR* What, const FString& Value) { Text += FString::Printf(TEXT("%s: %s\n"), What, *Value); };
	for (const TCHAR* Field : { TEXT("version"), TEXT("written"), TEXT("map"), TEXT("role"), TEXT("place"), TEXT("position"), TEXT("gameTime"), TEXT("character"), TEXT("body"), TEXT("mission"), TEXT("stage") })
	{
		Add(Field, BCNotes::TextOf(*Known, Field));
	}
	Add(TEXT("computer"), FBCPending::DescribeMachine());
	Add(TEXT("speed"), FString::Printf(TEXT("%.0f pictures a second over %.0f s; the middle one took %.1f ms, 95 of 100 at most %.1f, 99 of 100 %.1f, the slowest %.0f"), Sum > 0.f ? Times.Num() / Sum : 0.f, Sum, Part(0.5), Part(0.95), Part(0.99), Part(1.0)));
	Add(TEXT("still being made now"), FBCPending::Now(Owner.GetPlayWorld()).Describe());
	Add(TEXT("HUD"), Owner.DescribeHud());
	Text += TEXT("\nREADY, measured now:\n") + BCReady::Page();
	TArray<FLong> Recent = Long.FilterByPredicate([Now](const FLong& One) { return Now - One.Time < 60.0; });
	Text += FString::Printf(TEXT("\nPictures that took longer than 60 ms: %d. The worst:\n"), Recent.Num());
	Recent.Sort([](const FLong& A, const FLong& B) { return A.Ms > B.Ms; });
	for (int32 Index = 0; Index < FMath::Min(Recent.Num(), 15); ++Index)
	{
		Text += FString::Printf(TEXT("  %2.0f s ago, %4.0f ms: %s\n"), Now - Recent[Index].Time, Recent[Index].Ms, Recent[Index].Why.IsEmpty() ? TEXT("no cause known") : *Recent[Index].Why);
	}
	Text += TEXT("\nWhat happened:\n");
	for (const FMoment& One : Moments)
	{
		if (Now - One.Time < 60.0)
		{
			Text += FString::Printf(TEXT("  %2.0f s ago: %s%s\n"), Now - One.Time, *One.What, One.Times > 1 ? *FString::Printf(TEXT(" (%d times)"), One.Times) : TEXT(""));
		}
	}
	TArray<FString> Lines;
	Log.Read(Lines, true);
	Text += TEXT("\nThe end of the log:\n") + FString::Join(Lines, TEXT("\n")) + TEXT("\n");
	const FString Folder = NotesFolder();
	const FString Name = FDateTime::Now().ToString(TEXT("report_%Y-%m-%d_%H-%M-%S.txt"));
	const bool bKept = BCNotes::ToFile(Clean(Text), Folder / Name);
	Owner.ShowToast(!bKept ? TEXT("The report couldn't be written.") : Folder.Contains(TEXT("/Desktop/")) ? TEXT("Report saved on your desktop") : TEXT("Report saved in the game's folder"),
		bKept ? EBCUITone::Good : EBCUITone::Bad, TEXT("news"), TEXT("notes"));
}

// ---------------------------------------------------------------- a note

void FBCNotes::HideNames() const
{
	Owner.HideNames();
}

void FBCNotes::Begin()
{
	if (Step != EStep::Idle || Owner.GetPage() == EBCUIPage::Note)
	{
		return;
	}
	bCrash = false;
	// Before the picture costs a frame.
	Facts = Describe(true);
	Step = EStep::Hiding;
	Frames = 0;
	Since = FPlatformTime::Seconds();
}

void FBCNotes::Tick(float DeltaTime)
{
	const double Now = FPlatformTime::Seconds();
	if (!Key.IsValid() && FSlateApplication::IsInitialized())
	{
		Key = MakeShared<FBCNotesKey>(AsWeak());
		FSlateApplication::Get().RegisterInputPreProcessor(Key);
	}
	Watch(Owner.GetPlayWorld());
	const float Real = static_cast<float>(FApp::GetDeltaTime());
	if (FrameTimes.Num() < BCNotes::MostFrames)
	{
		FrameTimes.Add(Real);
		NextFrame = FrameTimes.Num() % BCNotes::MostFrames;
	}
	else
	{
		FrameTimes[NextFrame] = Real;
		NextFrame = (NextFrame + 1) % BCNotes::MostFrames;
	}
	if (Real > BCNotes::LongFrame)
	{
		NoteLong(Now, Real);
	}
	const FBCHudData& Hud = Owner.GetHud();
	if (Now > NextPlace && Owner.GetPerson())
	{
		NextPlace = Now + 5.0;
		Remember(FString::Printf(TEXT("at %.0f %.0f %.0f, %s"), Hud.Place.X, Hud.Place.Y, Hud.Place.Z, Hud.bInCar ? TEXT("in a car") : TEXT("on foot")));
	}

	switch (Step)
	{
	case EStep::Idle:
		if (bWatchesRun && Now > NextWrite)
		{
			NextWrite = Now + BCNotes::WriteEvery;
			WriteLast(false);
		}
		if (Crashes.Num() > 0)
		{
			// Not before there is something behind the page.
			const bool bCalm = Owner.GetPage() == EBCUIPage::Title || (Owner.GetPage() == EBCUIPage::None && !Owner.IsInTitle() && Owner.GetPerson());
			CrashAskAt = !bCalm ? 0.0 : CrashAskAt > 0.0 ? CrashAskAt : Now + 2.0;
			if (bCalm && Now > CrashAskAt)
			{
				bCrash = true;
				Facts = BCNotes::FromFile(Crashes.Last());
				if (!Facts.IsValid())
				{
					// It stopped while it was writing this very file.
					Facts = MakeShared<FJsonObject>();
				}
				Step = EStep::Asking;
				Since = Now;
				Owner.OpenPage(EBCUIPage::Note);
			}
		}
		break;
	case EStep::Hiding:
		HideNames();
		if (++Frames >= 2)
		{
			Step = EStep::Taking;
			Frames = 0;
			if (FApp::CanEverRender())
			{
				IFileManager::Get().MakeDirectory(*LastFolder(), true);
				IFileManager::Get().Delete(*Shot, false, true, true);
				// On these pages stand names and the code of the game: the world behind them has to do.
				const EBCUIPage Page = Owner.GetPage();
				const bool bPrivate = Page == EBCUIPage::Title || Page == EBCUIPage::Host || Page == EBCUIPage::Join || Page == EBCUIPage::Crew || Page == EBCUIPage::Cast;
				FScreenshotRequest::RequestScreenshot(Shot, !bPrivate, false);
			}
		}
		break;
	case EStep::Taking:
		HideNames();
		if ((++Frames >= 2 && !FScreenshotRequest::IsScreenshotRequested()) || Now - Since > 1.5)
		{
			Step = EStep::Asking;
			Since = Now;
			Owner.OpenPage(EBCUIPage::Note);
		}
		break;
	case EStep::Asking:
		if (Owner.GetPage() != EBCUIPage::Note && Now - Since > 0.5)
		{
			// Closed without a word.
			Drop();
		}
		break;
	}
}

void FBCNotes::Drop()
{
	IFileManager::Get().Delete(*Shot, false, true, true);
	if (bCrash)
	{
		// Asked once is enough.
		for (const FString& File : Crashes)
		{
			IFileManager::Get().Delete(*File, false, true, true);
		}
		Crashes.Reset();
		bCrash = false;
	}
	Facts.Reset();
	Step = EStep::Idle;
}

void FBCNotes::Keep(const FString& Said)
{
	if (Step != EStep::Asking || !Facts.IsValid())
	{
		return;
	}
	const FString Folder = NotesFolder();
	int32 Number = 1;
	while (IFileManager::Get().FileExists(*(Folder / FString::Printf(TEXT("note_%03d.json"), Number))))
	{
		++Number;
	}
	const FString Name = FString::Printf(TEXT("note_%03d"), Number);
	Facts->SetNumberField(TEXT("number"), Number);
	Facts->SetStringField(TEXT("said"), Said.TrimStartAndEnd());
	Facts->SetBoolField(TEXT("crash"), bCrash);
	if (!bCrash && IFileManager::Get().FileExists(*Shot) && IFileManager::Get().Move(*(Folder / Name + TEXT(".png")), *Shot))
	{
		Facts->SetStringField(TEXT("picture"), Name + TEXT(".png"));
	}
	const bool bKept = BCNotes::ToFile(BCNotes::ToText(Facts.ToSharedRef()), Folder / Name + TEXT(".json"));
	if (bKept)
	{
		WritePage(Folder);
	}
	const bool bDesktop = Folder.Contains(TEXT("/Desktop/"));
	Drop();
	Owner.ClosePage(EBCUIPage::Note);
	Owner.ShowToast(!bKept ? TEXT("The note couldn't be written.") : bDesktop ? TEXT("Thank you. Note saved on your desktop") : TEXT("Thank you. Note saved in the game's folder"),
		bKept ? EBCUITone::Good : EBCUITone::Bad, TEXT("news"), TEXT("notes"));
}

void FBCNotes::WritePage(const FString& Folder)
{
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("note_*.json")), true, false);
	Files.Sort();
	FString Page = TEXT("<!DOCTYPE html><html lang=\"en\"><meta charset=\"utf-8\"><title>Grapevine notes</title><style>body{font:16px/1.45 Georgia,serif;max-width:900px;margin:2em auto;padding:0 1em;background:#f4ecd8;color:#221c14}")
		TEXT("h2{margin:2.2em 0 .3em}img{width:100%;border:1px solid #998}.said{font-size:1.25em;margin:.4em 0 .8em}td{padding:.1em 1em .1em 0;vertical-align:top}pre{white-space:pre-wrap;font-size:12px}summary{cursor:pointer;margin:.5em 0}</style><h1>Grapevine notes</h1>");
	Page += FString::Printf(TEXT("<p>%d notes, the newest first. To pass them on, send the whole folder.</p>\n"), Files.Num());
	for (int32 Index = Files.Num() - 1; Index >= 0; --Index)
	{
		const TSharedPtr<FJsonObject> Note = BCNotes::FromFile(Folder / Files[Index]);
		if (!Note.IsValid())
		{
			continue;
		}
		const FString Said = BCNotes::TextOf(*Note, TEXT("said"));
		const FString Picture = BCNotes::TextOf(*Note, TEXT("picture"));
		bool bStopped = false;
		Note->TryGetBoolField(TEXT("crash"), bStopped);
		Page += FString::Printf(TEXT("<h2>%s%s</h2><p class=\"said\">%s</p>\n"), *BCNotes::ForPage(FPaths::GetBaseFilename(Files[Index]).Replace(TEXT("note_"), TEXT("Note "))), bStopped ? TEXT(": the game stopped by itself") : TEXT(""),
			Said.IsEmpty() ? TEXT("(no words)") : *BCNotes::ForPage(Said));
		if (!Picture.IsEmpty())
		{
			Page += FString::Printf(TEXT("<img src=\"%s\" alt=\"\">\n"), *BCNotes::ForPage(Picture));
		}
		Page += TEXT("<table>");
		const auto Row = [&Page, &Note](const TCHAR* Title, const TCHAR* Field)
		{
			const FString Value = BCNotes::TextOf(*Note, Field);
			if (!Value.IsEmpty())
			{
				Page += FString::Printf(TEXT("<tr><td>%s</td><td>%s</td></tr>"), Title, *BCNotes::ForPage(Value));
			}
		};
		Row(TEXT("Where"), TEXT("place"));
		Row(TEXT("In the game"), TEXT("gameTime"));
		Row(TEXT("Written"), TEXT("written"));
		Row(TEXT("Character"), TEXT("character"));
		Row(TEXT("Condition"), TEXT("body"));
		Row(TEXT("Job"), TEXT("mission"));
		Row(TEXT("Task"), TEXT("stage"));
		Row(TEXT("Version"), TEXT("version"));
		Row(TEXT("Map"), TEXT("map"));
		Row(TEXT("Position"), TEXT("position"));
		double Fps = 0.0;
		double Slowest = 0.0;
		double Players = 1.0;
		Note->TryGetNumberField(TEXT("fps"), Fps);
		Note->TryGetNumberField(TEXT("slowestFrameMs"), Slowest);
		Note->TryGetNumberField(TEXT("players"), Players);
		Page += FString::Printf(TEXT("<tr><td>Pictures a second</td><td>%.0f, the slowest took %.0f ms</td></tr><tr><td>Players</td><td>%.0f, this was the %s</td></tr></table>\n"), Fps, Slowest, Players, *BCNotes::ForPage(BCNotes::TextOf(*Note, TEXT("role"))));
		const auto List = [&Page, &Note](const TCHAR* Title, const TCHAR* Field)
		{
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if (Note->TryGetArrayField(Field, Values) && Values && Values->Num() > 0)
			{
				Page += FString::Printf(TEXT("<details><summary>%s</summary><pre>"), Title);
				for (const TSharedPtr<FJsonValue>& Value : *Values)
				{
					Page += BCNotes::ForPage(Value.IsValid() ? Value->AsString() : FString()) + TEXT("\n");
				}
				Page += TEXT("</pre></details>\n");
			}
		};
		List(TEXT("The thirty seconds before"), TEXT("before"));
		List(TEXT("For the programmers: the end of the log"), TEXT("log"));
	}
	Page += TEXT("</html>\n");
	BCNotes::ToFile(Page, Folder / TEXT("notes.html"));
}
