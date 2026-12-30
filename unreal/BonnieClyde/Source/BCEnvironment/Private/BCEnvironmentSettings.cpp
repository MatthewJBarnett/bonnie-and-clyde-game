#include "BCEnvironmentSettings.h"

#include "BCGameUserSettings.h"

const FBCEnvironmentQuality& UBCEnvironmentSettings::GetQuality() const
{
	static const FBCEnvironmentQuality Fallback;
	const UBCGameUserSettings* User = UBCGameUserSettings::Get();
	const int32 Level = User ? static_cast<int32>(User->GetPreset()) : 2;
	return Presets.Num() > 0 ? Presets[FMath::Clamp(Level, 0, Presets.Num() - 1)] : Fallback;
}
