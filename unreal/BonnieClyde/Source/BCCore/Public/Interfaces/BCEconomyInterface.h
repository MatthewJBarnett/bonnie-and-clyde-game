#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCInteractionInterface.h"
#include "UObject/Interface.h"
#include "BCEconomyInterface.generated.h"

class AActor;
class APawn;

/** Money, things, robberies and the shared plan, for other modules. docs/unreal/economy.md has examples. All money is in cents. */

UENUM(BlueprintType)
enum class EBCItemKind : uint8 { Food, Drink, Medical, Tool, Wear, Gift, Valuable, Part, Weapon, Story };

/** Everything known about an item. The same table on every machine. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCItemInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Text;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCItemKind Kind = EBCItemKind::Story;
	/** Cents: over the counter, and what a fence starts from. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Price = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Sell = 0;
	/** Kilograms. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") float Weight = 0.2f;
};

UENUM(BlueprintType)
enum class EBCRobberyMode : uint8
{
	HoldUp,
	/** After hours. */
	Burglary,
	/** Posing as somebody the manager wants to please. */
	Con
};

UENUM(BlueprintType)
enum class EBCRobberyPhase : uint8 { Inside, Getaway, Over };

UENUM(BlueprintType)
enum class EBCAlarm : uint8
{
	None,
	/** A button under the counter. The crew does not hear it. */
	Silent,
	Bell,
	/** Shots, screams, dynamite. */
	Heard,
	/** Places that never call the police call friends instead. */
	Owners
};

UENUM(BlueprintType)
enum class EBCSafeState : uint8 { None, Locked, TimeLocked, Fuse, Open, Empty };

UENUM(BlueprintType)
enum class EBCHeistRole : uint8 { None, Driver, Vault, Crowd, Door, Lookout, Fixer };

/** Things learned by looking around a bank as a customer. Bits. */
namespace BCHeistFact
{
	constexpr uint8 Guards = 1;
	constexpr uint8 Safe = 2;
	constexpr uint8 Hours = 4;
	constexpr uint8 BackDoor = 8;
	constexpr uint8 PhoneLine = 16;
	constexpr uint8 Manager = 32;
	/** Somebody on the staff remembers a face that looked around too long. */
	constexpr uint8 Wary = 128;
}

/** Preparations. Bits. */
namespace BCHeistSetup
{
	constexpr uint8 FastCar = 1;
	constexpr uint8 HiddenCar = 2;
	constexpr uint8 PhoneLine = 4;
	constexpr uint8 Dynamite = 8;
	constexpr uint8 Bribe = 16;
	constexpr uint8 Disguise = 32;
	constexpr int32 Count = 6;
}

USTRUCT(BlueprintType)
struct BCCORE_API FBCHeistMember
{
	GENERATED_BODY()

	/** Null while somebody's connection is down; their share is kept. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TObjectPtr<APlayerState> Player = nullptr;
	/** Who they play. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName CastId;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCHeistRole Role = EBCHeistRole::None;
	/** Per cent. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Share = 0;
	/** Agrees with the plan as it stands. Any change of roles or shares takes this back for everybody. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") bool bAgreed = false;
	/** Server. Arrested or shot since they were last in the place. */
	bool bFell = false;
};

/** The plan on the table. One for the whole game: everybody who joins sees it and may take part. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCHeistPlan
{
	GENERATED_BODY()

	/** None when there is no plan. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Place;
	/** BCHeistSetup bits: what the crew decided to do, and what is ready. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Chosen = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Done = 0;
	/** How many preparations there is time for. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Slots = 2;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TObjectPtr<AActor> FastCar = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TObjectPtr<AActor> HiddenCar = nullptr;
	/** For the map, also when the car is too far away to be loaded. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FVector_NetQuantize HiddenCarAt = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TArray<FBCHeistMember> Crew;
};

/** Something at a robbery that somebody of the crew should do now: task:<id> of shops.json, and the person or the fixture it is about. */
USTRUCT()
struct BCCORE_API FBCRobberyTaskView
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() TObjectPtr<AActor> Who = nullptr;
	UPROPERTY() uint32 Mark = 0;
};

/** One robbery that is going on. Everything the HUD needs; late joiners get it whole. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCRobberyView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCRobberyMode Mode = EBCRobberyMode::HoldUp;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCRobberyPhase Phase = EBCRobberyPhase::Inside;
	/** What the crew knows: a silent alarm shows as None. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCAlarm Alarm = EBCAlarm::None;
	/** Server time the first cars are expected, when the crew can guess it. 0 when not. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") float LawAt = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") EBCSafeState Safe = EBCSafeState::None;
	/** Server time at which the fuse or the time lock ends. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") float SafeAt = 0.f;
	/** 0 to 100, everybody in the room together. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Fear = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Drawers = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 DrawersLeft = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Loads = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 LoadsLeft = 0;
	/** People on the floor, people who may do something stupid, people who fight. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Quiet = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Restless = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") uint8 Fighting = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") bool bLineCut = false;
	/** The mortgage books have not been burnt yet. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") bool bBooks = false;
	/** What is different about this hold-up while it waits for an answer: twist:<id> of shops.json, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Twist;
	/** Somebody of the crew has closed the door and turned the sign. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") bool bDoorShut = false;
	/** What the first drawer is called when it is not a drawer. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Till;
	/** Cents taken so far. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int64 Taken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TArray<FBCHeistMember> Crew;
	/** For friends who have their hands free. Never when somebody robs a place alone. */
	UPROPERTY() TArray<FBCRobberyTaskView> Tasks;
	/** A car outside has its engine running. */
	UPROPERTY() bool bCarReady = false;
};

/** What the world remembers about a place. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCPlaceNote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") FName Place;
	/** BCHeistFact bits. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") uint8 Facts = 0;
	/** 0 trusting to 3: a second guard, higher prices, a harder safe. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") uint8 Level = 0;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") uint8 TimesRobbed = 0;
	/** Hours since the start of the game (ABCGameState::GetTotalHours): nothing worth taking until then. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") float ClosedUntil = 0.f;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") float LastRobbed = -1.f;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") bool bBooksBurnt = false;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCSafehouse
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") FName Place;
	/** Bits in the order of the upgrade list: beds, medicine, false floor, bench, garage, lookout, radio, pantry. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") int32 Upgrades = 0;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Economy") uint8 Cars = 0;
};

/** One line of a counter: something to buy, sell, do or decide. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCounterRow
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Id;
	/** Rows with the same tab belong together. The tabs appear in the order they are first used. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Tab;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Text;
	/** Item, weapon, outfit or car model for the picture. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Picture;
	/** Cents for one. Positive costs, negative pays you. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Price = 0;
	/** How many there are; -1 for no limit. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Stock = -1;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Owned = 0;
	/** Empty when it can be done. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Refusal;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") bool bCrime = false;
};

/** A shop, fence, doctor, stash, garage, wardrobe, gift or planning table: all are lists of rows, so one screen shows them all. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCounterView
{
	GENERATED_BODY()

	/** 0 when nothing is open. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") int32 Session = 0;
	/** shop safehouse gift plan */
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Kind;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Title;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Speaker;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") FString Line;
	UPROPERTY(BlueprintReadOnly, Category = "Economy") TArray<FBCCounterRow> Rows;
};

/** Local: the counter changed or closed. */
DECLARE_MULTICAST_DELEGATE(FBCCounterEvent);
/** Local: how a request ended. Row, worked, what to say, change of money in cents. */
DECLARE_MULTICAST_DELEGATE_FourParams(FBCReceiptEvent, FName, bool, const FString&, int64);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCWalletInterface : public UInterface
{
	GENERATED_BODY()
};

/** On every player state. Reading is right for the owner and the server; requests are for the owner. */
class IBCWalletInterface
{
	GENERATED_BODY()

public:
	static IBCWalletInterface* Get(const APlayerState* Player)
	{
		return Player ? Cast<IBCWalletInterface>(Player->FindComponentByInterface(UBCWalletInterface::StaticClass())) : nullptr;
	}

	virtual const TArray<FBCItemStack>& GetItems() const = 0;
	virtual int32 CountItem(FName Item) const = 0;
	virtual const TArray<FName>& GetOutfits() const = 0;
	/** Shares that wait for this player, cents. */
	virtual int64 GetOwed() const = 0;

	virtual const FBCCounterView& GetCounter() const = 0;
	virtual FBCCounterEvent& OnCounterChanged() = 0;
	virtual FBCReceiptEvent& OnReceipt() = 0;
	/** Does a row of the open counter Count times. */
	virtual void RequestDeal(FName Row, int32 Count) = 0;
	virtual void RequestCloseCounter() = 0;
	/** The planning table, from anywhere. */
	virtual void RequestOpenPlan() = 0;
	/** Eats, drinks, bandages, puts on. */
	virtual void RequestUseItem(FName Item) = 0;
	/** "On the floor!" */
	virtual void RequestShout() = 0;
	/** Gives some to the player nearby. */
	virtual void RequestHandOver(APlayerState* To, FName Item, int32 Count) = 0;
	/** Cents to the player nearby. */
	virtual void RequestHandMoney(APlayerState* To, int64 Cents) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCEconomyInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state. */
class IBCEconomyInterface
{
	GENERATED_BODY()

public:
	static IBCEconomyInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCEconomyInterface>(State->FindComponentByInterface(UBCEconomyInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	virtual const TArray<FBCRobberyView>& GetRobberies() const = 0;
	virtual const FBCHeistPlan& GetPlan() const = 0;
	virtual const TArray<FBCPlaceNote>& GetPlaceNotes() const = 0;
	virtual const TArray<FBCSafehouse>& GetSafehouses() const = 0;
	/** False for an unknown id; Out then has a readable name made from the id. */
	virtual bool GetItemInfo(FName Item, FBCItemInfo& Out) const = 0;

	// ---- Server
	/** Items, guns (Count = rounds) and thrown weapons. Unknown ids are story items. */
	virtual bool GiveItem(APlayerState* Player, FName Item, int32 Count) = 0;
	virtual bool TakeItem(APlayerState* Player, FName Item, int32 Count) = 0;
	virtual int32 CountItem(const APlayerState* Player, FName Item) const = 0;
	virtual void GiveOutfit(APlayerState* Player, FName Outfit) = 0;
	virtual void GiveSafehouse(FName Place) = 0;

	/** Starts a robbery whatever the hour. MinimumCents makes it worth at least that much, for missions. Returns its id, or 0. Ends with BC.Event.Robbery.Done. */
	virtual int32 StartRobbery(FName Place, APawn* By, EBCRobberyMode Mode, int64 MinimumCents) = 0;
	virtual void AbortRobbery(int32 Id) = 0;
	/**
	 * The robbery here, the next one or the one that is going on, pays at least this much and ignores the opening hours. 0 takes it back.
	 * bInDrawers: all of it lies in the drawers and there is nothing to open. Till: what the first drawer is called, such as "Take the lunch pail"; empty for a drawer.
	 */
	virtual void PrepareRobbery(FName Place, int64 MinimumCents, bool bInDrawers = false, const FString& Till = FString()) = 0;
	/** A mission begins, or begins again: whatever was taken here is back, sacks from here are gone, and nobody remembers. */
	virtual void ResetRobbery(FName Place) = 0;
	/** People made by somebody else work here: none are added. */
	virtual void ClaimStaff(FName Place) = 0;
	/** Server: the money in all hideouts together, which belongs to the crew, and taking some of it. False when there is not enough: then nothing is taken. */
	virtual int64 GetHiddenMoney() const { return 0; }
	virtual bool TakeHiddenMoney(int64 Cents) { return false; }
	/**
	 * Server. The job is over: every sack from this place that one of the crew carries or has within 100 metres is opened, and everybody gets their part.
	 * Whoever of the crew never went inside (the one at the wheel) gets one as well. Returns how much was shared out.
	 */
	virtual int64 ShareSacks(FName Place, const TArray<APlayerState*>& Crew) { return 0; }
};
