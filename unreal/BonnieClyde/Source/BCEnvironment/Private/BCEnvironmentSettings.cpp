#include "BCEnvironmentSettings.h"

#include "BCGameUserSettings.h"

const FBCEnvironmentQuality& UBCEnvironmentSettings::GetQuality() const
{
	static const FBCEnvironmentQuality Fallback;
	const UBCGameUserSettings* User = UBCGameUserSettings::Get();
	const int32 Level = User ? static_cast<int32>(User->GetPreset()) : 2;
	return Presets.Num() > 0 ? Presets[FMath::Clamp(Level, 0, Presets.Num() - 1)] : Fallback;
}

void FBCPlaceLook::Blend(const FBCPlaceLook& Other, float Alpha)
{
	Soil = FMath::Lerp(Soil, Other.Soil, Alpha);
	Grime = FMath::Lerp(Grime, Other.Grime, Alpha);
	Air = FMath::Lerp(Air, Other.Air, Alpha);
	Soot = FMath::Lerp(Soot, Other.Soot, Alpha);
	Bleach = FMath::Lerp(Bleach, Other.Bleach, Alpha);
	Moss = FMath::Lerp(Moss, Other.Moss, Alpha);
	Drift = FMath::Lerp(Drift, Other.Drift, Alpha);
	Haze = FMath::Lerp(Haze, Other.Haze, Alpha);
	GroundDust = FMath::Lerp(GroundDust, Other.GroundDust, Alpha);
	NightDamp = FMath::Lerp(NightDamp, Other.NightDamp, Alpha);
}

FBCPlaceLook UBCEnvironmentSettings::PlaceAt(double X, double Y) const
{
	FBCPlaceLook Out;
	for (const FBCPlaceLook& Row : Places)
	{
		const double Away = FVector2D::Distance(Row.Middle, FVector2D(X, Y));
		const float Alpha = Row.Far > Row.Near ? 1.f - static_cast<float>(FMath::SmoothStep(static_cast<double>(Row.Near), static_cast<double>(Row.Far), Away)) : 0.f;
		if (Alpha > 0.f)
		{
			Out.Blend(Row, Alpha);
		}
	}
	return Out;
}
