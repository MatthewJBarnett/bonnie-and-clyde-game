#include "BCVehicle.h"
#include "BCVehicleVisualsComponent.h"

bool ABCVehicle::IsRearHinged(int32 Seat) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FBCDoorSpec* Door = Spec.Seats.IsValidIndex(Seat) ? Spec.FindDoor(Spec.Seats[Seat].Door) : nullptr;
	return Door && Door->IsRearHinged();
}

bool ABCVehicle::GetDoorPoint(int32 Seat, bool bLeftSide, EBCDoorPoint Point, FVector& Out) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FBCDoorSpec* Door = Spec.Seats.IsValidIndex(Seat) ? Spec.FindDoor(Spec.Seats[Seat].Door) : nullptr;
	if (!Door || !Visuals)
	{
		return false;
	}
	FVector At = Door->Handle;
	if (Point == EBCDoorPoint::Inside)
	{
		// The palm against the lining, in the middle of the door and below the window
		At = FVector((Door->Hinge.X + Door->EdgeX) * 0.5, At.Y - 12.0, At.Z - 8.0);
	}
	else if (Point == EBCDoorPoint::Edge)
	{
		At.X = Door->EdgeX;
	}
	At.Y *= bLeftSide ? -1.0 : 1.0;
	const bool bBack = Spec.Seats[Seat].Door == EBCPart::DoorRL || Spec.Seats[Seat].Door == EBCPart::DoorRR;
	return Visuals->GetPointOnPart(bBack ? (bLeftSide ? EBCPart::DoorRL : EBCPart::DoorRR) : (bLeftSide ? EBCPart::DoorFL : EBCPart::DoorFR), At, Out);
}
