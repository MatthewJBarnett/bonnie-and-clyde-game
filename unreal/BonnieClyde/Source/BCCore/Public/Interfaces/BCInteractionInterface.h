#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "BCInteractionInterface.generated.h"

class AActor;
class APawn;
class APlayerController;

/**
 * Prompts, doors, use points, pickups and carrying, for other modules. docs/unreal/interaction.md has examples.
 * Get the service with UBCInteractionServiceBase::Get(this).
 *
 * Doors and use points ("fixtures") are not actors: every machine reads the same Content/Data/buildings.json, and only what differs from it
 * is replicated. A fixture is named by a number that is the same on all machines running the same build.
 */

/** One thing a person can do here. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCInteractOption
{
	GENERATED_BODY()

	/** What comes back in RunAction or OnInteract. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") FName Action;
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") FText Label;
	/** Seconds the key is held. 0 is a tap. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") float Hold = 0.f;
	/** Why it cannot be done now. Shown greyed out; empty when it can. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") FText Refusal;
	/** Yours to use. Checked on the server like the action. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") int32 Payload = 0;
	/** Centimetres from the person to the thing. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") float Range = 220.f;
	/** Looped on the upper body while holding, played once for a tap. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") FName Clip;
	/** Against the law: shown in red. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") bool bCrime = false;
	/** Lower comes first. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction") int32 Order = 0;
};

/** What a prompt belongs to: an actor or a fixture. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCInteractTarget
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Interaction") TObjectPtr<AActor> Actor = nullptr;
	/** 0 when it is an actor. */
	UPROPERTY() uint32 Fixture = 0;

	bool IsValidTarget() const { return Actor != nullptr || Fixture != 0; }
	bool operator==(const FBCInteractTarget& Other) const { return Actor == Other.Actor && Fixture == Other.Fixture; }
	bool operator!=(const FBCInteractTarget& Other) const { return !(*this == Other); }
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCItemStack
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") FName Item;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") int32 Count = 0;
};

/** What is in a sack. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCBagContents
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") int64 Cents = 0;
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") TArray<FBCItemStack> Items;
	/** Kilograms. */
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") float Weight = 0.f;
	/** The place it was taken from. */
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") FName Source;
	/** The job it belongs to; 0 for none. */
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Items") int32 Job = 0;

	bool IsEmpty() const { return Cents <= 0 && Items.IsEmpty(); }
};

/** A point of use inside or beside a building. */
struct FBCMark
{
	uint32 Id = 0;
	int32 Building = INDEX_NONE;
	/** counter register safe stash loot bed phone wardrobe car fuel alarm box seat work guard stand cover ... */
	FName Kind;
	/** Who stands or sits here. */
	FName Role;
	/** What it is: till, vault, office, flour_tin... */
	FName Item;
	/** Id inside the building, for saved games. */
	FName Name;
	FName Room;
	FName RoomKind;
	/** The spot in front of it, on the floor. */
	FVector Location = FVector::ZeroVector;
	/** The way a person using it faces. */
	float Yaw = 0.f;
};

struct FBCDoorInfo
{
	uint32 Id = 0;
	int32 Building = INDEX_NONE;
	/** front back double inner steel cell vault garage barn dock swing hidden */
	FName Kind;
	FName RoomA;
	FName RoomB;
	/** Middle of the opening, on the floor. */
	FVector Location = FVector::ZeroVector;
	/** Relative to the building. */
	FVector Local = FVector::ZeroVector;
	/** True when the leaf lies along the building's Y axis. */
	bool bAlongY = true;
	float Width = 90.f;
	float Height = 210.f;
	bool bLocked = false;
	bool bMain = false;
	bool bOutside = false;
};

/** One building. */
struct FBCPlace
{
	int32 Index = INDEX_NONE;
	/** The location id for places on the map, else the building id. This is the id to use everywhere. */
	FName Id;
	FName BuildingId;
	/** None when it is not one of the places in locations.json. */
	FName LocationId;
	FString Name;
	/** bank grocery cafe tailor home ... */
	FName Use;
	FName Town;
	FName District;
	FName Owner;
	/** Floor level at the centre, X towards the street. */
	FTransform Transform;
	/** X depth, Y width, half sizes in centimetres. */
	FVector2D HalfSize = FVector2D::ZeroVector;
	float Height = 0.f;
	/** 0 and 24 when it never closes. Close can be smaller than Open. */
	float OpenHour = 0.f;
	float CloseHour = 24.f;
	bool bHasHours = false;
	bool bEnter = false;
	bool bBoarded = false;
	TArray<FBCMark> Marks;
	TArray<FBCDoorInfo> Doors;

	bool IsOpenAt(float Hour) const
	{
		return !bHasHours || (OpenHour <= CloseHour ? Hour >= OpenHour && Hour < CloseHour : Hour >= OpenHour || Hour < CloseHour);
	}
	bool Contains(const FVector& Location, float Margin = 0.f) const
	{
		const FVector P = Transform.InverseTransformPositionNoScale(Location);
		return FMath::Abs(P.X) <= HalfSize.X + Margin && FMath::Abs(P.Y) <= HalfSize.Y + Margin && P.Z > -500.f - Margin && P.Z < Height + 200.f + Margin;
	}
	const FBCDoorInfo* MainDoor() const
	{
		for (const FBCDoorInfo& Door : Doors)
		{
			if (Door.bMain)
			{
				return &Door;
			}
		}
		return Doors.IsEmpty() ? nullptr : &Doors[0];
	}
	/** In front of the main door, or the middle of the building. */
	FVector GetDoorLocation() const { const FBCDoorInfo* Door = MainDoor(); return Door ? Door->Location : Transform.GetLocation(); }
};

/** One of the things within reach that something can be done with. */
struct FBCPromptThing
{
	FBCInteractTarget Target;
	FVector Location = FVector::ZeroVector;
	FText Name;
};

/** What the prompt shows: everything that can be done from here, the likeliest first. Local. */
struct FBCPromptView
{
	/** The first of Things. */
	FBCInteractTarget Target;
	FText Name;
	FVector Location = FVector::ZeroVector;
	/** Never empty while there is a target. The key Interact does the first. Holding it does the rest: at once when that is one, else a list opens. */
	TArray<FBCInteractOption> Options;
	/** Where each of Options is. */
	TArray<FBCPromptThing> Things;
	/** The second of Options has the key EnterVehicle. A car always has it when it is not the first. */
	bool bSecondKey = false;
	/** Real seconds: when that key last did something that is no car. */
	double SecondAt = -10.0;
	/** How many are only there while the key is held. */
	int32 GetRest() const { return FMath::Max(0, Options.Num() - (bSecondKey ? 2 : 1)); }
	/** The label, with the name behind it when something else has the same one. */
	FString GetWords(int32 Index) const
	{
		const FText& Label = Options[Index].Label;
		int32 Same = 0;
		for (const FBCInteractOption& Other : Options)
		{
			Same += Other.Label.EqualTo(Label) ? 1 : 0;
		}
		return Same > 1 && Things.IsValidIndex(Index) && !Things[Index].Name.IsEmpty() ? FString::Printf(TEXT("%s (%s)"), *Label.ToString(), *Things[Index].Name.ToString()) : Label.ToString();
	}
	bool bListOpen = false;
	int32 Selected = 0;
	/** The option being held, or -1. */
	int32 Holding = INDEX_NONE;
	float Progress = 0.f;
};

/** Something near that can be used, or that says why it cannot. Local. */
struct FBCThingView
{
	/** One of the two, as in FBCInteractTarget. */
	TWeakObjectPtr<AActor> Actor;
	uint32 Fixture = 0;
	/** In the world; for an actor from its middle, so that it moves along. */
	FVector Location = FVector::ZeroVector;
	FText Name;
	/** The first thing one can do there. */
	FBCInteractOption First;
	/** Centimetres from the person. */
	double Distance = 0.0;
	/** The key works from here. */
	bool bInReach = false;

	FVector GetPlace() const { return Actor.IsValid() ? Actor->GetActorLocation() + Location : Location; }
};

/** Local player: a line to show, and whether it is bad news. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FBCNoticeEvent, const FText&, bool);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/** Any replicated actor, or one of its components, that people can use. It needs a collision that blocks BCCollision::Interaction. */
class IBCInteractableInterface
{
	GENERATED_BODY()

public:
	/** Any machine. The server asks again before anything happens, so the answer must come from replicated state. */
	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const = 0;
	virtual FText GetInteractName() const { return FText::GetEmpty(); }
	/** Where the prompt floats. Return false to use the middle of the actor. */
	virtual bool GetInteractLocation(FVector& Out) const { return false; }
	/** Server. Message is shown to the player who did it. */
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) = 0;
	/** Server. A hold began or ended (also after success). */
	virtual void OnInteractHold(APawn* By, FName Action, bool bHolding) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCInteractionProviderInterface : public UInterface
{
	GENERATED_BODY()
};

/** Adds things to do to anything: fixtures, people, cars. Register the object on every machine; RunAction runs on the server. */
class IBCInteractionProviderInterface
{
	GENERATED_BODY()

public:
	/** Out already holds the options of others, which may be removed or changed. */
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const = 0;
	/** Return true when the action was yours, whether or not it worked. */
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) = 0;
	virtual void HoldChanged(const FBCInteractTarget& Target, APawn* By, FName Action, bool bHolding) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCBagInterface : public UInterface
{
	GENERATED_BODY()
};

/** A sack, crate or cash box that somebody has to carry. */
class IBCBagInterface
{
	GENERATED_BODY()

public:
	virtual const FBCBagContents& GetBagContents() const = 0;
	/** A person or a car. Null on the ground. */
	virtual AActor* GetBagHolder() const = 0;
	/** Server. Adds to what is in it. */
	virtual void AddToBag(const FBCBagContents& More) = 0;
	/** Server. Empties and removes it. Works once: the second caller gets false, so the money cannot be paid twice. */
	virtual bool TakeBag(FBCBagContents& Out) = 0;
	/** Server. */
	virtual void DropBag(const FVector& Velocity) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCPromptInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the local player controller, for the HUD. */
class IBCPromptInterface
{
	GENERATED_BODY()

public:
	virtual const FBCPromptView& GetPrompt() const = 0;
	virtual FBCNoticeEvent& OnNotice() = 0;
	/** Everything in view and not behind a wall within Radius that can be used, the best first. Not cheap: a few times a second. */
	virtual void FindThings(double Radius, TArray<FBCThingView>& Out) const = 0;
	/** Picks a line of the open list, for a mouse. */
	virtual void ChooseOption(int32 Index) = 0;
	/** What the person carries. */
	virtual void GetCarried(TArray<AActor*>& Out) const = 0;
	/** Asks the server to put down (or throw) the last thing picked up. */
	virtual void RequestDrop(bool bThrow) = 0;
	/** The key for everything went down while a page was closing and nobody heard it: as if it went down now. False: nothing is in front of the player yet, ask again. */
	virtual bool PressLate(bool bStillDown) { return true; }
	/** That key has been let go. */
	virtual void ReleaseLate() {}
};

UCLASS(Abstract)
class BCCORE_API UBCInteractionServiceBase : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBCInteractionServiceBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UBCInteractionServiceBase>() : nullptr;
	}

	// ---- Buildings. Any machine. Pointers stay valid as long as the world.
	virtual const TArray<FBCPlace>& GetPlaces() const PURE_VIRTUAL(UBCInteractionServiceBase::GetPlaces, static const TArray<FBCPlace> None; return None;);
	/** By place id or building id. */
	virtual const FBCPlace* FindPlace(FName Id) const PURE_VIRTUAL(UBCInteractionServiceBase::FindPlace, return nullptr;);
	virtual const FBCPlace* FindPlaceAt(const FVector& Location, float Margin) const PURE_VIRTUAL(UBCInteractionServiceBase::FindPlaceAt, return nullptr;);
	virtual void GetPlacesNear(const FVector& Location, float Radius, TArray<const FBCPlace*>& Out) const PURE_VIRTUAL(UBCInteractionServiceBase::GetPlacesNear, );
	virtual const FBCMark* FindMark(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::FindMark, return nullptr;);
	virtual const FBCDoorInfo* FindDoor(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::FindDoor, return nullptr;);

	/** Any machine. Eight bits that belong to whoever gives the mark its meaning. 0 to begin with. */
	virtual uint8 GetMarkBits(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::GetMarkBits, return 0;);
	/** Server. */
	virtual void SetMarkBits(uint32 Fixture, uint8 Bits) PURE_VIRTUAL(UBCInteractionServiceBase::SetMarkBits, );

	/** Customer stands at a counter and Clerk behind it, bars or not: they can talk, and be threatened. Any machine. */
	virtual bool IsAcrossCounter(const FVector& Customer, const FVector& Clerk) const { return false; }

	// ---- Doors
	virtual bool IsDoorOpen(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::IsDoorOpen, return false;);
	/** Also true for the street door of a shop after hours. */
	virtual bool IsDoorLocked(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::IsDoorLocked, return false;);
	virtual bool IsDoorBroken(uint32 Fixture) const PURE_VIRTUAL(UBCInteractionServiceBase::IsDoorBroken, return false;);
	/** Server. Opens away from By. Opening also unlocks. */
	virtual void SetDoorOpen(uint32 Fixture, bool bOpen, const AActor* By) PURE_VIRTUAL(UBCInteractionServiceBase::SetDoorOpen, );
	/** Server. Closes it first when locking. */
	virtual void SetDoorLocked(uint32 Fixture, bool bLocked) PURE_VIRTUAL(UBCInteractionServiceBase::SetDoorLocked, );
	/** Server. Off its lock for good. */
	virtual void BreakDoor(uint32 Fixture, const AActor* By) PURE_VIRTUAL(UBCInteractionServiceBase::BreakDoor, );

	// ---- Prompts
	virtual void RegisterProvider(UObject* Provider) PURE_VIRTUAL(UBCInteractionServiceBase::RegisterProvider, );
	virtual void UnregisterProvider(UObject* Provider) PURE_VIRTUAL(UBCInteractionServiceBase::UnregisterProvider, );
	/** Server. A prompt without a thing, for missions. Using it raises BC.Event.Interaction.Used with Name = Id and Target = the actor. Destroy the actor to remove it. */
	virtual AActor* SpawnPrompt(FName Id, const FText& Label, const FVector& Location, float HoldSeconds, float Range, AActor* AttachTo) PURE_VIRTUAL(UBCInteractionServiceBase::SpawnPrompt, return nullptr;);

	// ---- Things. Server
	/** Holder may be a person, a car or null. The result implements IBCBagInterface. */
	virtual AActor* SpawnBag(const FBCBagContents& Contents, const FVector& Location, AActor* Holder) PURE_VIRTUAL(UBCInteractionServiceBase::SpawnBag, return nullptr;);
	/** Something small that goes into the pocket: an item, a gun (Count = rounds) or, with Item none, money in cents. Id is reported when it is taken. */
	virtual AActor* SpawnPickup(FName Id, FName Item, int32 Count, const FVector& Location, const FText& Label) PURE_VIRTUAL(UBCInteractionServiceBase::SpawnPickup, return nullptr;);
	/** Money that is in the right hand of Thrower now, leaves it a third of a second later and flies in an arc to Landing. */
	virtual AActor* SpawnThrownMoney(AActor* Thrower, int32 Cents, const FVector& Landing, const FText& Label) { return SpawnPickup(NAME_None, NAME_None, Cents, Landing, Label); }

	// ---- Carrying. Any machine unless it says otherwise
	virtual void GetCarried(const AActor* Holder, TArray<AActor*>& Out) const PURE_VIRTUAL(UBCInteractionServiceBase::GetCarried, );
	virtual void GetBags(TArray<AActor*>& Out) const PURE_VIRTUAL(UBCInteractionServiceBase::GetBags, );
	/** Kilograms this person can carry in sacks. */
	virtual float GetCapacity(const APawn* Pawn) const PURE_VIRTUAL(UBCInteractionServiceBase::GetCapacity, return 0.f;);
	/** Server. */
	virtual void DropEverything(AActor* Holder) PURE_VIRTUAL(UBCInteractionServiceBase::DropEverything, );
	/** Server. Takes a helpless person onto the shoulder; null puts them down. */
	virtual bool CarryPerson(APawn* Carrier, APawn* Person) PURE_VIRTUAL(UBCInteractionServiceBase::CarryPerson, return false;);

	/** Server. A line for one player. */
	virtual void Notify(const APawn* Pawn, const FText& Text, bool bBad) PURE_VIRTUAL(UBCInteractionServiceBase::Notify, );
};

namespace BCInteract
{
	/** The interface on the actor or on the first component that has it. */
	template <class TInterface>
	TInterface* Find(AActor* Actor)
	{
		if (!IsValid(Actor))
		{
			return nullptr;
		}
		if (TInterface* Direct = Cast<TInterface>(Actor))
		{
			return Direct;
		}
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (TInterface* Found = Cast<TInterface>(Component))
			{
				return Found;
			}
		}
		return nullptr;
	}
}
