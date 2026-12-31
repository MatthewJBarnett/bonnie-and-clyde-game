#pragma once

#include "BCLawTypes.h"

class ABCLawPhoneBox;
class UBCDataSubsystem;
class UBCLawSubsystem;

struct FBCLawPhone
{
	FName Id;
	FString Name;
	FName Type;
	FName Town;
	FVector Location = FVector::ZeroVector;
};

/** Somebody who saw something and means to tell. */
struct FBCTeller
{
	int32 Id = 0;
	TWeakObjectPtr<AActor> Actor;
	FVector Location = FVector::ZeroVector;
	EBCWitnessEvent Stage = EBCWitnessEvent::Shocked;
	float Timer = 0.f;
	FName Phone;
	TSet<FName> Tried;
	/** Everyone they could describe. Nobody else is ever named. */
	TMap<FName, FBCLawLook> Seen;
	bool bMoves = false;
	float Slack = 8.f;
	float Scared = 0.f;
};

/** One scene: everything unlawful within 70 m and 40 s. */
struct FBCLawIncident
{
	int32 Id = 0;
	FVector Location = FVector::ZeroVector;
	double Time = 0.0;
	TMap<FName, FBCOffence> Offenders;
	TArray<FBCTeller> Tellers;
	float AlarmIn = -1.f;
	FName AlarmPhone;
	bool bToldUnknown = false;
	/** A townsman has only spotted somebody the police are looking for. */
	bool bSighting = false;
	bool bAnyWitness = false;
	/** A robbery or something as serious: everyone who took an armed part is in it together. */
	bool bJoint = false;
	/** Who is telling, for the file. */
	FString Caller;
};

/** Who saw it, who runs to a telephone, and whether the line still works. */
class FBCLawWitnesses
{
public:
	explicit FBCLawWitnesses(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void StartUp(UBCDataSubsystem& Data);
	void Tick(float DeltaTime);
	void Record(const FBCCrimeSpec& Crime, FBCOutlaw& Offender, AActor* Victim, const FVector& Where, float Severity, FName LocationId);
	void RecordHelp(FBCOutlaw& Helper, FBCOutlaw& Helped, float Involvement, const FVector& Where);
	void Forget(FName OutlawId);
	/** Whoever sits in a cell has paid for what was seen: calls still on the way are not a new crime afterwards. */
	void Settle(FName OutlawId);
	/** The robbery itself says that the wire has been pulled: no more waiting. */
	void HurryAlarm(const FVector& Where);
	/** A bystander near a hunted person may telephone. */
	void Sighting(FBCOutlaw& Outlaw);
	bool Silence(AActor* Witness);

	bool Cut(FBCOutlaw* By, FName Key);
	bool IsWorking(FName LocationId) const;
	bool IsTrunkUp(FName Town) const;
	FName TownOf(const FVector& Where, float SlackMetres) const;
	const FBCLawPhone* FindPhone(FName Id) const;
	const FBCLawPhone* NearestPhone(const FVector& Where, float Metres, const TSet<FName>* Skip) const;
	const TMap<FName, double>& GetCuts() const { return Cuts; }
	void RestoreCuts(const TMap<FName, double>& Saved);
	void Publish();

private:
	FBCLawIncident& IncidentAt(const FVector& Where);
	void GatherPeople(const FVector& Where, float Metres, TArray<AActor*>& Out) const;
	bool Sees(const AActor* Witness, const AActor* Offender, float Metres) const;
	void Recruit(FBCLawIncident& Incident, AActor* Person, const TMap<FName, FBCLawLook>& Seen, float Reluctance);
	void SetOut(FBCTeller& Teller);
	void Notify(const FBCTeller& Teller, EBCWitnessEvent Event) const;
	bool TickTeller(FBCLawIncident& Incident, FBCTeller& Teller, float DeltaTime);
	void SpawnBoxes();
	void RefreshCuts();

	UBCLawSubsystem& Law;
	TArray<FBCLawPhone> Phones;
	struct FTown
	{
		FName Id;
		FVector Location = FVector::ZeroVector;
		float Radius = 0.f;
	};
	TArray<FTown> Towns;
	/** Line -> day it is mended. */
	TMap<FName, double> Cuts;
	TMap<FName, TWeakObjectPtr<ABCLawPhoneBox>> Boxes;
	TArray<TSharedPtr<FBCLawIncident>> Incidents;
	TMap<TWeakObjectPtr<AActor>, double> Silenced;
	int32 NextId = 1;
	float SlowIn = 0.f;
};
