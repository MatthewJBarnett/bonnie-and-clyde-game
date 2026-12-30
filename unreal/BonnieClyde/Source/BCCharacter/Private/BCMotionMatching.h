#pragma once

#include "Templates/UniquePtr.h"

class UPoseSearchDatabase;
struct FAnimNode_Base;

/** Hides the experimental Pose Search nodes from the rest of the module. See BCMotionMatching.cpp. */
class IBCMotionMatcher
{
public:
	virtual ~IBCMotionMatcher() {}

	/** Records the poses that Child makes; sits above everything that moves the feet. */
	virtual FAnimNode_Base* LinkHistory(FAnimNode_Base* Child) = 0;
	/** The motion matching node itself. It has to be updated below the history node. */
	virtual FAnimNode_Base* GetMatching() = 0;
	/** Any thread that updates the graph. */
	virtual void SetDatabase(UPoseSearchDatabase* Database) = 0;

	/** Null when the module was built without motion matching. */
	static TUniquePtr<IBCMotionMatcher> Make();
};
