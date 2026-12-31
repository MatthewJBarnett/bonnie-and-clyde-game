#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "BCWalletComponent.generated.h"

class ABCPlayerState;
class UBCEconomySubsystem;

/** What a counter is about. Server. */
struct FBCCounterSession
{
	/** 0 when none is open. */
	int32 Id = 0;
	/** shop safehouse gift plan */
	FName Kind;
	FName Place;
	/** Where the player must stay; not used for the plan. */
	FVector Location = FVector::ZeroVector;
	/** The person who gets a gift. */
	TWeakObjectPtr<AActor> Person;
	/** An extra line: a rumour, "thank you". */
	FString Line;
};

/**
 * One player's pockets, on their player state, added by the server. The owner sees everything here; the others see nothing.
 * Every request carries a number that only goes up. The server does a request at once, completely or not at all, and never twice.
 */
UCLASS()
class BCECONOMY_API UBCWalletComponent : public UActorComponent, public IBCWalletInterface, public IBCUIProvider
{
	GENERATED_BODY()

public:
	UBCWalletComponent();

	// ---- IBCWalletInterface
	virtual const TArray<FBCItemStack>& GetItems() const override { return Items; }
	virtual int32 CountItem(FName Item) const override;
	virtual const TArray<FName>& GetOutfits() const override { return Outfits; }
	virtual int64 GetOwed() const override { return Owed; }
	virtual const FBCCounterView& GetCounter() const override { return Counter; }
	virtual FBCCounterEvent& OnCounterChanged() override { return CounterChanged; }
	virtual FBCReceiptEvent& OnReceipt() override { return Receipt; }
	virtual void RequestDeal(FName Row, int32 Count) override;
	virtual void RequestCloseCounter() override;
	virtual void RequestOpenPlan() override;
	virtual void RequestUseItem(FName Item) override;
	virtual void RequestShout() override;
	virtual void RequestHandOver(APlayerState* To, FName Item, int32 Count) override;
	virtual void RequestHandMoney(APlayerState* To, int64 Cents) override;

	// ---- IBCUIProvider
	virtual bool GetUIShop(const APlayerController* Player, FBCUIShop& Out) const override;
	virtual bool GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

	// ---- Server
	bool AddItem(FName Item, int32 Count);
	bool RemoveItem(FName Item, int32 Count);
	/** The first item in the pockets that does this job, or none. Right for the owner too. */
	FName FindTool(FName Tool) const;
	float GetPocketWeight() const;
	void AddOutfit(FName Outfit);
	void SetOwed(int64 Cents);
	void OpenCounter(FBCCounterSession&& NewSession);
	void CloseCounter();
	/** Sends the rows again: something in them changed. */
	void RefreshCounter();
	const FBCCounterSession& GetSession() const { return Session; }
	FBCCounterSession& EditSession() { return Session; }
	/** The result of something that was not a request: a share, a gift from a friend. */
	void SendReceipt(FName Row, bool bWorked, const FString& Text, int64 Cents);
	/** A sound for this player alone. */
	void SendCue(FName Cue);
	void RestoreItems(const TArray<FBCItemStack>& NewItems, const TArray<FName>& NewOutfits, float NewVest);
	void SetVest(float Health);
	void SetSleep(float Until);
	ABCPlayerState* GetPlayer() const;
	APawn* GetPerson() const;

	/** What is left of the vest, in health points. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy") float Vest = 0.f;
	/** Sleeping until this server time. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy") float SleepUntil = 0.f;
	/** Server: the hotel this player has paid for, until this hour of the game. */
	FName RoomPlace;
	double RoomUntil = 0.0;
	/** How long they want to stay in bed: 0 until morning, 1 a week, 2 until there is news. */
	uint8 RestFor = 0;
	/** Hour of the game in which sleep last did them good. */
	double RestedAt = -1000.0;
	/** The row that was clicked and has no answer yet. */
	FName WaitingRow;
	double WaitingSince = -10.0;
	/** Server: the body that wears the vest and has been woken up. */
	TWeakObjectPtr<APawn> KnownPerson;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION(Server, Reliable) void ServerDeal(int32 SessionId, uint32 Request, FName Row, int32 Count, int32 ShownPrice);
	UFUNCTION(Server, Reliable) void ServerClose();
	UFUNCTION(Server, Reliable) void ServerOpenPlan();
	UFUNCTION(Server, Reliable) void ServerUseItem(uint32 Request, FName Item);
	UFUNCTION(Server, Unreliable) void ServerShout();
	UFUNCTION(Server, Reliable) void ServerHandOver(uint32 Request, APlayerState* To, FName Item, int32 Count);
	UFUNCTION(Server, Reliable) void ServerHandMoney(uint32 Request, APlayerState* To, int64 Cents);
	UFUNCTION(Client, Reliable) void ClientCounter(const FBCCounterView& View);
	UFUNCTION(Client, Reliable) void ClientReceipt(FName Row, bool bWorked, const FString& Text, int64 Cents);
	UFUNCTION(Client, Unreliable) void ClientCue(FName Cue);

	UPROPERTY(Replicated) TArray<FBCItemStack> Items;
	UPROPERTY(Replicated) TArray<FName> Outfits;
	UPROPERTY(Replicated) int64 Owed = 0;

private:
	UBCEconomySubsystem* GetService() const;
	bool IsLocal() const;
	/** Server. False for a repeated, old or too frequent request. */
	bool Accept(uint32 Request);
	bool AcceptRate();

	FBCCounterView Counter;
	FBCCounterEvent CounterChanged;
	FBCReceiptEvent Receipt;
	int32 Revision = 0;
	uint32 NextRequest = 0;

	// Server
	FBCCounterSession Session;
	uint32 LastRequest = 0;
	int32 NextSession = 0;
	double RateWindow = 0.0;
	int32 RateCount = 0;
	double LastShout = -10.0;
};
