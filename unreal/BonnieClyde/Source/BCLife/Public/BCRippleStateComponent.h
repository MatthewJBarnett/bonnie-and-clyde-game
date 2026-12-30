#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCRippleInterface.h"
#include "BCRippleStateComponent.generated.h"

class FBCRippleData;
class UBCRippleSubsystem;

/** Who comes after a dead resident: names and words are in ripples.json on every machine. */
USTRUCT()
struct FBCRippleStandState
{
	GENERATED_BODY()

	UPROPERTY() FName Resident;
	UPROPERTY() uint8 Generation = 1;
	/** Total game hours at which they arrive. */
	UPROPERTY() int32 Due = 0;

	bool operator==(const FBCRippleStandState& Other) const { return Resident == Other.Resident && Generation == Other.Generation && Due == Other.Due; }
};

USTRUCT()
struct FBCRippleOwnerState
{
	GENERATED_BODY()

	UPROPERTY() FName Place;
	UPROPERTY() uint8 Count = 0;
	/** Somebody of docs/MINDS.md who had saved for it. Empty: a stranger, whose name every machine works out. */
	UPROPERTY() FString Heir;

	bool operator==(const FBCRippleOwnerState& Other) const { return Place == Other.Place && Count == Other.Count && Heir == Other.Heir; }
};

/** One district, in tenths, so that it is only sent when somebody could notice. */
USTRUCT()
struct FBCRippleMoodState
{
	GENERATED_BODY()

	UPROPERTY() uint8 Fear = 0;
	UPROPERTY() uint8 Blood = 0;
	UPROPERTY() uint8 Care = 0;
	/** EBCRippleMood. */
	UPROPERTY() uint8 Talk = 5;

	bool operator==(const FBCRippleMoodState& Other) const { return Fear == Other.Fear && Blood == Other.Blood && Care == Other.Care && Talk == Other.Talk; }
};

/** What every machine may know about ripples. Made by UBCRippleSubsystem on the server; the sums and the plans stay there. */
UCLASS()
class BCLIFE_API UBCRippleStateComponent : public UActorComponent, public IBCRippleInterface
{
	GENERATED_BODY()

public:
	UBCRippleStateComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Read from ripples.json the first time it is asked for. */
	const FBCRippleData& GetData() const;

	// ---- Server
	void SetPeople(const TArray<FBCRippleStandState>& NewStands, uint32 NewSeed);
	void SetOwners(const TArray<FBCRippleOwnerState>& NewOwners);
	/** Somebody has arrived: nothing in the state changes, but bHere does. */
	void AnnounceArrival() { Changed.Broadcast(); }
	void SetMoods(const TArray<FBCRippleMoodState>& NewMoods);
	/** Returns that have been met, oldest first. */
	void SetMet(const TArray<FName>& NewMet);

	// ---- IBCRippleInterface
	virtual FBCRippleChanged& OnRipplesChanged() override { return Changed; }
	virtual bool GetStandIn(FName ResidentId, FBCStandIn& Out) const override;
	virtual int32 GetNewOwner(FName PlaceId, FString& OutName) const override;
	virtual void GetEpilogue(TArray<FString>& Out) const override;
	virtual bool GetMood(const FVector& At, FBCRippleMood& Out) const override;
	virtual float GetTakeFactor(FName PlaceId) const override;
	virtual bool NameVictim(const FVector& At, FString& OutName, FString& OutWork) override;
	virtual void ReportRipple(const FBCRippleReport& Report) override;

protected:
	UFUNCTION() void OnRep_Ripples();

private:
	UBCRippleSubsystem* GetServer() const;

	UPROPERTY(ReplicatedUsing = OnRep_Ripples) TArray<FBCRippleStandState> Stands;
	UPROPERTY(ReplicatedUsing = OnRep_Ripples) TArray<FBCRippleOwnerState> Owners;
	UPROPERTY(ReplicatedUsing = OnRep_Ripples) TArray<FBCRippleMoodState> Moods;
	UPROPERTY(ReplicatedUsing = OnRep_Ripples) TArray<FName> Met;
	UPROPERTY(ReplicatedUsing = OnRep_Ripples) uint32 Seed = 0;

	mutable TSharedPtr<FBCRippleData> Data;
	FBCRippleChanged Changed;
};
