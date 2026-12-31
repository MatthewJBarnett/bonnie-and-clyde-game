#include "BCMood.h"

#include "BCLog.h"
#include "BCVoiceLines.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAIInterface.h"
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
		/** The same without the shapes that only the ten have. */
		FBCMoodFace Plain[static_cast<int32>(EBCMood::Count)];
		TMap<FName, int32> WrySides;
		/** By the hash of the words, the same as in the names of the recordings. */
		TMap<uint32, FBCSaid> Lines;
		TArray<FBCGesture> Gestures;
	};

	const TCHAR* const MoodNames[] = { TEXT("calm"), TEXT("tense"), TEXT("angry"), TEXT("afraid"), TEXT("sad"), TEXT("amused"), TEXT("hurt"), TEXT("wry"), TEXT("wary") };
	const TCHAR* const MoodShapes[] = { TEXT("blink"), TEXT("smile"), TEXT("frown"), TEXT("brow_up"), TEXT("brow_down"), TEXT("eyes_wide"), TEXT("jaw_open"), TEXT("lips_round"), TEXT("lips_wide"), TEXT("brow_sad"), TEXT("lids_narrow"), TEXT("mouth_corner_l"), TEXT("mouth_corner_r") };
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
		const TSharedPtr<FJsonObject>* Sides = nullptr;
		if (Root->TryGetObjectField(TEXT("wry"), Sides))
		{
			for (const auto& Pair : (*Sides)->Values)
			{
				Book.WrySides.Add(FName(*FString(*Pair.Key)), Pair.Value.IsValid() && Pair.Value->AsString() == TEXT("r") ? 1 : -1);
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Moves = nullptr;
		if (Root->TryGetArrayField(TEXT("gestures"), Moves))
		{
			for (const TSharedPtr<FJsonValue>& Item : *Moves)
			{
				const TSharedPtr<FJsonObject>* Row = nullptr;
				FString Clip;
				if (!Item.IsValid() || !Item->TryGetObject(Row) || !(*Row)->TryGetStringField(TEXT("clip"), Clip))
				{
					continue;
				}
				const auto Number = [Row](const TCHAR* Name, double Otherwise)
				{
					double Value = Otherwise;
					(*Row)->TryGetNumberField(Name, Value);
					return static_cast<float>(Value);
				};
				FBCGesture& Move = Book.Gestures.AddDefaulted_GetRef();
				Move.Clip = FName(*Clip);
				for (int32 Mood = 0; Mood < static_cast<int32>(EBCMood::Count); ++Mood)
				{
					Move.Often[Mood] = Number(MoodNames[Mood], 0.0);
				}
				Move.Seconds = Number(TEXT("seconds"), 2.0);
				Move.bHold = Number(TEXT("hold"), 0.0) > 0.5f;
				Move.bHead = Number(TEXT("head"), 0.0) > 0.5f;
				const TArray<TSharedPtr<FJsonValue>>* Stress = nullptr;
				if ((*Row)->TryGetArrayField(TEXT("stress"), Stress) && Stress->Num() == 2)
				{
					Move.StressFrom = FMath::RoundToInt32((*Stress)[0]->AsNumber());
					Move.StressTo = FMath::RoundToInt32((*Stress)[1]->AsNumber());
				}
				FString Cue;
				if ((*Row)->TryGetStringField(TEXT("cue"), Cue) && !Cue.IsEmpty())
				{
					Move.Cue = Cue[0];
				}
			}
		}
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
				FBCMoodFace& Same = Book.Plain[Mood];
				Same = Out;
				const auto Replace = [&Same](int32 Fine, int32 Rough, float Much)
				{
					Same.Shape[Rough] = FMath::Min(1.f, Same.Shape[Rough] + Same.Shape[Fine] * Much);
					Same.Shape[Fine] = 0.f;
				};
				Replace(FBCMoodFace::BrowSad, FBCMoodFace::Frown, 0.4f);
				Replace(FBCMoodFace::LidsNarrow, FBCMoodFace::Blink, 0.3f);
				Replace(FBCMoodFace::CornerL, FBCMoodFace::Smile, 0.45f);
				Replace(FBCMoodFace::CornerR, FBCMoodFace::Smile, 0.45f);
			}
			FString Listed;
			if (Lines && (*Lines)->TryGetStringField(MoodNames[Mood], Listed))
			{
				TArray<FString> Keys;
				Listed.ParseIntoArrayWS(Keys);
				for (const FString& Key : Keys)
				{
					// Eight signs of the hash, one of stress, one of what the hands do.
					if (Key.Len() >= 10)
					{
						FBCSaid Said;
						Said.Mood = static_cast<EBCMood>(Mood);
						Said.Stress = FMath::Clamp(static_cast<int32>(Key[8] - TEXT('0')), 0, 9);
						Said.Cue = Key[9];
						Book.Lines.Add(FParse::HexNumber(*Key.Left(8)), Said);
					}
				}
			}
		}
		return Book;
	}

	EBCMood LastSaid = EBCMood::Calm;
}

const FBCMoodFace& BCMood::GetFace(EBCMood Mood, bool bAll)
{
	const int32 Number = FMath::Clamp(static_cast<int32>(Mood), 0, static_cast<int32>(EBCMood::Count) - 1);
	return bAll ? ReadMoods().Faces[Number] : ReadMoods().Plain[Number];
}

int32 BCMood::GetWrySide(FName CastId)
{
	const int32* Side = ReadMoods().WrySides.Find(CastId);
	return Side ? *Side : 0;
}

FBCSaid BCMood::Read(const FString& Line)
{
	const FBCSaid* Found = Line.IsEmpty() ? nullptr : ReadMoods().Lines.Find(BCVoiceLines::Hash(Line.TrimStartAndEnd()));
	return Found ? *Found : FBCSaid();
}

const TArray<FBCGesture>& BCMood::GetGestures()
{
	return ReadMoods().Gestures;
}

void BCMood::Say(EBCMood Mood)
{
	LastSaid = Mood;
}

EBCMood BCMood::Heard()
{
	return LastSaid;
}

static TAutoConsoleVariable<int32> CVarBCSaveAims(TEXT("bc.AI.SaveAims"), 1, TEXT("Who aims is looked up once for all faces, ten times a second. 0: every face goes through all people by itself."));

namespace
{
	/** Everybody in this world who aims now; mostly nobody. */
	const TArray<TWeakObjectPtr<const APawn>>& FindAimers(const UWorld* World)
	{
		static TArray<TWeakObjectPtr<const APawn>> Aimers;
		static TWeakObjectPtr<const UWorld> AimersOf;
		static double AimersAt = 0.0;
		const double Now = World->GetTimeSeconds();
		if (CVarBCSaveAims.GetValueOnGameThread() == 0 || AimersOf.Get() != World || Now < AimersAt || Now > AimersAt + 0.1)
		{
			AimersOf = World;
			AimersAt = Now;
			Aimers.Reset();
			for (TActorIterator<APawn> It(World); It; ++It)
			{
				// Players and townspeople alike.
				const IBCAITarget* Someone = Cast<IBCAITarget>(*It);
				if (Someone && Someone->IsAiming())
				{
					Aimers.Add(*It);
				}
			}
		}
		return Aimers;
	}
}

bool BCMood::IsAimedAt(const APawn& Who)
{
	const FVector Chest = Who.GetActorLocation() + FVector(0.0, 0.0, 35.0);
	for (const TWeakObjectPtr<const APawn>& Aimer : FindAimers(Who.GetWorld()))
	{
		const APawn* Other = Aimer.Get();
		if (!Other)
		{
			continue;
		}
		const FVector Way = Chest - Other->GetActorLocation() - FVector(0.0, 0.0, 50.0);
		const double Away = Way.SizeSquared();
		if (Other == &Who || Away > FMath::Square(1500.0) || Away < 1.0)
		{
			continue;
		}
		if (FVector::DotProduct(Other->GetBaseAimRotation().Vector(), Way) > 0.98 * FMath::Sqrt(Away))
		{
			return true;
		}
	}
	return false;
}
