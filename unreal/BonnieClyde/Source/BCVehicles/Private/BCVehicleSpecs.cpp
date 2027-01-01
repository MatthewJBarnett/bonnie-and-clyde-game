#include "BCVehicleTypes.h"

#include "Interfaces/BCVehiclesInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/PhysicsSettings.h"

DEFINE_LOG_CATEGORY(LogBCVehicles);

namespace
{
	/** Measured and tuned per model. Lengths in centimetres from the point on the ground under the middle of the car. */
	struct FRow
	{
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Engine;
		const TCHAR* Class;
		int32 Value;
		float Mass;
		/** 1 is the 65 horsepower Ford V8. */
		float Torque;
		float Top;
		float Grip;
		float Brake;
		float Armor;
		float AxleF, AxleR, TrackF, TrackR;
		float Nose, Tail, Half, Roof, Belt;
		int32 Doors;
		float LampX, LampY, LampZ;
		/** -1 same as the body, -2 black. */
		int32 Fender;
		TArray<uint32> Paints;
	};

	const TArray<FRow>& Rows()
	{
		static const TArray<FRow> Table = {
			{ TEXT("ford_v8_b400"), TEXT("1932 Ford V-8 B-400"), TEXT("v8"), TEXT("fast"), 600, 1080.f, 1.00f, 3500.f, 1.00f, 1.00f, 1.f, 134.6f, 134.6f, 68.1f, 68.1f, 189.5f, 190.2f, 88.5f, 173.9f, 115.f, 2, 146.f, 36.f, 84.5f, -2, { 0x1f2a44, 0x4a1716, 0x24352c, 0x5b4a33, 0x15161a } },
			{ TEXT("ford_v8_sedan"), TEXT("1934 Ford V-8 Fordor Deluxe"), TEXT("v8"), TEXT("fast"), 700, 1190.f, 1.15f, 3750.f, 1.00f, 1.05f, 1.f, 142.f, 142.f, 68.2f, 68.2f, 198.5f, 210.f, 90.f, 170.6f, 115.f, 4, 150.f, 37.f, 85.f, -1, { 0xa58f66, 0x1b1c1f, 0x26364a, 0x43151a, 0x2f3c30 } },
			{ TEXT("ford_v8_roadster"), TEXT("1932 Ford V-8 Roadster"), TEXT("v8"), TEXT("fast"), 520, 980.f, 1.05f, 3600.f, 1.05f, 1.00f, 1.f, 134.6f, 134.6f, 68.1f, 68.1f, 189.5f, 197.4f, 88.5f, 148.f, 112.f, 2, 146.f, 36.f, 84.5f, -2, { 0x8a1f17, 0x11131a, 0x7d7447, 0x1d3a30 } },
			{ TEXT("ford_model_a"), TEXT("1929 Ford Model A Tudor"), TEXT("four"), TEXT("common"), 210, 1020.f, 0.72f, 2700.f, 0.92f, 0.80f, 1.f, 131.4f, 131.4f, 67.6f, 67.6f, 184.f, 198.f, 88.5f, 183.f, 120.f, 2, 134.f, 37.f, 90.f, -2, { 0x33402f, 0x1c2338, 0x4b3b2b, 0x141414, 0x5d5a4c } },
			{ TEXT("ford_model_t"), TEXT("1924 Ford Model T Touring"), TEXT("tee"), TEXT("common"), 60, 740.f, 0.38f, 1850.f, 0.80f, 0.55f, 1.f, 127.f, 127.f, 70.f, 70.f, 160.f, 161.3f, 85.f, 190.f, 113.f, 4, 124.f, 33.f, 92.f, -2, { 0x0d0d0e, 0x111110 } },
			{ TEXT("chevrolet_confederate"), TEXT("1932 Chevrolet Confederate"), TEXT("six"), TEXT("common"), 480, 1210.f, 0.78f, 3050.f, 0.97f, 0.95f, 1.f, 138.5f, 138.5f, 68.f, 68.f, 196.5f, 198.f, 88.5f, 173.9f, 115.f, 4, 152.f, 36.f, 84.5f, -2, { 0x6e5a3f, 0x2b3f56, 0x3f2520, 0x55604a } },
			{ TEXT("plymouth"), TEXT("1933 Plymouth PD Coupe"), TEXT("six"), TEXT("common"), 460, 1140.f, 0.80f, 3150.f, 1.00f, 1.10f, 1.f, 142.f, 142.f, 68.2f, 68.2f, 199.f, 218.f, 89.f, 164.8f, 115.f, 2, 150.f, 37.f, 85.f, -2, { 0x5a1c22, 0x274034, 0x23304d, 0x6c6858 } },
			{ TEXT("buick_roadster"), TEXT("1931 Buick Roadster"), TEXT("eight"), TEXT("luxury"), 1100, 1480.f, 1.00f, 3400.f, 1.00f, 1.00f, 1.f, 157.5f, 157.5f, 68.5f, 68.5f, 220.f, 214.f, 93.f, 150.f, 113.f, 2, 172.f, 40.f, 88.f, 0x4a2a1c, { 0xcfc19a, 0x6d1d1c, 0x2c4a45, 0xb5a36c } },
			{ TEXT("packard"), TEXT("1933 Packard Eight Limousine"), TEXT("eight"), TEXT("luxury"), 2400, 2150.f, 1.75f, 3800.f, 0.98f, 1.00f, 1.f, 180.f, 180.f, 69.f, 69.f, 255.f, 277.f, 99.f, 188.f, 120.f, 4, 202.f, 43.f, 93.f, -2, { 0x0f1013, 0x1b2338, 0x32120f, 0x2b2f28 } },
			{ TEXT("hudson_police"), TEXT("1932 Hudson Police Sedan"), TEXT("eight"), TEXT("police"), 700, 1420.f, 1.3f, 3650.f, 1.02f, 1.05f, 1.f, 151.f, 151.f, 68.3f, 68.3f, 211.f, 210.f, 91.f, 176.2f, 115.f, 4, 162.f, 39.f, 88.f, -2, { 0x0d0f12 } },
			{ TEXT("ford_police"), TEXT("1933 Ford V-8 Sheriff Tudor"), TEXT("v8"), TEXT("police"), 600, 1130.f, 1.02f, 3600.f, 1.00f, 1.00f, 1.f, 142.f, 142.f, 68.2f, 68.2f, 198.5f, 210.f, 90.f, 170.6f, 115.f, 2, 150.f, 37.f, 85.f, 0x0c0c0d, { 0x3a4032, 0x16171a } },
			{ TEXT("truck_flatbed"), TEXT("1931 Ford AA Stake Truck"), TEXT("four"), TEXT("truck"), 300, 1900.f, 1.00f, 2400.f, 0.88f, 0.75f, 1.f, 172.f, 173.f, 74.f, 76.f, 235.f, 286.f, 94.f, 197.f, 132.f, 2, 184.f, 42.f, 100.f, -2, { 0x3c4a38, 0x5a2a1c, 0x2f3b4c, 0x6b6552 } },
			{ TEXT("truck_moonshine"), TEXT("1930 Dodge Whiskey Truck"), TEXT("six"), TEXT("truck"), 420, 1850.f, 1.35f, 3100.f, 0.95f, 0.90f, 1.f, 172.f, 173.f, 74.f, 76.f, 235.f, 286.f, 94.f, 197.f, 132.f, 2, 184.f, 42.f, 100.f, -2, { 0x232323, 0x2d2a22 } },
			{ TEXT("truck_mail"), TEXT("1931 U.S. Mail Panel Truck"), TEXT("four"), TEXT("service"), 380, 1500.f, 0.80f, 2600.f, 0.92f, 0.85f, 1.f, 172.f, 173.f, 74.f, 76.f, 230.f, 276.f, 94.f, 197.f, 132.f, 2, 184.f, 42.f, 100.f, 0x0c0c0d, { 0x2f3a26 } },
			{ TEXT("truck_oil"), TEXT("1932 Pecan Gap Tank Truck"), TEXT("six"), TEXT("truck"), 520, 2600.f, 1.20f, 2200.f, 0.86f, 0.70f, 1.f, 172.f, 173.f, 74.f, 76.f, 235.f, 286.f, 94.f, 197.f, 132.f, 2, 184.f, 42.f, 100.f, -2, { 0x8a1c14, 0x1f4a2e } },
			{ TEXT("bank_car"), TEXT("1932 Armored Express Car"), TEXT("six"), TEXT("bank"), 900, 3100.f, 1.55f, 2400.f, 0.90f, 0.80f, 4.f, 172.f, 173.f, 74.f, 76.f, 233.f, 280.f, 97.f, 207.f, 140.f, 2, 184.f, 44.f, 100.f, 0x202423, { 0x39403f } },
			{ TEXT("bus"), TEXT("1931 Parlor Coach"), TEXT("six"), TEXT("bus"), 1500, 4600.f, 1.70f, 2300.f, 0.85f, 0.70f, 1.f, 172.f, 355.f, 82.f, 86.f, 237.f, 576.f, 114.f, 270.f, 158.f, 2, 196.f, 44.f, 105.5f, -2, { 0x23456b, 0x6a231c, 0x2d5038 } },
			{ TEXT("wagon"), TEXT("Two-Horse Farm Wagon"), TEXT("team"), TEXT("wagon"), 45, 900.f, 0.3f, 650.f, 0.8f, 0.4f, 1.f, 102.f, 98.f, 76.f, 76.f, 130.f, 164.f, 96.f, 134.f, 128.f, 0, 120.f, 60.f, 110.f, -2, { 0x4a3a26, 0x23301f } },
			{ TEXT("hearse"), TEXT("1931 Henney Hearse"), TEXT("eight"), TEXT("service"), 800, 1950.f, 1.05f, 3000.f, 0.95f, 0.90f, 1.f, 212.f, 162.f, 72.f, 73.f, 281.f, 289.f, 94.f, 195.f, 120.f, 2, 245.f, 42.f, 102.f, -2, { 0x0b0b0e, 0x1b1520 } },
			{ TEXT("ambulance"), TEXT("1932 Henney Ambulance"), TEXT("eight"), TEXT("service"), 800, 1950.f, 1.3f, 3300.f, 0.97f, 0.95f, 1.f, 212.f, 162.f, 72.f, 73.f, 281.f, 287.f, 94.f, 195.f, 120.f, 2, 245.f, 42.f, 102.f, -1, { 0xddd5c0 } },
			{ TEXT("motorcycle"), TEXT("1931 Harley-Davidson VL"), TEXT("twin"), TEXT("bike"), 260, 260.f, 0.34f, 3600.f, 1.05f, 0.95f, 1.f, 78.5f, 76.5f, 0.f, 0.f, 112.f, 112.f, 38.f, 105.f, 90.f, 0, 72.f, 0.f, 84.f, -2, { 0x2c3a26, 0x5a1a16, 0x1a2036 } },
			{ TEXT("tractor"), TEXT("1931 Farmall Regular"), TEXT("tractor"), TEXT("farm"), 220, 1700.f, 0.80f, 750.f, 1.10f, 0.70f, 1.f, 102.f, 92.f, 52.f, 66.f, 150.f, 164.f, 100.f, 190.f, 110.f, 0, 100.f, 24.f, 130.f, -2, { 0x5d6468 } },
#include "BCVehicles1920sRows.inl"
		};
		return Table;
	}

	FColor ToColor(uint32 Hex)
	{
		return FColor(static_cast<uint8>(Hex >> 16), static_cast<uint8>(Hex >> 8), static_cast<uint8>(Hex));
	}

	struct FEngineRow
	{
		const TCHAR* Id;
		float Idle, Max, Peak;
		float Thirst;
		float Tank;
	};

	const FEngineRow Engines[] = {
		{ TEXT("tee"), 420.f, 1800.f, 900.f, 15.f, 38.f },
		{ TEXT("four"), 450.f, 2700.f, 1000.f, 14.f, 38.f },
		{ TEXT("six"), 480.f, 3300.f, 1400.f, 17.f, 45.f },
		{ TEXT("v8"), 520.f, 3900.f, 1700.f, 18.f, 53.f },
		{ TEXT("eight"), 480.f, 3500.f, 1400.f, 22.f, 75.f },
		{ TEXT("twin"), 600.f, 4600.f, 2400.f, 6.f, 15.f },
		{ TEXT("tractor"), 420.f, 1300.f, 850.f, 20.f, 60.f },
		// Two horses. The revolutions only serve the simulation; hay is free.
		{ TEXT("team"), 420.f, 1300.f, 850.f, 0.f, 1.f },
	};

	FBCSeatSpec MakeSeat(float X, float Y, float Z, EBCSeatRole Role, EBCPart Door, float Yaw = 0.f)
	{
		FBCSeatSpec S;
		S.Hip = FVector(X, Y, Z);
		S.Role = Role;
		S.Door = Door;
		S.Side = Y > 1.f ? 1 : -1;
		S.Yaw = Yaw;
		return S;
	}

	void AddSeats(FBCVehicleSpec& S, const FRow& R)
	{
		using EP = EBCPart;
		using ER = EBCSeatRole;
		const FName Id = S.Id;
		if (S.bBike)
		{
			S.Seats.Add(MakeSeat(-24.f, -0.1f, 90.f, ER::Driver, EP::Body));
			S.Seats.Add(MakeSeat(-62.f, -0.1f, 94.f, ER::Passenger, EP::Body));
			return;
		}
		if (S.bTractor)
		{
			S.Seats.Add(MakeSeat(-100.f, -0.1f, 122.f, ER::Driver, EP::Body));
			S.Seats.Add(MakeSeat(-92.f, 58.f, 118.f, ER::RunningBoard, EP::Body));
			return;
		}
		if (S.bHorse)
		{
			// Two on the box, four on the boards of the bed.
			S.Seats.Add(MakeSeat(101.f, -24.f, 174.f, ER::Driver, EP::Body));
			S.Seats.Add(MakeSeat(101.f, 24.f, 174.f, ER::Passenger, EP::Body));
			S.Seats.Add(MakeSeat(-10.f, -40.f, 110.f, ER::Cargo, EP::Body, 90.f));
			S.Seats.Add(MakeSeat(-10.f, 40.f, 110.f, ER::Cargo, EP::Body, -90.f));
			S.Seats.Add(MakeSeat(-90.f, -40.f, 110.f, ER::Cargo, EP::Body, 90.f));
			S.Seats.Add(MakeSeat(-90.f, 40.f, 110.f, ER::Cargo, EP::Body, -90.f));
			return;
		}
		if (Id == TEXT("bus"))
		{
			// As in the model: the driver alone in front, then rows of two on both sides of the aisle.
			S.Seats.Add(MakeSeat(0.f, -32.f, 104.f, ER::Driver, EP::DoorFL));
			for (int32 Row = 0; Row < 5; ++Row)
			{
				const float X = -104.f - 66.f * Row;
				S.Seats.Add(MakeSeat(X, 60.f, 118.f, ER::Passenger, EP::DoorFR));
				S.Seats.Add(MakeSeat(X, -60.f, 118.f, ER::Passenger, EP::DoorFR));
			}
			S.SteerHub = FVector(38.f, -32.f, 140.f);
			S.SteerTilt = 41.3f;
			S.SteerRim = 21.5f;
			return;
		}

		const bool bTruck = S.Class == TEXT("truck") || Id == TEXT("truck_mail") || Id == TEXT("bank_car");
		if (bTruck)
		{
			S.Seats.Add(MakeSeat(22.f, -30.f, 105.f, ER::Driver, EP::DoorFL));
			S.Seats.Add(MakeSeat(22.f, 30.f, 105.f, ER::Passenger, EP::DoorFR));
			if (Id == TEXT("truck_flatbed") || Id == TEXT("truck_moonshine") || Id == TEXT("ford_tt_truck"))
			{
				S.Seats.Add(MakeSeat(-70.f, -45.f, 128.f, ER::Cargo, EP::Body, -90.f));
				S.Seats.Add(MakeSeat(-70.f, 45.f, 128.f, ER::Cargo, EP::Body, 90.f));
				S.Seats.Add(MakeSeat(-190.f, -45.f, 128.f, ER::Cargo, EP::Body, -90.f));
				S.Seats.Add(MakeSeat(-190.f, 45.f, 128.f, ER::Cargo, EP::Body, 90.f));
			}
			else if (Id == TEXT("truck_oil"))
			{
				S.Seats.Add(MakeSeat(28.f, -R.Half - 12.f, 140.f, ER::RunningBoard, EP::Body));
				S.Seats.Add(MakeSeat(28.f, R.Half + 12.f, 140.f, ER::RunningBoard, EP::Body));
			}
			else
			{
				S.Seats.Add(MakeSeat(-120.f, -48.f, 108.f, ER::Passenger, EP::Trunk, 90.f));
				S.Seats.Add(MakeSeat(-120.f, 48.f, 108.f, ER::Passenger, EP::Trunk, -90.f));
				S.Seats.Add(MakeSeat(-190.f, -48.f, 108.f, ER::Passenger, EP::Trunk, 90.f));
				S.Seats.Add(MakeSeat(-190.f, 48.f, 108.f, ER::Passenger, EP::Trunk, -90.f));
			}
			return;
		}

		const float FrontX = Id == TEXT("packard") || Id == TEXT("hearse") || Id == TEXT("ambulance") ? -8.f : Id == TEXT("hudson_police") ? -22.f : -28.f;
		S.Seats.Add(MakeSeat(FrontX, -30.f, 82.f, ER::Driver, EP::DoorFL));
		S.Seats.Add(MakeSeat(FrontX, 30.f, 82.f, ER::Passenger, EP::DoorFR));
		if (Id == TEXT("hearse") || Id == TEXT("ambulance"))
		{
			S.Seats.Add(MakeSeat(-150.f, -40.f, 86.f, ER::Passenger, EP::Trunk, 90.f));
			S.Seats.Add(MakeSeat(-150.f, 40.f, 86.f, ER::Passenger, EP::Trunk, -90.f));
		}
		else if (Id == TEXT("ford_v8_roadster") || Id == TEXT("buick_roadster") || Id == TEXT("plymouth"))
		{
			// The rumble seat: outside, behind the hood of the roof.
			S.Seats.Add(MakeSeat(-128.f, -24.f, 92.f, ER::Cargo, EP::Trunk));
			S.Seats.Add(MakeSeat(-128.f, 24.f, 92.f, ER::Cargo, EP::Trunk));
		}
		else
		{
			const float BackX = Id == TEXT("packard") ? -152.f : Id == TEXT("ford_model_t") ? -98.f : -106.f;
			S.Seats.Add(MakeSeat(BackX, -30.f, 83.f, ER::Passenger, R.Doors >= 4 ? EP::DoorRL : EP::DoorFL));
			S.Seats.Add(MakeSeat(BackX, 30.f, 83.f, ER::Passenger, R.Doors >= 4 ? EP::DoorRR : EP::DoorFR));
		}
		// Everybody else stands on the running boards and holds on.
		S.Seats.Add(MakeSeat(-36.f, -R.Half - 4.f, 128.f, ER::RunningBoard, EP::Body));
		S.Seats.Add(MakeSeat(-36.f, R.Half + 4.f, 128.f, ER::RunningBoard, EP::Body));
	}

#include "BCVehicleFit.inl"
#include "BCVehicleDoors.inl"

	/** Wheels as measured in the models: radius, and height of the hub where it is not the radius. */
	struct FMeasuredWheels
	{
		const TCHAR* Id;
		float Front, Rear, HubF, HubR;
	};

	const FMeasuredWheels MeasuredWheels[] = {
		{ TEXT("ford_v8_b400"), 36.f, 36.f, 0.f, 0.f },
		{ TEXT("ford_v8_roadster"), 36.f, 36.f, 0.f, 0.f },
		{ TEXT("ford_v8_sedan"), 35.f, 35.f, 0.f, 0.f },
		{ TEXT("ford_police"), 35.f, 35.f, 0.f, 0.f },
		{ TEXT("plymouth"), 35.f, 35.f, 0.f, 0.f },
		{ TEXT("ford_model_a"), 35.6f, 35.6f, 0.f, 0.f },
		{ TEXT("ford_model_t"), 37.7f, 37.7f, 0.f, 0.f },
		{ TEXT("chevrolet_confederate"), 36.f, 36.f, 0.f, 0.f },
		{ TEXT("buick_roadster"), 38.8f, 38.8f, 0.f, 0.f },
		{ TEXT("packard"), 40.2f, 40.2f, 0.f, 0.f },
		{ TEXT("hudson_police"), 37.f, 37.f, 0.f, 0.f },
		{ TEXT("hearse"), 39.f, 39.f, 0.f, 0.f },
		{ TEXT("ambulance"), 39.f, 39.f, 0.f, 0.f },
		{ TEXT("bus"), 46.f, 46.f, 42.f, 42.f },
		{ TEXT("motorcycle"), 33.5f, 33.5f, 0.f, 0.f },
		{ TEXT("tractor"), 39.f, 72.5f, 36.f, 72.f },
		{ TEXT("wagon"), 56.f, 66.f, 0.f, 0.f },
	};

	FBCVehicleSpec Build(const FRow& R)
	{
		FBCVehicleSpec S;
		S.Id = FName(R.Id);
		S.Name = R.Name;
		S.Engine = FName(R.Engine);
		S.Class = FName(R.Class);
		S.Value = R.Value;
		S.Mass = R.Mass;
		S.MaxTorque = R.Torque * 176.f;
		S.TopSpeed = R.Top;
		S.Grip = R.Grip;
		S.Braking = 7.f * R.Brake;
		S.Armor = R.Armor;
		S.NumDoors = R.Doors;
		S.bBike = S.Class == TEXT("bike");
		S.bTractor = S.Class == TEXT("farm");
		S.bHorse = S.Class == TEXT("wagon");
		S.bPolice = S.Class == TEXT("police");
		S.bSiren = S.bPolice || S.Id == TEXT("ambulance");
		S.bFuelCargo = S.Id == TEXT("truck_oil");
		S.bOpenTop = S.Id == TEXT("ford_v8_roadster") || S.Id == TEXT("buick_roadster") || S.Id == TEXT("ford_model_t") || S.bBike || S.bTractor || S.bHorse;
		S.bHandCrank = S.Id == TEXT("ford_model_t") || S.Id == TEXT("ford_tt_truck") || S.bTractor || S.bHorse;

		for (const FEngineRow& E : Engines)
		{
			if (S.Engine == E.Id)
			{
				S.IdleRpm = E.Idle;
				S.MaxRpm = E.Max;
				S.PeakRpm = E.Peak;
				S.Thirst = E.Thirst * (0.7f + 0.3f * R.Mass / 1200.f);
				S.Tank = E.Tank;
			}
		}

		const bool bHeavy = S.Class == TEXT("truck") || S.Class == TEXT("bus") || S.Class == TEXT("bank") || S.Id == TEXT("truck_mail");
		if (S.bBike)
		{
			S.RadiusF = S.RadiusR = 33.f;
			S.WheelWidth = 10.f;
			S.Gears = { 2.95f, 1.7f, 1.f };
			S.ReverseGear = 3.2f;
			S.SteerDegrees = 32.f;
			S.RideFrequency = 1.9f;
			S.CentreOfMass = 46.f;
		}
		else if (S.bTractor)
		{
			S.RadiusF = 33.f;
			S.RadiusR = 68.f;
			S.WheelWidth = 22.f;
			S.Gears = { 1.9f, 1.4f, 1.f };
			S.ReverseGear = 2.1f;
			S.SteerDegrees = 48.f;
			S.RideFrequency = 2.4f;
			S.CentreOfMass = 78.f;
		}
		else if (S.bHorse)
		{
			S.WheelWidth = 6.f;
			S.Gears = { 1.6f, 1.f };
			S.ReverseGear = 1.9f;
			S.SteerDegrees = 32.f;
			S.RideFrequency = 2.4f;
			S.CentreOfMass = 85.f;
		}
		else if (bHeavy)
		{
			S.RadiusF = S.RadiusR = S.Class == TEXT("bus") ? 46.f : 42.f;
			S.WheelWidth = 17.f;
			S.Gears = { 6.4f, 3.09f, 1.69f, 1.f };
			S.ReverseGear = 7.8f;
			S.SteerDegrees = 33.f;
			S.RideFrequency = 1.55f;
			S.CentreOfMass = S.Class == TEXT("bus") ? 82.f : 70.f;
		}
		else
		{
			S.RadiusF = S.RadiusR = S.Engine == TEXT("tee") ? 38.f : 36.5f;
			S.WheelWidth = S.Engine == TEXT("tee") ? 9.f : 13.f;
			S.Gears = S.Engine == TEXT("tee") ? TArray<float>{ 2.75f, 1.f } : TArray<float>{ 2.82f, 1.62f, 1.f };
			S.ReverseGear = S.Engine == TEXT("tee") ? 4.f : 3.38f;
			S.SteerDegrees = 34.f;
			S.RideFrequency = S.Class == TEXT("luxury") ? 1.25f : 1.5f;
			S.CentreOfMass = 58.f;
		}
		float HubF = 0.f;
		float HubR = 0.f;
		for (const FMeasuredWheels& M : MeasuredWheels)
		{
			if (S.Id == M.Id)
			{
				S.RadiusF = M.Front;
				S.RadiusR = M.Rear;
				HubF = M.HubF;
				HubR = M.HubR;
			}
		}
		if (const FVehicleFit* Fit = FindFit(S.Id))
		{
			if (Fit->Wheel > 0.f)
			{
				S.RadiusF = S.RadiusR = Fit->Wheel;
			}
			if (Fit->Open >= 0)
			{
				S.bOpenTop = Fit->Open != 0;
			}
		}
		HubF = HubF > 0.f ? HubF : S.RadiusF;
		HubR = HubR > 0.f ? HubR : S.RadiusR;
		// A little before the middle between the axles; loaded trucks a little behind it. The origin of the models is not always in the middle.
		S.CentreOfMassX = (R.AxleF - R.AxleR) * 0.5f + (S.bBike ? -5.f : S.bTractor ? -42.f : (R.AxleF + R.AxleR) * (bHeavy ? -0.05f : 0.02f));
		// Top speed is reached a little before the engine runs out of breath in top gear.
		S.FinalRatio = S.MaxRpm * 0.93f * UE_TWO_PI / 60.f * S.RadiusR / S.TopSpeed;

		if (S.bBike)
		{
			S.Wheels = { FVector(R.AxleF, 0, HubF), FVector(-R.AxleR, 0, HubR) };
			S.Chassis = FBox(FVector(-88.f, -17.f, 24.f), FVector(80.f, 17.f, 78.f));
			S.Cabin = FBox(FVector(20.f, -36.f, 78.f), FVector(62.f, 36.f, 104.f));
			S.Engine3D = FVector(5, 0, 50);
		}
		else
		{
			S.Wheels = { FVector(R.AxleF, -R.TrackF, HubF), FVector(R.AxleF, R.TrackF, HubF), FVector(-R.AxleR, -R.TrackR, HubR), FVector(-R.AxleR, R.TrackR, HubR) };
			const float Floor = S.bHorse ? 48.f : bHeavy ? 42.f : 30.f;
			const float HoodTop = S.bTractor ? 118.f : R.Belt - 6.f;
			S.Chassis = FBox(FVector(-R.Tail + 8.f, -R.Half + 6.f, Floor), FVector(R.Nose - 6.f, R.Half - 6.f, HoodTop));
			const float CabFront = S.bTractor ? -60.f : R.AxleF * 0.42f + (bHeavy ? 20.f : 0.f);
			const bool bBed = S.Id == TEXT("ford_tt_truck") || S.Id == TEXT("truck_flatbed") || S.Id == TEXT("truck_moonshine") || S.Id == TEXT("truck_oil");
			const bool bRumble = S.Id == TEXT("ford_v8_roadster") || S.Id == TEXT("buick_roadster") || S.Id == TEXT("plymouth");
			const float CabBack = bBed ? -34.f : bRumble ? -92.f : -R.Tail + 40.f;
			const float RoofTop = S.bTractor ? 135.f : S.bOpenTop && S.Engine != TEXT("tee") ? R.Belt + 26.f : R.Roof;
			S.Cabin = FBox(FVector(CabBack, -R.Half + 14.f, HoodTop), FVector(CabFront, R.Half - 14.f, RoofTop));
			S.Engine3D = FVector(R.AxleF * 0.85f, 0, R.Belt - 25.f);
		}
		S.LampOffset = FVector(R.LampX, R.LampY, R.LampZ);
		S.Exhaust = S.bTractor ? FVector(40, 30, 197) : S.bBike ? FVector(-106, 13, 25) : FVector(-R.Tail + 22.f, 44, 27);
		for (const uint32 Hex : R.Paints)
		{
			S.Paints.Add(ToColor(Hex));
		}
		S.Fender = R.Fender == -1 ? FColor(0, 0, 0, 0) : R.Fender == -2 ? FColor(14, 14, 15) : ToColor(static_cast<uint32>(R.Fender));
		AddSeats(S, R);
		FitSeats(S);
		for (const FMeasuredDoor& M : MeasuredDoors)
		{
			if (S.Id == M.Id)
			{
				FBCDoorSpec& Door = S.Doors[M.bBack ? 1 : 0];
				Door.Hinge = FVector(M.HingeX, M.HingeY, 0.0);
				Door.Handle = FVector(M.HandleX, M.HandleY, M.HandleZ);
				Door.EdgeX = M.EdgeX;
			}
		}
		S.bHighSeat = !S.bBike && S.Seats.Num() > 0 && S.Seats[0].Hip.Z >= BCHighSeat;
		return S;
	}

	const TCHAR* const PartNames[BCVehicles::NumParts] = {
		TEXT("body"), TEXT("door_fl"), TEXT("door_fr"), TEXT("door_rl"), TEXT("door_rr"), TEXT("hood"), TEXT("trunk"), TEXT("steering_wheel"),
		TEXT("glass_front"), TEXT("glass_rear"), TEXT("glass_l"), TEXT("glass_r"), TEXT("lamp_l"), TEXT("lamp_r"), TEXT("tail_l"), TEXT("tail_r"),
		TEXT("plate"), TEXT("wheel_fl"), TEXT("wheel_fr"), TEXT("wheel_rl"), TEXT("wheel_rr"), TEXT("bumper_f"), TEXT("bumper_r"), TEXT("spare"),
		TEXT("fender_fl"), TEXT("fender_fr"), TEXT("fender_rl"), TEXT("fender_rr"), TEXT("interior"), TEXT("cargo"), TEXT("roof"), TEXT("other")
	};

	const TArray<BCVehicles::FSurface>& Surfaces()
	{
		static const TArray<BCVehicles::FSurface> Table = {
			//  name                 grip   roll    rough  wet    dust  mud
			// Dirt, gravel and grass hold a fifth more than the real ones: Main Street is 9.6 m of dirt, and at 30 km/h a corner took 14 m.
			{ TEXT("dirt"),          0.78f, 0.030f, 0.42f, 0.38f, 0.8f, 0.25f },
			{ TEXT("asphalt"),       0.86f, 0.014f, 0.06f, 0.28f, 0.f,  0.f },
			{ TEXT("concrete"),      0.90f, 0.013f, 0.05f, 0.26f, 0.f,  0.f },
			{ TEXT("brick"),         0.80f, 0.017f, 0.20f, 0.36f, 0.f,  0.f },
			{ TEXT("gravel"),        0.71f, 0.036f, 0.38f, 0.18f, 0.7f, 0.05f },
			{ TEXT("mud"),           0.36f, 0.130f, 0.45f, 0.20f, 0.f,  1.f },
			{ TEXT("sand"),          0.46f, 0.140f, 0.25f, 0.05f, 0.9f, 0.1f },
			{ TEXT("grass"),         0.64f, 0.055f, 0.50f, 0.42f, 0.1f, 0.2f },
			{ TEXT("crop"),          0.48f, 0.110f, 0.70f, 0.35f, 0.4f, 0.4f },
			{ TEXT("rock"),          0.72f, 0.040f, 0.85f, 0.30f, 0.2f, 0.f },
			{ TEXT("wood"),          0.68f, 0.020f, 0.22f, 0.45f, 0.f,  0.f },
			{ TEXT("metal"),         0.55f, 0.016f, 0.12f, 0.45f, 0.f,  0.f },
			{ TEXT("water"),         0.40f, 0.180f, 0.35f, 0.00f, 0.f,  0.6f },
			{ TEXT("snow"),          0.26f, 0.070f, 0.20f, 0.05f, 0.f,  0.1f },
			{ TEXT("ice"),           0.10f, 0.012f, 0.05f, 0.05f, 0.f,  0.f },
		};
		return Table;
	}

	struct FWord
	{
		const TCHAR* Found;
		const TCHAR* Surface;
	};

	/** Other modules' words for the same ground. */
	FName Canonical(const FString& Text)
	{
		static const FWord Words[] = {
			{ TEXT("mud"), TEXT("mud") }, { TEXT("asphalt"), TEXT("asphalt") }, { TEXT("tarmac"), TEXT("asphalt") }, { TEXT("concrete"), TEXT("concrete") }, { TEXT("cement"), TEXT("concrete") },
			{ TEXT("pavement"), TEXT("concrete") }, { TEXT("stone"), TEXT("concrete") }, { TEXT("cobble"), TEXT("brick") }, { TEXT("brick"), TEXT("brick") }, { TEXT("gravel"), TEXT("gravel") },
			{ TEXT("sand"), TEXT("sand") }, { TEXT("dust"), TEXT("sand") }, { TEXT("grass"), TEXT("grass") }, { TEXT("leaf"), TEXT("grass") }, { TEXT("forest"), TEXT("grass") },
			{ TEXT("crop"), TEXT("crop") }, { TEXT("plough"), TEXT("crop") }, { TEXT("plow"), TEXT("crop") }, { TEXT("field"), TEXT("crop") }, { TEXT("rock"), TEXT("rock") },
			{ TEXT("wood"), TEXT("wood") }, { TEXT("plank"), TEXT("wood") }, { TEXT("metal"), TEXT("metal") }, { TEXT("steel"), TEXT("metal") }, { TEXT("water"), TEXT("water") },
			{ TEXT("snow"), TEXT("snow") }, { TEXT("ice"), TEXT("ice") }, { TEXT("dirt"), TEXT("dirt") }, { TEXT("soil"), TEXT("dirt") }, { TEXT("clay"), TEXT("dirt") }
		};
		for (const FWord& Word : Words)
		{
			if (Text.Contains(Word.Found))
			{
				return FName(Word.Surface);
			}
		}
		return NAME_None;
	}
}

EBCPart BCVehicles::PartFromName(const FString& Name)
{
	const FString Lower = Name.ToLower();
	for (int32 i = 0; i < NumParts; ++i)
	{
		if (Lower == PartNames[i])
		{
			return static_cast<EBCPart>(i);
		}
	}
	// The motorcycle's two wheels sit in the slots of the left front and left rear.
	if (Lower == TEXT("wheel_f") || Lower == TEXT("wheel_front"))
	{
		return EBCPart::WheelFL;
	}
	if (Lower == TEXT("wheel_r") || Lower == TEXT("wheel_rear"))
	{
		return EBCPart::WheelRL;
	}
	return EBCPart::Other;
}

FName BCVehicles::PartName(EBCPart Part)
{
	return FName(PartNames[FMath::Clamp(static_cast<int32>(Part), 0, NumParts - 1)]);
}

const BCVehicles::FSurface& BCVehicles::FindSurface(FName Name)
{
	for (const FSurface& Surface : Surfaces())
	{
		if (Surface.Name == Name)
		{
			return Surface;
		}
	}
	return Surfaces()[0];
}

const BCVehicles::FSurface& BCVehicles::FindSurface(const UPhysicalMaterial* Material)
{
	static TMap<TWeakObjectPtr<const UPhysicalMaterial>, uint8> Known;
	if (!Material)
	{
		return Surfaces()[0];
	}
	if (const uint8* Found = Known.Find(Material))
	{
		return Surfaces()[*Found];
	}
	FName Name = Canonical(Material->GetName());
	if (Name.IsNone())
	{
		for (const FPhysicalSurfaceName& Entry : UPhysicsSettings::Get()->PhysicalSurfaces)
		{
			if (Entry.Type == Material->SurfaceType)
			{
				Name = Canonical(Entry.Name.ToString());
				break;
			}
		}
	}
	const FSurface& Surface = FindSurface(Name);
	Known.Add(Material, SurfaceIndex(Surface));
	return Surface;
}

uint8 BCVehicles::SurfaceIndex(const FSurface& Surface)
{
	return static_cast<uint8>(FMath::Max(0, Surfaces().IndexOfByPredicate([&Surface](const FSurface& S) { return S.Name == Surface.Name; })));
}

const BCVehicles::FSurface& BCVehicles::SurfaceAt(uint8 Index)
{
	return Surfaces()[Surfaces().IsValidIndex(Index) ? Index : 0];
}

const TArray<FBCVehicleSpec>& FBCVehicleSpec::All()
{
	static const TArray<FBCVehicleSpec> Table = []()
	{
		TArray<FBCVehicleSpec> Out;
		for (const FRow& Row : Rows())
		{
			Out.Add(Build(Row));
		}
		return Out;
	}();
	return Table;
}

const FBCVehicleSpec& FBCVehicleSpec::Find(FName Id)
{
	const TArray<FBCVehicleSpec>& Table = All();
	const FBCVehicleSpec* Found = Table.FindByPredicate([Id](const FBCVehicleSpec& S) { return S.Id == Id; });
	return Found ? *Found : Table[0];
}

bool FBCVehicleSpec::Exists(FName Id)
{
	return All().ContainsByPredicate([Id](const FBCVehicleSpec& S) { return S.Id == Id; });
}
