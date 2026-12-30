#pragma once

#include "BCLawTypes.h"

class FJsonObject;
class UBCDataSubsystem;
class UBCLawSubsystem;

/**
 * Courts of rumour. Each town tries every outlaw on what it has heard. News rides with travellers, jumps along telephone wires that still work,
 * and is printed next morning. The verdict changes who telephones, who joins a posse and what a judge hands down.
 */
class FBCLawCourts
{
public:
	explicit FBCLawCourts(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void StartUp(UBCDataSubsystem& Data);
	void Tick();
	/** This town has heard it now. */
	void Hear(FName OutlawId, FName Deed, float Sympathy, float Weight, FName Town, bool bAtHome);
	/** Sends it on its way: with the word (IBCWordInterface) when there is one, else by the simple rule below. */
	void Spread(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where);
	/** -1 .. 1 */
	float Opinion(FName OutlawId, FName Town) const;
	/** 0 .. 1 */
	float Fame(FName OutlawId, FName Town) const;
	float BestFame(FName OutlawId) const;
	/** The opinion of the town nearest this place. */
	float LocalOpinion(FName OutlawId, const FVector& Where) const;
	void Publish(TArray<FBCTownVerdict>& Out) const;
	void Save(FJsonObject& Root) const;
	void Load(const FJsonObject& Root);

private:
	struct FVerdict
	{
		float Opinion = 0.f;
		float Fame = 0.f;
	};
	struct FRumour
	{
		FName OutlawId;
		FName Deed;
		float Sympathy = 0.f;
		float Weight = 0.f;
		/** Town -> day it gets there. Removed on arrival. */
		TMap<FName, double> Arrivals;
	};
	struct FCourtTown
	{
		FName Id;
		FVector Location = FVector::ZeroVector;
		/** How the town leans before it hears anything. The bank has foreclosed on half of Boise City. */
		float Lean = 0.f;
	};

	UBCLawSubsystem& Law;
	TArray<FCourtTown> Towns;
	TMap<FName, TMap<FName, FVerdict>> Verdicts;
	TArray<FRumour> Rumours;
	double LastDay = -1.0;
};
