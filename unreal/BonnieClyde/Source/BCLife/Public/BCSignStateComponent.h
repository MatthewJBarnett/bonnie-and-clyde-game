#pragma once

#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCSignInterface.h"
#include "BCSignStateComponent.generated.h"

class UBCLifeSubsystem;

/** One kind of deed at one place, and how often each town has heard of it. */
USTRUCT()
struct FBCSignCount
{
	GENERATED_BODY()

	UPROPERTY() FName Deed;
	UPROPERTY() FName Place;
	/** By town, in the order of the town nodes in src/content/legend/word.js. */
	UPROPERTY() TArray<uint8> Known;
};

/** The deed counter for signs: the server counts a deed for a town once word of it has got there, and never forgets it again. */
UCLASS()
class BCLIFE_API UBCSignStateComponent : public UActorComponent, public IBCSignInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCSignStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// ---- IBCSignInterface
	virtual int32 CountKnown(FName Deed, FName Place, const FVector& Where) const override;
	virtual bool HasGrief(FName Place) const override { return Grief.Contains(Place); }
	virtual FName GetLegendAt(const FVector& Where) const override;

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("signs"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	/** For the console: everybody has heard of one more. */
	void Pretend(FName Deed, FName Place);

private:
	/** Server, every five seconds: what have the towns heard since? */
	void Count();
	void AddTo(FName Deed, FName Place, uint8 Towns);
	int32 TownAt(const FVector& Where) const;
	UBCLifeSubsystem* GetServer() const;

	UPROPERTY(Replicated) TArray<FBCSignCount> Counts;
	UPROPERTY(Replicated) TArray<FName> Grief;
	/** Deed of the record to the towns it has been counted for; bit 7: the blown vault has been counted as well. */
	TMap<int32, uint8> Heard;
	FTimerHandle CountTimer;
};
