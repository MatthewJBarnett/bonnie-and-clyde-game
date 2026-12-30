#pragma once

#include "BCLifeTypes.h"

class FJsonObject;
class UBCDataSubsystem;

struct FBCRoutineRow
{
	float From = 0.f;
	float To = 24.f;
	/** A location id, home or work. */
	FName At;
	FName Do;
	/** Bit 0 is Sunday. */
	uint8 Days = 0x7F;
};

struct FBCResidentSpot
{
	FName Place;
	/** Centimetres from the middle of the place. */
	FVector Offset = FVector::ZeroVector;
	/** An ordinary house in a town, not a named place. */
	bool bHouse = false;
	/** Filled when a lot was found for it. */
	int32 Lot = INDEX_NONE;
};

/** How somebody lives. It changes after some missions. */
struct FBCResidentLife
{
	FBCResidentSpot Home;
	FBCResidentSpot Work;
	TArray<FBCRoutineRow> Routine;
	bool bOffstage = false;
};

struct FBCResidentRelation
{
	FString Kind;
	float Feel = 0.f;
};

struct FBCResidentRumour
{
	FName About;
	FString Text;
};

enum class EBCSecretFind : uint8 { Trust, Overhear, Search };

struct FBCResidentSecret
{
	FName Id;
	FName Owner;
	FName Kind;
	FString Text;
	FName Place;
	FVector Offset = FVector::ZeroVector;
	int32 Cents = 0;
	FName About;
	EBCSecretFind Find = EBCSecretFind::Trust;
	float MinTrust = 40.f;
	FName FindAt;
};

struct FBCResidentFavour
{
	/** item, letter or money; none when they want nothing. */
	FName Kind;
	FName Item;
	int32 Count = 1;
	FName To;
	int32 Cents = 0;
	FString Text;
	FString Thanks;
};

/** 0 to 1 each. */
struct FBCTraits
{
	float Loyal = 0.3f;
	float Gossip = 0.35f;
	float Greedy = 0.25f;
	float Lawful = 0.4f;
	float Brave = 0.4f;
	float Need = 0.35f;
	float Kind = 0.4f;
	float Proud = 0.3f;
	float Nosy = 0.3f;
	float Bitter = 0.1f;
};

/** One entry of residents.json. Never changes while the game runs. */
struct FBCResidentData
{
	FName Id;
	uint32 Seed = 0;
	FString Name;
	FName Preset;
	bool bFemale = false;
	int32 Age = 40;
	FBCTraits Traits;
	FBCResidentLife Life;
	/** Mission id: the life that begins after it. */
	TMap<FName, FBCResidentLife> After;
	TMap<FName, FBCResidentRelation> Relations;
	TMap<FName, TArray<FString>> Lines;
	TArray<FBCResidentRumour> Rumours;
	TArray<FBCResidentSecret> Secrets;
	FBCResidentFavour Favour;
	TArray<FName> Family;
	bool bEssential = false;
	bool bHeals = false;
	bool bRich = false;
	/** Cents that buy silence. 0: cannot be bought. */
	int32 PriceCents = 0;
	float BaseOpinion = 0.f;

	float Feels(FName Other) const
	{
		const FBCResidentRelation* Found = Relations.Find(Other);
		return Found ? Found->Feel : 0.f;
	}
	bool IsLawman() const;
	bool HasCar() const { return Traits.Need < 0.6f && Age < 72; }
};

/** What the world generator knows about the ground a building stands on. */
struct FBCLifeLot
{
	FName Id;
	FName Location;
	FName Town;
	FName Zone;
	FVector Position = FVector::ZeroVector;
	FVector Front = FVector::ZeroVector;
	float Yaw = 0.f;
	float Width = 1000.f;
	float Depth = 1000.f;
	float Walk = 0.f;
};

struct FBCLifeSpot
{
	FName Activity;
	FTransform Transform;
};

/** Everything that is read from files, the same on every machine. */
class FBCLifeData
{
public:
	void Load(UBCDataSubsystem& Data);

	const TArray<TSharedPtr<FBCResidentData>>& GetResidents() const { return Residents; }
	const FBCResidentData* Find(FName Id) const;
	const FBCResidentSecret* FindSecret(FName Id) const;
	const TArray<const FBCResidentSecret*>& GetSecrets() const { return Secrets; }
	const FBCLifeLot* LotOf(FName Place) const;
	const FBCLifeLot* GetLot(int32 Index) const { return Lots.IsValidIndex(Index) ? &Lots[Index] : nullptr; }
	/** A pavement in this town, or null without lots. */
	const FBCLifeLot* StreetLot(FName Town, uint32 Seed) const;

private:
	bool ReadResident(const FJsonObject& Json, FBCResidentData& Out) const;
	void ReadLife(const FJsonObject& Json, FBCResidentLife& Out) const;
	void ReadLots();
	void GiveHouse(FBCResidentSpot& Spot, const UBCDataSubsystem& Data, TSet<int32>& Taken) const;

	TArray<TSharedPtr<FBCResidentData>> Residents;
	TMap<FName, const FBCResidentData*> ById;
	TArray<const FBCResidentSecret*> Secrets;
	TArray<FBCLifeLot> Lots;
	TMap<FName, int32> LotByPlace;
	TMap<FName, TArray<int32>> StreetLots;
};
