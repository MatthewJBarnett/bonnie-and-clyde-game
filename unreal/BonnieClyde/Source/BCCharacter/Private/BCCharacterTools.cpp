#include "BCCharacterTools.h"

#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "UObject/UnrealType.h"

bool UBCCharacterTools::SetLodSteps(USkeletalMesh* Mesh, const TArray<float>& Shares, const TArray<float>& ScreenSizes, bool bShapes)
{
#if WITH_EDITOR
	if (!Mesh || (Shares.Num() > 0 && Shares.Num() != ScreenSizes.Num()))
	{
		return false;
	}
	Mesh->Modify();
	bool bAny = false;
	for (int32 Index = 0; Index < ScreenSizes.Num(); ++Index)
	{
		FSkeletalMeshLODInfo* Level = Mesh->GetLODInfo(Index + 1);
		if (!Level)
		{
			break;
		}
		Level->ScreenSize.Default = ScreenSizes[Index];
		if (Shares.IsValidIndex(Index))
		{
			Level->ReductionSettings.NumOfTrianglesPercentage = Shares[Index];
			Level->ReductionSettings.BaseLOD = Index;
			// Or the face would freeze at the first step. By name, so that it still builds if the engine renames it.
			if (const FBoolProperty* Morphs = FindFProperty<FBoolProperty>(FSkeletalMeshOptimizationSettings::StaticStruct(), TEXT("bRemapMorphTargets")))
			{
				Morphs->SetPropertyValue_InContainer(&Level->ReductionSettings, bShapes);
			}
		}
		bAny = true;
	}
	if (bAny)
	{
		Mesh->MarkPackageDirty();
	}
	return bAny;
#else
	return false;
#endif
}

bool UBCCharacterTools::IsWholePerson(const UPhysicsAsset* Physics)
{
	// The importer decides how many bones get a body of their own; a pair of hands has two, a whole person about twelve.
	return Physics && Physics->FindBodyIndex(FName(TEXT("hips"))) != INDEX_NONE && Physics->SkeletalBodySetups.Num() >= 8;
}

bool UBCCharacterTools::SetRetargeting(USkeleton* Skeleton)
{
#if WITH_EDITOR
	const int32 Hips = Skeleton ? Skeleton->GetReferenceSkeleton().FindBoneIndex(FName(TEXT("hips"))) : INDEX_NONE;
	if (Hips == INDEX_NONE)
	{
		return false;
	}
	Skeleton->Modify();
	for (int32 Bone = 0; Bone < Skeleton->GetReferenceSkeleton().GetNum(); ++Bone)
	{
		Skeleton->SetBoneTranslationRetargetingMode(Bone, Bone == Hips ? EBoneTranslationRetargetingMode::AnimationScaled : EBoneTranslationRetargetingMode::Skeleton, false);
	}
	Skeleton->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}
