// What the ten cars of the 1920s have of their own (contributor 2): wheel size, seats, open or closed. Included in BCVehicleSpecs.cpp above Build.
struct FFit1920s
{
	const TCHAR* Id;
	/** Tyre radius, cm. */
	float Wheel;
	/** Hips of the front and the back row along the car, and their height. Back 0: one row. */
	float Front, Back, Hip;
	bool bOpen;
};

const FFit1920s* FindFit1920s(FName Id)
{
	static const FFit1920s Table[] = {
		{ TEXT("ford_tt_truck"), 38.5f, 26.f, 0.f, 92.5f, false },
		{ TEXT("dodge_touring"), 38.5f, -22.f, -113.f, 83.5f, true },
		{ TEXT("chevrolet_superior"), 36.8f, -20.f, 0.f, 84.f, false },
		{ TEXT("essex_coach"), 37.1f, -23.f, -107.f, 84.5f, false },
		{ TEXT("mack_ac"), 50.f, 17.f, 0.f, 152.f, true },
		{ TEXT("lincoln_l_police"), 40.6f, -10.f, -125.f, 85.f, true },
		{ TEXT("studebaker_commander"), 38.1f, -13.f, -108.f, 84.5f, false },
		{ TEXT("cadillac_341"), 40.6f, -10.f, -107.f, 86.f, false },
		{ TEXT("packard_roadster"), 40.f, -22.f, 0.f, 82.5f, true },
		{ TEXT("duesenberg_j"), 41.2f, -4.f, -141.f, 83.5f, true },
	};
	for (const FFit1920s& Fit : Table)
	{
		if (Id == Fit.Id)
		{
			return &Fit;
		}
	}
	return nullptr;
}

/** Moves the seats that AddSeats made to where the benches of these cars are, and takes away the back row of a car that has none. */
void FitSeats1920s(FBCVehicleSpec& S)
{
	const FFit1920s* Fit = FindFit1920s(S.Id);
	if (!Fit)
	{
		return;
	}
	const float OldFront = S.Seats.Num() > 0 ? static_cast<float>(S.Seats[0].Hip.X) : 0.f;
	for (int32 i = S.Seats.Num() - 1; i >= 0; --i)
	{
		FBCSeatSpec& Seat = S.Seats[i];
		if (Seat.Role != EBCSeatRole::Driver && Seat.Role != EBCSeatRole::Passenger)
		{
			continue;
		}
		const bool bFront = FMath::IsNearlyEqual(static_cast<float>(Seat.Hip.X), OldFront, 1.f);
		if (!bFront && Fit->Back == 0.f)
		{
			S.Seats.RemoveAt(i);
			continue;
		}
		Seat.Hip.X = bFront ? Fit->Front : Fit->Back;
		Seat.Hip.Z = Fit->Hip + (bFront ? 0.f : 1.f);
		if (S.NumDoors == 0)
		{
			Seat.Door = EBCPart::Body;
		}
	}
}
