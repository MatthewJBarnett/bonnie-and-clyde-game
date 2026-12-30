#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCCharacterSettings.generated.h"

/** Config/DefaultBCCharacter.ini. Class paths are soft so that this module does not depend on the others. */
UCLASS(config = BCCharacter, defaultconfig, meta = (DisplayName = "BC Character"))
class BCCHARACTER_API UBCCharacterSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Falls back to ABCPlayerCharacter when the generated Blueprint does not exist yet. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/BCCharacter.BCPlayerCharacter"))
	FSoftClassPath PlayerCharacterClass;

	/** An AAIController that also implements IBCPartnerBrain. Empty uses ABCPartnerController. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/AIModule.AIController"))
	FSoftClassPath PartnerControllerClass;

	/** A UWorldSubsystem that implements IBCWaterProviderInterface. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/Engine.WorldSubsystem"))
	FSoftClassPath WaterProviderClass;

	/** Extra components for every player character, added under the same name on every machine. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/Engine.ActorComponent"))
	TArray<FSoftClassPath> ExtraComponents;

	/** Where a new game starts if the map has no player start. A location id. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	FName FirstSpawnLocation = TEXT("barrow_station");

	/** Who rides along when one person plays, unless that person picked this one; then it is Clyde. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	FName SoloPartner = TEXT("bonnie");

	UPROPERTY(config, EditAnywhere, Category = "Players")
	float BleedOutSeconds = 45.f;

	UPROPERTY(config, EditAnywhere, Category = "Players")
	float ReviveSeconds = 4.f;

	/** How long a character waits for a player whose connection dropped. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	float ReconnectSeconds = 30.f;

	/** Which way the imported people face in their own space, in degrees. docs/BLENDER.md: the importer turns the front to +X, so 0. */
	UPROPERTY(config, EditAnywhere, Category = "Body")
	float MeshYaw = 0.f;

	/** Strand hair is only used at view distance quality this high and above; cards below. */
	UPROPERTY(config, EditAnywhere, Category = "Body")
	int32 StrandHairMinQuality = 2;

	static const UBCCharacterSettings& Get() { return *GetDefault<UBCCharacterSettings>(); }
};
