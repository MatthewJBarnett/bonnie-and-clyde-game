#pragma once

#include "BCLawTypes.h"

class ABCLawBars;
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
	/** Shot down by the police and helped by nobody: they take them to the cell, and the county doctor comes there. False when no police are about. */
	bool Carry(FBCOutlaw& Outlaw, bool bOfficersThere = true);
	void Choose(FBCOutlaw& Outlaw, EBCArrestChoice Choice);
	void JailChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice);
	/** Pay a lawman who has not laid hands on them yet. */
	bool Bribe(FBCOutlaw& Outlaw, FBCLawMan* Officer);
	/** Pay the desk sergeant to lose the file this state keeps. */
	bool GreaseDesk(FBCOutlaw& Outlaw, FName StationId);
	/** A friend at the desk pays the fine: out of the front door right away. */
	bool PayFor(FBCOutlaw& Payer, FBCOutlaw& Prisoner);
	/** A friend at the desk hands in a pie with a saw in it. */
	bool HandInPie(FBCOutlaw& Bringer, FBCOutlaw& Prisoner);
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
	/** What an arrest comes to. False when there is no jail to go to. */
	bool Judge(const FBCOutlaw& Outlaw, FName& OutJail, float& OutSentence, int32& OutFine) const;
	/** The papers from the beginning, for somebody whose body or pockets are not here yet. */
	void BookLater(FBCOutlaw& Outlaw, float Stars);

	/** Out of the handcuffs, without moving them. */
	void Release(FBCOutlaw& Outlaw);
	/** The small game: no cell, no sentence. */
	bool IsShort() const;

private:
	void SendToJail(FBCOutlaw& Outlaw, bool bShot = false);
	/** Grapevine has no cell to sit in: a fine, no stars, and back in the street. */
	void SendHome(FBCOutlaw& Outlaw);
	/** All guns. False when they had none, or when a job that is going on keeps the account of them. */
	bool TakeGuns(const FBCOutlaw& Outlaw) const;
	/** Nobody sits longer than this. */
	float LongestSentence() const;
	void PutInCell(FBCOutlaw& Outlaw);
	void WalkOut(FBCOutlaw& Outlaw, bool bEscaped, const FString& Words);
	void SetState(FBCOutlaw& Outlaw, EBCCustody Custody);
	void TickHeld(FBCOutlaw& Outlaw, float DeltaTime);
	void TickJail(FBCOutlaw& Outlaw, float DeltaTime);
	/** One pin more. The last one opens the door. */
	void SetPin(FBCOutlaw& Outlaw);

	// ---- BCLawBooking.cpp: the papers, and life behind bars
	void StartBooking(FBCOutlaw& Outlaw);
	/** Takes what they really carry, and puts it where it can be stolen back. */
	void Search(FBCOutlaw& Outlaw);
	void ReturnProperty(FBCOutlaw& Outlaw, bool bAtTheDesk);
	void AskQuestion(FBCOutlaw& Outlaw);
	void Answer(FBCOutlaw& Outlaw, EBCJailChoice Choice);
	/** Out before the papers were finished: the office keeps what it has got so far. */
	void CloseBook(FBCOutlaw& Outlaw);
	void TickBooking(FBCOutlaw& Outlaw, float DeltaTime);
	/** False when the choice is not one of these. */
	bool CellChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice);
	void TalkToNeighbour(FBCOutlaw& Outlaw);
	void CallOut(FBCOutlaw& Outlaw);
	bool WindowOf(const FBCOutlaw& Outlaw, FVector& OutPlace, float& OutYaw) const;
	/** A free player this near to the window. */
	const APlayerState* FriendAt(const FBCOutlaw& Outlaw, double Reach) const;
	/** A free player who could still get to somebody in handcuffs in time. */
	bool HelpIsNear(const FBCOutlaw& Outlaw) const;
	/** The car of a free player close to the window, and whose it is. */
	AActor* CarAtWindow(const FBCOutlaw& Outlaw, FBCOutlaw*& OutDriver) const;
	void TieRope(FBCOutlaw& Outlaw);
	/** The car drives off with the rope tied. True when the prisoner is out. */
	bool TickRope(FBCOutlaw& Outlaw);
	/** The window of this station as everybody sees it. Made on the first call. */
	ABCLawBars* BarsOf(const FBCOutlaw& Outlaw);
	/** Two pins of four. True when that opened the door. */
	bool CutPins(FBCOutlaw& Prisoner);

	// ---- Nobody to play with outside: the partner, a companion or somebody who owes a favour comes of their own accord
	/** True when the prisoner is out. */
	bool TickHelp(FBCOutlaw& Outlaw, float DeltaTime);
	void OfferHelp(FBCOutlaw& Outlaw);
	bool TickTruck(FBCOutlaw& Outlaw, float DeltaTime);
	/** The hired truck goes home when nobody is near it. */
	void ClearTruck(FBCOutlaw& Outlaw) const;
	FName NearestJail(const FBCOutlaw& Outlaw) const;
	/** The cell itself, its door and the street in front of the station. */
	bool FindCell(FBCOutlaw& Outlaw) const;
	static void Move(const FBCOutlaw& Outlaw, const FVector& Ground, double Yaw);

	UBCLawSubsystem& Law;
	/** By station. */
	TMap<FName, TWeakObjectPtr<ABCLawBars>> Bars;
};
