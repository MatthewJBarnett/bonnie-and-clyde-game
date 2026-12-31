#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "BCEconomyStateComponent.generated.h"

/** What the whole crew shares, on the game state: robberies, the plan, what is known about places, hideouts. Late joiners get all of it. */
UCLASS()
class BCECONOMY_API UBCEconomyStateComponent : public UActorComponent, public IBCEconomyInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCEconomyStateComponent();

	// ---- IBCEconomyInterface
	virtual const TArray<FBCRobberyView>& GetRobberies() const override { return Robberies; }
	virtual const FBCHeistPlan& GetPlan() const override { return Plan; }
	virtual const TArray<FBCPlaceNote>& GetPlaceNotes() const override { return Notes; }
	virtual const TArray<FBCSafehouse>& GetSafehouses() const override { return Safehouses; }
	virtual bool GetItemInfo(FName Item, FBCItemInfo& Out) const override;
	virtual bool GiveItem(APlayerState* Player, FName Item, int32 Count) override;
	virtual bool TakeItem(APlayerState* Player, FName Item, int32 Count) override;
	virtual int32 CountItem(const APlayerState* Player, FName Item) const override;
	virtual void GiveOutfit(APlayerState* Player, FName Outfit) override;
	virtual void GiveSafehouse(FName Place) override;
	virtual int32 StartRobbery(FName Place, APawn* By, EBCRobberyMode Mode, int64 MinimumCents) override;
	virtual void AbortRobbery(int32 Id) override;
	virtual void PrepareRobbery(FName Place, int64 MinimumCents, bool bInDrawers = false, const FString& Till = FString()) override;
	virtual void ClaimStaff(FName Place) override;
	virtual int64 GetHiddenMoney() const override;
	virtual bool TakeHiddenMoney(int64 Cents) override;
	virtual int64 ShareSacks(FName Place, const TArray<APlayerState*>& Crew) override;
	virtual void ResetRobbery(FName Place) override;

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("economy"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;
	virtual FString WritePlayerSave(const ABCPlayerState* Player) const override;
	virtual void ReadPlayerSave(ABCPlayerState* Player, const FString& Text, int32 Version) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- for this module
	static UBCEconomyStateComponent* Get(const UObject* WorldContext);
	const FBCPlaceNote* FindNote(FName Place) const;
	const FBCSafehouse* FindSafehouse(FName Place) const;
	const FBCRobberyView* FindRobbery(FName Place) const;
	/** Server. Makes one when there is none. Call MarkNotes afterwards. */
	FBCPlaceNote& EditNote(FName Place);
	FBCSafehouse* EditSafehouse(FName Place);
	void RemoveSafehouse(FName Place);
	/** Server. Say which part changed after editing it. */
	void MarkNotes();
	void MarkSafehouses();
	void MarkRobberies();
	void MarkPlan();

	UPROPERTY(Replicated) TArray<FBCRobberyView> Robberies;
	UPROPERTY(Replicated) FBCHeistPlan Plan;

protected:
	UPROPERTY(Replicated) TArray<FBCPlaceNote> Notes;
	UPROPERTY(Replicated) TArray<FBCSafehouse> Safehouses;
};
