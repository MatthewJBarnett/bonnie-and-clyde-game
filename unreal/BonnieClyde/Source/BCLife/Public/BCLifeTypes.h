#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCLifeInterface.h"
#include "Logging/LogMacros.h"
#include "BCLifeTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBCLife, Log, All);

/** What the public knows about something that happened. The papers and the radio on every machine make their stories from this. */
USTRUCT()
struct FBCPublicFact
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	UPROPERTY() EBCDeed Deed = EBCDeed::Story;
	/** Cast ids of the people who were recognised. Empty when nobody knows who it was. */
	UPROPERTY() TArray<FName> Names;
	/** How many people did it, whether they were recognised or not. */
	UPROPERTY() uint8 Doers = 1;
	UPROPERTY() FName Place;
	/** Town whose paper prints it first. */
	UPROPERTY() FName Town;
	/** Resident it happened to. */
	UPROPERTY() FName Victim;
	/** Total game hours since 1 March 1932. */
	UPROPERTY() float Hours = 0.f;
	/** Total game hours at which the radio has it. */
	UPROPERTY() float AirHours = 0.f;
	/** The day it is printed; -1 while it is only on the radio. */
	UPROPERTY() int32 PrintDay = -1;
	/** Cents, or a number of people. */
	UPROPERTY() int32 Amount = 0;
	UPROPERTY() uint8 Importance = 0;
	/** Whoever died of it and is no resident: the first of the dead in the record. */
	UPROPERTY() FString DeadName;
	/** Papers whose editors have it: bit 0 dallas, 1 joplin, 2 gibsland, 3 boise_city. */
	UPROPERTY() uint8 Papers = 0;
	UPROPERTY() FName Mission;
	/** A more exact word for the event, as in news.json: vault_blown, mortgages_burned, car_theft, place_shut. */
	UPROPERTY() FName Detail;
	/** In a dust storm. */
	UPROPERTY() bool bDust = false;
	/** Only for stories written by other systems. */
	UPROPERTY() FString Headline;
	UPROPERTY() FString Body;
};

/** A place to sit, work or sleep, as the builder of the interiors tells it. */
struct FBCLifeSpot
{
	FName Activity;
	FTransform Transform;
};

namespace BCLife
{
	inline uint32 Hash(uint32 A, uint32 B = 0x9E3779B9u)
	{
		uint32 H = A * 0x85EBCA6Bu ^ (B + 0x9E3779B9u + (A << 6) + (A >> 2));
		H ^= H >> 15;
		H *= 0x2C1B3C6Du;
		H ^= H >> 12;
		H *= 0x297A2D39u;
		H ^= H >> 15;
		return H;
	}
	inline float Hash01(uint32 A, uint32 B = 0x9E3779B9u) { return static_cast<float>(Hash(A, B) & 0xFFFFFF) / 16777216.f; }
	/** The same for a name on every machine and in every run, which GetTypeHash(FName) is not. */
	BCLIFE_API uint32 HashName(FName Name);

	/** "Clyde Barrow", from cast.json; the id with capitals if it is not there. */
	BCLIFE_API FString CastName(const UObject* WorldContext, FName CastId);
	BCLIFE_API FString PlaceName(const UObject* WorldContext, FName PlaceId);
	/** The place in the middle of a sentence: "the Miners State Bank", but "Marco's Cafe". See UBCDataSubsystem::GetPlaceText. */
	BCLIFE_API FString PlaceText(const UObject* WorldContext, FName PlaceId);
	/** "at the Miners State Bank", "in Joplin", "on Dove Road"; "on the open road" for no place at all. */
	BCLIFE_API FString WhereText(const UObject* WorldContext, FName PlaceId);

	/** Of whom a sentence speaks. Somebody: one person or one gang, of whom nothing more is known, "somebody was seen, and they..." */
	enum class EVoice : uint8 { He, She, Several, Somebody };
	BCLIFE_API EVoice VoiceOf(const TArray<FName>& CastIds);
	/** The same for a name in print: a resident by their record, else a man, as all names on the list of the dead are. */
	BCLIFE_API EVoice VoiceOfName(const UObject* WorldContext, const FString& Name);
	/** Chooses among the words of a text. For those who did it [one|several] or [he|she|they], for whom it happened to <one|several> or <he|she|they>. */
	BCLIFE_API void Speak(FString& Text, EVoice Doers, EVoice Victim = EVoice::He);
	/** Puts a word in place of its token. Capital letter at the beginning of a sentence, "an" before a vowel; in a headline all capitals and no article. */
	BCLIFE_API void PutWord(FString& Text, const TCHAR* Token, const FString& Word, bool bHeadline = false);
	/** The bit of a town in FBCPublicFact::Papers. */
	inline uint8 PaperBit(FName Town) { return Town == TEXT("joplin") ? 2 : Town == TEXT("gibsland") ? 4 : Town == TEXT("boise_city") ? 8 : 1; }
	/** Stories that reach an editor like any other news. The rest is written by us. */
	inline bool IsNews(EBCDeed Deed) { return Deed != EBCDeed::Mission && Deed != EBCDeed::Story && Deed != EBCDeed::Informer && Deed != EBCDeed::Betrayal; }
	/** The four towns with a newspaper: dallas, joplin, gibsland, boise_city. */
	BCLIFE_API FName PaperTownAt(const UObject* WorldContext, const FVector& Position);
	BCLIFE_API FString PaperName(FName PaperTown);
	/** Cents as "$12" or "$3.50". */
	BCLIFE_API FString Money(int32 Cents);
	BCLIFE_API double TotalHours(const UObject* WorldContext);
}
