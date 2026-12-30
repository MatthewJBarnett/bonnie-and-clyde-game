#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "UObject/SoftObjectPath.h"
#include "BCSignInterface.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCSignInterface : public UInterface
{
	GENERATED_BODY()
};

/** What the painters and shopkeepers of each town have heard, for signs that answer the news. On the game state, implemented by BCLife; replicated, so any machine may ask. */
class IBCSignInterface
{
	GENERATED_BODY()

public:
	static IBCSignInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCSignInterface>(State->FindComponentByInterface(UBCSignInterface::StaticClass())) : nullptr;
	}

	/** How often this has happened, as far as word of it has reached the town around Where. Deed: robbery bank_robbery vault_blown arson escape. Place: a place of locations.json, or none for anywhere. */
	virtual int32 CountKnown(FName Deed, FName Place, const FVector& Where) const = 0;
	/** Somebody was killed there: no sign makes a joke of it any more. */
	virtual bool HasGrief(FName Place) const = 0;
	/** hero butcher famous ghost, as the crew is known; none where nobody has heard of anything they did. */
	virtual FName GetLegendAt(const FVector& Where) const = 0;
};

/** A piece of a printed page: an advertisement, a comic strip, a notice. */
struct FBCSignPicture
{
	/** A UTexture2D. It may not have been made on this computer. */
	FSoftObjectPath Texture;
	/** 0 to 1 on that page. */
	FBox2D UV = FBox2D(FVector2D::ZeroVector, FVector2D(1.0, 1.0));
	/** Runs across the whole page. */
	bool bStrip = false;
};

/** The signs of this machine. Implemented by BCWorldGen. */
UCLASS(Abstract)
class BCCORE_API UBCSignServiceBase : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBCSignServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UBCSignServiceBase>() : nullptr;
	}

	/** What the edition of this day carries besides the news. Paper: its name as printed, "The Dallas Dispatch". The same day gives the same page. */
	virtual void GetPress(const FString& Paper, int32 Day, int32 MaxAds, TArray<FBCSignPicture>& Out) const PURE_VIRTUAL(UBCSignServiceBase::GetPress, );
	virtual TStatId GetStatId() const override PURE_VIRTUAL(UBCSignServiceBase::GetStatId, return TStatId(););
};
