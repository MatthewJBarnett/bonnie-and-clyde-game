#pragma once

#include "BCRippleWeb.h"
#include "CoreMinimal.h"

class FJsonObject;
class UBCDataSubsystem;

struct FBCRippleSuccessor
{
	FName Resident;
	FString Name;
	bool bFemale = false;
	FString Kin;
	FString Line;
};

/** Content/Data/ripples.json. The same on every machine; never changes while the game runs. */
class FBCRippleData
{
public:
	void Load(UBCDataSubsystem& Files);

	const FBCRippleBook& GetBook() const { return Book; }
	const FBCRippleSuccessor* FindSuccessor(FName Resident) const { return Successors.Find(Resident); }
	/** A name and a first line for somebody nobody has written: the same for the same seed. */
	FString StrangerName(uint32 Seed, bool bFemale) const;
	FString StrangerLine(uint32 Seed) const;
	const FString& GetStrangerKin() const { return StrangerKin; }
	/** Prices here belong to missions: leave them alone. */
	/** What people say in passing. Mood: blood care need glad. */
	const TArray<FString>* FindVoices(FName Mood) const { return Voices.Find(Mood); }
	bool IsPriceHeld(FName Place) const { return PriceHeld.Contains(Place); }

private:
	FBCRippleWhen ReadWhen(const FString& Text) const;

	FBCRippleBook Book;
	TMap<FName, FBCRippleSuccessor> Successors;
	TArray<FString> Men;
	TArray<FString> Women;
	TArray<FString> Families;
	TArray<FString> Lines;
	FString StrangerKin;
	TMap<FName, TArray<FString>> Voices;
	TArray<FName> PriceHeld;
};
