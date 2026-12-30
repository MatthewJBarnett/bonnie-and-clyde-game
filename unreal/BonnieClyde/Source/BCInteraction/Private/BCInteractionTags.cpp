#include "BCInteractionTags.h"

namespace BCInteractionTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Used, "BC.Event.Interaction.Used", "Server: Instigator used something. Name=mark kind (bed, piano, poker...) or prompt id, Position, Target=the prompt actor if any, Amount=fixture");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pickup, "BC.Event.Interaction.Pickup", "Server: Instigator picked something up. Name=its id or item, Amount=count or cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(BagTaken, "BC.Event.Interaction.BagTaken", "Server: Instigator took the sack Target. Name=place it came from, Amount=cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(BagDropped, "BC.Event.Interaction.BagDropped", "Server: Instigator (may be null) lost or put down the sack Target. Position, Amount=cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(BodyLifted, "BC.Event.Interaction.BodyLifted", "Server: Instigator carries the person Target (Amount 1) or put them down (0)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DoorOpened, "BC.Event.Interaction.DoorOpened", "Server: Instigator opened a door. Name=place id, Position, Amount=fixture");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DoorForced, "BC.Event.Interaction.DoorForced", "Server: Instigator broke a door. Name=place id, Position, Amount=fixture");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(FXDoor, "BC.Event.InteractionFX.Door", "Every machine, for sound: Position, Name=door kind, Amount=1 opening, 0 closing, 2 broken");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(FXBag, "BC.Event.InteractionFX.Bag", "Every machine, for sound: a sack was lifted (Amount 1) or landed (0). Position");
}
