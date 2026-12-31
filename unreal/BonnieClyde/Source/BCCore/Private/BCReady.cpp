#include "BCReady.h"

#include "BCLog.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProperties.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Object.h"
#include "UObject/WeakObjectPtrTemplates.h"

namespace
{
	/** Every line of the page. A name that is here and that nobody answers is a No. */
	const TCHAR* const GReadyNames[] = {
		TEXT("HUD painted"), TEXT("small map"), TEXT("compass"), TEXT("job on the compass"), TEXT("job on the small map"), TEXT("job on the big map"), TEXT("job in the world"), TEXT("letters"), TEXT("HUD sources"), TEXT("keys bound"), TEXT("body"), TEXT("camera"), TEXT("ground"),
		TEXT("gun"), TEXT("people can be shot"), TEXT("blood and flashes"), TEXT("sounds"), TEXT("engines"), TEXT("voices"), TEXT("surroundings"),
		TEXT("people"), TEXT("streets"), TEXT("cars"), TEXT("prompts"), TEXT("jobs"), TEXT("law"), TEXT("sky"), TEXT("events"), TEXT("settings"), TEXT("nothing missing") };

	struct FBCReadyAnswer
	{
		TWeakObjectPtr<const UObject> Owner;
		TFunction<BCReady::EAnswer(FString&)> Measure;
	};

	TMap<FString, FBCReadyAnswer>& BCReadyAnswers()
	{
		// Never taken down: at the end of the program the modules that the functions belong to may have gone already.
		static TMap<FString, FBCReadyAnswer>& Answers = *new TMap<FString, FBCReadyAnswer>();
		return Answers;
	}

	TArray<FName>& BCSilentNames()
	{
		static TArray<FName>& Names = *new TArray<FName>();
		return Names;
	}

	const TCHAR* BCReadyWord(BCReady::EAnswer Answer)
	{
		return Answer == BCReady::EAnswer::Yes ? TEXT("yes") : Answer == BCReady::EAnswer::No ? TEXT("NO") : TEXT("not now");
	}

	/** Names of console variables in one of our files. Prefix: only sections that begin with it; null takes all. */
	bool BCReadNames(const TCHAR* File, TConstArrayView<FString> Sections, TArray<FString>& Out)
	{
		TArray<FString> Rows;
		if (!FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectConfigDir() / File)))
		{
			return false;
		}
		bool bMine = Sections.IsEmpty();
		for (const FString& Row : Rows)
		{
			FString Line = Row.TrimStartAndEnd();
			if (Line.IsEmpty() || Line.StartsWith(TEXT(";")))
			{
				continue;
			}
			if (Line.StartsWith(TEXT("[")))
			{
				bMine = Sections.IsEmpty() || Sections.ContainsByPredicate([&Line](const FString& Section) { return Line.StartsWith(TEXT("[") + Section); });
				continue;
			}
			if (!bMine)
			{
				continue;
			}
			Line.RemoveFromStart(TEXT("+CVars="));
			FString Name;
			FString Value;
			// Every console variable has a dot in its name, and the other keys of these sections have none.
			if (Line.Split(TEXT("="), &Name, &Value) && Name.Contains(TEXT(".")) && !Name.Contains(TEXT(" ")) && !Name.StartsWith(TEXT("+")) && !Name.StartsWith(TEXT("-")))
			{
				Out.AddUnique(Name);
			}
		}
		return true;
	}
}

void BCReady::Silent(FName Name, const TCHAR* Missed)
{
	check(IsInGameThread());
	// Asked in every frame by loops of sound: a short list, and nothing is made here when the name is known.
	if (BCSilentNames().Contains(Name))
	{
		return;
	}
	BCSilentNames().Add(Name);
	UE_LOG(LogBC, Warning, TEXT("SILENT: %s. %s"), *Name.ToString(), Missed);
}

void BCReady::Watch(const TCHAR* Name, const UObject* Owner, TFunction<EAnswer(FString& OutWords)> Measure)
{
	FBCReadyAnswer& One = BCReadyAnswers().FindOrAdd(FString(Name));
	One.Owner = Owner;
	One.Measure = MoveTemp(Measure);
}

void BCReady::Measure(TArray<FLine>& Out)
{
	Out.Reset();
	for (const TCHAR* Name : GReadyNames)
	{
		FLine& Line = Out.AddDefaulted_GetRef();
		Line.Name = Name;
		const FBCReadyAnswer* Found = BCReadyAnswers().Find(Line.Name);
		if (Found && Found->Owner.IsValid() && Found->Measure)
		{
			Line.Answer = Found->Measure(Line.Words);
		}
		else
		{
			Line.Words = Found ? TEXT("whoever answered belongs to a world that has gone") : TEXT("nobody answers: this part has never started");
		}
	}
}

bool BCReady::HasNo(const TArray<FLine>& Lines)
{
	return Lines.ContainsByPredicate([](const FLine& Line) { return Line.Answer == EAnswer::No; });
}

FString BCReady::InOneLine(const TArray<FLine>& Lines, bool bOnlyNo)
{
	TArray<FString> Words;
	for (const FLine& Line : Lines)
	{
		if (!bOnlyNo || Line.Answer == EAnswer::No)
		{
			Words.Add(FString::Printf(TEXT("%s %s"), *Line.Name, BCReadyWord(Line.Answer)) + (Line.Answer == EAnswer::Yes || Line.Words.IsEmpty() ? FString() : TEXT(" (") + Line.Words + TEXT(")")));
		}
	}
	return FString::Join(Words, TEXT(", "));
}

FString BCReady::Page()
{
	TArray<FLine> Lines;
	Measure(Lines);
	FString Text;
	for (const FLine& Line : Lines)
	{
		Text += FString::Printf(TEXT("  %s %s: %s\n"), *Line.Name, BCReadyWord(Line.Answer), *Line.Words);
	}
	return Text;
}

void BCReady::Write(const FString& When)
{
	TArray<FLine> Lines;
	Measure(Lines);
	UE_LOG(LogBC, Display, TEXT("READY: %s (%s)"), *InOneLine(Lines), *When);
	for (const FLine& Line : Lines)
	{
		if (Line.Answer == EAnswer::No)
		{
			UE_LOG(LogBC, Warning, TEXT("READY NO: %s: %s"), *Line.Name, *Line.Words);
		}
		else
		{
			UE_LOG(LogBC, Display, TEXT("READY %s: %s: %s"), BCReadyWord(Line.Answer), *Line.Name, *Line.Words);
		}
	}
}

BCReady::EAnswer BCReady::CheckSettings(FString& OutWords)
{
#if UE_BUILD_SHIPPING
	OutWords = TEXT("not looked at in this build");
	return EAnswer::NotNow;
#else
	TArray<FString> Names;
	const FString Engine[] = { TEXT("/Script/Engine.RendererSettings]"), TEXT("SystemSettings]"), TEXT("ConsoleVariables]") };
	// The profiles of other systems name variables that only those have.
	const FString Profile[] = { FString(FPlatformProperties::IniPlatformName()) + TEXT(" DeviceProfile]") };
	bool bRead = BCReadNames(TEXT("DefaultEngine.ini"), Engine, Names);
	bRead = BCReadNames(TEXT("DefaultScalability.ini"), TConstArrayView<FString>(), Names) && bRead;
	bRead = BCReadNames(TEXT("DefaultDeviceProfiles.ini"), Profile, Names) && bRead;
	if (!bRead)
	{
		OutWords = TEXT("the files are not in this app");
		return EAnswer::NotNow;
	}
	TArray<FString> Lost;
	for (const FString& Name : Names)
	{
		// The engine keeps a place for a name that it does not know and answers null for it.
		if (!IConsoleManager::Get().FindConsoleVariable(*Name))
		{
			Lost.Add(Name);
			Silent(FName(*Name), TEXT("This engine has no such setting, so the line in Config does nothing."));
		}
	}
	OutWords = FString::Printf(TEXT("%d names, "), Names.Num()) + (Lost.IsEmpty() ? FString(TEXT("all known to this engine")) : TEXT("unknown to this engine: ") + FString::Join(Lost, TEXT(" ")));
	return Lost.IsEmpty() ? EAnswer::Yes : EAnswer::No;
#endif
}

BCReady::EAnswer BCReady::CheckSilent(FString& OutWords)
{
	const TArray<FName>& Names = BCSilentNames();
	OutWords = Names.IsEmpty() ? FString(TEXT("nothing was passed over in silence")) : FString::Printf(TEXT("%d missing: "), Names.Num());
	for (int32 Index = 0; Index < FMath::Min(Names.Num(), 12); ++Index)
	{
		OutWords += (Index > 0 ? TEXT(", ") : TEXT("")) + Names[Index].ToString();
	}
	return Names.IsEmpty() ? EAnswer::Yes : EAnswer::No;
}
