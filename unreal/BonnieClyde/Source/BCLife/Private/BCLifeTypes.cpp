#include "BCLifeTypes.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY(LogBCLife);

uint32 BCLife::HashName(FName Name)
{
	return FCrc::StrCrc32(*Name.ToString().ToLower());
}

FString BCLife::CastName(const UObject* WorldContext, FName CastId)
{
	FString Name;
	if (UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext))
	{
		const TSharedPtr<FJsonObject> Entry = Data->FindEntry(TEXT("cast"), CastId);
		if (Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Name) && !Name.IsEmpty())
		{
			return Name;
		}
	}
	Name = CastId.ToString().Replace(TEXT("_"), TEXT(" "));
	return FName::NameToDisplayString(Name, false);
}

FString BCLife::PlaceName(const UObject* WorldContext, FName PlaceId)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	const FBCLocation* Location = Data ? Data->FindLocation(PlaceId) : nullptr;
	return Location ? Location->Name : FString();
}

FString BCLife::PlaceText(const UObject* WorldContext, FName PlaceId)
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	return Data ? Data->GetPlaceText(PlaceId) : FString();
}

FString BCLife::WhereText(const UObject* WorldContext, FName PlaceId)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	const FBCLocation* Location = Data ? Data->FindLocation(PlaceId) : nullptr;
	const FString Place = PlaceText(WorldContext, PlaceId);
	return Place.IsEmpty() || !Location ? FString(TEXT("on the open road")) : (Location->Radius > 0.f ? TEXT("in ") : Place.EndsWith(TEXT(" Road")) ? TEXT("on ") : TEXT("at ")) + Place;
}

BCLife::EVoice BCLife::VoiceOf(const TArray<FName>& CastIds)
{
	static const FName Women[] = { FName(TEXT("bonnie")), FName(TEXT("blanche")), FName(TEXT("ma_barker")), FName(TEXT("st_clair")) };
	if (CastIds.Num() != 1)
	{
		return CastIds.IsEmpty() ? EVoice::Somebody : EVoice::Several;
	}
	for (const FName Woman : Women)
	{
		if (CastIds[0] == Woman)
		{
			return EVoice::She;
		}
	}
	return EVoice::He;
}

BCLife::EVoice BCLife::VoiceOfName(const UObject* WorldContext, const FString& Name)
{
	if (UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext))
	{
		for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("residents")))
		{
			const TSharedPtr<FJsonObject>* Person = nullptr;
			FString Text;
			if (Value.IsValid() && Value->TryGetObject(Person) && (*Person)->TryGetStringField(TEXT("name"), Text) && Text == Name)
			{
				return (*Person)->TryGetStringField(TEXT("gender"), Text) && Text == TEXT("f") ? EVoice::She : EVoice::He;
			}
		}
	}
	return EVoice::He;
}

void BCLife::Speak(FString& Text, EVoice Doers, EVoice Victim)
{
	const auto Choose = [&Text](TCHAR Open, TCHAR Close, EVoice Voice)
	{
		int32 From = INDEX_NONE;
		while (Text.FindChar(Open, From))
		{
			const int32 To = Text.Find(FString::Chr(Close), ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
			if (To == INDEX_NONE)
			{
				return;
			}
			TArray<FString> Words;
			Text.Mid(From + 1, To - From - 1).ParseIntoArray(Words, TEXT("|"), false);
			const int32 Index = Words.Num() == 2 ? (Voice == EVoice::Several ? 1 : 0) : Voice == EVoice::He ? 0 : Voice == EVoice::She ? 1 : 2;
			Text = Text.Left(From) + (Words.IsValidIndex(Index) ? Words[Index] : FString()) + Text.Mid(To + 1);
		}
	};
	Choose(TEXT('['), TEXT(']'), Doers);
	Choose(TEXT('<'), TEXT('>'), Victim);
}

void BCLife::PutWord(FString& Text, const TCHAR* Token, const FString& Word, bool bHeadline)
{
	FString Plain = Word;
	if (bHeadline)
	{
		Plain.RemoveFromStart(TEXT("the "), ESearchCase::CaseSensitive);
		Plain = Plain.ToUpper();
	}
	const int32 Length = FCString::Strlen(Token);
	int32 At = 0;
	while ((At = Text.Find(Token, ESearchCase::CaseSensitive, ESearchDir::FromStart, At)) != INDEX_NONE)
	{
		FString One = Plain;
		FString Before = Text.Left(At);
		const FString Last = Before.TrimEnd().Right(1);
		if (One.Len() > 0 && (Last.IsEmpty() || Before.EndsWith(TEXT("\n")) || Before.EndsWith(TEXT(" \"")) || (Before.EndsWith(TEXT(" ")) && (Last == TEXT(".") || Last == TEXT("!") || Last == TEXT("?")))))
		{
			One[0] = FChar::ToUpper(One[0]);
		}
		if (One.Len() > 0 && Before.EndsWith(TEXT(" a "), ESearchCase::CaseSensitive) && FString(TEXT("aeiouAEIOU")).Contains(One.Left(1), ESearchCase::CaseSensitive))
		{
			Before = Before.LeftChop(1) + TEXT("n ");
		}
		Text = Before + One + Text.Mid(At + Length);
		At = Before.Len() + One.Len();
	}
}

FName BCLife::PaperTownAt(const UObject* WorldContext, const FVector& Position)
{
	static const FName Papers[] = { FName(TEXT("dallas")), FName(TEXT("joplin")), FName(TEXT("gibsland")), FName(TEXT("boise_city")) };
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	FName Best = Papers[0];
	double BestDistance = TNumericLimits<double>::Max();
	for (const FName Town : Papers)
	{
		const FBCLocation* Location = Data ? Data->FindLocation(Town) : nullptr;
		const double Distance = Location ? FVector::DistSquared2D(Location->Position, Position) : TNumericLimits<double>::Max();
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Town;
		}
	}
	return Best;
}

FString BCLife::PaperName(FName PaperTown)
{
	if (PaperTown == TEXT("joplin"))
	{
		return TEXT("The Joplin Morning Argus");
	}
	if (PaperTown == TEXT("gibsland"))
	{
		return TEXT("The Bienville Messenger");
	}
	if (PaperTown == TEXT("boise_city"))
	{
		return TEXT("The Cimarron Plainsman");
	}
	return TEXT("The Dallas Dispatch");
}

FString BCLife::Money(int32 Cents)
{
	const int32 Whole = FMath::Abs(Cents) / 100;
	const int32 Rest = FMath::Abs(Cents) % 100;
	const FString Dollars = Whole >= 1000 ? FString::Printf(TEXT("%d,%03d"), Whole / 1000, Whole % 1000) : FString::FromInt(Whole);
	return Rest == 0 ? TEXT("$") + Dollars : FString::Printf(TEXT("$%s.%02d"), *Dollars, Rest);
}

double BCLife::TotalHours(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	return State ? State->GetTotalHours() : 0.0;
}
