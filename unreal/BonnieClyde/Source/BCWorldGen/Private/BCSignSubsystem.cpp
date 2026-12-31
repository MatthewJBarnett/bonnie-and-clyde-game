#include "BCSignSubsystem.h"

#include "BCCsv.h"
#include "Async/Async.h"
#include "BCBuildingPart.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Stats/Stats.h"

/** When a text shows. All of it must hold. */
struct FBCSignWhen
{
	int32 From = MIN_int32;
	int32 Before = MAX_int32;
	FName After;
	FName Not;
	FName Deed;
	FName At;
	int32 Count = 1;
	FName Weather;
	FName Legend;
	/** 0 is Monday. */
	int32 Weekday = INDEX_NONE;
	float HourFrom = -1.f;
	float HourTo = -1.f;
	/** Nothing is asked. */
	bool bPlain = true;
	/** A condition this program does not know. Better an old sign than a wrong one. */
	bool bNever = false;
};

struct FBCSignState
{
	FBCSignWhen When;
	/** None: an empty wall. */
	FName Art;
	/** Centimetres. */
	float Width = 0.f;
	float Height = 0.f;
};

struct FBCSignBook
{
	struct FArt
	{
		FName Page;
		FVector4f Rect = FVector4f(0.f, 0.f, 1.f, 1.f);
	};
	struct FSign
	{
		FName Id;
		FName Place;
		TArray<FBCSignState> States;
		int32 Rotate = 0;
		float Depth = 0.4f;
		bool bFlat = false;
		/** It makes a joke of what was done here. */
		bool bReacts = false;
	};
	struct FPress
	{
		TArray<FString> Words;
		TArray<FName> Ads;
		TArray<FName> Comics;
		TArray<FBCSignState> Notice;
	};
	TMap<FName, FArt> Arts;
	TArray<FSign> Signs;
	TMap<FName, int32> ById;
	/** From the first month on. */
	TArray<FName> Months;
	int32 FirstMonth = 0;
	TArray<FPress> Press;
	/** By EBCLettering: what is painted, and its size in centimetres. */
	struct FFleetName
	{
		FName Art;
		FVector2D Size = FVector2D(100.0, 50.0);
	};
	TArray<FFleetName> Fleet[3];
};

namespace BCSigns
{
	/** Custom primitive data: see BCBuildingPart.cpp. */
	constexpr int32 DataLight = 3;
	constexpr double Reach = 30000.0;
	constexpr double NeonReach = 15000.0;

	static FName NameOf(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		return Json.TryGetStringField(Field, Text) && !Text.IsEmpty() ? FName(*Text) : FName(NAME_None);
	}

	static float NumberOf(const FJsonObject& Json, const TCHAR* Field, float Default = 0.f)
	{
		double Value = Default;
		return Json.TryGetNumberField(Field, Value) ? static_cast<float>(Value) : Default;
	}

	/** 1932-10 or 1932-10-08, in days since 1 March 1932. */
	static bool DayOf(const FString& Text, int32& Out)
	{
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT("-"));
		const int32 Year = Parts.Num() > 1 ? FCString::Atoi(*Parts[0]) : 0;
		const int32 Month = Parts.Num() > 1 ? FCString::Atoi(*Parts[1]) : 0;
		const int32 Day = Parts.Num() > 2 ? FCString::Atoi(*Parts[2]) : 1;
		if (!FDateTime::Validate(Year, Month, Day, 0, 0, 0, 0))
		{
			return false;
		}
		Out = (FDateTime(Year, Month, Day) - FDateTime(1932, 3, 1)).GetDays();
		return true;
	}

	static FBCSignWhen ReadWhen(const FJsonObject& Row)
	{
		FBCSignWhen When;
		const TSharedPtr<FJsonObject>* Json = nullptr;
		if (!Row.TryGetObjectField(TEXT("when"), Json))
		{
			return When;
		}
		for (const auto& Pair : (*Json)->Values)
		{
			const FString Key(Pair.Key);
			const TSharedPtr<FJsonValue>& Value = Pair.Value;
			FString Text;
			double Number = 0.0;
			const bool bText = Value.IsValid() && Value->TryGetString(Text);
			const bool bNumber = Value.IsValid() && Value->TryGetNumber(Number);
			When.bPlain = false;
			if (Key == TEXT("from"))
			{
				When.bNever |= !bText || !DayOf(Text, When.From);
			}
			else if (Key == TEXT("before"))
			{
				When.bNever |= !bText || !DayOf(Text, When.Before);
			}
			else if (Key == TEXT("after") && bText)
			{
				When.After = FName(*Text);
			}
			else if (Key == TEXT("not") && bText)
			{
				When.Not = FName(*Text);
			}
			else if (Key == TEXT("deed") && bText)
			{
				When.Deed = FName(*Text);
			}
			else if (Key == TEXT("at") && bText)
			{
				When.At = FName(*Text);
			}
			else if (Key == TEXT("count") && bNumber)
			{
				When.Count = FMath::Max(1, FMath::RoundToInt32(Number));
			}
			else if (Key == TEXT("weather") && bText)
			{
				When.Weather = FName(*Text);
			}
			else if (Key == TEXT("legend") && bText)
			{
				When.Legend = FName(*Text);
			}
			else if (Key == TEXT("day") && bText)
			{
				static const TCHAR* const Days[] = { TEXT("mon"), TEXT("tue"), TEXT("wed"), TEXT("thu"), TEXT("fri"), TEXT("sat"), TEXT("sun") };
				for (int32 Index = 0; Index < 7; ++Index)
				{
					When.Weekday = Text.ToLower().StartsWith(Days[Index]) ? Index : When.Weekday;
				}
				When.bNever |= When.Weekday == INDEX_NONE;
			}
			else if (Key == TEXT("hours"))
			{
				const TArray<TSharedPtr<FJsonValue>>* Pairs = nullptr;
				if (Value.IsValid() && Value->TryGetArray(Pairs) && Pairs->Num() == 2)
				{
					When.HourFrom = static_cast<float>((*Pairs)[0]->AsNumber());
					When.HourTo = static_cast<float>((*Pairs)[1]->AsNumber());
				}
				else
				{
					When.bNever = true;
				}
			}
			else
			{
				When.bNever = true;
			}
		}
		return When;
	}

	template <class TCallback>
	static void ForRows(const FJsonObject& Json, const TCHAR* Field, TCallback&& Callback)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (Json.TryGetArrayField(Field, Rows))
		{
			for (const TSharedPtr<FJsonValue>& Row : *Rows)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Row.IsValid() && Row->TryGetObject(Entry))
				{
					Callback(**Entry);
				}
			}
		}
	}

	static void ReadNames(const FJsonObject& Json, const TCHAR* Field, TArray<FName>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (Json.TryGetArrayField(Field, Rows))
		{
			for (const TSharedPtr<FJsonValue>& Row : *Rows)
			{
				FString Text;
				if (Row.IsValid() && Row->TryGetString(Text))
				{
					Out.Add(FName(*Text));
				}
			}
		}
	}

	static FBCSignState ReadState(const FJsonObject& Json)
	{
		FBCSignState State;
		State.When = ReadWhen(Json);
		State.Art = NameOf(Json, TEXT("a"));
		State.Width = NumberOf(Json, TEXT("w"));
		State.Height = NumberOf(Json, TEXT("h"));
		return State;
	}

	/** On a worker thread: four megabytes, of which a tenth is kept. */
	static TSharedPtr<FBCSignBook, ESPMode::ThreadSafe> ReadBook(const FString& Path)
	{
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
		{
			return nullptr;
		}
		const TSharedPtr<FBCSignBook, ESPMode::ThreadSafe> Book = MakeShared<FBCSignBook, ESPMode::ThreadSafe>();
		TSet<FName> Used;
		ForRows(*Root, TEXT("changing"), [&](const FJsonObject& Json)
		{
			FBCSignBook::FSign Sign;
			Sign.Id = NameOf(Json, TEXT("id"));
			Sign.Place = NameOf(Json, TEXT("place"));
			Sign.Rotate = FMath::RoundToInt32(NumberOf(Json, TEXT("rotate")));
			Sign.Depth = FMath::Max(0.2f, NumberOf(Json, TEXT("d"), 0.4f));
			Sign.bFlat = NumberOf(Json, TEXT("p")) > 89.f;
			ForRows(Json, TEXT("states"), [&](const FJsonObject& Row)
			{
				Sign.States.Add(ReadState(Row));
				Used.Add(Sign.States.Last().Art);
				Sign.bReacts |= !Sign.States.Last().When.Deed.IsNone() && !Sign.States.Last().When.At.IsNone();
			});
			Book->ById.Add(Sign.Id, Book->Signs.Num());
			Book->Signs.Add(MoveTemp(Sign));
		});
		const TSharedPtr<FJsonObject>* Part = nullptr;
		const TSharedPtr<FJsonObject>* Inner = nullptr;
		if (Root->TryGetObjectField(TEXT("months"), Part) && (*Part)->TryGetObjectField(TEXT("arts"), Inner))
		{
			TMap<int32, FName> Leaves;
			for (const auto& Pair : (*Inner)->Values)
			{
				const FString Key(Pair.Key);
				FString Art;
				if (Key.Len() == 7 && Pair.Value.IsValid() && Pair.Value->TryGetString(Art))
				{
					Leaves.Add(FCString::Atoi(*Key.Left(4)) * 12 + FCString::Atoi(*Key.Right(2)) - 1, FName(*Art));
				}
			}
			Leaves.KeySort(TLess<int32>());
			for (const TPair<int32, FName>& Leaf : Leaves)
			{
				Book->FirstMonth = Book->Months.IsEmpty() ? Leaf.Key : Book->FirstMonth;
				Book->Months.Add(Leaf.Value);
				Used.Add(Leaf.Value);
			}
		}
		if (Root->TryGetObjectField(TEXT("press"), Part))
		{
			for (const auto& Pair : (*Part)->Values)
			{
				const TSharedPtr<FJsonObject>* Paper = nullptr;
				if (!Pair.Value.IsValid() || !Pair.Value->TryGetObject(Paper))
				{
					continue;
				}
				FBCSignBook::FPress& Press = Book->Press.AddDefaulted_GetRef();
				FString(Pair.Key).ParseIntoArray(Press.Words, TEXT("_"));
				ReadNames(**Paper, TEXT("ads"), Press.Ads);
				ReadNames(**Paper, TEXT("comics"), Press.Comics);
				ForRows(**Paper, TEXT("notice"), [&](const FJsonObject& Row)
				{
					Press.Notice.Add(ReadState(Row));
					Used.Add(Press.Notice.Last().Art);
				});
				Used.Append(Press.Ads);
				Used.Append(Press.Comics);
			}
		}
		if (Root->TryGetObjectField(TEXT("fleet"), Part))
		{
			static const TCHAR* const Kinds[] = { TEXT("doors"), TEXT("trains"), TEXT("boxcars") };
			for (int32 Kind = 0; Kind < 3; ++Kind)
			{
				ForRows(**Part, Kinds[Kind], [&](const FJsonObject& Row)
				{
					// A van drives anywhere, and whoever joins later must read the same name on it: so no names that belong to one far state.
					const FName Region = NameOf(Row, TEXT("region"));
					if (Kind == 0 && Region != TEXT("all") && Region != TEXT("texas"))
					{
						return;
					}
					FBCSignBook::FFleetName& Name = Book->Fleet[Kind].AddDefaulted_GetRef();
					Name.Art = NameOf(Row, TEXT("a"));
					Name.Size = FVector2D(FMath::Max(1.f, NumberOf(Row, TEXT("w"), 100.f)), FMath::Max(1.f, NumberOf(Row, TEXT("h"), 50.f)));
					Used.Add(Name.Art);
				});
			}
		}
		if (Root->TryGetObjectField(TEXT("art"), Part))
		{
			for (const auto& Pair : (*Part)->Values)
			{
				const FName Id(*FString(Pair.Key));
				const TSharedPtr<FJsonObject>* Json = nullptr;
				const TArray<TSharedPtr<FJsonValue>>* Rect = nullptr;
				if (Used.Contains(Id) && Pair.Value.IsValid() && Pair.Value->TryGetObject(Json) && (*Json)->TryGetArrayField(TEXT("rect"), Rect) && Rect->Num() == 4)
				{
					FBCSignBook::FArt& Art = Book->Arts.Add(Id);
					Art.Page = NameOf(**Json, TEXT("page"));
					Art.Rect = FVector4f(static_cast<float>((*Rect)[0]->AsNumber()), static_cast<float>((*Rect)[1]->AsNumber()), static_cast<float>((*Rect)[2]->AsNumber()), static_cast<float>((*Rect)[3]->AsNumber()));
				}
			}
		}
		return Book;
	}
}

// ---------------------------------------------------------------- life

bool UBCSignSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld() && !IsRunningDedicatedServer();
}

void UBCSignSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/brand_placements.json");
	Loading = Async(EAsyncExecution::ThreadPool, [Path]() { return BCSigns::ReadBook(Path); });
}

void UBCSignSubsystem::Deinitialize()
{
	if (Loading.IsValid())
	{
		Loading.Wait();
	}
	Loading.Reset();
	Book.Reset();
	Pages.Reset();
	Super::Deinitialize();
}

TStatId UBCSignSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCSignSubsystem, STATGROUP_Tickables);
}

bool UBCSignSubsystem::HasBook()
{
	if (!Book.IsValid() && Loading.IsValid() && Loading.IsReady())
	{
		Book = Loading.Get();
		Loading.Reset();
		if (!Book.IsValid())
		{
			UE_LOG(LogBC, Warning, TEXT("No Content/Data/brand_placements.json: signs keep their first text. Run tools/worldgen/brands.py"));
		}
	}
	return Book.IsValid();
}

void UBCSignSubsystem::AddPart(ABCBuildingPart* Part)
{
	static const FName Ours(TEXT("BCGenerated:brands"));
	if (Part && Part->ActorHasTag(Ours))
	{
		Waiting.Add(Part);
	}
}

void UBCSignSubsystem::Read(ABCBuildingPart& Part)
{
	static const FName Fails(TEXT("BCNeon.Fails"));
	static const FName Blinks(TEXT("BCNeon.Blinks"));
	static const FString Prefix(TEXT("BCSign."));
	static const FString Month(TEXT("BCSign.month"));
	TInlineComponentArray<UInstancedStaticMeshComponent*> Pieces(&Part);
	for (UInstancedStaticMeshComponent* Piece : Pieces)
	{
		for (const FName Tag : Piece->ComponentTags)
		{
			if (Tag == Fails || Tag == Blinks)
			{
				FTube& Tube = Tubes.AddDefaulted_GetRef();
				Tube.Part = &Part;
				Tube.Piece = Piece;
				Tube.Where = Piece->Bounds.Origin;
				Tube.bFails = Tag == Fails;
				// From the place, so that it is the same on every machine.
				Tube.Seed = HashCombine(GetTypeHash(FMath::RoundToInt32(Tube.Where.X / 100.0)), GetTypeHash(FMath::RoundToInt32(Tube.Where.Y / 100.0)));
				continue;
			}
			const FString Text = Tag.ToString();
			if (!Text.StartsWith(Prefix))
			{
				continue;
			}
			const int32* Found = Text == Month ? nullptr : Book->ById.Find(FName(*Text.RightChop(Prefix.Len())));
			if (Found || Text == Month)
			{
				FHung& One = Hung.AddDefaulted_GetRef();
				One.Piece = Piece;
				One.Where = Piece->Bounds.Origin;
				One.Sign = Found ? *Found : INDEX_NONE;
			}
		}
	}
}

// ---------------------------------------------------------------- what holds

bool UBCSignSubsystem::Holds(const FBCSignWhen& When, const FVector& Where, int32 Day, float Hour) const
{
	if (When.bPlain)
	{
		return true;
	}
	if (When.bNever || Day < When.From || Day >= When.Before)
	{
		return false;
	}
	if (When.Weekday != INDEX_NONE)
	{
		// Weekdays go on while the date waits. Monday is 0 here and Sunday in the calendar.
		const ABCGameState* Calendar = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
		if (Calendar && (Calendar->GetWeekday() + 6) % 7 != When.Weekday)
		{
			return false;
		}
	}
	if (When.HourFrom >= 0.f && !(When.HourFrom <= When.HourTo ? Hour >= When.HourFrom && Hour < When.HourTo : Hour >= When.HourFrom || Hour < When.HourTo))
	{
		return false;
	}
	if (!When.After.IsNone() || !When.Not.IsNone())
	{
		const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
		if ((!When.After.IsNone() && (!Missions || !Missions->IsMissionDone(When.After))) || (!When.Not.IsNone() && Missions && Missions->IsMissionDone(When.Not)))
		{
			return false;
		}
	}
	if (!When.Weather.IsNone())
	{
		const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
		const FBCWeatherSample Air = Sky ? Sky->SampleWeather(Where) : FBCWeatherSample();
		if (When.Weather != TEXT("duststorm") || Air.Dust < 0.5f)
		{
			return false;
		}
	}
	if (!When.Deed.IsNone() || !When.Legend.IsNone())
	{
		// Only what people in this town have heard.
		const IBCSignInterface* Heard = IBCSignInterface::Get(this);
		if (!Heard || (!When.Deed.IsNone() && Heard->CountKnown(When.Deed, When.At, Where) < When.Count) || (!When.Legend.IsNone() && Heard->GetLegendAt(Where) != When.Legend))
		{
			return false;
		}
	}
	return true;
}

int32 UBCSignSubsystem::Choose(const TArray<FBCSignState>& States, int32 Rotate, bool bSober, const FVector& Where, int32 Day, float Hour) const
{
	int32 Best = INDEX_NONE;
	TArray<int32, TInlineAllocator<8>> Turns;
	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		const FBCSignWhen& When = States[Index].When;
		if (Rotate > 0 && When.bPlain)
		{
			Turns.Add(Index);
		}
		else if (!(bSober && !When.Deed.IsNone()) && Holds(When, Where, Day, Hour))
		{
			Best = Index;
		}
	}
	if (Best == INDEX_NONE && Turns.Num() > 0)
	{
		Best = Turns[(FMath::Max(0, Day + 800) / Rotate) % Turns.Num()];
	}
	return Best != INDEX_NONE && !States[Best].Art.IsNone() ? Best : INDEX_NONE;
}

// ---------------------------------------------------------------- showing it

bool UBCSignSubsystem::Show(UInstancedStaticMeshComponent& Piece, FName ArtId, const FVector* Scale)
{
	const FBCSignBook::FArt* Art = Book->Arts.Find(ArtId);
	if (!Art)
	{
		return true;
	}
	const FString Name = TEXT("MI_Signs_") + Art->Page.ToString();
	const FSoftObjectPath Path(FString::Printf(TEXT("/Game/Generated/World/Buildings/Materials/%s.%s"), *Name, *Name));
	UMaterialInterface* Page = Cast<UMaterialInterface>(Path.ResolveObject());
	if (!Page)
	{
		const TSharedPtr<FStreamableHandle>* Asked = Pages.Find(Art->Page);
		if (!Asked)
		{
			Pages.Add(Art->Page, UAssetManager::GetStreamableManager().RequestAsyncLoad(Path));
			return false;
		}
		if (Asked->IsValid() && !(*Asked)->HasLoadCompleted())
		{
			return false;
		}
		// The page has not been made on this computer: what hangs there stays.
		return true;
	}
	Piece.SetMaterial(0, Page);
	const float Data[5] = { 0.f, Art->Rect.X, Art->Rect.Y, Art->Rect.Z, Art->Rect.W };
	const int32 Leaves = Piece.GetInstanceCount();
	for (int32 Index = 0; Index < Leaves; ++Index)
	{
		FTransform Frame;
		if (Scale && Piece.GetInstanceTransform(Index, Frame, false) && !Frame.GetScale3D().Equals(*Scale, 1.0e-4))
		{
			Frame.SetScale3D(*Scale);
			Piece.UpdateInstanceTransform(Index, Frame, false, false, true);
		}
		Piece.SetCustomData(Index, MakeArrayView(Data, 5), Index == Leaves - 1);
	}
	Piece.SetVisibility(true);
	// From here on the piece itself keeps the page in memory.
	Pages.Remove(Art->Page);
	return true;
}

void UBCSignSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Signs);
	Super::Tick(DeltaTime);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	if (!Player || !Player->IsLocalController() || !Game || !HasBook())
	{
		return;
	}
	for (int32 Turn = 0; Turn < 2 && Waiting.Num() > 0; ++Turn)
	{
		if (ABCBuildingPart* Part = Waiting.Pop().Get())
		{
			Read(*Part);
		}
	}
	for (int32 Turn = 0; Turn < 4 && Letters.Num() > 0; ++Turn)
	{
		LetterCursor = LetterCursor + 1 < Letters.Num() ? LetterCursor + 1 : 0;
		if (Paint(Letters[LetterCursor]))
		{
			Letters.RemoveAtSwap(LetterCursor);
		}
	}
	FVector Eye;
	FRotator View;
	Player->GetPlayerViewPoint(Eye, View);
	if ((FlickerIn -= DeltaTime) <= 0.f)
	{
		FlickerIn = 0.05f;
		Flicker(Eye);
	}
	if ((LookIn -= DeltaTime) > 0.f)
	{
		return;
	}
	LookIn = 0.1f;
	const int32 Day = Game->GetDateDay();
	const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromDays(Day);
	const int32 Leaf = Book->Months.IsEmpty() ? INDEX_NONE : FMath::Clamp(Date.GetYear() * 12 + Date.GetMonth() - 1 - Book->FirstMonth, 0, Book->Months.Num() - 1);
	const IBCSignInterface* Heard = IBCSignInterface::Get(this);
	int32 Work = 0;
	// All that are loaded come round within a second or two; the far ones cost one comparison.
	for (int32 Turn = 0; Turn < 64 && Work < 12 && Hung.Num() > 0; ++Turn)
	{
		Cursor = Cursor + 1 < Hung.Num() ? Cursor + 1 : 0;
		FHung& One = Hung[Cursor];
		UInstancedStaticMeshComponent* Piece = One.Piece.Get();
		if (!Piece)
		{
			Hung.RemoveAtSwap(Cursor);
			continue;
		}
		if (FVector::DistSquared2D(One.Where, Eye) > FMath::Square(BCSigns::Reach))
		{
			continue;
		}
		++Work;
		const bool bMonth = One.Sign == INDEX_NONE;
		const FBCSignBook::FSign* Sign = bMonth ? nullptr : &Book->Signs[One.Sign];
		const int32 Now = bMonth ? Leaf : Choose(Sign->States, Sign->Rotate, Sign->bReacts && Heard && Heard->HasGrief(Sign->Place), One.Where, Day, Game->Hour);
		if (One.Shown.IsSet() && One.Shown.GetValue() == Now)
		{
			continue;
		}
		// Nobody sees a sign change. A new one hangs there when they look again.
		if (One.Shown.IsSet() && Piece->WasRecentlyRendered(0.5f))
		{
			continue;
		}
		if (Now == INDEX_NONE)
		{
			Piece->SetVisibility(false);
			One.Shown = Now;
			continue;
		}
		if (bMonth)
		{
			if (Show(*Piece, Book->Months[Now], nullptr))
			{
				One.Shown = Now;
			}
			continue;
		}
		const FBCSignState& State = Sign->States[Now];
		const FVector Scale = Sign->bFlat ? FVector(State.Height, State.Width, Sign->Depth) * 0.01 : FVector(Sign->Depth, State.Width, State.Height) * 0.01;
		if (Show(*Piece, State.Art, State.Width > 0.f && State.Height > 0.f ? &Scale : nullptr))
		{
			One.Shown = Now;
		}
	}
}

void UBCSignSubsystem::Flicker(const FVector& Eye)
{
	const AGameStateBase* Game = GetWorld()->GetGameState();
	const double Time = Game ? Game->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	for (int32 Index = Tubes.Num() - 1; Index >= 0; --Index)
	{
		FTube& Tube = Tubes[Index];
		UInstancedStaticMeshComponent* Piece = Tube.Piece.Get();
		const ABCBuildingPart* Part = Tube.Part.Get();
		if (!Piece || !Part)
		{
			Tubes.RemoveAtSwap(Index);
			continue;
		}
		if (!Part->IsGroupLit(Piece))
		{
			// Dark by day. The part switches it on at dusk.
			Tube.bBright = true;
			continue;
		}
		bool bBright = true;
		if (FVector::DistSquared2D(Tube.Where, Eye) < FMath::Square(BCSigns::NeonReach))
		{
			if (Tube.bFails)
			{
				// Goes out for a tenth of a second now and then, twice in a row when it is in the mood.
				const uint32 Turn = HashCombine(Tube.Seed, GetTypeHash(static_cast<int32>(FMath::Fmod(Time, 86400.0) * 10.0) / 2));
				bBright = Turn % 23u != 0u;
			}
			else
			{
				bBright = FMath::Fmod(Time + (Tube.Seed % 10u) * 0.1, 1.0) < 0.5;
			}
		}
		if (bBright != Tube.bBright)
		{
			Tube.bBright = bBright;
			Piece->SetCustomPrimitiveDataFloat(BCSigns::DataLight, bBright ? 1.f : 0.f);
		}
	}
}

// ---------------------------------------------------------------- names on vehicles

UInstancedStaticMeshComponent* UBCSignSubsystem::AddLettering(USceneComponent& Parent, const FTransform& Middle, const FVector2D& Room, EBCLettering Kind, int32 Seed)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube || !Parent.GetOwner())
	{
		return nullptr;
	}
	UInstancedStaticMeshComponent* Piece = NewObject<UInstancedStaticMeshComponent>(Parent.GetOwner(), NAME_None, RF_Transient);
	Piece->SetMobility(EComponentMobility::Movable);
	Piece->SetStaticMesh(Cube);
	Piece->SetNumCustomDataFloats(5);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetCastShadow(false);
	Piece->SetReceivesDecals(false);
	Piece->SetCanEverAffectNavigation(false);
	Piece->SetCullDistances(0, Kind == EBCLettering::VanDoor ? 15000 : 40000);
	Piece->SetupAttachment(&Parent);
	Piece->SetRelativeTransform(Middle);
	Piece->RegisterComponent();
	FLetter& Letter = Letters.AddDefaulted_GetRef();
	Letter.Piece = Piece;
	Letter.Room = Room;
	Letter.Kind = Kind;
	Letter.Seed = Seed;
	return Piece;
}

bool UBCSignSubsystem::Paint(const FLetter& Letter)
{
	UInstancedStaticMeshComponent* Piece = Letter.Piece.Get();
	const TArray<FBCSignBook::FFleetName>& Names = Book->Fleet[static_cast<int32>(Letter.Kind)];
	if (!Piece || Names.IsEmpty())
	{
		return true;
	}
	const FBCSignBook::FFleetName& Name = Names[GetTypeHash(Letter.Seed) % static_cast<uint32>(Names.Num())];
	const FBCSignBook::FArt* Art = Book->Arts.Find(Name.Art);
	if (!Art)
	{
		return true;
	}
	const FString Page = Art->Page.ToString() + TEXT("_Moving");
	const FName Key(*Page);
	const FSoftObjectPath Path(FString::Printf(TEXT("/Game/Generated/World/Buildings/Materials/MI_Signs_%s.MI_Signs_%s"), *Page, *Page));
	UMaterialInterface* Material = Cast<UMaterialInterface>(Path.ResolveObject());
	if (!Material)
	{
		const TSharedPtr<FStreamableHandle>* Asked = Pages.Find(Key);
		if (!Asked)
		{
			Pages.Add(Key, UAssetManager::GetStreamableManager().RequestAsyncLoad(Path));
			return false;
		}
		return !Asked->IsValid() || (*Asked)->HasLoadCompleted();
	}
	const double Fit = FMath::Min(Letter.Room.X / Name.Size.X, Letter.Room.Y / Name.Size.Y);
	Piece->SetMaterial(0, Material);
	// Half a centimetre before the metal: nearer, the two would flicker in the distance.
	Piece->AddInstance(FTransform(FQuat::Identity, FVector(0.4, 0.0, 0.0), FVector(0.002, Name.Size.X * Fit * 0.01, Name.Size.Y * Fit * 0.01)));
	const float Data[5] = { 0.f, Art->Rect.X, Art->Rect.Y, Art->Rect.Z, Art->Rect.W };
	Piece->SetCustomData(0, MakeArrayView(Data, 5), true);
	Pages.Remove(Key);
	return true;
}

// ---------------------------------------------------------------- the paper

void UBCSignSubsystem::GetPress(const FString& Paper, int32 Day, int32 MaxAds, TArray<FBCSignPicture>& Out) const
{
	// "The Joplin Morning Argus" is joplin_argus: all words of the id are in the name.
	TArray<FString> Title;
	Paper.ToLower().ParseIntoArray(Title, TEXT(" "));
	const FBCSignBook::FPress* Press = Book.IsValid() ? Book->Press.FindByPredicate([&Title](const FBCSignBook::FPress& One)
	{
		return One.Words.Num() > 0 && !One.Words.ContainsByPredicate([&Title](const FString& Word) { return !Title.Contains(Word); });
	}) : nullptr;
	if (!Press)
	{
		return;
	}
	const auto Add = [this, &Out](FName Id, bool bStrip)
	{
		if (const FBCSignBook::FArt* Art = Book->Arts.Find(Id))
		{
			FBCSignPicture& Picture = Out.AddDefaulted_GetRef();
			const FString Name = TEXT("T_Signs_") + Art->Page.ToString();
			Picture.Texture = FSoftObjectPath(FString::Printf(TEXT("/Game/Generated/World/Buildings/Textures/%s.%s"), *Name, *Name));
			Picture.UV = FBox2D(FVector2D(Art->Rect.X, Art->Rect.Y), FVector2D(Art->Rect.Z, Art->Rect.W));
			Picture.bStrip = bStrip;
		}
	};
	const uint32 Count = static_cast<uint32>(FMath::Max(0, Day));
	for (int32 Index = 0; Index < FMath::Min(MaxAds, Press->Ads.Num()); ++Index)
	{
		// On from where yesterday stopped, so that a reader has seen them all after some weeks.
		Add(Press->Ads[(Count * static_cast<uint32>(MaxAds) + static_cast<uint32>(Index)) % static_cast<uint32>(Press->Ads.Num())], false);
	}
	if (Press->Notice.Num() > 0)
	{
		// The undertaker reads his own paper: what the town of the player has heard is near enough.
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		const int32 Now = Choose(Press->Notice, 0, false, Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector, Day, 6.f);
		if (Now != INDEX_NONE)
		{
			Add(Press->Notice[Now].Art, false);
		}
	}
	if (Press->Comics.Num() > 0)
	{
		Add(Press->Comics[Count % static_cast<uint32>(Press->Comics.Num())], true);
	}
}

FString UBCSignSubsystem::Describe(float Radius) const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Book.IsValid() || !Player)
	{
		return TEXT("No signs.");
	}
	FVector Eye;
	FRotator View;
	Player->GetPlayerViewPoint(Eye, View);
	FString Text = FString::Printf(TEXT("%d changing signs loaded, %d tubes, %d pages on their way\n"), Hung.Num(), Tubes.Num(), Pages.Num());
	for (const FHung& One : Hung)
	{
		if (One.Sign != INDEX_NONE && FVector::Dist(One.Where, Eye) < Radius)
		{
			const FBCSignBook::FSign& Sign = Book->Signs[One.Sign];
			const int32 Now = One.Shown.Get(-2);
			Text += FString::Printf(TEXT("%s: %s (%d of %d)\n"), *Sign.Id.ToString(), Now == -2 ? TEXT("not looked at yet") : Sign.States.IsValidIndex(Now) ? *Sign.States[Now].Art.ToString() : TEXT("empty"), Now + 1, Sign.States.Num());
		}
	}
	return Text;
}

#if !UE_BUILD_SHIPPING

static void BCRunSigns(const TArray<FString>& Args, UWorld* World)
{
	const UBCSignSubsystem* Signs = World ? World->GetSubsystem<UBCSignSubsystem>() : nullptr;
	if (Signs)
	{
		UE_LOG(LogBC, Log, TEXT("%s"), *Signs->Describe(Args.Num() > 0 ? FCString::Atof(*Args[0]) * 100.f : 5000.f));
	}
}

static FAutoConsoleCommandWithWorldAndArgs BCSignsCommand(TEXT("BC.Signs"), TEXT("BC.Signs 50: the changing signs within 50 m and what they say now."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BCRunSigns));

#endif
