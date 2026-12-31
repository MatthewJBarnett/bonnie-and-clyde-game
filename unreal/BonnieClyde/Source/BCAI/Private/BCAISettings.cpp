#include "BCAISettings.h"

#include "Animation/AnimBank.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "BCModelAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

UBCAISettings::UBCAISettings()
{
	PeoplePerKm.Add(TEXT("grapevine"), 155.f);
	PeoplePerKm.Add(TEXT("kilgore"), 110.f);
	PeoplePerKm.Add(TEXT("boise_city"), 45.f);
}

static TAutoConsoleVariable<float> CVarBCAIShare(TEXT("bc.AI.Share"), 1.f, TEXT("Part of the usual traffic, full passers-by and the distance to the last person drawn, 0.2 to 1. BCFrameKeeper lowers it while the processor is too slow."), ECVF_Default);

float UBCAISettings::GetShare()
{
	return FMath::Clamp(CVarBCAIShare.GetValueOnGameThread(), 0.2f, 1.f);
}

int32 UBCAISettings::GetRealCarsMost()
{
	return FMath::Max(4, FMath::RoundToInt32(Get().RealCarsMost * GetShare()));
}

double UBCAISettings::GetRealCarRadius()
{
	return FMath::Max(2500.0, static_cast<double>(Get().RealCarRadius * GetShare()));
}

static TAutoConsoleVariable<float> CVarBCAIFullRadius(TEXT("bc.AI.FullRadius"), 1.f, TEXT("Part of the usual distance within which passers-by are full characters, 0.3 to 1. Further away they are instances of the crowd."), ECVF_Scalability);
static TAutoConsoleVariable<float> CVarBCAILife(TEXT("bc.AI.Life"), 1.f, TEXT("Part of 22 m within which townspeople look about, lean and shift their weight, and of 12 m within which their faces move, 0 to 1."), ECVF_Scalability);

float UBCAISettings::GetLifeShare()
{
	return FMath::Clamp(CVarBCAILife.GetValueOnGameThread(), 0.f, 1.f);
}

float UBCAISettings::GetFullRadius()
{
	return FMath::Clamp(CVarBCAIFullRadius.GetValueOnGameThread(), 0.3f, 1.f);
}

int32 UBCPopulationAsset::FindLook(FName Id) const
{
	return Looks.IndexOfByPredicate([Id](const FBCPersonLook& Look) { return Look.Id == Id; });
}

int32 UBCPopulationAsset::FindVehicle(FName Id) const
{
	return Vehicles.IndexOfByPredicate([Id](const FBCTrafficModel& Model) { return Model.Id == Id; });
}
