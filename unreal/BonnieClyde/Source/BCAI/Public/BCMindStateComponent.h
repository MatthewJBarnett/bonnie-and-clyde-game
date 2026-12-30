#pragma once

#include "Components/ActorComponent.h"
#include "Interfaces/BCMindInterface.h"
#include "BCMindStateComponent.generated.h"

class UBCMindSubsystem;

/** The front door of the minds on the server's game state. Not replicated: what guests see of minds is people, lines and papers. */
UCLASS()
class BCAI_API UBCMindStateComponent : public UActorComponent, public IBCMindInterface
{
	GENERATED_BODY()

public:
	virtual bool GetMind(FName Id, FBCMindView& Out) const override;
	virtual bool GetErrand(FName ResidentId, FName& OutPlace, FName& OutDo, float& OutUntil) const override;
	virtual void AddTalkOptions(FName ResidentId, const ABCPlayerState* Player, float Opinion, TArray<FBCLifeOption>& Out) const override;
	virtual bool ChooseTalkOption(FName ResidentId, ABCPlayerState* Player, FName Option, float Opinion, FString& OutAnswer) override;
	virtual float GetTill(FName PlaceId) const override;
	virtual float GetHoursSinceRobbed(FName PlaceId) const override;
	virtual FString GetBelongings(const AActor* Person) const override;
	virtual bool GetCarThings(const AActor* Car, FString& OutNote, TArray<FName>& OutThings) const override;
	virtual FName FindHeir(FName PlaceId) const override;
	virtual void TakePlace(FName PlaceId, FName MindId) override;
	virtual void Arrested(const AActor* Person) override;

private:
	UBCMindSubsystem* Minds() const;
};
