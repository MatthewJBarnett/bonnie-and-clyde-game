#include "BCComplete.h"

#include "BCLog.h"
#include "HAL/PlatformProperties.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

const FString& BCComplete::Missing()
{
	static const FString Words = []()
	{
		TArray<FString> Rows;
		FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectContentDir() / TEXT("Data/complete.txt")));
		TArray<FString> Lost;
		for (const FString& Row : Rows)
		{
			// step | minutes | words | file | how many
			TArray<FString> Part;
			if (Row.StartsWith(TEXT("#")) || Row.ParseIntoArray(Part, TEXT("|")) < 5 || Part[3].Contains(TEXT("*")))
			{
				continue;
			}
			// An app holds only the maps it was made for.
			if (FPlatformProperties::RequiresCookedData() && Part[3].EndsWith(TEXT(".umap")))
			{
				continue;
			}
			const FString Package = TEXT("/Game/Generated/") + FPaths::GetBaseFilename(Part[3], false);
			if (!FPackageName::DoesPackageExist(Package))
			{
				UE_LOG(LogBC, Error, TEXT("Not complete: %s is missing, made by the step %s of build_all.py"), *Package, *Part[0]);
				Lost.AddUnique(Part[2]);
			}
		}
		// For us, when the list is wrong or half a game is enough for a look.
		if (!Lost.IsEmpty() && FParse::Param(FCommandLine::Get(), TEXT("BCIncomplete")))
		{
			UE_LOG(LogBC, Warning, TEXT("Not complete, started all the same: -BCIncomplete"));
			Lost.Reset();
		}
		else if (!Lost.IsEmpty())
		{
			UE_LOG(LogBC, Error, TEXT("The first page says so before anybody plays. Without that question: -BCIncomplete"));
		}
		return FString::Join(Lost, TEXT(", "));
	}();
	return Words;
}
