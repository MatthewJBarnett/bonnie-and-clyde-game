#pragma once

#include "BCLifeTypes.h"

class FJsonObject;
class UBCDataSubsystem;

/** History that has not happened yet: something is known, said or there only from a day on, or after a mission. */
struct FBCGate
{
	int32 FromDay = 0;
	FName After;

	bool IsOpen(int32 Today, const TSet<FName>& MissionsDone) const { return Today >= FromDay && (After.IsNone() || MissionsDone.Contains(After)); }
};

struct FBCLaterLine
{
	FName Event;
	FString Text;
	FBCGate Gate;
};

/** A newspaper, from news.json. */
struct FBCPaper
{
	FName Id;
	FString Name;
	FName Town;
	bool bWeekly = false;
};

/** One way a paper writes about one kind of event. */
struct FBCStoryForm
{
	FName Event;
	FName Paper;
	FString Headline;
	FString Body;
	/** -1 either, 1 somebody was recognised, 0 nobody was. */
	int32 Known = -1;
	int32 LeastDoers = 0;
	FName Town;
	FName PlaceType;
	bool bDust = false;
	int32 FromDay = 0;
	int32 BeforeDay = MAX_int32;
	FName After;
	float Weight = 1.f;
	bool bNeedsNames = false;
	bool bNeedsPlace = false;
	bool bNeedsAmount = false;
	bool bNeedsVictim = false;
};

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
	/** An ordinary house in the town called Place, near Offset. */
	bool bHouse = false;
	/** The building or lot that was found for it: FBCLifeData::GiveHouses. */
	FName House;

	FName GetId() const { return bHouse && !House.IsNone() ? House : Place; }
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
	FBCGate Gate;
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
	FBCGate Gate;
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
	FBCGate Gate;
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
	TArray<FBCLaterLine> Later;
	/** Comes to the map on that day. */
	FBCGate Arrives;
	/** Other ids that mean this person. */
	TArray<FName> Aliases;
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

/** Everything that is read from files, the same on every machine. */
class FBCLifeData
{
public:
	void Load(UBCDataSubsystem& Data);

	const TArray<TSharedPtr<FBCResidentData>>& GetResidents() const { return Residents; }
	const FBCResidentData* Find(FName Id) const;
	const FBCResidentSecret* FindSecret(FName Id) const;
	const TArray<const FBCResidentSecret*>& GetSecrets() const { return Secrets; }
	const TArray<FBCPaper>& GetPapers() const { return Papers; }
	const TArray<FBCStoryForm>& GetStories() const { return Stories; }
	/** Picks an ordinary house for everybody who has no named home. Does nothing until the map is known, and nothing the second time. */
	void GiveHouses(const UObject* WorldContext);
	/** Residents whose home this building is. */
	void FindLivingAt(FName Building, TArray<const FBCResidentData*>& Out) const;

private:
	bool ReadResident(const FJsonObject& Json, FBCResidentData& Out) const;
	void ReadLife(const FJsonObject& Json, FBCResidentLife& Out) const;

	TArray<TSharedPtr<FBCResidentData>> Residents;
	TMap<FName, const FBCResidentData*> ById;
	TArray<const FBCResidentSecret*> Secrets;
	void ReadNews(UBCDataSubsystem& Data);

	TArray<FBCPaper> Papers;
	TArray<FBCStoryForm> Stories;
	bool bHousesGiven = false;
};
