#pragma once

#include "BCLawTypes.h"
#include "Engine/DeveloperSettings.h"
#include "BCLawSettings.generated.h"

class AActor;
class APawn;
class USoundBase;
class UStaticMesh;

/** Assets and tuning. Project Settings, Game, BC Law. Paths point at what Content/Python/bc/law.py makes; missing assets fall back to plain shapes. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BC Law"))
class BCLAW_API UBCLawSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBCLawSettings();

	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }

	/** Blueprint per agency, subclasses of BCLawOfficer. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TMap<EBCLawAgency, TSoftClassPtr<APawn>> OfficerClasses;
	/** Cars per agency. Any actor whose class has IBCLawVehicleInterface. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TMap<EBCLawAgency, TSoftClassPtr<AActor>> CarClasses;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftClassPtr<AActor> HamerClass;

	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> PhoneBoxMesh;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> PhonePoleMesh;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> BarrierMesh;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> NailBoardMesh;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> LanternMesh;

	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<USoundBase> GunSound;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<USoundBase> WireCutSound;
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<USoundBase> CellDoorSound;

	/** 0.6 easy, 1 normal, 1.4 hard. Officers' aim and the speed at which they recognise people. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning", meta = (ClampMin = "0.3", ClampMax = "2")) float Difficulty = 1.f;
	/** Police cars in the world at once, with one pursuit. Two more for every other pursuit far from the first. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxCars = 8;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxCarsTotal = 14;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 MaxOfficers = 26;
	/** Line-of-sight traces per second for the whole law system. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") int32 SightTracesPerSecond = 320;
	/** Seconds in a cell for the lightest charge. Doubles at three stars, never more than MaxSentence. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float BaseSentence = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float MaxSentence = 180.f;
	/** Seconds in handcuffs before the car takes a prisoner away: the time a crew has for a rescue. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float HeldSeconds = 14.f;
	/** Kilometres per game hour at which gossip travels by road. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") float GossipSpeed = 0.5f;
	/** Turns Frank Hamer on from the first day, for testing. */
	UPROPERTY(Config, EditAnywhere, Category = "Tuning") bool bHunterFromStart = false;
};
