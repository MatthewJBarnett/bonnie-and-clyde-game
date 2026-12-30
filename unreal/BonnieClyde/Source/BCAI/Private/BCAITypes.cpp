#include "BCAITypes.h"

DEFINE_LOG_CATEGORY(LogBCAI);

namespace BCAITags
{
	UE_DEFINE_GAMEPLAY_TAG(Rethink, "BC.AI.Rethink");
	UE_DEFINE_GAMEPLAY_TAG(Report, "BC.Event.AI.Report");
	UE_DEFINE_GAMEPLAY_TAG(Surrender, "BC.Event.AI.Surrender");
	UE_DEFINE_GAMEPLAY_TAG(Hostage, "BC.Event.AI.Hostage");
	UE_DEFINE_GAMEPLAY_TAG(HostageReleased, "BC.Event.AI.HostageReleased");
	UE_DEFINE_GAMEPLAY_TAG(Robbed, "BC.Event.AI.Robbed");
	UE_DEFINE_GAMEPLAY_TAG(Looted, "BC.Event.AI.Looted");
	UE_DEFINE_GAMEPLAY_TAG(Gift, "BC.Event.AI.Gift");
	UE_DEFINE_GAMEPLAY_TAG(Recognised, "BC.Event.AI.Recognised");
	UE_DEFINE_GAMEPLAY_TAG(Alert, "BC.Event.AI.Alert");
	UE_DEFINE_GAMEPLAY_TAG(Lost, "BC.Event.AI.Lost");
	UE_DEFINE_GAMEPLAY_TAG(Killed, "BC.Event.AI.Killed");
	UE_DEFINE_GAMEPLAY_TAG(Arrest, "BC.Event.AI.Arrest");
	UE_DEFINE_GAMEPLAY_TAG(GangDown, "BC.Event.AI.GangDown");
	UE_DEFINE_GAMEPLAY_TAG(GangLeft, "BC.Event.AI.GangLeft");
	UE_DEFINE_GAMEPLAY_TAG(GangBetrayed, "BC.Event.AI.GangBetrayed");
	UE_DEFINE_GAMEPLAY_TAG(Breakdown, "BC.Event.AI.Breakdown");
	UE_DEFINE_GAMEPLAY_TAG(CarTaken, "BC.Event.AI.CarTaken");
	UE_DEFINE_GAMEPLAY_TAG(Speech, "BC.Event.AI.Speech");
}

const FBCAIGun* BCAI::FindGun(FName Weapon)
{
	static const TMap<FName, FBCAIGun> Guns = {
		//                Interval Burst Mag Damage Pellets Range  Pref   Spread  Reload Long
		{TEXT("revolver"),	{0.46f, 2, 6, 20.f, 1, 4200.f, 1300.f, 0.012f, 2.6f, false}},
		{TEXT("colt45"),	{0.34f, 3, 7, 22.f, 1, 4200.f, 1300.f, 0.013f, 1.9f, false}},
		{TEXT("sawed_off"),	{0.80f, 2, 2, 9.f, 8, 1300.f, 600.f, 0.060f, 2.4f, true}},
		{TEXT("shotgun"),	{1.05f, 1, 5, 8.f, 8, 2400.f, 1000.f, 0.035f, 3.2f, true}},
		{TEXT("rifle"),		{1.35f, 1, 5, 44.f, 1, 11500.f, 3200.f, 0.003f, 2.8f, true}},
		{TEXT("lever_rifle"),	{1.05f, 1, 6, 33.f, 1, 8500.f, 2600.f, 0.005f, 3.7f, true}},
		{TEXT("bar"),		{0.13f, 5, 20, 24.f, 1, 8500.f, 2200.f, 0.017f, 2.9f, true}},
		{TEXT("thompson"),	{0.09f, 7, 50, 13.f, 1, 4500.f, 1400.f, 0.024f, 3.0f, true}}};
	return Guns.Find(Weapon);
}

FString BCAI::MakeName(uint32 Seed, bool bFemale)
{
	static const TCHAR* Women[] = {TEXT("Ruby"), TEXT("Pearl"), TEXT("Opal"), TEXT("Mabel"), TEXT("Edna"), TEXT("Viola"), TEXT("Bessie"), TEXT("Lottie"), TEXT("Irene"), TEXT("Della"), TEXT("Myrtle"), TEXT("Velma"), TEXT("Ora"), TEXT("Lula"), TEXT("Thelma"), TEXT("Inez"), TEXT("Beulah"), TEXT("Gladys"), TEXT("Jewel"), TEXT("Eula"), TEXT("Leona"), TEXT("Estelle")};
	static const TCHAR* Men[] = {TEXT("Earl"), TEXT("Homer"), TEXT("Virgil"), TEXT("Otis"), TEXT("Floyd"), TEXT("Clarence"), TEXT("Lester"), TEXT("Elmer"), TEXT("Roscoe"), TEXT("Amos"), TEXT("Hollis"), TEXT("Jasper"), TEXT("Leland"), TEXT("Orville"), TEXT("Rufus"), TEXT("Thurman"), TEXT("Wendell"), TEXT("Alvin"), TEXT("Emmett"), TEXT("Luther"), TEXT("Percy"), TEXT("Silas")};
	static const TCHAR* Last[] = {TEXT("Hargrove"), TEXT("Suggs"), TEXT("Beasley"), TEXT("Crowder"), TEXT("Mayfield"), TEXT("Odom"), TEXT("Ledbetter"), TEXT("Fenner"), TEXT("Stroud"), TEXT("Renfro"), TEXT("Pickett"), TEXT("Gentry"), TEXT("Vickers"), TEXT("Moreno"), TEXT("Tillman"), TEXT("Easley"), TEXT("Cobb"), TEXT("Landry"), TEXT("Fontenot"), TEXT("Guidry"), TEXT("Akers"), TEXT("Purcell"), TEXT("Standish"), TEXT("Yates"), TEXT("Boone"), TEXT("Reyes"), TEXT("Washington"), TEXT("Freeman"), TEXT("Booker"), TEXT("Garza"), TEXT("Novak"), TEXT("Schultz"), TEXT("Lindqvist"), TEXT("Brandt")};
	const TCHAR* First = bFemale ? Women[Hash(Seed, 1) % UE_ARRAY_COUNT(Women)] : Men[Hash(Seed, 1) % UE_ARRAY_COUNT(Men)];
	return FString::Printf(TEXT("%s %s"), First, Last[Hash(Seed, 2) % UE_ARRAY_COUNT(Last)]);
}
