#pragma once

#include "NativeGameplayTags.h"

/** Events raised by BCCore. The meaning of each is in BCCoreTags.cpp. */
namespace BCCoreTags
{
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Player_Joined);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Player_Left);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Player_CastChanged);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Player_MoneyChanged);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Time_Hour);
	BCCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Time_Day);
}
