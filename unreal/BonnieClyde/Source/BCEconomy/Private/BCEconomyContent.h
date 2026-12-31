#pragma once

#include "BCEconomyTables.h"
#include "CoreMinimal.h"
#include "Interfaces/BCInteractionInterface.h"

class FJsonObject;

/** A loot table of shops.json. */
struct FBCLootTable
{
	struct FRow
	{
		FName Item;
		float Weight = 1.f;
		int32 Low = 1;
		int32 High = 1;
		/** Cents, when it is money. */
		int32 CentsLow = 0;
		int32 CentsHigh = 0;
	};
	TArray<FRow> Rows;
	int32 RollsLow = 1;
	int32 RollsHigh = 1;
	/** Chance that there is nothing at all. */
	float Nothing = 0.f;

	void Roll(int32 Count, FRandomStream& Random, TArray<FBCItemStack>& Out, int64* OutCents) const;
};

/** What makes one hold-up in a shop different from the next: src/content/shops/twists.js. */
struct FBCShopTwist
{
	/** twist:<id> */
	FName Id;
	/** friend box gun visitor ring dog known */
	FName Kind;
	/** Only these shops, and always there. Empty: anywhere, in turn. */
	TArray<FName> Places;
	TArray<FName> Uses;
	/** What the clerk says, what a player tells the clerk, the two answers, and the line on the screen. */
	FString Say;
	FString Ask;
	FString Good;
	FString Bad;
	FString Tell;
};

/** Something that happens while a robbery for two or more goes on, or (only Tell) what somebody is told about the spot where they stand: src/content/shops/posts.js. */
struct FBCRobTask
{
	/** task:<id> or post:<id> */
	FName Id;
	/** guest officer ring person */
	FName Kind;
	/** Only with so many players near the place. */
	int32 Crew = 2;
	TArray<FName> Places;
	TArray<FName> Uses;
	FName Look;
	FString Say;
	FString Ask;
	FString Good;
	FString Bad;
	FString Tell;
	FString Lost;
};

/** What the writers put into Content/Data/items.json and shops.json (docs/unreal/content-items.md), turned into the tables of this module. Read once. */
struct FBCEconomyContent
{
	TMap<FName, FBCItemDef> Items;
	/** By place id, or use:<use>. */
	TMap<FName, FBCTrade> Trades;
	TMap<FName, FBCTakeProfile> Profiles;
	TMap<FName, FBCLootTable> Loot;
	TArray<FBCHideout> Hideouts;
	TArray<FBCUpgrade> Upgrades;
	TArray<FBCRecipe> Recipes;
	TArray<FBCDatedEvent> Events;
	TArray<FBCCause> Causes;
	TArray<FBCOutfitOffer> Outfits;
	/** In the order in which a crew meets them. */
	TArray<FBCShopTwist> Twists;
	TArray<FBCRobTask> Tasks;
	TArray<FBCRobTask> Posts;
	/** Buildings without a record of their own use that of another. */
	TMap<FName, FName> Alias;
	/** Places with a record, so that an empty one is not replaced by the general one. */
	TSet<FName> Known;

	static const FBCEconomyContent& Get(const UObject* WorldContext);

	/** The record of the place, else of the place before the dot, else of its use. */
	template <class TRecord>
	const TRecord* FindFor(const TMap<FName, TRecord>& Records, const FBCPlace& Place) const
	{
		if (Known.Contains(Place.Id))
		{
			return Records.Find(Place.Id);
		}
		FString Base;
		FString Part;
		if (Place.BuildingId.ToString().Split(TEXT("."), &Base, &Part) && Known.Contains(FName(*Base)))
		{
			return Records.Find(FName(*Base));
		}
		const FName Use(*(TEXT("use:") + Place.Use.ToString()));
		if (Known.Contains(Use))
		{
			return Records.Find(Use);
		}
		const FName* Other = Alias.Find(Place.Use);
		return Other ? Records.Find(FName(*(TEXT("use:") + Other->ToString()))) : nullptr;
	}

private:
	void Load(class UBCDataSubsystem& Data);
	void LoadItem(const FJsonObject& Row);
	void LoadShop(FName Id, const FJsonObject& Row, const TMap<FName, FBCServiceOffer>& Services);
	void LoadLoot(FName Id, const FJsonObject& Row);
	bool LoadService(const FJsonObject& Row, FBCServiceOffer& Out) const;
};
