#include "BCSaveFolder.h"

#include "BCLog.h"
#include "BCOnlineTypes.h"
#include "BCWorldSave.h"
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

	/** First under another name: a copy that stops half-way must not pass for a whole one. Never over a file that is there. */
	bool CopyWhole(const FString& From, const FString& To)
	{
		IFileManager& Files = IFileManager::Get();
		const FString Part = To + TEXT(".part");
		if (Files.FileExists(*To) || Files.Copy(*Part, *From, true) != COPY_OK || Files.FileSize(*Part) != Files.FileSize(*From))
		{
			return false;
		}
		return Files.Move(*To, *Part, false);
	}

	void TakeOver(const FString& New)
	{
		const FString Old = Given() / TEXT("Online");
		if (FPaths::IsSamePath(Old, New) || !IFileManager::Get().DirectoryExists(*Old))
		{
			return;
		}
		// Name and hour of every state that was looked at: a game that the player has deleted since must not come back, one that has gone on in the older app must.
		const FString List = Old / TEXT("brought.txt");
		TArray<FString> Brought;
		FFileHelper::LoadFileToStringArray(Brought, *List);
		const auto Remember = [&Brought, &List](const FString& What)
		{
			// After each one, so that a crash forgets nothing.
			Brought.Add(What);
			FFileHelper::SaveStringArrayToFile(Brought, *List);
		};

		TArray<FString> Games;
		IFileManager::Get().FindFiles(Games, *(Old / TEXT("Games/*.bcsave")), true, false);
		for (const FString& File : Games)
		{
			FBCWorldSave Save;
			if (BCSave::ReadFile(Old / TEXT("Games") / File, Save) != EBCSaveResult::Ok)
			{
				UE_LOG(LogBC, Warning, TEXT("Saved games: %s of the older app cannot be read and stays where it is"), *File);
				continue;
			}
			const FString Key = FString::Printf(TEXT("%s %lld"), *File, Save.SavedAt);
			if (Brought.Contains(Key))
			{
				continue;
			}
			FString Path = New / TEXT("Games") / File;
			FBCWorldSave There;
			const EBCSaveResult Result = BCSave::ReadFile(Path, There);
			if (Result == EBCSaveResult::Ok && There.GameId == Save.GameId && There.SavedAt >= Save.SavedAt)
			{
				UE_LOG(LogBC, Display, TEXT("Saved games: %s is here already, and not older than in the older app"), *File);
				Remember(Key);
				continue;
			}
			if (Result != EBCSaveResult::Missing)
			{
				// A name, a code and a secret of its own: the next save would otherwise fall on the other one, and friends could land in either.
				Save.GameId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
				Save.Code = BCOnline::MakeCode();
				Save.Secret = BCOnline::MakeKey();
				Save.Title += TEXT(" (from the older app)");
				Path = New / TEXT("Games") / Save.GameId + TEXT(".bcsave");
			}
			// Writes beside it first and gives it its name at the end.
			if (BCSave::WriteFile(Path, Save))
			{
				UE_LOG(LogBC, Display, TEXT("Saved games: %s of the older app is now %s"), *File, *Path);
				Remember(Key);
			}
		}
		const FString Profile(TEXT("profile.json"));
		if (!Brought.Contains(Profile) && FPaths::FileExists(Old / Profile) && (FPaths::FileExists(New / Profile) || CopyWhole(Old / Profile, New / Profile)))
		{
			Remember(Profile);
		}
	}
}
