#pragma once

#include "BCLawTypes.h"

class ABCLawCell;
class UBCLawSubsystem;

/** Handcuffs, a folded bill in a handshake, the cell, and the ways out of it. */
class FBCLawCustody
{
public:
	explicit FBCLawCustody(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void Tick(float DeltaTime);
	/** An officer has hold of somebody who stands still. Called every tick while it lasts. */
	void Touch(FBCOutlaw& Outlaw, ABCLawOfficer& Officer, float DeltaTime);
	void Surrender(FBCOutlaw& Outlaw);
	void Choose(FBCOutlaw& Outlaw, EBCArrestChoice Choice);
	void JailChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice);
	/** Pay a lawman who has not laid hands on them yet. */
	void Bribe(FBCOutlaw& Outlaw, ABCLawOfficer* Officer);
	/** Pay the desk sergeant to lose the file this state keeps. */
	void GreaseDesk(FBCOutlaw& Outlaw, FName StationId);
	/** A friend works on the cuffs or the cell door. */
	void SetFreeing(FBCOutlaw& Rescuer, FBCOutlaw* Prisoner);
	void OnBlast(const FVector& Where, float Metres);
	int32 BribePrice(const FBCOutlaw& Outlaw) const;
	int32 GreasePrice(const FBCOutlaw& Outlaw) const;
	void FillPrompt(const FBCOutlaw& Outlaw, FBCArrestPrompt& Out) const;
	void FillJail(const FBCOutlaw& Outlaw, FBCJailState& Out) const;
	/** A prisoner's connection came back, or a save was loaded. */
	void Reattach(FBCOutlaw& Outlaw);

private:
	void Take(FBCOutlaw& Outlaw, ABCLawOfficer& Officer);
	void Release(FBCOutlaw& Outlaw);
	void SendToJail(FBCOutlaw& Outlaw);
	void PutInCell(FBCOutlaw& Outlaw);
	void WalkOut(FBCOutlaw& Outlaw, bool bEscaped, const FString& Words);
	void SetState(FBCOutlaw& Outlaw, EBCCustody Custody);
	void TickHeld(FBCOutlaw& Outlaw, float DeltaTime);
	void TickJail(FBCOutlaw& Outlaw, float DeltaTime);
	FName NearestJail(const FBCOutlaw& Outlaw) const;
	FTransform CellPlace(FName JailId, int32 Slot, bool& bOutInterior) const;

	UBCLawSubsystem& Law;
	/** Outlaw id -> their cell. */
	TMap<FName, TWeakObjectPtr<ABCLawCell>> Cells;
	struct FFreeing
	{
		FName Rescuer;
		FName Prisoner;
		float Time = 0.f;
	};
	TArray<FFreeing> Freeing;
};
