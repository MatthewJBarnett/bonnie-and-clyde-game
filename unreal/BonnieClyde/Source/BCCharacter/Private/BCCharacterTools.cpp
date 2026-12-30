#include "BCCharacterTools.h"

#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "UObject/UnrealType.h"

bool UBCCharacterTools::SetLodSteps(USkeletalMesh* Mesh, const TArray<float>& Shares, const TArray<float>& ScreenSizes)
{
#if WITH_EDITOR
	if (!Mesh || Shares.Num() != ScreenSizes.Num())
	{
		return false;
	}
	Mesh->Modify();
	bool bAny = false;
	for (int32 Index = 0; Index < Shares.Num(); ++Index)
	{
		FSkeletalMeshLODInfo* Level = Mesh->GetLODInfo(Index + 1);
		if (!Level)
		{
			break;
		}
		Level->ReductionSettings.NumOfTrianglesPercentage = Shares[Index];
		Level->ScreenSize.Default = ScreenSizes[Index];
		// Or the face would freeze at the first step. By name, so that it still builds if the engine renames it.
		if (const FBoolProperty* Morphs = FindFProperty<FBoolProperty>(FSkeletalMeshOptimizationSettings::StaticStruct(), TEXT("bRemapMorphTargets")))
		{
			Morphs->SetPropertyValue_InContainer(&Level->ReductionSettings, Index < 2);
		}
		bAny = true;
	}
	return bAny;
#else
	return false;
#endif
}
