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
	/** An AAIController that also implements IBCPartnerBrain. Empty uses ABCPartnerController. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/AIModule.AIController"))
	FSoftClassPath PartnerControllerClass;

	/** Optional: a UWorldSubsystem that implements IBCWaterProviderInterface. Empty uses the rivers and lakes of UBCWorldMapBase. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/Engine.WorldSubsystem"))
	FSoftClassPath WaterProviderClass;

	/** Extra components for every player character, added under the same name on every machine. */
	UPROPERTY(config, EditAnywhere, Category = "Classes", meta = (MetaClass = "/Script/Engine.ActorComponent"))
	TArray<FSoftClassPath> ExtraComponents;

	/** Who rides along when one person plays, unless that person picked this one; then it is Clyde. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	FName SoloPartner = TEXT("bonnie");

	UPROPERTY(config, EditAnywhere, Category = "Players")
	float BleedOutSeconds = 45.f;

	UPROPERTY(config, EditAnywhere, Category = "Players")
	float ReviveSeconds = 4.f;

	/** How long a character waits for a player whose connection dropped. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	float ReconnectSeconds = 60.f;

	/** What a new outlaw carries, with the number of rounds. Somebody who comes back or loads a game gets their own weapons instead. */
	UPROPERTY(config, EditAnywhere, Category = "Players")
	TMap<FName, int32> StartWeapons = { { FName(TEXT("revolver")), 36 } };

	/** Turns the mesh so that it faces the way the actor does, in degrees. docs/BLENDER.md: the importer turns the front to +X, so 0. */
	UPROPERTY(config, EditAnywhere, Category = "Body")
	float MeshYaw = -90.f;

	static const UBCCharacterSettings& Get() { return *GetDefault<UBCCharacterSettings>(); }
};
