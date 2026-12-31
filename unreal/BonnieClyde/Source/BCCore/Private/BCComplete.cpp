#include "BCComplete.h"

#include "BCLog.h"
#include "HAL/PlatformProperties.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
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
		return FString::Join(Lost, TEXT(", "));
	}();
	return Words;
}
