// Seats and steering wheels as they are in the models, measured from the files (contributor 2). Included in BCVehicleSpecs.cpp above Build.
// All in centimetres in the space of the vehicle: X ahead, Z up, origin between the axles on the ground. A new or changed model needs a new row here.
struct FVehicleFit
{
	const TCHAR* Id;
	/** Hips of the people in front: along the car, distance from the middle, height. A hand's breadth in front of the backrest, a little sunk into the cushion. */
	float Front, Side, Hip;
	/** The row behind them: along the car, height. 0: not in this table. */
	float Back, BackHip;
	/** Hub of the steering wheel, how far its column leans to the driver in degrees from upright, and the radius of the rim. */
	float HubX, HubY, HubZ, Tilt, Rim;
	/** Tyre radius. 0: as Build has it. */
	float Wheel;
	/** Open top: 1 yes, 0 no, -1 as Build has it. */
	int8 Open;
	/** The model has no second row. */
	bool bOneRow;
};

const FVehicleFit* FindFit(FName Id)
{
	static const FVehicleFit Table[] = {
		{ TEXT("ford_tt_truck"), -5.f, 28.f, 98.5f, 0.f, 0.f, 29.f, 30.f, 121.5f, 34.4f, 20.f, 38.5f, 0, true },
		{ TEXT("dodge_touring"), -50.f, 29.2f, 89.5f, -134.5f, 91.5f, -8.f, 31.5f, 112.5f, 42.4f, 21.5f, 38.5f, 1, false },
		{ TEXT("chevrolet_superior"), -50.f, 28.f, 90.f, 0.f, 0.f, -17.5f, 30.f, 114.f, 44.7f, 20.8f, 36.8f, 0, true },
		{ TEXT("essex_coach"), -53.f, 29.f, 90.5f, -128.5f, 92.5f, -11.f, 31.f, 115.f, 44.7f, 21.f, 37.1f, 0, false },
		{ TEXT("mack_ac"), 10.f, 34.f, 150.f, 0.f, 0.f, 50.f, 34.f, 180.f, 24.1f, 23.f, 50.f, 1, true },
		{ TEXT("lincoln_l_police"), -35.f, 31.5f, 91.f, -146.5f, 93.f, 7.f, 34.f, 115.5f, 42.4f, 22.2f, 40.6f, 1, false },
		{ TEXT("studebaker_commander"), -39.f, 30.2f, 90.5f, -129.5f, 92.5f, 3.f, 32.5f, 115.f, 43.5f, 21.5f, 38.1f, 0, false },
		{ TEXT("cadillac_341"), -34.f, 31.8f, 92.f, -128.5f, 94.f, 8.f, 34.5f, 117.f, 42.4f, 22.2f, 40.6f, 0, false },
		{ TEXT("packard_roadster"), -46.f, 30.5f, 88.5f, 0.f, 0.f, -4.f, 33.f, 111.f, 41.3f, 21.5f, 40.f, 1, true },
		{ TEXT("duesenberg_j"), -31.f, 31.5f, 89.5f, -162.5f, 91.5f, 11.f, 34.f, 113.f, 40.1f, 22.2f, 41.2f, 1, false },
		{ TEXT("ford_v8_b400"), -62.5f, 31.f, 88.f, -133.5f, 90.f, -22.5f, 33.f, 115.f, 45.8f, 21.3f, 0.f, -1, false },
		{ TEXT("ford_v8_sedan"), -51.f, 31.f, 79.5f, -127.5f, 81.5f, -9.f, 33.f, 110.f, 47.f, 21.5f, 0.f, -1, false },
		{ TEXT("ford_police"), -51.f, 31.f, 79.5f, -127.5f, 81.5f, -9.f, 33.f, 110.f, 47.f, 21.5f, 0.f, -1, false },
		{ TEXT("plymouth"), -35.5f, 31.f, 79.5f, 0.f, 0.f, -10.5f, 33.f, 110.5f, 45.8f, 21.5f, 0.f, -1, false },
		{ TEXT("ford_model_a"), -52.f, 30.5f, 89.5f, -110.5f, 91.5f, -10.f, 32.f, 115.f, 40.1f, 21.5f, 0.f, -1, false },
		{ TEXT("ford_model_t"), -40.f, 29.f, 90.5f, -120.5f, 92.5f, 2.f, 29.f, 120.f, 35.5f, 20.5f, 0.f, -1, false },
		{ TEXT("chevrolet_confederate"), -56.5f, 31.f, 87.5f, -128.5f, 89.5f, -15.f, 33.f, 115.f, 44.7f, 21.5f, 0.f, -1, false },
		{ TEXT("hudson_police"), -56.5f, 31.f, 87.5f, -128.5f, 89.5f, -15.f, 33.f, 115.f, 44.7f, 21.5f, 0.f, -1, false },
		{ TEXT("buick_roadster"), -53.f, 31.f, 86.f, 0.f, 0.f, -11.f, 33.f, 112.f, 45.8f, 22.f, 0.f, -1, false },
		{ TEXT("packard"), -58.f, 32.5f, 90.5f, -158.5f, 92.5f, -16.f, 36.f, 119.f, 45.8f, 22.5f, 0.f, -1, false },
		{ TEXT("truck_flatbed"), 9.f, 34.f, 96.f, 0.f, 0.f, 51.f, 34.f, 132.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("truck_moonshine"), 9.f, 34.f, 96.f, 0.f, 0.f, 51.f, 34.f, 132.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("truck_mail"), 3.f, 30.f, 96.f, 0.f, 0.f, 45.f, 30.f, 132.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("truck_oil"), 9.f, 34.f, 96.f, 0.f, 0.f, 51.f, 34.f, 132.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("bank_car"), 1.f, 30.f, 96.f, 0.f, 0.f, 43.f, 30.f, 132.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("hearse"), -12.f, 32.f, 86.f, 0.f, 0.f, 30.f, 32.f, 122.f, 41.3f, 22.f, 0.f, -1, false },
		{ TEXT("ambulance"), -12.f, 32.f, 86.f, 0.f, 0.f, 30.f, 32.f, 122.f, 41.3f, 21.5f, 0.f, -1, false },
		{ TEXT("tractor"), -105.f, 0.f, 118.f, 0.f, 0.f, -52.f, 0.f, 133.f, 35.5f, 21.5f, 0.f, -1, false },
	};
	for (const FVehicleFit& Fit : Table)
	{
		if (Id == Fit.Id)
		{
			return &Fit;
		}
	}
	return nullptr;
}

/** Moves the seats that AddSeats made to where the benches of the model are, and takes away the back row of a car that has none. */
void FitSeats(FBCVehicleSpec& S)
{
	const FVehicleFit* Fit = FindFit(S.Id);
	if (!Fit || S.Seats.Num() == 0)
	{
		return;
	}
	S.SteerHub = FVector(Fit->HubX, -Fit->HubY, Fit->HubZ);
	S.SteerTilt = Fit->Tilt;
	S.SteerRim = Fit->Rim;
	const double OldFront = S.Seats[0].Hip.X;
	for (int32 i = S.Seats.Num() - 1; i >= 0; --i)
	{
		FBCSeatSpec& Seat = S.Seats[i];
		// People on running boards, in the bed, in rumble seats and on the benches along the sides stay where they are.
		if ((Seat.Role != EBCSeatRole::Driver && Seat.Role != EBCSeatRole::Passenger) || Seat.Yaw != 0.f)
		{
			continue;
		}
		const bool bFront = FMath::Abs(Seat.Hip.X - OldFront) < 1.0;
		if (!bFront && Fit->bOneRow)
		{
			S.Seats.RemoveAt(i);
			continue;
		}
		if (bFront)
		{
			Seat.Hip = FVector(Fit->Front, FMath::Sign(Seat.Hip.Y) * Fit->Side, Fit->Hip);
		}
		else if (Fit->Back != 0.f)
		{
			Seat.Hip.X = Fit->Back;
			Seat.Hip.Z = Fit->BackHip;
		}
		if (S.NumDoors == 0)
		{
			Seat.Door = EBCPart::Body;
		}
	}
}
