#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Engine/NetSerialization.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCLifeInterface.h"
#include "UObject/Interface.h"
#include "BCLegendInterface.generated.h"

/**
 * THE LEGEND: who people believe you are. It grows out of word that has reached them (BCWordInterface.h), and it may be wrong. Rules: docs/LEGEND.md.
 * What really happened is in BCRecordInterface.h.
 */

UENUM(BlueprintType)
enum class EBCLegendKind : uint8
{
	/** Neither help nor danger. */
	Nobody,
	/** They tell of somebody, but there is no name and no face. */
	Ghost,
	Famous,
	Hero,
	Butcher
};

/** What people believe of one member, or of the whole gang (Id "gang"). Never show the numbers: show what people do. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendStanding
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Id;
	/** 0 to 100, how much they talk. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") uint8 Name = 0;
	/** -100 butcher to 100 hero. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Heart = 0;
	/** 0 to 100, how many would know them on sight. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") uint8 Face = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") EBCLegendKind Kind = EBCLegendKind::Nobody;
	/** A clear picture is going round. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") bool bPhoto = false;

	bool operator==(const FBCLegendStanding& Other) const { return Id == Other.Id && Name == Other.Name && Heart == Other.Heart && Face == Other.Face && Kind == Other.Kind && bPhoto == Other.bPhoto; }
};

/** One story on its way. The words are made on each machine, from src/content/legend. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendTale
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Id = 0;
	/** bank store killing mercy gift escape fire arrest */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Group;
	/** Who they think it was; the first is said to have done it. Empty: nobody knows. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") TArray<FName> Names;
	/** Somebody outside the crew whom they name instead, right or wrong. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FString Suspect;
	/** Nobody of the crew had anything to do with it. With Names all the same, they are blamed for what others did. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") bool bOthers = false;
	/** Everybody is sure that it was the Satterlees. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") bool bRivals = false;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Town;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FString Victim;
	/** How it was done, and how they say it was done away from there. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName How;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Told;
	/** 0 seen, 1 printed, 2 at the barber's, 3 a county further on, 4 sung. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") uint8 Stage = 0;
	/** 0 plain, 1 kind, 2 cruel. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") uint8 Twist = 0;
	/** Cents as told now, and how many people did it, as told now. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Amount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") uint8 Count = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") float Hours = 0.f;

	bool operator==(const FBCLegendTale& Other) const
	{
		return Id == Other.Id && Names == Other.Names && Suspect == Other.Suspect && bOthers == Other.bOthers && Stage == Other.Stage && Twist == Other.Twist && Told == Other.Told && How == Other.How && Amount == Other.Amount && bRivals == Other.bRivals && Victim == Other.Victim;
	}
};

/** What really happened, counted, so that it can be laid beside the legend. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendTruth
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Robberies = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 TakenCents = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 GivenCents = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Spared = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Killed = 0;

	bool operator==(const FBCLegendTruth& Other) const { return Id == Other.Id && Robberies == Other.Robberies && TakenCents == Other.TakenCents && GivenCents == Other.GivenCents && Spared == Other.Spared && Killed == Other.Killed; }
};

/** Somebody who is dead because of the crew. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendDead
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Legend") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Day = 0;
	/** Money has been sent to the family. Once. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") bool bSent = false;

	bool operator==(const FBCLegendDead& Other) const { return Name == Other.Name && Day == Other.Day && bSent == Other.bSent; }
};

/** One Last Look: a robbery through the eyes of somebody who saw it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Legend") FVector_NetQuantize Eye = FVector::ZeroVector;
	/** Where the crew stood at that moment. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") TArray<FVector_NetQuantize> Crew;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FString Who;
	/** name face plate car coat mask voice kind dead nothing */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Clue;
	/** Car model, plate or outfit that belongs to the clue. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Detail;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCLegendLook
{
	GENERATED_BODY()

	/** 0: there is nothing to look back at. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Legend") float Hours = 0.f;
	/** At most four, the worst last. */
	UPROPERTY(BlueprintReadOnly, Category = "Legend") TArray<FBCLegendView> Views;
};

DECLARE_MULTICAST_DELEGATE(FBCLegendChanged);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLegendInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state, implemented by BCLife. Readers work on every machine, for late joiners too. */
class IBCLegendInterface
{
	GENERATED_BODY()

public:
	static IBCLegendInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCLegendInterface>(State->FindComponentByInterface(UBCLegendInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	/** One member, or "gang". An unknown id gets the standing of nobody. */
	virtual FBCLegendStanding GetStanding(FName Id) const = 0;
	/** What a stranger goes by when they see this member: half their own name, half the gang's. */
	virtual FBCLegendStanding GetReputation(FName CastId) const = 0;
	virtual const TArray<FBCLegendTale>& GetTales() const = 0;
	virtual const TArray<FBCLegendTruth>& GetTruth() const = 0;
	virtual const TArray<FBCLegendDead>& GetDead() const = 0;
	virtual const FBCLegendLook& GetLook() const = 0;
	/** 0 to 1 each, for IBCAIService::SetPublicMood: how well known the gang is, and how well liked (half is the middle). */
	virtual void GetPublicMood(float& OutFame, float& OutSympathy) const = 0;
	/** For people behind a counter who recognise somebody. Fear in points of 100, negative when they are calmer than usual; Fight 0 to 0.35, how much sooner somebody with a gun uses it. */
	virtual void GetNerves(FName CastId, float& OutFear, float& OutFight) const = 0;
	/** 0 to 1: chance that a stranger places the face, without a mask. */
	virtual float GetFaceKnown(FName CastId) const = 0;
	/** Something a stranger says who knows the name. Empty for nobody. The same Seed gives the same line. */
	virtual FString GetGreeting(FName CastId, int32 Seed) const = 0;
	/** How a story sounds in this town, empty when nobody tells any. */
	virtual FString GetRumour(FName Town, int32 Seed) const = 0;
	/** The song about the gang: verses of four lines. Empty until something has been worth singing about. */
	virtual void GetBallad(TArray<FString>& OutVerses) const = 0;
	/** A skipping rhyme, for a wall or the sound of a yard. No child is ever shown. */
	virtual FString GetRhyme() const = 0;
	virtual FString GetPosterText(FName CastId, int32 BountyDollars) const = 0;
	/** A card for a shop window, or empty. */
	virtual FString GetSignText(int32 Seed) const = 0;
	virtual FBCLegendChanged& OnLegendChanged() = 0;

	// ---- Server
	/** A clear photograph of them is going round, or the last one has been destroyed. */
	virtual void SetPhotograph(FName CastId, bool bOut) = 0;
};
