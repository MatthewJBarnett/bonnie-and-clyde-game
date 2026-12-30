#include "BCGameUserSettings.h"

#include "BCLog.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "RHI.h"
#include "RHIGlobals.h"

namespace
{
	/** Some of these have been renamed between engine versions, so a missing one is a warning and not an error. */
	void SetConsoleVariable(const TCHAR* Name, float Value, const TCHAR* OtherName = nullptr)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		if (!Variable && OtherName)
		{
			Variable = IConsoleManager::Get().FindConsoleVariable(OtherName);
		}
		if (Variable)
		{
			// SetByCode: it has to win against the project settings, which scalability levels cannot do.
			Variable->Set(Value, ECVF_SetByCode);
		}
		else
		{
			UE_LOG(LogBC, Warning, TEXT("This engine has no console variable %s"), Name);
		}
	}
}

UBCGameUserSettings* UBCGameUserSettings::Get()
{
	return GEngine ? Cast<UBCGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

EBCGraphicsPreset UBCGameUserSettings::DetectPreset() const
{
	if (!FApp::CanEverRender())
	{
		return EBCGraphicsPreset::Low;
	}
	const FString Brand = GRHIAdapterName;
#if PLATFORM_MAC
	// Apple graphics are named after the chip: "Apple M5", "Apple M5 Pro", "Apple M5 Max". Memory is shared with the processor.
	const bool bLargeChip = Brand.Contains(TEXT("Max")) || Brand.Contains(TEXT("Ultra"));
	const bool bMiddleChip = Brand.Contains(TEXT("Pro"));
	const bool bOldChip = Brand.Contains(TEXT("M1")) || Brand.Contains(TEXT("M2"));
	if (bLargeChip && !bOldChip)
	{
		return EBCGraphicsPreset::Ultra;
	}
	// High traces rays in hardware, which a base chip cannot do in 16 ms. Medium on a Mac is tuned for exactly that chip, see StorePreset.
	return bMiddleChip && !bOldChip ? EBCGraphicsPreset::High : EBCGraphicsPreset::Medium;
#else
	if (!GRHISupportsRayTracing)
	{
		return EBCGraphicsPreset::Medium;
	}
	const bool bFast = Brand.Contains(TEXT("4080")) || Brand.Contains(TEXT("4090")) || Brand.Contains(TEXT("5070 Ti")) || Brand.Contains(TEXT("5080")) || Brand.Contains(TEXT("5090"));
	return bFast ? EBCGraphicsPreset::Ultra : EBCGraphicsPreset::High;
#endif
}

bool UBCGameUserSettings::UsesHardwareRayTracing() const
{
	return GRHISupportsRayTracing && Preset >= EBCGraphicsPreset::High;
}

bool UBCGameUserSettings::UsesMegaLights() const
{
	// MegaLights shadows many lights by tracing rays. Without ray tracing hardware ordinary shadowed lights look better.
	return UsesHardwareRayTracing();
}

bool UBCGameUserSettings::UsesStrandHair() const
{
	return Preset >= (PLATFORM_MAC ? EBCGraphicsPreset::Ultra : EBCGraphicsPreset::High);
}

void UBCGameUserSettings::StorePreset(EBCGraphicsPreset NewPreset)
{
	Preset = NewPreset;
	bPresetChosen = true;
	const int32 Level = static_cast<int32>(NewPreset);
	SetOverallScalabilityLevel(Level);
#if PLATFORM_MAC
	if (NewPreset == EBCGraphicsPreset::Medium)
	{
		// The base M5: light and distance of Medium, surfaces and near detail of High. Wet streets need their reflections.
		SetTextureQuality(2);
		SetReflectionQuality(2);
		SetPostProcessingQuality(2);
		SetShadingQuality(2);
	}
#endif

	// The picture is drawn smaller and rebuilt by TSR. Dynamic resolution moves inside the limits of the device profile. The engine does not
	// support it on a Mac, so there the share below is what counts, and it has to hold in the worst street.
	constexpr float WindowsScale[] = { 50.f, 58.f, 67.f, 75.f, 100.f };
	constexpr float MacScale[] = { 45.f, 52.f, 55.f, 62.f, 75.f };
	SetResolutionScaleValueEx(PLATFORM_MAC ? MacScale[Level] : WindowsScale[Level]);
	SetFrameRateLimit(NewPreset == EBCGraphicsPreset::Cinematic ? 30.f : 60.f);
	SetDynamicResolutionEnabled(NewPreset != EBCGraphicsPreset::Cinematic);
}

void UBCGameUserSettings::SetPreset(EBCGraphicsPreset NewPreset)
{
	StorePreset(NewPreset);
	ApplySettings(false);
}

void UBCGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	Preset = EBCGraphicsPreset::High;
	bPresetChosen = false;
	KeyOverrides.Reset();
}

void UBCGameUserSettings::ApplyNonResolutionSettings()
{
	if (!bPresetChosen && FApp::CanEverRender() && !GIsEditor)
	{
		StorePreset(DetectPreset());
	}
	Super::ApplyNonResolutionSettings();
	ApplyFeatures();
	OnGraphicsChanged.Broadcast();
}

void UBCGameUserSettings::ApplyFeatures() const
{
	// The editor keeps the project settings: a play session must not change what the artist sees in the viewport.
	if (!FApp::CanEverRender() || GIsEditor)
	{
		return;
	}

	const bool bRays = UsesHardwareRayTracing();
	const bool bBest = Preset >= EBCGraphicsPreset::Ultra;
	SetConsoleVariable(TEXT("r.Lumen.HardwareRayTracing"), bRays ? 1.f : 0.f);
	// 0 = surface cache, 2 = evaluate the material and the light where the ray lands: right colours in mirrors and car paint.
	SetConsoleVariable(TEXT("r.Lumen.HardwareRayTracing.LightingMode"), bRays && bBest && !PLATFORM_MAC ? 2.f : 0.f);
	// Not a scalability variable in 5.8, so DefaultScalability.ini cannot set it.
	constexpr float PixelsPerEdge[] = { 2.5f, PLATFORM_MAC ? 1.6f : 2.f, 1.4f, 1.f, 1.f };
	SetConsoleVariable(TEXT("r.Nanite.MaxPixelsPerEdge"), PixelsPerEdge[FMath::Clamp(static_cast<int32>(Preset), 0, 4)]);
	SetConsoleVariable(TEXT("r.MegaLights.Allowed"), UsesMegaLights() ? 1.f : 0.f, TEXT("r.MegaLights.Allow"));
	SetConsoleVariable(TEXT("r.HairStrands.Strands"), UsesStrandHair() ? 1.f : 0.f);
	ApplyMacPools();
	UE_LOG(LogBC, Log, TEXT("Graphics: preset %d on %s, hardware ray tracing %d, MegaLights %d, strand hair %d"),
		static_cast<int32>(Preset), *GRHIAdapterName, bRays ? 1 : 0, UsesMegaLights() ? 1 : 0, UsesStrandHair() ? 1 : 0);
}

void UBCGameUserSettings::ApplyMacPools() const
{
#if PLATFORM_MAC
	// By memory first, because too large a pool makes the system swap; by quality second. 64 GB is not held to what a laptop can spare.
	struct FPools
	{
		float Textures;
		float Nanite;
		float ShadowPages;
	};
	const uint32 Memory = FPlatformMemory::GetConstants().TotalPhysicalGB;
	FPools Pools = Memory <= 18 ? FPools{ 1800.f, 384.f, 2048.f } : Memory <= 36 ? FPools{ 3000.f, 512.f, 4096.f } : FPools{ 6000.f, 1024.f, 8192.f };
	if (Preset <= EBCGraphicsPreset::Medium)
	{
		Pools.Textures = FMath::Min(Pools.Textures, Preset == EBCGraphicsPreset::Low ? 1200.f : 2500.f);
		Pools.ShadowPages = 2048.f;
	}
	SetConsoleVariable(TEXT("r.Streaming.PoolSize"), Pools.Textures);
	SetConsoleVariable(TEXT("r.Nanite.Streaming.StreamingPoolSize"), Pools.Nanite);
	SetConsoleVariable(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), Pools.ShadowPages);
#endif
}
