#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCLifeSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** Assets and tuning. Project Settings, Game, BC Life. The meshes are made by Content/Python/bc/life.py; without them nothing is shown. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BC Life"))
class BCLIFE_API UBCLifeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }
	static const UBCLifeSettings& Get() { return *GetDefault<UBCLifeSettings>(); }

	// ---- What a changed place looks like
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> BoardsMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Life/SM_Boards.SM_Boards")));
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> ClosedSignMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Life/SM_ClosedSign.SM_ClosedSign")));
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> WreathMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Life/SM_Wreath.SM_Wreath")));
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> NoticeMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Life/SM_Notice.SM_Notice")));
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> LampMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Life/SM_WindowLamp.SM_WindowLamp")));
	/** Deferred decal, box projection, for soot above doors and windows. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UMaterialInterface> SootDecal = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Generated/Life/M_SootDecal.M_SootDecal")));
	/** A resident id, or a preset from residents.json, and the look in the population asset it uses. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TMap<FName, FName> Looks;

	// ---- Bodies
	/** Centimetres from a player at which a resident gets a body, and at which it is taken away again. */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") float EmbodyRadius = 14000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") float ReleaseRadius = 17500.f;
	/** Residents with a body at once: around one player, and in the whole world. */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") int32 BodiesPerPlayer = 14;
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") int32 BodiesTotal = 42;
	/** Longer trips are made by car, by those who have one. Centimetres. */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") float DriveFrom = 45000.f;
	/** Game hours a trip of any length takes while nobody is watching. */
	UPROPERTY(Config, EditAnywhere, Category = "Bodies") float AbstractTripHours = 0.6f;

	// ---- Talk
	/** Centimetres. */
	UPROPERTY(Config, EditAnywhere, Category = "Talk") float TalkRange = 330.f;
	/** Opinions out of 100 at which somebody trusts a player with small and with dangerous things. */
	UPROPERTY(Config, EditAnywhere, Category = "Talk") float FriendAt = 25.f;
	UPROPERTY(Config, EditAnywhere, Category = "Talk") float HideAt = 38.f;
	/** Cents for wounds: half for friends. */
	UPROPERTY(Config, EditAnywhere, Category = "Talk") int32 DoctorCents = 600;

	// ---- Memory
	/** Chance that two people who are together pass something on, for each ten minutes of game time, with ordinary tongues. */
	UPROPERTY(Config, EditAnywhere, Category = "Memory") float GossipChance = 0.16f;
	/** Game hours in which a feeling fades by half. */
	UPROPERTY(Config, EditAnywhere, Category = "Memory") float OpinionHalfLife = 480.f;
	/** Game hours after which an ordinary event is forgotten. */
	UPROPERTY(Config, EditAnywhere, Category = "Memory") float ForgetHours = 400.f;
	/** Chance per game hour that somebody who dislikes a wanted player and knows where they are tells the law. */
	UPROPERTY(Config, EditAnywhere, Category = "Memory") float BetrayChance = 0.3f;
	/** Game hours between two betrayals of the same player. */
	UPROPERTY(Config, EditAnywhere, Category = "Memory") float BetrayPause = 20.f;

	// ---- Places, game hours
	UPROPERTY(Config, EditAnywhere, Category = "Places") float ShutAfterRobbery = 5.f;
	UPROPERTY(Config, EditAnywhere, Category = "Places") float BoardedHours = 60.f;
	UPROPERTY(Config, EditAnywhere, Category = "Places") float GuardedHours = 120.f;
	UPROPERTY(Config, EditAnywhere, Category = "Places") float BurntHours = 504.f;
	/** After this many robberies in ten days a place goes out of business for two weeks. */
	UPROPERTY(Config, EditAnywhere, Category = "Places") int32 RuinedAfter = 3;
	/** Seconds a fire must burn at a building to gut it. */
	UPROPERTY(Config, EditAnywhere, Category = "Places") float SecondsToGut = 25.f;

	// ---- Street scenes
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") int32 ScenesTotal = 3;
	/** Real seconds between two scenes near the same player, at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenes") float ScenePause = 95.f;
};
