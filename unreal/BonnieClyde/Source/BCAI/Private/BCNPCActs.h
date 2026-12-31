#pragma once

#include "CoreMinimal.h"

class ABCNPCCharacter;
class UAnimSequence;
class UStaticMeshComponent;

/** How a thing is held. Both palms are measured from the bones, so the thing follows whatever clip is played. */
enum class EBCActHold : uint8
{
	None,
	/** A stick from the left palm down past the right one, shortened to end on the floor. */
	Stick,
	/** Between the palms, its face to the eyes: a newspaper. */
	Page,
	/** Between the palms, upright: a crate. */
	Box,
	/** In the right fist, along it. */
	Fist,
	/** Lies over the left hand. */
	Lap,
	/** Stands on the ground half a metre ahead, and stays there when they go. */
	Ground,
	/** The same, a washing line to reach up to. */
	Line,
	/** From palm to palm and round: once for every turn of the clip's half. */
	Rope
};

/** One thing people do with their hands. Clips by the names of ABCNPCCharacter::FindClip. */
struct FBCActForm
{
	const TCHAR* Word;
	/** None: not done this way; the ordinary clip then. */
	const TCHAR* Stand;
	const TCHAR* Sit;
	/** Area and model of the thing. */
	const TCHAR* Area;
	const TCHAR* Model;
	EBCActHold Hold;
};

namespace BCNPCActs
{
	/** The words of residents.json (`do`), and ours. */
	const FBCActForm* Find(FName Word);
	/** The thing that goes with a clip, for acts that a body has chosen itself. */
	const FBCActForm* FindByClip(FName Clip);
	/** Getting up from a chair or staying in it out of fear, and work at a counter: words of ShowAct that are played as they are, whatever else goes on. */
	struct FStaged
	{
		const TCHAR* Word;
		const TCHAR* Clip;
		/** For those that are played once: how fast. The brain moves the body at the same pace. 0: goes on. */
		float Rate;
		bool bSeat;
	};
	const FStaged* FindStaged(FName Word);
	/** Everything that has to be in memory. */
	void GetModels(TArray<FSoftObjectPath>& Out);
}

/** The thing in the hands of one person: made when they are close enough to see it, placed in every frame, gone with the act. */
struct FBCNPCProp
{
	void Show(ABCNPCCharacter& Me, const FBCActForm* Form, float Turn);

private:
	TWeakObjectPtr<UStaticMeshComponent> Thing;
	/** A tub does not vanish because somebody has looked up: it waits here until nobody sees it. */
	TWeakObjectPtr<UStaticMeshComponent> Waits;
	const FBCActForm* WaitsFor = nullptr;
	const FBCActForm* Held = nullptr;
};
