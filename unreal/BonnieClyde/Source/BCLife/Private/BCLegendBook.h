#pragma once

#include "BCLifeTypes.h"

class FJsonObject;
class UBCDataSubsystem;

/** Content/Data/legend.json, made from src/content/legend: all numbers of the word and the legend, and all their words. The same on every machine. */
class FBCLegendBook
{
public:
	struct FNode
	{
		FName Id;
		/** office paper radio town */
		FName Use;
		FName Town;
		/** The place whose telephone and desk it uses. */
		FName At;
		FString Name;
		FString Keeper;
		FVector Position = FVector::ZeroVector;
		bool bNight = false;
		bool bTeletype = false;
	};
	struct FDeedRule
	{
		FName Group;
		float Size = 0.f;
		float Warm = 0.f;
	};
	struct FTurn
	{
		FName Flag;
		FName Place;
		FName How;
		int32 Claim = 0;
		/** -1 nothing, 0 the pictures are gone, 1 they are out. */
		int32 Photo = -1;
		TArray<FName> Cast;
	};
	struct FRival
	{
		FName Group;
		FName Place;
		int32 Cents = 0;
	};
	struct FDead
	{
		FString Name;
		FString Trade;
		/** Earns for a family of the ripples: named only through them. */
		bool bFamily = false;
	};

	void Load(UBCDataSubsystem& Files);
	/** False without legend.json: then nothing of this runs. */
	bool IsReady() const { return Numbers.Num() > 0 && Nodes.Num() > 0; }

	/** A number of rules.js by its path: "word.phone", "stages.2". */
	float Rule(const TCHAR* Path, float Default = 0.f) const;
	const TArray<FNode>& GetNodes() const { return Nodes; }
	const FNode* FindNode(FName Id) const { return Nodes.FindByPredicate([Id](const FNode& Node) { return Node.Id == Id; }); }
	const FDeedRule* FindDeed(FName Deed) const { return Deeds.Find(Deed); }
	const TArray<FTurn>& GetTurns() const { return Turns; }
	const TArray<FRival>& GetRivals() const { return Rivals; }
	const TArray<FDead>& GetDead() const { return Dead; }

	/** One of the texts under a key such as "rumour/bank/2/kind" or "note/town"; empty when there is none. Lines are divided by \n. */
	FString Pick(const FString& Key, uint32 Seed) const;
	int32 Count(const FString& Key) const;
	FString At(const FString& Key, int32 Index) const;

private:
	void Flatten(const FString& Path, const FJsonObject& Json);

	TMap<FString, float> Numbers;
	TArray<FNode> Nodes;
	TMap<FName, FDeedRule> Deeds;
	TArray<FTurn> Turns;
	TArray<FRival> Rivals;
	TArray<FDead> Dead;
	TMap<FString, TArray<FString>> Texts;
};

namespace BCLegend
{
	/** Puts the words in place of {tokens}. */
	inline void Put(FString& Text, const TCHAR* Token, const FString& Word) { BCLife::PutWord(Text, Token, Word); }
	/** "ten past four in the afternoon" is for novelists: "4:10 p.m., Tuesday". */
	FString TimeText(const UObject* Context, float Hours);
	/** ford_v8_b400 as people say it. */
	FString CarText(FName Model);
	/** The clothes as a witness says them: "work clothes", from items.json. */
	FString CoatText(const UObject* Context, FName Outfit);
	/** 0 mornings from five, 1 afternoons from eleven, 2 evenings from five, 3 nights from eleven. */
	inline int32 PartOf(float Hours) { return FMath::Clamp(FMath::FloorToInt32(FMath::Fmod(FMath::Fmod(Hours, 24.f) + 19.f, 24.f) / 6.f), 0, 3); }
	const TCHAR* PartText(int32 Part);
}
