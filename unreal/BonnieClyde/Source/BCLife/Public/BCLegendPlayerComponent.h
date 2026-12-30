#pragma once

#include "BCLifeTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCUIInterface.h"
#include "BCLegendPlayerComponent.generated.h"

class UBCLifeSubsystem;

/** The papers that lie open in front of one player: a letter to write, or a file with a few things one could do to it. Sent to that player only. */
USTRUCT()
struct FBCLegendPapers
{
	GENERATED_BODY()

	/** None: nothing is open. letter, or the node whose file it is. */
	UPROPERTY() FName Kind;
	UPROPERTY() TArray<FBCLifeOption> Options;
	UPROPERTY() uint8 Serial = 0;
};

/** On each player state. */
UCLASS()
class BCLIFE_API UBCLegendPlayerComponent : public UActorComponent, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCLegendPlayerComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	static UBCLegendPlayerComponent* Get(const APlayerState* Player);

	// ---- Server
	void OpenDesk(FName Kind, const TArray<FBCLifeOption>& Options);
	/** How they came to be found, for reading afterwards. */
	void AddWhy(const FString& Text);

	// ---- IBCUIProvider
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

protected:
	UFUNCTION() void OnRep_Papers();
	UFUNCTION(Server, Reliable) void ServerChoose(FName Option, uint8 Serial);

private:
	APlayerController* GetLocalController() const;

	UPROPERTY(ReplicatedUsing = OnRep_Papers) FBCLegendPapers Papers;
	/** Newest first, at most three. */
	UPROPERTY(Replicated) TArray<FString> Why;
	FVector OpenedAt = FVector::ZeroVector;
	double LastAsked = 0.0;
	bool bPageOpen = false;
};
