#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCVehiclesInterface.h"

/**
 * The clips between the door of a car and its seat, with the moments at which something happens in them. All start at the door point (GetDoorTransform), carry the
 * body with the hips and exist as _l and _r for the side of the car, and as _rear_l and _rear_r for doors with the hinge at the back. The car, the players and the townspeople read the same table, or a door would open without a hand.
 */
struct FBCCarClip
{
	const TCHAR* Name;
	/** Seconds of the clip. */
	float Length;
	/** The door begins to swing open. */
	float Opens;
	/** Getting in: the body leaves the door point; until then it can be broken off. Getting out: both feet stand, one may walk off. */
	float Free;
	/** The hand pulls the door shut. */
	float Shuts;
	/** Getting in: from here on the seat holds them. */
	float Ends;
	/** Played so much faster than it was made. */
	float Pace;
	/** The clip has the hand open the door. The old ones begin beside an open door, so it is opened a moment before. */
	bool bOpens;
};

namespace BCCarClips
{
	inline constexpr FBCCarClip GetIn{ TEXT("get_in"), 2.1f, 0.45f, 0.9f, 1.75f, 2.0f, 1.f, true };
	inline constexpr FBCCarClip GetOut{ TEXT("get_out"), 1.9f, 0.3f, 1.3f, 1.5f, 1.9f, 1.f, true };
	/** Until the new ones are imported. */
	inline constexpr FBCCarClip OldIn{ TEXT("enter_car"), 1.5f, 0.f, 0.15f, 1.15f, 1.5f, 1.25f, false };
	inline constexpr FBCCarClip OldOut{ TEXT("exit_car"), 1.4f, 0.15f, 0.8f, 1.0f, 1.4f, 1.f, true };

	/** The thief and the driver who is pulled out, both from the same moment. */
	inline constexpr const TCHAR* Thief = TEXT("drag_out");
	inline constexpr const TCHAR* Driver = TEXT("dragged_out");
	struct FDrag { float Opens, Grip, Out, Falls, Ends; };
	inline constexpr FDrag Drag{ 0.35f, 0.8f, 1.25f, 1.5f, 2.0f };
	/** Without those clips: the door opens, a hand goes in, and the driver comes out along the way that the clip would take. */
	inline constexpr FDrag PlainDrag{ 0.05f, 0.4f, 0.95f, 0.95f, 1.15f };

	/** The old clips begin this much later than the door. */
	inline constexpr float DoorFirst = 0.25f;
	/** cm/s on the way to the door. */
	inline constexpr float WalkSpeed = 150.f;
	/** Under fire everything goes so much quicker. */
	inline constexpr float Haste = 1.4f;
	/** One long frame counts as no more than this, or half of a clip would be over between two pictures. */
	inline constexpr float LongestStep = 0.15f;

	/** The seat as seen from the door point in these clips, in the space of a body that faces the left door: x to its left, y ahead. */
	inline FVector SeatInClip(bool bLeftSide, bool bRear = false)
	{
		const double Aside = bRear ? 50.0 : 12.0;
		return FVector(bLeftSide ? -Aside : Aside, 121.0, 82.0);
	}

	/** The same clip for a door with the hinge at the back: get_in_l, get_in_rear_l. Only whoever shows the clip asks for it; the times are the same. */
	inline FName Rear(FName Clip)
	{
		const FString Name = Clip.ToString();
		return Name.Len() > 2 ? FName(*(Name.LeftChop(2) + TEXT("_rear") + Name.Right(2))) : Clip;
	}

	/** When a hand is on the door. The clips were made for one door; here it is led to the door of this car. Seconds of the clip: from, full, until, gone. */
	struct FTouch { const TCHAR* Clip; EBCDoorPoint Point; float From, Full, Until, Gone; };
	inline constexpr FTouch Touches[] = {
		{ TEXT("get_in"), EBCDoorPoint::Handle, 0.12f, 0.33f, 0.60f, 0.85f },
		{ TEXT("get_in"), EBCDoorPoint::Inside, 1.60f, 1.76f, 1.95f, 2.08f },
		{ TEXT("drag_out"), EBCDoorPoint::Handle, 0.06f, 0.24f, 0.45f, 0.62f },
		{ TEXT("get_out"), EBCDoorPoint::Inside, 0.04f, 0.20f, 0.48f, 0.66f },
		{ TEXT("get_out"), EBCDoorPoint::Edge, 1.28f, 1.48f, 1.66f, 1.84f },
	};

	/** 0 to 1: how much a hand is on the door at this second. OutHand: 0 left, 1 right. */
	inline float FindTouch(FName Clip, float Time, bool bLeftSide, bool bRear, int32& OutHand, EBCDoorPoint& OutPoint)
	{
		const FString Name = Clip.ToString();
		for (const FTouch& Touch : Touches)
		{
			if (Time > Touch.From && Time < Touch.Gone && Name.StartsWith(Touch.Clip))
			{
				OutPoint = Touch.Point;
				// Whoever sits has the door on its own side; whoever stands has it on the side of the hinge, and the handle on the other.
				OutHand = Touch.Point == EBCDoorPoint::Inside ? (bLeftSide ? 0 : 1) : (bLeftSide == bRear ? 0 : 1);
				return FMath::SmoothStep(Touch.From, Touch.Full, Time) * (1.f - FMath::SmoothStep(Touch.Until, Touch.Gone, Time));
			}
		}
		return 0.f;
	}

	/** No stretched arms: a hand that cannot get there stays with the clip. Far: the way from the shoulder in lengths of the arm. */
	inline float InReach(double Far) { return 1.f - FMath::SmoothStep(1.f, 1.12f, static_cast<float>(Far)); }

	/** Saddles, truck beds, running boards and the high cab of a Mack are not reached through a car door. */
	inline bool Fits(EBCSeatRole Role, const FVector& DoorPoint, const FVector& SeatPoint)
	{
		const double Way = FVector::Dist2D(DoorPoint, SeatPoint);
		const double Height = SeatPoint.Z - DoorPoint.Z;
		return (Role == EBCSeatRole::Driver || Role == EBCSeatRole::Passenger) && Way > 80.0 && Way < 230.0 && Height > 50.0 && Height < 128.0;
	}

	inline FName Sided(const TCHAR* Name, bool bLeftSide) { return FName(*(FString(Name) + (bLeftSide ? TEXT("_l") : TEXT("_r")))); }
}
