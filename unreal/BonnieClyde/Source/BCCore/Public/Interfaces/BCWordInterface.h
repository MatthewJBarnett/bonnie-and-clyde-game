#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Engine/NetSerialization.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCLawInterface.h"
#include "UObject/Interface.h"
#include "BCWordInterface.generated.h"

/**
 * WORD: what somebody has actually learned, where it sits, and how it travels. Rules: docs/LEGEND.md.
 * Nobody in the game world knows anything that has not reached them here (or was not seen with their own eyes). A module that wants to know whether
 * the police, a town or a newspaper has heard of something asks this interface about that office, that town, that paper; never the truth.
 */

/** How word got to where it is. The names match CHANNELS in src/content/legend/_kit.js. */
UENUM(BlueprintType)
enum class EBCWordChannel : uint8
{
	Seen,
	Call,
	Phone,
	Telegram,
	Teletype,
	Car,
	Mail,
	Paper,
	Radio,
	Talk,
	Tip,
	Hamer,
	/** Read on a wall. */
	Poster
};

UENUM(BlueprintType)
enum class EBCWordKind : uint8
{
	/** A crime, or something kind, told by somebody who was there. */
	Report,
	/** Somebody was seen somewhere. */
	Sighting,
	/** Somebody rang up. It may be nonsense, and it may be yours. */
	Tip,
	/** A place somebody wonders about. */
	Question,
	/** A page is missing here. */
	Gap,
	/** Taken at a booking. A picture cannot go over a wire: mail only. */
	Photograph,
	/** Ten fingers on a card. Mail only. */
	Prints,
	/** What a prisoner said under questioning. True or not. */
	Statement
};

/** What a prisoner did when they were asked. */
UENUM(BlueprintType)
enum class EBCWordAnswer : uint8
{
	Silence,
	/** Told them where the crew stays. */
	Truth,
	/** Sent them somewhere else. */
	Lie,
	/** Gave them somebody. */
	Named
};

/** Everything one arrest taught one office. Filled by the booking of BCLawCustody and handed to IBCWordInterface::Book. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWordBooking
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Word") FName CastId;
	/** Where they were booked. The office that looks after this point gets the papers. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FVector_NetQuantize Position = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "Word") bool bPhotograph = false;
	UPROPERTY(BlueprintReadWrite, Category = "Word") bool bPrints = false;
	/** They gave a name that is not theirs, and nobody there knew better. The papers then name nobody until something contradicts it. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") bool bFalseName = false;
	/** Clothes, and the car found with them if there was one. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FBCLawLook Look;
	/** What the search turned up that tells something: a map, a letter, a matchbook from somewhere. A place of locations.json, or none. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FName FoundPlace;
	UPROPERTY(BlueprintReadWrite, Category = "Word") EBCWordAnswer Answer = EBCWordAnswer::Silence;
	/** The place they told of, true or invented. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FName SaidPlace;
	/** Whom they named. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FName SaidCast;
	/** Whoever wrote it down. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FString Officer;
	/** Stars of what they were taken for. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") float Stars = 1.f;
};

/** One place that has it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWordHolder
{
	GENERATED_BODY()

	/** A node of src/content/legend/word.js, such as dallas, paper_joplin, radio, town_gibsland; or hamer. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") FName Node;
	/** Where they had it from. None: from whoever saw it. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") FName From;
	UPROPERTY(BlueprintReadOnly, Category = "Word") EBCWordChannel Channel = EBCWordChannel::Seen;
	/** Total game hours. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") float Hours = 0.f;
};

/** One piece of paper, or one thing people repeat. A copy with a mistake in it is a note of its own. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWordNote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Word") int32 Id = 0;
	/** The note this one was copied from, with a mistake. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") int32 Parent = 0;
	UPROPERTY(BlueprintReadWrite, Category = "Word") EBCWordKind Kind = EBCWordKind::Report;
	/** Crime id of the law, or a deed: kindness, favour, escape, arrest. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FName Crime;
	/** Whom it names: cast ids. Empty: nobody knows who it was. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") TArray<FName> Names;
	/** A man they suspect who had nothing to do with it, or the name a prisoner gave. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FString Suspect;
	UPROPERTY(BlueprintReadWrite, Category = "Word") FBCLawLook Look;
	/** Somebody could pick out the face. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") bool bFace = false;
	UPROPERTY(BlueprintReadWrite, Category = "Word") FName Place;
	UPROPERTY(BlueprintReadWrite, Category = "Word") FVector_NetQuantize Position = FVector::ZeroVector;
	/** When it happened, total game hours. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") float Hours = 0.f;
	/** Who says so: "Opal Reeves", "a caller", "an officer". */
	UPROPERTY(BlueprintReadWrite, Category = "Word") FString Who;
	/** How much the law cares, 0 to 5. Falls with the days. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") float Stars = 0.f;
	/** What ordinary people feel about it, -1 to 1, and how much they talk, 0 to 3. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") float Sympathy = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "Word") float Weight = 0.f;
	/** Per cent an office believes it. */
	UPROPERTY(BlueprintReadWrite, Category = "Word") uint8 Trust = 100;
	/** It has been checked and was false. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") bool bExposed = false;
	/** Every place that has this very note. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") TArray<FBCWordHolder> Held;

	/** Server only, and only to work out whether somebody standing there looks like the person described. */
	UPROPERTY(NotReplicated) TArray<FName> Truth;
	/** Server only: something in it is false. */
	UPROPERTY(NotReplicated) bool bWrong = false;
	/** Server only: the deed in IBCRecordInterface, or 0. */
	UPROPERTY(NotReplicated) int32 Deed = 0;
	/** Server only: total hours at which somebody has gone to look whether it is so. 0: nobody will. */
	UPROPERTY(NotReplicated) float CheckAt = 0.f;
};

/** One line of Hamer's notebook. The words are in src/content/legend/hamer.js. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWordLine
{
	GENERATED_BODY()

	/** town part car bed letter clue fooled wait home hero butcher ghost famous lost blank */
	UPROPERTY(BlueprintReadOnly, Category = "Word") FName Topic;
	/** Town, place or car model. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") FName About;
	/** 0 mornings, 1 afternoons, 2 evenings, 3 nights. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") uint8 Part = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Word") float Hours = 0.f;

	bool operator==(const FBCWordLine& Other) const { return Topic == Other.Topic && About == Other.About && Part == Other.Part && Hours == Other.Hours; }
};

/** A file as the crew last read it. It does not change by itself afterwards: what is on the desk now may be something else. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWordDesk
{
	GENERATED_BODY()

	/** None when nothing has been read yet. */
	UPROPERTY(BlueprintReadOnly, Category = "Word") FName Node;
	UPROPERTY(BlueprintReadOnly, Category = "Word") float Hours = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Word") TArray<FBCWordNote> Notes;
	UPROPERTY(BlueprintReadOnly, Category = "Word") TArray<FBCWordLine> Lines;
};

DECLARE_MULTICAST_DELEGATE(FBCWordChanged);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCWordInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state, implemented by BCLife. Functions marked Server do nothing on guests. */
class IBCWordInterface
{
	GENERATED_BODY()

public:
	static IBCWordInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCWordInterface>(State->FindComponentByInterface(UBCWordInterface::StaticClass())) : nullptr;
	}

	// ---- Server: somebody learns something
	/** This place has it now, and passes it on as such places do. Id, Held and the like are filled in here. Returns the id of the note. */
	virtual int32 Learn(const FBCWordNote& Note, FName Node, EBCWordChannel Channel) = 0;
	/**
	 * An arrest has been written up. One note for the photograph, one for the prints, one for what was found and one for what was said; all of them lie in that office,
	 * go to the others at the speed of mail or wire, and can be taken from the desk before they leave. A lie is believed until somebody has gone to look.
	 */
	virtual void Book(const FBCWordBooking& Booking) = 0;
	/** Everything in one file goes into another as well: Hamer reads what lies on the desk. */
	virtual void CopyFile(FName From, FName To) = 0;
	/** Hamer's own pages, and the place where they lie at night. */
	virtual void SetNotebook(const TArray<FBCWordLine>& Lines, FName Lodging) = 0;
	/** Whoever stays beside this pole hears what goes over the wire of the town. */
	virtual bool Listen(APawn* By, FName Town) = 0;

	// ---- Server: what does somebody know
	/** The sheriff's or police office whose men look after this point. None before the world has started. */
	virtual FName OfficeAt(const FVector& Where) const = 0;
	/** Stars this office has on somebody, by name or by description. 0: never heard of them. */
	virtual float OfficeStars(FName Office, FName CastId) const = 0;
	/** 0 to 1: how well somebody who looks like this fits what lies in this file. 0 when there is nothing. */
	virtual float OfficeFit(FName Office, FName CastId, const FBCLawLook& Look) const = 0;
	/** The office has a name to go with it, not only a description. */
	virtual bool OfficeNames(FName Office, FName CastId) const = 0;
	/** People in this town (dallas, west_dallas, joplin, gibsland, boise_city) have heard of them, by name. */
	virtual bool TownKnows(FName Town, FName CastId) const = 0;
	virtual FName TownAt(const FVector& Where) const = 0;
	/** The notes in one place, oldest first. */
	virtual void GetFile(FName Node, TArray<FBCWordNote>& Out) const = 0;
	/** Where the file of an office can be read now. False while nobody is near, or when the building has no desk. */
	virtual bool GetDeskPlace(FName Office, FVector& Out) const { return false; }
	/** How the office that looks after this point came to know somebody, step by step, in words. Empty when it does not. For telling players afterwards. */
	virtual FString Explain(const FVector& Where, FName CastId) const = 0;
	/** The same, kept for this player to read once they are safe. */
	virtual void Remember(FName CastId, const FVector& Where) = 0;

	// ---- Any machine
	/** The file somebody of the crew read last. */
	virtual const FBCWordDesk& GetDesk() const = 0;
	virtual FBCWordChanged& OnWordChanged() = 0;
};
