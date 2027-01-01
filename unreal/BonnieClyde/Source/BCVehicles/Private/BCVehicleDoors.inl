// Doors as they are in the models. Written by assets-src/people/doors.py, not by hand. Included in BCVehicleSpecs.cpp above Build.
// Centimetres in the space of the vehicle: X ahead, Y from the middle outwards, Z up. The doors on the right are the mirror image.
struct FMeasuredDoor
{
	const TCHAR* Id;
	bool bBack;
	float HingeX, HingeY, HandleX, HandleY, HandleZ, EdgeX;
};

const FMeasuredDoor MeasuredDoors[] = {
	{ TEXT("ambulance"), false, 57.0f, 68.9f, -13.8f, 81.3f, 112.0f, -26.0f },
	{ TEXT("bank_car"), false, 58.0f, 68.6f, 6.2f, 93.4f, 122.0f, -6.0f },
	{ TEXT("buick_roadster"), false, -58.0f, 67.0f, 8.1f, 65.0f, 103.2f, 17.2f },
	{ TEXT("chevrolet_confederate"), false, 14.0f, 58.5f, -48.3f, 71.8f, 111.2f, -58.6f },
	{ TEXT("chevrolet_confederate"), true, -131.9f, 66.9f, -70.6f, 72.0f, 111.2f, -60.4f },
	{ TEXT("ford_model_a"), false, 13.0f, 56.0f, -62.5f, 68.0f, 109.7f, -72.6f },
	{ TEXT("ford_model_t"), false, 6.0f, 54.9f, -30.4f, 61.2f, 102.2f, -40.6f },
	{ TEXT("ford_model_t"), true, -66.0f, 56.9f, -102.3f, 60.9f, 102.2f, -112.1f },
	{ TEXT("ford_police"), false, -78.4f, 68.9f, 13.8f, 62.3f, 108.1f, 22.6f },
	{ TEXT("ford_v8_b400"), false, 4.0f, 58.7f, -79.0f, 71.5f, 111.2f, -89.1f },
	{ TEXT("ford_v8_sedan"), false, -50.0f, 69.1f, 13.8f, 62.3f, 108.1f, 22.6f },
	{ TEXT("ford_v8_sedan"), true, -53.0f, 69.1f, -118.9f, 68.6f, 108.2f, -130.4f },
	{ TEXT("hearse"), false, 57.0f, 68.8f, -13.8f, 80.4f, 112.0f, -26.0f },
	{ TEXT("hudson_police"), false, 21.0f, 59.1f, -46.3f, 73.3f, 111.2f, -56.6f },
	{ TEXT("hudson_police"), true, -133.8f, 68.7f, -68.6f, 73.5f, 111.2f, -58.4f },
	{ TEXT("packard"), false, -68.0f, 73.5f, 4.3f, 67.0f, 115.7f, 13.2f },
	{ TEXT("packard"), true, -150.0f, 72.4f, -80.7f, 77.4f, 115.8f, -70.7f },
	{ TEXT("plymouth"), false, -40.0f, 67.5f, 10.8f, 62.7f, 108.1f, 19.6f },
	{ TEXT("truck_flatbed"), false, 65.5f, 64.9f, 7.7f, 73.3f, 122.0f, -4.5f },
	{ TEXT("truck_mail"), false, 60.0f, 66.7f, 10.2f, 93.3f, 122.0f, -2.0f },
	{ TEXT("truck_moonshine"), false, 65.5f, 64.9f, 7.7f, 73.3f, 122.0f, -4.5f },
	{ TEXT("truck_oil"), false, 65.5f, 64.9f, 7.7f, 73.3f, 122.0f, -4.5f },
};
