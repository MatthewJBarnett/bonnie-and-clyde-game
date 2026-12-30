#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCDragPrompts.generated.h"

/** The line "Drag by the collar" at a friend who lies bleeding. Everything else about it is in BCCharacterDowned.cpp. */
UCLASS()
class UBCDragPrompts : public UWorldSubsystem, public IBCInteractionProviderInterface
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;
};
