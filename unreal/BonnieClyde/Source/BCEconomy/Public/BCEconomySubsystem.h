#pragma once

#include "BCTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "GameplayTagContainer.h"
#include "BCEconomySubsystem.generated.h"

class ABCPlayerState;
class FJsonObject;
class UBCEconomyStateComponent;
class UBCRobberySubsystem;
class UBCWalletComponent;
struct FBCCounterSession;
struct FBCDatedEvent;
struct FBCHideout;
struct FBCItemDef;
struct FBCTakeProfile;
struct FBCTrade;

BCECONOMY_API DECLARE_LOG_CATEGORY_EXTERN(LogBCEconomy, Log, All);

/** One entry of a job's share-out. Kept after the robbery, because sacks may be opened days later. */
struct FBCShare
{
	/** Shares belong to characters: no two players have the same one, and it survives a reconnection. */
	FName CastId;
	int32 Percent = 0;
};

/** What lies in the stash of a hideout. Shared by the crew. Server only; whoever opens it is sent the list. */
struct FBCStash
{
	int64 Cents = 0;
	/** Day the rent is due again; 0 when nothing is owed for the place. */
	int32 PaidUntil = 0;
	/** Rent of weeks spent in bed that nobody could pay. */
	int64 RentOwed = 0;
	TArray<FBCItemStack> Items;
	TArray<FBCLoadoutEntry> Guns;
	TArray<FBCVehicleRecord> Cars;
};

/**
 * Shops, pockets, hideouts and sharing out. On clients it only offers prompts; all changes happen on the server, in one call each: checked
 * completely, then done completely. Nothing waits for an answer in between, so a lost connection cannot leave half a deal or copy anything.
 */
UCLASS()
class BCECONOMY_API UBCEconomySubsystem : public UTickableWorldSubsystem, public IBCInteractionProviderInterface
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- IBCInteractionProviderInterface
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	bool IsServer() const;
	UBCEconomyStateComponent* GetState() const;
	UBCRobberySubsystem* GetRobbery() const;
	UBCInteractionServiceBase* GetThings() const;
	double GetGameHours() const;
	/** Server: lies down where they are, as in a rented bed. For BC.Sleep and the endurance test. */
	void SleepHere(const APawn* Person);
	static UBCWalletComponent* WalletOf(const AActor* PawnOrPlayer);
	/** The person of a player, also while they sit in a car. */
	static APawn* PersonOf(const APlayerState* Player);
	/** Null for people the computer plays. */
	static ABCPlayerState* PlayerOf(const AActor* PawnOrPlayer);
	static FName CastOf(const AActor* PawnOrPlayer);
	static float Style(const APawn* Pawn, const TCHAR* Key);
	void Raise(const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount) const;

	// ---- Any machine
	bool IsPlaceOpen(const FBCPlace& Place) const;
	/** Price factor of a place for this player. */
	float GetPriceFactor(const FBCPlace& Place, const APawn* By) const;
	/** What the season, the weather and Washington do to the price of this at this place today. Item may be null for services. */
	float GetEventFactor(const FBCPlace& Place, const FBCItemDef* Item) const;
	/** Factor on what they pay here today; 0 when they no longer take this. */
	float GetBuyFactor(const FBCPlace& Place, FName Item) const;
	bool IsHideout(FName Place) const;
	/** 0 Sunday to 6. */
	int32 GetWeekday() const;
	int32 GetToday() const;
	bool IsPayday(const FBCTakeProfile& Profile) const;
	/** The story has given it to the crew. */
	bool IsHideoutFree(const FBCHideout& House) const;

	// ---- Server: pockets
	/** Items, guns and thrown weapons. False when it does not fit. */
	bool Give(ABCPlayerState* Player, FName Item, int32 Count);
	bool TakeFrom(ABCPlayerState* Player, FName Item, int32 Count);
	int32 Count(const ABCPlayerState* Player, FName Item) const;
	bool UseItem(UBCWalletComponent& Wallet, FName Item, FString& OutText);
	bool HandOver(UBCWalletComponent& From, APlayerState* To, FName Item, int32 Count, FString& OutText);
	bool HandMoney(UBCWalletComponent& From, APlayerState* To, int64 Cents, FString& OutText);

	// ---- Server: counters
	void BuildCounter(const UBCWalletComponent& Wallet, const FBCCounterSession& Session, FBCCounterView& Out) const;
	bool RunRow(UBCWalletComponent& Wallet, const FBCCounterRow& Row, int32 Count, FString& OutText, int64& OutCents);
	/** Everybody who looks at this counter gets it anew. */
	void RefreshPlace(FName Place);
	void OpenCounter(APawn* By, FName Kind, FName Place, const FVector& Location, AActor* Person);

	// ---- Server: jobs and shares
	int32 NewJob(const TArray<FBCShare>& Shares);
	void SetJobShares(int32 Job, const TArray<FBCShare>& Shares);
	/** Opens a sack and pays everybody their part, also those who are away. */
	bool SplitBag(AActor* Bag, APawn* By, FString& OutText);
	int64 ShareSacks(FName Place, const TArray<APlayerState*>& Crew);
	void Pay(FName CastId, int64 Cents, const FString& Why);

	void GiveSafehouse(FName Place);
	/** Sets the bits of a mark until some days have passed. Saved. */
	void UseMark(uint32 Fixture, uint8 Bits, float Days);
	void ClaimStaff(FName Place) { ClaimedStaff.Add(Place); }
	int64 GetHiddenMoney() const;
	bool TakeHiddenMoney(int64 Cents);

	// ---- Save
	void WriteTo(FJsonObject& Root) const;
	void ReadFrom(const FJsonObject& Root);
	void WritePlayer(const ABCPlayerState& Player, FJsonObject& Root) const;
	void ReadPlayer(ABCPlayerState& Player, const FJsonObject& Root);

private:
	struct FShelfState
	{
		int32 Day = -1;
		TMap<FName, int32> Sold;
		/** Cents paid out today, by line of what they buy. */
		TMap<int32, int64> Spent;
	};
	struct FListener
	{
		FGameplayTag Tag;
		FDelegateHandle Handle;
	};

	void Listen(const TCHAR* Tag, void (UBCEconomySubsystem::*Function)(const FBCEvent&));
	void OnRespawned(const FBCEvent& Event);
	void OnDamage(const FBCEvent& Event);
	void OnDay(const FBCEvent& Event);
	void OnUnlocked(const FBCEvent& Event);
	void OnCarStolen(const FBCEvent& Event);
	void OnMissionEnded(const FBCEvent& Event);
	void ServerPlayers();
	void ServerStaff();
	void ServerSleep();
	/** bGood: it heals and calms. Not when they have slept a short while ago. */
	void Wake(UBCWalletComponent& Wallet, bool bRested, bool bGood);
	/** The clock is being moved by people in bed. */
	bool bResting = false;
	void Sleep(UBCWalletComponent& Wallet, FName Place);
	bool IsBusinessMark(const FBCMark& Mark, const FBCPlace& Place) const;
	const FBCPlace* PlaceOfMark(int32 Building) const;
	void LendPockets();
	void CollectRent();
	/** Once a day: does the law look into one of the hideouts? */
	void PlanRaid();
	/** Whether the town around this person has heard that they are wanted. */
	bool IsKnownHere(const AActor* Person) const;
	void TickRaid();
	/** Nobody is at home. They take what they find. */
	void SearchHideout(FName Place);
	/** Film, negatives and prints go to the nearest station with the men who searched. Stash: null when it was not found. */
	void TakePictures(class IBCFilmInterface& Film, const FBCPlace& Place, FBCStash* Stash) const;
	void TellEverybody(const FString& Text, bool bUrgent) const;
	/** Is it that time, and does it count at this place? bOther: only its weather is missing. */
	bool IsEventOn(const FBCDatedEvent& Event, const FBCPlace& Place, bool& bOther) const;
	/** Piano, telephone. */
	bool UseHouse(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, FName What, FString& OutText);

	// Prompts
	void AddMarkOptions(const FBCMark& Mark, const FBCPlace& Place, const APawn* By, TArray<FBCInteractOption>& Out) const;
	void AddDoorOptions(const FBCDoorInfo& Door, const FBCPlace& Place, const APawn* By, TArray<FBCInteractOption>& Out) const;
	void AddActorOptions(AActor* Actor, const APawn* By, TArray<FBCInteractOption>& Out) const;
	bool RunMark(const FBCMark& Mark, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage);
	bool RunDoor(const FBCDoorInfo& Door, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage);
	bool RunActor(AActor* Actor, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage);
	void SearchMark(const FBCMark& Mark, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage);
	bool PickLock(const FBCDoorInfo& Door, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage);

	// Counters
	void ShopRows(const FBCPlace& Place, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const;
	void HideoutRows(const FBCPlace& Place, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const;
	void GiftRows(const UBCWalletComponent& Wallet, const APawn* By, const AActor* Person, TArray<FBCCounterRow>& Out) const;
	void GoodsRows(const FBCPlace& Place, const FBCTrade& Trade, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const;
	/** The best line of a shop for this item: index, or -1. */
	int32 FindBuyer(const FBCTrade& Trade, FName Item) const;
	/** Cents a line still has today; negative for no limit. */
	int64 GetCashLeft(FName Place, const FBCTrade& Trade, int32 Line) const;
	bool RunShopRow(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents);
	bool RunHideoutRow(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents);
	bool RunGiftRow(UBCWalletComponent& Wallet, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents);
	/** The nearest car nobody else sits in, or null. */
	APawn* FindCar(const FVector& Near, float Radius, const APawn* By) const;
	/** Why this car is not By's to sell, paint or hide: a friend who is here drove it last. Empty when it is. */
	FString GetOtherDriver(const APawn* Vehicle, const APawn* By) const;
	int32 GetStock(FName Place, FName Item, int32 Full) const;
	float GetPocketLimit(const APawn* By) const;
	void StoreCar(UBCWalletComponent& Wallet, FName Place, APawn* By, bool& bOutWorked, FString& OutText);
	void TakeCar(UBCWalletComponent& Wallet, FName Place, APawn* By, int32 Index, bool& bOutWorked, FString& OutText);
	int32 GetGarageSize(FName Place) const;

	TArray<FListener> Listeners;
	TMap<FName, FShelfState> Shelves;
	TMap<FName, FBCStash> Stashes;
	TMap<int32, TArray<FBCShare>> Jobs;
	/** Cents that wait for somebody who is not here. */
	TMap<FName, int64> OwedTo;
	int32 LastJob = 0;
	/** Drawers and safes that are not as they were, and the day on which they are again. */
	TMap<uint32, int32> Used;
	TSet<FName> ClaimedStaff;
	/** World time until which nobody new is put into a place. */
	TMap<FName, double> StaffedUntil;
	FRandomStream Random;

	float PlayersIn = 0.f;
	float StaffIn = 2.f;
	bool bLent = false;

	/** The hideout they are on the way to, and the world time at which they are there. */
	FName RaidPlace;
	double RaidAt = 0.0;
	/** A raid met somebody at home. As soon as they have gone the house is searched, unless they hold it. */
	FName SearchPlace;
	double SearchAt = 0.0;
	double SearchUntil = 0.0;
	void FollowRaid();
	void SpoilFood();
	/** The day on which it was last looked at: a week in hiding is one new day, and seven for a sandwich. */
	int32 SpoiledOn = INDEX_NONE;

	// ---- Trunks (BCEconomyTrunks.cpp). What lies in a car follows from its plate, so it is the same whoever looks, and is there once.
	bool IsAtTrunk(const AActor* Car, const APawn* By) const;
	/** Who drives such a car: a line about them, and what they have in the back. */
	void DescribeOwner(const AActor* Car, FString& OutLine, TArray<FName>& OutThings) const;
	bool SearchTrunk(AActor* Car, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage);
	TArray<FString> TrunksSeen;

	// ---- On the book: place, then cast id to cents.
	int32 GetOwedAt(FName Place, FName CastId) const;
	int32 GetBookLeft(const FBCPlace& Place, const FBCTrade& Trade, const ABCPlayerState* Player) const;
	int32 GetShelfPrice(const FBCPlace& Place, const FBCTrade& Trade, FName Item, const APawn* By) const;
	TMap<FName, TMap<FName, int32>> Books;

public:
	// ---- The owners of a place that calls no police. They want sixty cents on the dollar, for three weeks.
	void AngerOwners(int64 Cents);
	int64 GetOwnersDue() const { return OwnersDue; }

private:
	/** Takes what is due from those who have it. */
	void SettleOwners();
	int64 OwnersDue = 0;
	int32 OwnersUntil = 0;
	/** Whoever went out by the back, and until when nobody has seen it. */
	TArray<TWeakObjectPtr<const APlayerState>> OutBack;
	double OutBackUntil = 0.0;
	/** Cents given to each cause so far. */
	TMap<FName, int32> Given;
	/** The day on which somebody last played in each house. */
	TMap<FName, int32> Played;
};
