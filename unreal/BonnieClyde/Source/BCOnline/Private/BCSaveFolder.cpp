#include "BCSaveFolder.h"

#include "BCLog.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if PLATFORM_MAC
#include <pwd.h>
#include <unistd.h>
#endif

namespace BCSaveFolder
{
	/** Where the system sends this copy of the game: in the box, when it has one. */
	FString Given()
	{
		return FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("BonnieClyde"));
	}

	FString Find()
	{
#if PLATFORM_MAC
		// In a box every question for the home folder is answered with the box. Only the list of users tells the real one.
		const passwd* User = getpwuid(getuid());
		if (User && User->pw_dir)
		{
			const FString Shared = FString(UTF8_TO_TCHAR(User->pw_dir)) / TEXT("Library/Application Support/BonnieClyde");
			const FString Probe = Shared / FString::Printf(TEXT("may_write_%d"), static_cast<int32>(getpid()));
			IFileManager::Get().MakeDirectory(*Shared, true);
			if (FFileHelper::SaveStringToFile(TEXT("yes"), *Probe))
			{
				IFileManager::Get().Delete(*Probe, false, true, true);
				return Shared;
			}
			UE_LOG(LogBC, Warning, TEXT("Saved games: macOS does not let this app write to %s, so they stay in its own box"), *Shared);
		}
#endif
		return Given();
	}

	FString Root()
	{
		static const FString Found = Find();
		return Found;
	}

	void TakeOver()
	{
		const FString Old = Given() / TEXT("Online");
		const FString New = Root() / TEXT("Online");
		if (FPaths::IsSamePath(Old, New) || !IFileManager::Get().DirectoryExists(*Old))
		{
			return;
		}
		// Names of what was brought already: a game that the player has deleted since must not come back.
		const FString List = Old / TEXT("brought.txt");
		TArray<FString> Brought;
		FFileHelper::LoadFileToStringArray(Brought, *List);
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Old / TEXT("Games/*.bcsave")), true, false);
		for (FString& File : Files)
		{
			File = FString(TEXT("Games")) / File;
		}
		Files.Add(TEXT("profile.json"));
		int32 Count = 0;
		for (const FString& File : Files)
		{
			if (Brought.Contains(File) || !FPaths::FileExists(Old / File))
			{
				continue;
			}
			// What is there already is newer or belongs to another game.
			if (FPaths::FileExists(New / File) || IFileManager::Get().Copy(*(New / File), *(Old / File), false) == COPY_OK)
			{
				Brought.Add(File);
				++Count;
			}
			else
			{
				UE_LOG(LogBC, Warning, TEXT("Saved games: %s could not be brought from the older app"), *File);
			}
		}
		if (Count > 0)
		{
			FFileHelper::SaveStringArrayToFile(Brought, *List);
			UE_LOG(LogBC, Display, TEXT("Saved games: %d files of an older app looked at, now in %s"), Count, *New);
		}
	}
}
