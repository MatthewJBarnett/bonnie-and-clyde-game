#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCEconomySettings.generated.h"

/** Config/DefaultBCEconomy.ini */
UCLASS(config = BCEconomy, defaultconfig, meta = (DisplayName = "BC Economy"))
class BCECONOMY_API UBCEconomySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Puts a clerk, guards and a few customers into open places near players when nobody is there. */
	UPROPERTY(config, EditAnywhere, Category = "People") bool bStaffPlaces = true;
	/** Everything taken, multiplied. */
	UPROPERTY(config, EditAnywhere, Category = "Robbery") float TakeScale = 1.f;
	/** Seconds until the law is told and arrives, multiplied. */
	UPROPERTY(config, EditAnywhere, Category = "Robbery") float ResponseScale = 1.f;
	/** Share of the take for each companion the computer plays, and the most for all of them. */
	UPROPERTY(config, EditAnywhere, Category = "Robbery") float CompanionShare = 0.08f;
	UPROPERTY(config, EditAnywhere, Category = "Robbery") float CompanionShareMost = 0.24f;
	/** Metres from the door at which the crew has got away. */
	UPROPERTY(config, EditAnywhere, Category = "Robbery") float EscapeMetres = 90.f;
	UPROPERTY(config, EditAnywhere, Category = "Shops") float PriceScale = 1.f;
	/** Kilograms in the pockets, sacks not counted. */
	UPROPERTY(config, EditAnywhere, Category = "Shops") float PocketKilograms = 35.f;
	/** Real seconds in bed for a night. The clock only moves when everybody sleeps. */
	UPROPERTY(config, EditAnywhere, Category = "Safehouses") float SleepSeconds = 6.f;
	/** The doctor who picks you up: this share of the money, up to a limit in cents. */
	UPROPERTY(config, EditAnywhere, Category = "Safehouses") float DoctorShare = 0.1f;
	UPROPERTY(config, EditAnywhere, Category = "Safehouses") int32 DoctorMost = 5000;

	static const UBCEconomySettings& Get() { return *GetDefault<UBCEconomySettings>(); }
};
