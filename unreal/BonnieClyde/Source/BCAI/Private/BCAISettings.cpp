#include "BCAISettings.h"

#include "Animation/AnimBank.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "BCModelAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

int32 UBCPopulationAsset::FindLook(FName Id) const
{
	return Looks.IndexOfByPredicate([Id](const FBCPersonLook& Look) { return Look.Id == Id; });
}

int32 UBCPopulationAsset::FindVehicle(FName Id) const
{
	return Vehicles.IndexOfByPredicate([Id](const FBCTrafficModel& Model) { return Model.Id == Id; });
}
