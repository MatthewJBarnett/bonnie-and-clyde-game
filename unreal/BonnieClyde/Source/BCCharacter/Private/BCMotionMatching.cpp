#include "BCMotionMatching.h"

// Everything that touches the Pose Search plugin is in this file. If its headers changed in a way that is not quickly mended,
// set bMotionMatching to false in BCCharacter.Build.cs: the clip blending in BCAnimGraph.cpp takes over.

#if BC_MOTION_MATCHING

#include "BoneContainer.h"
#include "PoseSearch/AnimNode_MotionMatching.h"
#include "PoseSearch/AnimNode_PoseSearchHistoryCollector.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "UObject/UnrealType.h"

namespace
{
	class FBCMotionMatcher final : public IBCMotionMatcher
	{
	public:
		FBCMotionMatcher()
		{
			History.bGenerateTrajectory = true;
			History.PoseCount = 3;
			History.SamplingInterval = 0.05f;
			History.CollectedBones.Reset();
			for (const TCHAR* Bone : { TEXT("hips"), TEXT("foot_l"), TEXT("foot_r"), TEXT("hand_l"), TEXT("hand_r") })
			{
				History.CollectedBones.Add(FBoneReference(FName(Bone)));
			}
			// Private in 5.8, but still an editable property of the node.
			if (const FFloatProperty* BlendTime = FindFProperty<FFloatProperty>(FAnimNode_MotionMatching::StaticStruct(), TEXT("BlendTime")))
			{
				BlendTime->SetPropertyValue_InContainer(&Matching, 0.25f);
			}
		}

		virtual FAnimNode_Base* LinkHistory(FAnimNode_Base* Child) override
		{
			History.Source.SetLinkNode(Child);
			return &History;
		}

		virtual FAnimNode_Base* GetMatching() override
		{
			return &Matching;
		}

		virtual void SetDatabase(UPoseSearchDatabase* Database) override
		{
			if (Database != Current)
			{
				Current = Database;
				Matching.SetDatabaseToSearch(Database, EPoseSearchInterruptMode::InterruptOnDatabaseChange);
			}
		}

	private:
		FAnimNode_PoseSearchHistoryCollector History;
		FAnimNode_MotionMatching Matching;
		UPoseSearchDatabase* Current = nullptr;
	};
}

TUniquePtr<IBCMotionMatcher> IBCMotionMatcher::Make()
{
	return MakeUnique<FBCMotionMatcher>();
}

#else

TUniquePtr<IBCMotionMatcher> IBCMotionMatcher::Make()
{
	return nullptr;
}

#endif
