#include "BCGameUserSettings.h"

#include "BCFrameKeeper.h"
#include "BCLog.h"
#include "BCReady.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "UnrealClient.h"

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
			BCReady::Silent(FName(Name), TEXT("This engine has no such setting: the graphics level does not change it."));
		}
	}
}

namespace
{
	/** On a Retina screen the letters use every pixel of it. The world would have to fill three times as many as in a window: it stops here, and what is missing is enlarged. */
	TAutoConsoleVariable<float> MostPixels(TEXT("bc.World.MostPixels"), 2.3f, TEXT("Millions of pixels the world is put out in before it is enlarged to the screen. 0: all. The interface is always drawn at the full size."));

	/** Together with r.ScreenPercentage, which the quality level and BCFrameKeeper set: that is a share of this. */
	void LimitPixels(FViewport* Viewport)
	{
		const FIntPoint Size = Viewport ? Viewport->GetSizeXY() : FIntPoint::ZeroValue;
		if (Size.X <= 0 || Size.Y <= 0 || GIsEditor)
		{
			return;
		}
		const double Screen = static_cast<double>(Size.X) * Size.Y / 1.e6;
		const double Most = MostPixels.GetValueOnGameThread();
		const float Share = Most > 0.0 && Screen > Most ? static_cast<float>(100.0 * FMath::Sqrt(Most / Screen)) : 100.f;
		SetConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"), Share);
		const IConsoleVariable* Drawn = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		UE_LOG(LogBC, Display, TEXT("Screen: %d x %d, world put out at %.0f percent of that, r.ScreenPercentage %.0f"), Size.X, Size.Y, Share, Drawn ? Drawn->GetFloat() : 0.f);
	}

	void WatchPixels()
	{
		static bool bWatching = false;
		if (!bWatching)
		{
			bWatching = true;
			const auto Resized = [](FViewport* Viewport, uint32)
			{
				if (GEngine && GEngine->GameViewport && Viewport == GEngine->GameViewport->Viewport)
				{
					LimitPixels(Viewport);
				}
			};
			FViewport::ViewportResizedEvent.AddLambda(Resized);
			MostPixels->SetOnChangedCallback(FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { LimitPixels(GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr); }));
		}
		LimitPixels(GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr);
	}
}

#if PLATFORM_MAC
namespace
{
	/** "Apple M5 Max" is split into words, so that a later M10 is not taken for an M1. */
	bool BCIsChip(const FString& Name, const TCHAR* Word)
	{
		TArray<FString> Words;
		Name.ParseIntoArrayWS(Words);
		return Words.ContainsByPredicate([Word](const FString& Part) { return Part.Equals(Word, ESearchCase::IgnoreCase); });
	}
}
#endif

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
	// The M5 Max is the machine the game is made for: Ultra. High for a Pro, Medium tuned for a base chip, see StorePreset. The first two
	// generations trace no rays in hardware, whatever their size.
	const FString Chip = Brand + TEXT(" ") + FPlatformMisc::GetCPUBrand();
	const bool bOldChip = BCIsChip(Chip, TEXT("M1")) || BCIsChip(Chip, TEXT("M2")) || !GRHISupportsRayTracing;
	const bool bLargeChip = BCIsChip(Chip, TEXT("Max")) || BCIsChip(Chip, TEXT("Ultra"));
	if (bOldChip)
	{
		return EBCGraphicsPreset::Medium;
	}
	return bLargeChip ? EBCGraphicsPreset::Ultra : BCIsChip(Chip, TEXT("Pro")) ? EBCGraphicsPreset::High : EBCGraphicsPreset::Medium;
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

namespace
{
	/** The picture is drawn smaller and rebuilt by TSR. Dynamic resolution moves inside the limits of the device profile. The engine does not
	 * support it on a Mac, so there this share is what counts, and it has to hold in the worst street.
	 * Ultra on a Mac was 62 and in truth about 68. Measured on 31 December 2026, noon on Main Street, M5 Max: 25 ms so, 20 ms with 56. */
	float UsualSharpness(EBCGraphicsPreset Level)
	{
		constexpr float WindowsScale[] = { 50.f, 58.f, 67.f, 75.f, 100.f };
		constexpr float MacScale[] = { 45.f, 52.f, 55.f, 56.f, 75.f };
		const int32 Index = FMath::Clamp(static_cast<int32>(Level), 0, 4);
		return PLATFORM_MAC ? MacScale[Index] : WindowsScale[Index];
	}
}

void UBCGameUserSettings::SetSharpness(float Percent)
{
	Sharpness = FMath::Clamp(Percent, 40.f, 100.f);
	SetResolutionScaleValueEx(Sharpness);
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

	SetSharpness(UsualSharpness(NewPreset));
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
	Sharpness = 0.f;
	KeyOverrides.Reset();
}

void UBCGameUserSettings::ApplyNonResolutionSettings()
{
	if (!bPresetChosen && FApp::CanEverRender() && !GIsEditor)
	{
		StorePreset(DetectPreset());
	}
	if (FApp::CanEverRender() && !GIsEditor)
	{
		// The engine changes its own number by itself, for instance with the size of the window. Ours is what the menu shows and what is drawn.
		// A file from before: what somebody has chosen with the slider stays. 0, the engine's 100 and the 62 of Ultra nobody has chosen.
		const float Before = ScalabilityQuality.ResolutionQuality;
		const bool bOwn = Before >= 40.f && Before < 99.5f && !(PLATFORM_MAC && Preset == EBCGraphicsPreset::Ultra && FMath::IsNearlyEqual(Before, 62.f, 0.5f));
		SetSharpness(Sharpness > 0.f ? Sharpness : bOwn ? Before : UsualSharpness(Preset));
	}
	BCFrameKeeper::Release();
	Super::ApplyNonResolutionSettings();
	ApplyFeatures();
	if (FApp::CanEverRender() && !GIsEditor)
	{
		// Below 40 pictures a second, 25 ms, the hand feels it: then every step counts. 30 a second need 33.3 ms; the level Cinematic asks for exactly that, so there only what is clearly slower counts.
		// The same for somebody who has chosen a limit of 30 in the menu.
		const float Limit = GetFrameRateLimit();
		const bool bThirty = Preset == EBCGraphicsPreset::Cinematic || (Limit > 0.f && Limit <= 31.f);
		// 60 pictures a second need 16.7. A limit between the two, or none, has no such wish.
		BCFrameKeeper::Start(bThirty ? 37.f : 25.f, !bThirty && Limit > 55.f && Limit < 65.f ? 18.f : 0.f);
	}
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
	// 0 = surface cache, 2 = evaluate the material and the light where the ray lands: right colours in mirrors and car paint. On a Mac only at
	// 30 frames a second.
	const bool bHitLighting = bRays && (PLATFORM_MAC ? Preset == EBCGraphicsPreset::Cinematic : bBest);
	SetConsoleVariable(TEXT("r.Lumen.HardwareRayTracing.LightingMode"), bHitLighting ? 2.f : 0.f);
#if PLATFORM_MAC
	// The screens of these computers have more than 220 dots an inch. A history of twice that costs memory and milliseconds nobody sees.
	SetConsoleVariable(TEXT("r.TSR.History.ScreenPercentage"), Preset == EBCGraphicsPreset::Cinematic ? 200.f : 100.f);
#endif
	// Not a scalability variable in 5.8, so DefaultScalability.ini cannot set it.
	constexpr float PixelsPerEdge[] = { 2.5f, PLATFORM_MAC ? 1.6f : 2.f, 1.4f, 1.f, 1.f };
	SetConsoleVariable(TEXT("r.Nanite.MaxPixelsPerEdge"), PixelsPerEdge[FMath::Clamp(static_cast<int32>(Preset), 0, 4)]);
	// What the rays can meet, not scalability variables either: nothing further than 120 m (74,000 instances at the bank of Dallas, 256,000 within 200 m), and nothing that looks smaller than
	// 2 degrees. Things on the screen are found without them. BCFrameKeeper goes lower for a while.
	SetConsoleVariable(TEXT("r.RayTracing.Culling.Radius"), Preset == EBCGraphicsPreset::Cinematic ? 30000.f : 12000.f);
	SetConsoleVariable(TEXT("r.RayTracing.Culling.Angle"), Preset == EBCGraphicsPreset::Cinematic ? 1.f : Preset <= EBCGraphicsPreset::Medium ? 3.f : 2.f);
	if (Preset != EBCGraphicsPreset::Cinematic)
	{
		// The light of the sky, taken anew in six parts of which two are made in a frame: it is three frames behind, which nobody sees.
		SetConsoleVariable(TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice.SkyCloudCubeFacePerFrame"), 2.f);
		// The sun turns two or three times a second, and in between its shadows are kept. Needs the same fineness for a sun that stands and one that moves: ShadowQuality.
		SetConsoleVariable(TEXT("bc.Sun.Step"), 0.1f);
	}
	else
	{
		SetConsoleVariable(TEXT("bc.Sun.Step"), 0.f);
	}
	// Said here once more: with 0 the engine drew about 68 percent whatever the menu said, and BCFrameKeeper, which only makes a number smaller, could not take any pixels away.
	SetConsoleVariable(TEXT("r.ScreenPercentage"), Sharpness);
	SetConsoleVariable(TEXT("r.MegaLights.Allowed"), UsesMegaLights() ? 1.f : 0.f, TEXT("r.MegaLights.Allow"));
	SetConsoleVariable(TEXT("r.HairStrands.Strands"), UsesStrandHair() ? 1.f : 0.f);
	ApplyMacPools();
	WatchPixels();
	UE_LOG(LogBC, Log, TEXT("Graphics: %u GB of memory, processor %s"), FPlatformMemory::GetConstants().TotalPhysicalGB, *FPlatformMisc::GetCPUBrand());
	UE_LOG(LogBC, Log, TEXT("Graphics: preset %d on %s, hardware ray tracing %d, MegaLights %d, strand hair %d"),
		static_cast<int32>(Preset), *GRHIAdapterName, bRays ? 1 : 0, UsesMegaLights() ? 1 : 0, UsesStrandHair() ? 1 : 0);
}

void UBCGameUserSettings::ApplyMacPools() const
{
#if PLATFORM_MAC
	// By memory first, because too large a pool makes the system swap; by quality second. With 48 GB or
	// more nearly every picture of the game stays in memory at full size.
	struct FPools
	{
		float Textures;
		float Nanite;
		float ShadowPages;
	};
	const uint32 Memory = FPlatformMemory::GetConstants().TotalPhysicalGB;
	FPools Pools = Memory <= 18 ? FPools{ 1800.f, 384.f, 2048.f } : Memory <= 36 ? FPools{ 4000.f, 768.f, 6144.f } : FPools{ 8000.f, 1536.f, 8192.f };
	if (Preset <= EBCGraphicsPreset::Medium)
	{
		Pools.Textures = FMath::Min(Pools.Textures, Preset == EBCGraphicsPreset::Low ? 1200.f : 2500.f);
		Pools.ShadowPages = 2048.f;
	}
	else if (Preset == EBCGraphicsPreset::Cinematic && Memory > 36)
	{
		Pools.ShadowPages = 12288.f;
	}
	SetConsoleVariable(TEXT("r.Streaming.PoolSize"), Pools.Textures);
	// All pictures there are come to 18 GB at most, those of one town to 8 to 14 (GRAPHICS.md, What changes from one picture to the next). With 64 GB none of them waits until somebody comes near, and none gets sharper before the eyes.
	SetConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures"), Memory >= 60 && Pools.Textures >= 8000.f ? 1.f : 0.f);
	// With little memory what is behind one's back has to make room.
	SetConsoleVariable(TEXT("r.Streaming.HiddenPrimitiveScale"), Memory <= 18 ? 0.5f : 1.f);
	SetConsoleVariable(TEXT("r.Nanite.Streaming.StreamingPoolSize"), Pools.Nanite);
	SetConsoleVariable(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), Pools.ShadowPages);
	// The shapes that rays meet. The engine's 400 MB are for consoles: West Dallas asks for 490, and 228 are never let go. This is a limit and not a reservation.
	SetConsoleVariable(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"), Memory <= 18 ? 600.f : Memory <= 36 ? 1200.f : 2048.f);
#endif
}
