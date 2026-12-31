#include "BCMood.h"

#include "BCLog.h"
#include "BCVoiceLines.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	struct FMoodBook
	{
		FBCMoodFace Faces[static_cast<int32>(EBCMood::Count)];
		/** By the hash of the words, the same as in the names of the recordings. */
		TMap<uint32, EBCMood> Lines;
	};

	const TCHAR* const MoodNames[] = { TEXT("calm"), TEXT("tense"), TEXT("angry"), TEXT("afraid"), TEXT("sad"), TEXT("amused"), TEXT("hurt") };
	const TCHAR* const MoodShapes[] = { TEXT("blink"), TEXT("smile"), TEXT("frown"), TEXT("brow_up"), TEXT("brow_down"), TEXT("eyes_wide"), TEXT("jaw_open"), TEXT("lips_round"), TEXT("lips_wide") };
	static_assert(UE_ARRAY_COUNT(MoodNames) == static_cast<int32>(EBCMood::Count), "One name for each mood");
	static_assert(UE_ARRAY_COUNT(MoodShapes) == FBCMoodFace::Shapes, "One name for each shape");

	const FMoodBook& ReadMoods()
	{
		static FMoodBook Book;
		static bool bMoodsRead = false;
		if (bMoodsRead)
		{
			return Book;
		}
		bMoodsRead = true;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Data/faces.json");
		FString Text;
		TSharedPtr<FJsonObject> Root;
		const bool bLoaded = FFileHelper::LoadFileToString(Text, *Path);
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!bLoaded || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			UE_LOG(LogBC, Warning, TEXT("No faces: %s is missing or broken. Everybody looks calm."), *Path);
			return Book;
		}
		const TSharedPtr<FJsonObject>* Faces = nullptr;
		const TSharedPtr<FJsonObject>* Lines = nullptr;
		Root->TryGetObjectField(TEXT("faces"), Faces);
		Root->TryGetObjectField(TEXT("lines"), Lines);
		for (int32 Mood = 0; Mood < static_cast<int32>(EBCMood::Count); ++Mood)
		{
			const TSharedPtr<FJsonObject>* Row = nullptr;
			if (Faces && (*Faces)->TryGetObjectField(MoodNames[Mood], Row))
			{
				const auto Read = [Row](const TCHAR* Name)
				{
					double Value = 0.0;
					(*Row)->TryGetNumberField(Name, Value);
					return static_cast<float>(Value);
				};
				FBCMoodFace& Out = Book.Faces[Mood];
				for (int32 Shape = 0; Shape < FBCMoodFace::Shapes; ++Shape)
				{
					Out.Shape[Shape] = Read(MoodShapes[Shape]);
				}
				Out.Nod = Read(TEXT("nod"));
				Out.Tilt = Read(TEXT("tilt"));
			}
			FString Listed;
			if (Lines && (*Lines)->TryGetStringField(MoodNames[Mood], Listed))
			{
				TArray<FString> Keys;
				Listed.ParseIntoArrayWS(Keys);
				for (const FString& Key : Keys)
				{
					Book.Lines.Add(FParse::HexNumber(*Key), static_cast<EBCMood>(Mood));
				}
			}
		}
		return Book;
	}

	EBCMood LastSaid = EBCMood::Calm;
}

const FBCMoodFace& BCMood::GetFace(EBCMood Mood)
{
	return ReadMoods().Faces[FMath::Clamp(static_cast<int32>(Mood), 0, static_cast<int32>(EBCMood::Count) - 1)];
}

EBCMood BCMood::OfLine(const FString& Line)
{
	const EBCMood* Found = Line.IsEmpty() ? nullptr : ReadMoods().Lines.Find(BCVoiceLines::Hash(Line.TrimStartAndEnd()));
	return Found ? *Found : EBCMood::Calm;
}

void BCMood::Say(EBCMood Mood)
{
	LastSaid = Mood;
}

EBCMood BCMood::Heard()
{
	return LastSaid;
}

bool BCMood::IsAimedAt(const APawn& Who)
{
	const FVector Chest = Who.GetActorLocation() + FVector(0.0, 0.0, 35.0);
	for (TActorIterator<APawn> It(Who.GetWorld()); It; ++It)
	{
		const APawn* Other = *It;
		const FVector Way = Chest - Other->GetActorLocation() - FVector(0.0, 0.0, 50.0);
		const double Away = Way.SizeSquared();
		if (Other == &Who || Away > FMath::Square(1500.0) || Away < 1.0)
		{
			continue;
		}
		const IBCCharacterInterface* Player = Cast<IBCCharacterInterface>(Other);
		const IBCAIPerson* Someone = Player ? nullptr : Cast<IBCAIPerson>(Other);
		if (((Player && Player->IsAimingNow()) || (Someone && Someone->IsAiming())) && FVector::DotProduct(Other->GetBaseAimRotation().Vector(), Way) > 0.98 * FMath::Sqrt(Away))
		{
			return true;
		}
	}
	return false;
}
