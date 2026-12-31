#include "BCAnimalAsset.h"

#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"

const FBCAnimalClip* UBCAnimalAsset::FindClip(FName Name) const
{
	const FBCAnimalClip* Clip = Clips.Find(Name);
	return Clip && Clip->Animation ? Clip : nullptr;
}
