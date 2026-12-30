#pragma once

#include "BCMissionDef.h"
#include "CoreMinimal.h"

class ABCMissionRun;
class APlayerState;
class UBCMissionsComponent;

/** Decides when something happens on the road, in town or in the wild, for each group of players on its own. Server only. */
class FBCEncounterDirector
{
public:
	explicit FBCEncounterDirector(UBCMissionsComponent& InOwner) : Owner(InOwner) {}

	/** Once a second. */
	void Update();
	void OnOver(const ABCMissionRun& Run, bool bPassed);
	/** Nothing for this player before so many seconds are over. */
	void Rest(APlayerState* Player, double Seconds);
	/** Tests and the console: at once, near this player. */
	ABCMissionRun* Force(const FBCMissionDef& Def, APlayerState* Player);

	/** Id to the game hour at which it was last met; negative for never again. */
	TMap<FName, double> Last;

private:
	struct FGroup
	{
		TArray<APlayerState*> Players;
		FVector Centre = FVector::ZeroVector;
		/** What these people are doing: road, town, camp or wild. */
		FName Kind;
		bool bDriving = false;
		FVector Heading = FVector::ZeroVector;
	};

	void FindGroups(TArray<FGroup>& Out) const;
	bool IsCalm(const FGroup& Group) const;
	bool Fits(const FBCMissionDef& Def, const FGroup& Group) const;
	bool FindAnchor(const FBCMissionDef& Def, const FGroup& Group, FVector& Out) const;
	void UpdateRunning();

	UBCMissionsComponent& Owner;
	/** Every player carries their own wait; a group takes the longest of its members, so splitting up does not multiply encounters. */
	TMap<TWeakObjectPtr<APlayerState>, double> NextFor;
	/** Encounter serial to the time its people were last near. */
	TMap<int32, double> LastNear;
};
