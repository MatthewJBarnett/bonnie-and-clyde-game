#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "HAL/CriticalSection.h"
#include "Misc/OutputDevice.h"

class FBCNotesKey;
class FJsonObject;
class UBCUISubsystem;
class UWorld;
struct FBCEvent;

/** The last lines of the log, for a note. Written to from any thread. */
class FBCNotesLog : public FOutputDevice
{
public:
	static constexpr int32 Most = 200;

	virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override;
	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
	/** False when somebody else is just writing and bWait is false: after a crash nobody may wait. */
	bool Read(TArray<FString>& Out, bool bWait) const;

private:
	mutable FCriticalSection Lock;
	TArray<FString> Lines;
	int32 Next = 0;
};

/**
 * "Tell us what's wrong here": F8 or the pause page. A picture, one line typed by the person, and what the game knows about this moment.
 * Everything stays on this computer, in the folder "Grapevine notes" on the desktop: notes.html to read, and one .json and .png for each note.
 * Nobody's name, computer or address gets into it: Clean(), and the names of friends give way to their parts in the picture.
 */
class FBCNotes : public TSharedFromThis<FBCNotes>
{
public:
	explicit FBCNotes(UBCUISubsystem& InOwner);
	~FBCNotes();

	/** Every frame, last of all: it may change what the screen is about to draw. */
	void Tick(float DeltaTime);
	/** F9: the last minute as one small text on the desktop, without a word asked. */
	void Report();
	/** Somebody pressed a button that only a mouse has. */
	void NoteMouse();
	/** Takes the picture, then opens the page. */
	void Begin();
	/** The page is about the last time, when the game ended by itself. */
	bool IsAboutCrash() const { return bCrash; }
	/** Writes it all down. The page closes itself. */
	void Keep(const FString& Said);

	/** A line for the last thirty seconds. */
	void Remember(const FString& What);

private:
	struct FMoment
	{
		double Time = 0.0;
		FString What;
		int32 Times = 1;
	};

	/** A frame that everybody feels, and what the program was making in it. */
	struct FLong
	{
		double Time = 0.0;
		float Ms = 0.f;
		FString Why;
	};
	void NoteLong(double Now, float Seconds);

	void Watch(UWorld* World);
	void OnGameEvent(const FBCEvent& Event);
	/** What the game knows about now. */
	TSharedRef<FJsonObject> Describe(bool bMayWait) const;
	void HideNames() const;
	/** No names of people and computers, no folders of theirs, no addresses. */
	FString Clean(const FString& Text) const;
	void Drop();
	/** Every few seconds, and when the program breaks: so that the next start can tell of it. */
	void WriteLast(bool bBroken);
	void FindCrash();
	static FString LastFolder();
	static FString NotesFolder();
	static void WritePage(const FString& Folder);

	enum class EStep : uint8 { Idle, Hiding, Taking, Asking };

	UBCUISubsystem& Owner;
	FBCNotesLog Log;
	TSharedPtr<FBCNotesKey> Key;
	EStep Step = EStep::Idle;
	int32 Frames = 0;
	double Since = 0.0;
	bool bCrash = false;
	/** Files of runs that ended by themselves. */
	TArray<FString> Crashes;
	TSharedPtr<FJsonObject> Facts;
	FString Shot;
	FString LastFile;
	bool bWatchesRun = false;
	double NextWrite = 0.0;
	double NextPlace = 0.0;
	double CrashAskAt = 0.0;

	TArray<FMoment> Moments;
	TArray<float> FrameTimes;
	TArray<FLong> Long;
	double LastGarbage = 0.0;
	FDelegateHandle GarbageHandle;
	int32 NextFrame = 0;
	mutable TArray<FString> People;

	TWeakObjectPtr<UWorld> Watched;
	FDelegateHandle EventHandle;
	FDelegateHandle CrashHandle;
};
