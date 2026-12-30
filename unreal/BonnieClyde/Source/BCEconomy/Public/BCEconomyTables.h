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
	bool bMask = false;
	/** For a car nearby. */
	float Fuel = 0.f;
	bool bTyres = false;
	bool bPlates = false;
};

struct FBCItemDef : FBCItemInfo
{
	FBCItemEffect Effect;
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
};

struct FBCPaintOffer
{
	const TCHAR* Name = TEXT("");
	FColor Colour = FColor::Black;
};

/** What a kind of shop has and does. */
struct FBCTrade
{
	FName Id;
	const TCHAR* Keeper = TEXT("Storekeeper");
	TArray<FBCShelfRow> Stock;
	TArray<FName> Guns;
	/** heal room fuel fix paint plates wash_car sell_car sell_goods sell_moonshine donate bribe outfits rumour drink bath haircut */
	TArray<FName> Services;
	float Price = 1.f;
	const TCHAR* Greeting = TEXT("What can I get you folks?");
	bool bFence = false;
};

/** What a robbery of a kind of place is like. */
struct FBCTakeProfile
{
	FName Id;
	const TCHAR* Label = TEXT("place");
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
};

/** Things that differ between the banks. */
struct FBCBankTraits
{
	float Tier = 1.f;
	/** 0 Sunday to 6; twice the money. -1 for none. */
	int32 Payday = -1;
	/** Factor on the response. */
	float Response = 1.f;
	int32 ExtraGuards = 0;
	bool bTimeLock = false;
	/** Customers and neighbours with their own guns, 0 to 1. */
	float ArmedTown = 0.f;
	/** Robbing it costs sympathy unless the mortgage books burn. */
	bool bFarmersSavings = false;
};

struct FBCHideout
{
	FName Place;
	int32 Price = 0;
	const TCHAR* Text = TEXT("");
};

struct FBCUpgrade
{
	FName Id;
	const TCHAR* Name = TEXT("");
	int32 Price = 0;
	const TCHAR* Text = TEXT("");
};

struct FBCOutfitOffer
{
	FName Id;
	const TCHAR* Name = TEXT("");
	int32 Price = 0;
	const TCHAR* Text = TEXT("");
	/** plain poor rich law */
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
}

namespace BCEconomyTables
{
	/** Items of the table, then of Content/Data/items.json if there is one. Null for story items. */
	BCECONOMY_API const FBCItemDef* FindItem(const UObject* WorldContext, FName Id);
	/** Always gives something readable. */
	BCECONOMY_API FString GetName(const UObject* WorldContext, FName Id);
	BCECONOMY_API float GetWeight(const UObject* WorldContext, FName Id);
	BCECONOMY_API const FBCGunOffer* FindGun(FName Id);
	/** Null when nothing is sold here. */
	BCECONOMY_API const FBCTrade* FindTrade(const FBCPlace& Place);
	/** Null when there is nothing worth robbing. */
	BCECONOMY_API const FBCTakeProfile* FindProfile(const FBCPlace& Place);
	BCECONOMY_API FBCBankTraits GetTraits(FName Place);
	/** Adds Count draws from a loot table. */
	BCECONOMY_API void RollLoot(FName Table, int32 Count, FRandomStream& Random, TArray<FBCItemStack>& Out);
	BCECONOMY_API const TArray<FBCHideout>& GetHideouts();
	BCECONOMY_API const TArray<FBCUpgrade>& GetUpgrades();
	BCECONOMY_API const TArray<FBCOutfitOffer>& GetOutfits();
	BCECONOMY_API const FBCOutfitOffer* FindOutfit(FName Id);
	BCECONOMY_API const TArray<FBCPaintOffer>& GetPaints();
	BCECONOMY_API const TCHAR* PickRumour(int32 Seed);
	BCECONOMY_API FString Money(int64 Cents);
	BCECONOMY_API void AddStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count);
	BCECONOMY_API int32 CountOf(const TArray<FBCItemStack>& Stacks, FName Item);
	/** False, and nothing changes, when there are fewer. */
	BCECONOMY_API bool RemoveStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count);
}
