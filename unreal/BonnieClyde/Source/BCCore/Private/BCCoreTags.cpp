#include "BCCoreTags.h"

namespace BCCoreTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event, "BC.Event", "Everything sent through UBCEventSubsystem");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Player_Joined, "BC.Event.Player.Joined", "Server: Instigator is the new player state");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Player_Left, "BC.Event.Player.Left", "Server: Instigator is the player state that is leaving");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Player_CastChanged, "BC.Event.Player.CastChanged", "Every machine: Instigator is the player state, Name the cast id");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Player_MoneyChanged, "BC.Event.Player.MoneyChanged", "Every machine: Instigator is the player state, Amount the change in cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Time_Hour, "BC.Event.Time.Hour", "Every machine: a new hour began, Amount 0 to 23");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Time_Day, "BC.Event.Time.Day", "Every machine: a new day began, Amount is days since 1 March 1932");
}
