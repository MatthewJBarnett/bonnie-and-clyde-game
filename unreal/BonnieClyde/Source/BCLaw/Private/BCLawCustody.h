#pragma once

#include "BCLawTypes.h"

class UBCLawSubsystem;
struct FBCLawMan;

/** Handcuffs, a folded bill in a handshake, the cell, and the ways out of it. */
class FBCLawCustody
{
public:
	explicit FBCLawCustody(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void Tick(float DeltaTime);
	/** An officer has hold of somebody who stands still. Called every tick while it lasts. */
	void Touch(FBCOutlaw& Outlaw, FBCLawMan& Officer, float DeltaTime);
	/** The handcuffs close. Also used when a patrolman of the AI module makes the arrest. */
	void Take(FBCOutlaw& Outlaw, APawn* Officer);
	void Surrender(FBCOutlaw& Outlaw);
	void Choose(FBCOutlaw& Outlaw, EBCArrestChoice Choice);
	void JailChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice);
	/** Pay a lawman who has not laid hands on them yet. */
	bool Bribe(FBCOutlaw& Outlaw, FBCLawMan* Officer);
	/** Pay the desk sergeant to lose the file this state keeps. */
	bool GreaseDesk(FBCOutlaw& Outlaw, FName StationId);
	/** A friend has finished with the cuffs or the cell door. */
	bool Free(FBCOutlaw& Rescuer, FBCOutlaw& Prisoner);
	/** Somebody in handcuffs within reach of this place: the men there stand guard until the car comes. */
	FBCOutlaw* HeldNear(const FVector& Where, float Metres) const;
	/** Who sits behind this door, if anybody. */
	FBCOutlaw* PrisonerBehind(uint32 Door) const;
	void OnBlast(const FVector& Where, float Metres);
	int32 BribePrice(const FBCOutlaw& Outlaw) const;
	int32 GreasePrice(const FBCOutlaw& Outlaw) const;
	void FillPrompt(const FBCOutlaw& Outlaw, FBCArrestPrompt& Out) const;
	void FillJail(const FBCOutlaw& Outlaw, FBCJailState& Out) const;
	/** A prisoner's connection came back, or a save was loaded. */
	void Reattach(FBCOutlaw& Outlaw);

private:
	void Release(FBCOutlaw& Outlaw);
	void SendToJail(FBCOutlaw& Outlaw);
	void PutInCell(FBCOutlaw& Outlaw);
	void WalkOut(FBCOutlaw& Outlaw, bool bEscaped, const FString& Words);
	void SetState(FBCOutlaw& Outlaw, EBCCustody Custody);
	void TickHeld(FBCOutlaw& Outlaw, float DeltaTime);
	void TickJail(FBCOutlaw& Outlaw, float DeltaTime);
	FName NearestJail(const FBCOutlaw& Outlaw) const;
	/** The cell itself, its door and the street in front of the station. */
	bool FindCell(FBCOutlaw& Outlaw) const;
	static void Move(const FBCOutlaw& Outlaw, const FVector& Ground, double Yaw);

	UBCLawSubsystem& Law;
};
