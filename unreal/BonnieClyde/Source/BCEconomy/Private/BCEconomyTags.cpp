#include "BCEconomyTags.h"

namespace BCEconomyTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "BC.Event.Economy", "Money, shops, safehouses");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Split, "BC.Event.Economy.Split", "Server: the take was shared out. Instigator=the player state of the one who did it, Name=companion or none for all, Amount=cents each");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Bought, "BC.Event.Economy.Bought", "Server: Instigator (pawn) bought Name. Position, Amount=cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sold, "BC.Event.Economy.Sold", "Server: Instigator (pawn) sold Name. Position, Amount=cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gift, "BC.Event.Economy.Gift", "Server: Instigator (pawn) gave Target (or the family at a place) something. Name=item, or none for money. Amount=cents it was worth");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Slept, "BC.Event.Economy.Slept", "Server: Instigator (pawn) slept. Name=place, Amount=hours");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Safehouse, "BC.Event.Economy.Safehouse", "Server: the crew has a new hideout. Name=place");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(CarSold, "BC.Event.Economy.CarSold", "Server: Instigator (pawn) sold a car. Name=model, Amount=cents");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Outfit, "BC.Event.Economy.Outfit", "Server: Instigator (pawn) changed clothes. Name=outfit");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobRoot, "BC.Event.Robbery", "Robberies of places");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobBegin, "BC.Event.Robbery.Begin", "Server: a robbery or burglary began, and nobody has told the law. Instigator=pawn, Name=place, Position, Amount=0 hold-up, 1 burglary, 2 con");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobStart, "BC.Event.Robbery.Start", "Server: the law can hear of it now: alarm wire, runner or noise. Instigator=pawn, Name=place, Position. BCLaw reports the crime");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobAlarm, "BC.Event.Robbery.Alarm", "Server: an alarm went off. Name=place, Position, Amount=EBCAlarm");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobSafe, "BC.Event.Robbery.Safe", "Server: the safe is open. Instigator=pawn, Name=place, Position, Amount=0 key, 1 cracked, 2 dynamite");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobDone, "BC.Event.Robbery.Done", "Server: the crew got away. Instigator=pawn of the first member still there, Name=place, Position, Amount=cents taken");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(RobFailed, "BC.Event.Robbery.Failed", "Server: it ended with nothing. Instigator, Name=place, Position");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fact, "BC.Event.Robbery.Fact", "Server: Instigator learnt something about a bank. Name=place, Amount=BCHeistFact bit");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Books, "BC.Event.Robbery.Books", "Server: Instigator burnt the mortgage books. Name=place, Position");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cue, "BC.Event.EconomyFX.Cue", "This machine only, for sound: Name=till, coins, bills, safe_open, safe_dial, bell, cloth, pay, plan. Position when it has a place");
}
