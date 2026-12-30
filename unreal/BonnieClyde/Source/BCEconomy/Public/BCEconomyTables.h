#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCEconomyInterface.h"

struct FBCPlace;

/** What an item does when it is used. */
struct FBCItemEffect
{
	float Heal = 0.f;
	/** pick pry listen cut light tie map */
	FName Tool;
	/** Share of torso damage stopped. */
	float Armor = 0.f;
	/** Kilograms more in the sacks. */
	float Carry = 0.f;
	/** Opinion points when given to somebody. */
	float Gift = 0.f;
	/** Days until it has gone off, 0 for never. */
	float Spoils = 0.f;
	bool bMask = false;
	/** For a car nearby. */
	float Fuel = 0.f;
	bool bTyres = false;
	bool bPlates = false;
	/** Clothes: goes into the wardrobe instead of the pocket. */
	FName Outfit;
	/** poor plain work rich law church staff: what people take you for. */
	FName Style;
	/** Cartridges: a gun of this calibre, and how many. */
	FName Ammo;
	int32 Rounds = 0;
};

struct FBCItemDef : FBCItemInfo
{
	FBCItemEffect Effect;
	/** The word in items.json, for buyers: valuable trade gift ... */
	FName KindName;
	TArray<FName> Tags;
	/** Counts as this item when somebody asks for it. */
	FName As;
	/** Not over any honest counter. */
	bool bCrime = false;
};

struct FBCGunOffer
{
	FName Id;
	const TCHAR* Name = TEXT("");
	int32 Price = 0;
	/** Rounds that come with it. */
	int32 Rounds = 0;
	int32 BoxPrice = 0;
	int32 BoxRounds = 0;
	/** Sold one at a time: dynamite. */
	bool bEach = false;
	/** Not over any honest counter. */
	bool bCrime = false;
};

struct FBCShelfRow
{
	FName Item;
	/** How many are on the shelf each morning. */
	int32 Count = 0;
	/** Cents, or -1 for the usual price times the factor of the shop. */
	int32 Price = -1;
};

/** Something done for you. */
struct FBCServiceOffer
{
	/** heal room fuel fix paint plates wash_car sell_car donate bribe rumour calm outfits */
	FName Verb;
	FName Id;
	FString Name;
	FString Text;
	/** Cents, or -1 for a price worked out from what there is to do. */
	int32 Price = -1;
	/** Health, share of damage or of a tank, stars. */
	float Amount = 0.f;
};

/** What a shop takes off your hands. */
struct FBCBuyLine
{
	/** A kind, a tag or an item. */
	TArray<FName> What;
	float Rate = 1.f;
	/** Cents a day; 0 for no limit. */
	int32 Cash = 0;
	/** Also things people are looking for. */
	bool bHot = false;
};

struct FBCPaintOffer
{
	const TCHAR* Name = TEXT("");
	FColor Colour = FColor::Black;
};

/** What a shop has and does. */
struct FBCTrade
{
	FName Id;
	FString Keeper = TEXT("Storekeeper");
	FString Greeting = TEXT("What can I get you folks?");
	TArray<FBCShelfRow> Stock;
	TArray<FBCServiceOffer> Services;
	TArray<FBCBuyLine> Buys;
	float Price = 1.f;
	bool bFence = false;
	/** Cents a good customer may owe here. */
	int32 Credit = 0;
	/** Bit per weekday, Sunday first. */
	uint8 ClosedDays = 0;

	bool Offers(const TCHAR* Verb) const
	{
		const FName Id_(Verb);
		return Services.ContainsByPredicate([Id_](const FBCServiceOffer& Offer) { return Offer.Verb == Id_; });
	}
};

/** What a robbery of a kind of place is like. */
struct FBCTakeProfile
{
	FName Id;
	/** Cents. */
	int32 TillLow = 0;
	int32 TillHigh = 0;
	int32 Drawers = 0;
	int32 SafeLow = 0;
	int32 SafeHigh = 0;
	int32 Loads = 0;
	/** 1 to 5. */
	int32 Hardness = 1;
	/** Seconds from the alarm until the first cars, in the middle of a town. */
	float Response = 100.f;
	int32 Guards = 0;
	int32 Customers = 1;
	FName Loot;
	/** Valuables per load. */
	float LootPerLoad = 0.f;
	float CooldownDays = 2.f;
	/** The money goes into sacks and is shared out later. */
	bool bSacks = false;
	bool bBank = false;
	/** Belongs to people who do not call the police. */
	bool bOwners = false;
	bool bArmedClerk = false;
	TArray<FName> Guns;
	/** Seconds to fill one load. */
	float LoadSeconds = 2.8f;
	/** 0 Sunday to 6: more in the safe, more people watching it. -1 for none. */
	int32 Payday = -1;
	int32 PaydayLow = 0;
	int32 PaydayHigh = 0;
	int32 PaydayLoads = 0;
	int32 PaydayGuards = 0;
	/** The safe only opens for an hour from here on. -1 for none. */
	float TimeLock = -1.f;
	/** How likely townspeople with their own guns come first, 0 to 1. */
	float Posse = 0.f;
	float Fame = 1.f;
	/** For a job that hurts nobody, and what burning the mortgage books adds. */
	float Sympathy = -2.f;
	float BookSympathy = 6.f;
	/** What the captain wants for looking away, cents. */
	int32 Bribe = 6000;
};

struct FBCHideout
{
	FName Place;
	/** Cents: to get in, and each week after the first. */
	int32 Price = 0;
	int32 Rent = 0;
	FString Text;
	/** Free for the crew once this mission is done. */
	FName Mission;
	/** Chance a week that the law looks in, 0 to 1. */
	float Raid = 0.1f;
};

/** A time when prices and doors are different: the bank holiday, Christmas, a dust storm. */
struct FBCDatedEvent
{
	FName Id;
	/** YYYY-MM-DD, or MM-DD every year, or weather:<word>, or weekday:<0 Sunday to 6>. */
	FString From;
	FString Until;
	/** Item, kind of item, tag, or all: the factor on its price. */
	TMap<FName, float> Price;
	/** The same for weather that is not there. */
	TMap<FName, float> Otherwise;
	/** Uses of buildings that are shut. */
	TArray<FName> Closes;
	/** Items and the uses that no longer take them. */
	TMap<FName, TArray<FName>> Refuses;
	/** Factor on what shops pay. */
	float BuyCash = 1.f;
	TArray<FName> Regions;
	TArray<FName> ExceptRegions;
	TArray<FName> Places;
	TArray<FName> Except;
};

/** Where money goes when there is nothing left to buy. */
struct FBCCause
{
	FName Id;
	/** Resident who takes it, a little at a time. */
	FName Who;
	FString Name;
	FString Text;
	/** What it comes to in the end. */
	FString Done;
	/** Cents. */
	int32 Step = 0;
	int32 Total = 0;
	float Sympathy = 0.f;
	float Opinion = 0.f;
};

/** Something made by hand. */
struct FBCRecipe
{
	FName Id;
	FString Name;
	FString Text;
	TArray<FBCItemStack> Uses;
	TArray<FBCItemStack> Makes;
	/** any camp stove bench still */
	FName Where;
};

struct FBCUpgrade
{
	FName Id;
	FString Name;
	int32 Price = 0;
	FString Text;
};

struct FBCOutfitOffer
{
	FName Id;
	FString Name;
	int32 Price = 0;
	FString Text;
	/** plain poor rich law work church staff */
	FName Style;
	bool bFenceOnly = false;
};

namespace BCHideoutBits
{
	constexpr uint8 Beds = 1;
	constexpr uint8 Medicine = 2;
	constexpr uint8 Floor = 4;
	constexpr uint8 Bench = 8;
	constexpr uint8 Garage = 16;
	constexpr uint8 Lookout = 32;
	constexpr uint8 Radio = 64;
	constexpr uint8 Pantry = 128;
	constexpr int32 BackDoor = 256;
	constexpr int32 Telephone = 512;
	constexpr int32 Piano = 1024;
	constexpr int32 Curtains = 2048;
}

namespace BCEconomyTables
{
	/** From Content/Data/items.json, else from the table in the code. Null for story items nobody described. */
	BCECONOMY_API const FBCItemDef* FindItem(const UObject* WorldContext, FName Id);
	/** Always gives something readable. */
	BCECONOMY_API FString GetName(const UObject* WorldContext, FName Id);
	BCECONOMY_API float GetWeight(const UObject* WorldContext, FName Id);
	BCECONOMY_API const FBCGunOffer* FindGun(FName Id);
	/** Null when nothing is sold here. From Content/Data/shops.json, else from the code. */
	BCECONOMY_API const FBCTrade* FindTrade(const UObject* WorldContext, const FBCPlace& Place);
	/** Null when there is nothing worth robbing. */
	BCECONOMY_API const FBCTakeProfile* FindProfile(const UObject* WorldContext, const FBCPlace& Place);
	/** Adds draws from a loot table; Count 0 lets the table decide how many, which may be none. OutCents may be null. */
	BCECONOMY_API void RollLoot(const UObject* WorldContext, FName Table, int32 Count, FRandomStream& Random, TArray<FBCItemStack>& Out, int64* OutCents);
	BCECONOMY_API const TArray<FBCHideout>& GetHideouts(const UObject* WorldContext);
	BCECONOMY_API const TArray<FBCUpgrade>& GetUpgrades(const UObject* WorldContext);
	BCECONOMY_API const TArray<FBCDatedEvent>& GetEvents(const UObject* WorldContext);
	BCECONOMY_API const TArray<FBCCause>& GetCauses(const UObject* WorldContext);
	BCECONOMY_API const TArray<FBCRecipe>& GetRecipes(const UObject* WorldContext);
	BCECONOMY_API const FBCOutfitOffer* FindOutfit(const UObject* WorldContext, FName Id);
	BCECONOMY_API const TArray<FBCPaintOffer>& GetPaints();
	BCECONOMY_API const TCHAR* PickRumour(int32 Seed);
	BCECONOMY_API FString Money(int64 Cents);
	BCECONOMY_API void AddStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count);
	BCECONOMY_API int32 CountOf(const TArray<FBCItemStack>& Stacks, FName Item);
	/** False, and nothing changes, when there are fewer. */
	BCECONOMY_API bool RemoveStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count);
}
