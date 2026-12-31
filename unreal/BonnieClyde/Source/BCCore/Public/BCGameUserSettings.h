#pragma once

#include "BCInputSubsystem.h"
#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "BCGameUserSettings.generated.h"

UENUM(BlueprintType)
enum class EBCGraphicsPreset : uint8
{
	Low,
	Medium,
	High,
	Ultra,
	/** Everything the machine has, at 30 frames a second. */
	Cinematic
};

DECLARE_MULTICAST_DELEGATE(FBCGraphicsChanged);

/**
 * Graphics quality and keys, saved per computer. A preset is a set of scalability levels (Config/DefaultScalability.ini) plus the
 * features that have a fallback: hardware or software Lumen, MegaLights or ordinary shadowed lights, strand hair or cards.
 * The choice is made here from what the graphics card can do, never by hand.
 */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class BCCORE_API UBCGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static UBCGameUserSettings* Get();

	/** Applies and saves. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	void SetPreset(EBCGraphicsPreset NewPreset);
	UFUNCTION(BlueprintPure, Category = "BC")
	EBCGraphicsPreset GetPreset() const { return Preset; }

	/** A sensible preset for this computer. */
	EBCGraphicsPreset DetectPreset() const;

	/** Percent of the width and height that are really drawn; TSR makes the rest. The engine's own number is no use for it: it can be 0, "as the engine likes". */
	float GetSharpness() const { return Sharpness; }
	/** Without applying it. */
	void SetSharpness(float Percent);

	/** For telling the player, and for bug reports. */
	bool UsesHardwareRayTracing() const;
	bool UsesMegaLights() const;
	bool UsesStrandHair() const;

	FBCGraphicsChanged OnGraphicsChanged;
	/** Once in a run: the game was below 40 pictures a second for ten seconds, and BCFrameKeeper has made the picture simpler. */
	FBCGraphicsChanged OnPictureLowered;

	/** Written by UBCInputSubsystem. */
	UPROPERTY(Config) TArray<FBCKeyOverride> KeyOverrides;
	/** The table of keys that these changes belong to. */
	UPROPERTY(Config) int32 KeyTable = 0;
	/** The extra keys are on: UBCInputSubsystem::SetMoreKeys. */
	UPROPERTY(Config) bool bMoreKeys = false;

	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;

private:
	void StorePreset(EBCGraphicsPreset NewPreset);
	void ApplyFeatures() const;
	/** Texture, Nanite and shadow pools of a Mac, whose processor and graphics share one memory. */
	void ApplyMacPools() const;

	UPROPERTY(Config) EBCGraphicsPreset Preset = EBCGraphicsPreset::High;
	/** False until the first start has chosen a preset. */
	UPROPERTY(Config) bool bPresetChosen = false;
	/** 0 in a file from before there was this line: ApplyNonResolutionSettings fills it in. */
	UPROPERTY(Config) float Sharpness = 0.f;
};
