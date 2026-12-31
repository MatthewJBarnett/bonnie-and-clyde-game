#pragma once

#include "BCLawTypes.h"
#include "Engine/DeveloperSettings.h"
#include "BCLawSettings.generated.h"

class UBCModelAsset;

/** Assets and tuning. Project Settings, Game, BC Law. The models come from assets-src/law and assets-src/props; missing ones fall back to plain shapes. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BC Law"))
class BCLAW_API UBCLawSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBCLawSettings();

	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }

	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCModelAsset> PhoneBoxModel;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCModelAsset> PhonePoleModel;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCModelAsset> BarrierModel;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCModelAsset> NailBoardModel;


	/** 0.6 easy, 1 normal, 1.4 hard. Officers' skill and the speed at which they recognise people. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning", meta = (ClampMin = "0.3", ClampMax = "2")) float Difficulty = 1.f;
	/** Police cars in the world at once, with one pursuit. Two more for every other pursuit far from the first. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxCars = 8;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxCarsTotal = 14;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxOfficers = 26;
	/** Line-of-sight traces per second for the whole law system. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 SightTracesPerSecond = 320;
	/** Seconds in a cell for the lightest charge. Doubles at three stars, never more than MaxSentence: from the raised hands to the street again takes under three minutes. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float BaseSentence = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float MaxSentence = 100.f;
	/** Seconds in handcuffs before the car takes a prisoner away: the time a crew has for a rescue. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float HeldSeconds = 14.f;
	/** Whoever stands there with the hands up this long is taken to the cell, whether or not an officer has got through. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float HandsUpSeconds = 50.f;
	/** Kilometres per game hour at which gossip travels by road. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float GossipSpeed = 0.5f;
	/** Turns Frank Hamer on from the first day, for testing. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") bool bHunterFromStart = false;
};
