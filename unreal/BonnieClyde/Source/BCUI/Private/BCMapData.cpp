#include "BCMapData.h"

#include "Async/Async.h"
#include "BCDataSubsystem.h"
#include "BCLog.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	void Bounds(const TArray<FVector2f>& Points, FVector2f& Min, FVector2f& Max)
	{
		Min = FVector2f(1e9f, 1e9f);
		Max = FVector2f(-1e9f, -1e9f);
		for (const FVector2f& Point : Points)
		{
			Min.X = FMath::Min(Min.X, Point.X);
			Min.Y = FMath::Min(Min.Y, Point.Y);
			Max.X = FMath::Max(Max.X, Point.X);
			Max.Y = FMath::Max(Max.Y, Point.Y);
		}
	}

	float DistanceToSegment(const FVector2f& P, const FVector2f& A, const FVector2f& B)
	{
		const FVector2f Along = B - A;
		const float Length = Along.SizeSquared();
		const float T = Length > 0.f ? FMath::Clamp(FVector2f::DotProduct(P - A, Along) / Length, 0.f, 1.f) : 0.f;
		return FVector2f::Distance(P, A + Along * T);
	}

	/** Leaves out points that lie within Tolerance metres of the line between their neighbours. */
	TArray<FVector2f> Simplify(const TArray<FVector2f>& In, float Tolerance)
	{
		if (In.Num() < 3)
		{
			return In;
		}
		TArray<bool> Keep;
		Keep.Init(false, In.Num());
		Keep[0] = Keep.Last() = true;
		TArray<FIntPoint> Work;
		Work.Add(FIntPoint(0, In.Num() - 1));
		while (Work.Num() > 0)
		{
			const FIntPoint Range = Work.Pop();
			int32 Furthest = INDEX_NONE;
			float Most = Tolerance;
			for (int32 Index = Range.X + 1; Index < Range.Y; ++Index)
			{
				const float Distance = DistanceToSegment(In[Index], In[Range.X], In[Range.Y]);
				if (Distance > Most)
				{
					Most = Distance;
					Furthest = Index;
				}
			}
			if (Furthest != INDEX_NONE)
			{
				Keep[Furthest] = true;
				Work.Add(FIntPoint(Range.X, Furthest));
				Work.Add(FIntPoint(Furthest, Range.Y));
			}
		}
		TArray<FVector2f> Out;
		for (int32 Index = 0; Index < In.Num(); ++Index)
		{
			if (Keep[Index])
			{
				Out.Add(In[Index]);
			}
		}
		return Out;
	}

	TSharedPtr<FJsonObject> ReadFile(const TCHAR* Name)
	{
		const FString Path = FPaths::ProjectContentDir() / TEXT("Data") / TEXT("World") / Name;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogBC, Warning, TEXT("Map: no file %s"), *Path);
			return Root;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Root))
		{
			UE_LOG(LogBC, Error, TEXT("Map: %s: %s"), *Path, *Reader->GetErrorMessage());
			Root.Reset();
		}
		return Root;
	}

	TArray<FVector2f> ReadPoints(const FJsonObject& Object)
	{
		TArray<FVector2f> Points;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Object.TryGetArrayField(TEXT("pts"), List))
		{
			Points.Reserve(List->Num());
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TArray<TSharedPtr<FJsonValue>>* Numbers = nullptr;
				if (Value.IsValid() && Value->TryGetArray(Numbers) && Numbers->Num() >= 2)
				{
					Points.Add(FBCMapData::FromWorld(FVector((*Numbers)[0]->AsNumber(), (*Numbers)[1]->AsNumber(), 0.0)));
				}
			}
		}
		return Points;
	}

	void ReadLines(FBCMapData& Map, const FJsonObject& Root, const TCHAR* Field, EBCMapLine FixedKind, bool bRoads)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Root.TryGetArrayField(Field, List))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object))
			{
				continue;
			}
			FBCMapLine Line;
			Line.Kind = FixedKind;
			(*Object)->TryGetStringField(TEXT("name"), Line.Name);
			if (bRoads)
			{
				FString Kind;
				(*Object)->TryGetStringField(TEXT("kind"), Kind);
				Line.Kind = Kind == TEXT("highway") ? EBCMapLine::Highway : Kind == TEXT("dirt") ? EBCMapLine::Dirt : Kind == TEXT("street") ? EBCMapLine::Street
					: Kind == TEXT("alley") ? EBCMapLine::Alley : EBCMapLine::Road;
			}
			double Half = 0.0;
			const TArray<TSharedPtr<FJsonValue>>* Halves = nullptr;
			if ((*Object)->TryGetArrayField(TEXT("half"), Halves))
			{
				for (const TSharedPtr<FJsonValue>& Item : *Halves)
				{
					Half += Item->AsNumber() / Halves->Num();
				}
			}
			else
			{
				(*Object)->TryGetNumberField(TEXT("half"), Half);
			}
			Line.Width = Half > 0.0 ? static_cast<float>(Half * 0.02) : 2.f;
			Line.Points = Simplify(ReadPoints(**Object), 1.2f);
			if (Line.Points.Num() > 1)
			{
				Bounds(Line.Points, Line.Min, Line.Max);
				Map.Lines.Add(MoveTemp(Line));
			}
		}
	}

	void HatchLake(FBCMapLake& Lake)
	{
		for (float Y = Lake.Min.Y + 6.f; Y < Lake.Max.Y; Y += 12.f)
		{
			TArray<float> Crossings;
			for (int32 Index = 0; Index < Lake.Outline.Num(); ++Index)
			{
				const FVector2f& A = Lake.Outline[Index];
				const FVector2f& B = Lake.Outline[(Index + 1) % Lake.Outline.Num()];
				if ((A.Y <= Y) != (B.Y <= Y))
				{
					Crossings.Add(A.X + (B.X - A.X) * (Y - A.Y) / (B.Y - A.Y));
				}
			}
			Crossings.Sort();
			for (int32 Index = 0; Index + 1 < Crossings.Num(); Index += 2)
			{
				Lake.Hatch.Add(FVector2f(Crossings[Index] + 3.f, Y));
				Lake.Hatch.Add(FVector2f(Crossings[Index + 1] - 3.f, Y));
			}
		}
	}
}

TFuture<TSharedPtr<FBCMapData>> FBCMapData::Load(UBCDataSubsystem* Data)
{
	const TSharedPtr<FBCMapData> Map = MakeShared<FBCMapData>();
	TArray<FBCMapLine> Straight;
	if (Data)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			FBCMapPlace& Place = Map->Places.AddDefaulted_GetRef();
			Place.Id = Pair.Key;
			Place.Type = Pair.Value.Type;
			Place.Name = Pair.Value.Name;
			Place.Position = FromWorld(Pair.Value.Position);
			Place.Radius = Pair.Value.Radius * 0.01f;
		}
		// The sign of a house stands at its door. The place is a point somewhere on the lot: the bank and the store of Grapevine had theirs on the empty ground behind them.
		const TSharedPtr<FJsonObject> Made = ReadFile(TEXT("place_doors.json"));
		const TSharedPtr<FJsonObject>* Doors = nullptr;
		if (Made.IsValid() && Made->TryGetObjectField(TEXT("doors"), Doors))
		{
			for (FBCMapPlace& Place : Map->Places)
			{
				const TArray<TSharedPtr<FJsonValue>>* Door = nullptr;
				if (Place.Radius <= 0.f && (*Doors)->TryGetArrayField(Place.Id.ToString(), Door) && Door->Num() == 2)
				{
					Place.Position = FromWorld(FVector((*Door)[0]->AsNumber() * 100.0, (*Door)[1]->AsNumber() * 100.0, 0.0));
				}
			}
		}
		// Three small towns are no location of the game's data, but no map would leave them out. Map metres.
		struct FHamlet { const TCHAR* Id; const TCHAR* Name; float X; float Y; float Radius; };
		static const FHamlet Hamlets[] = { { TEXT("grapevine"), TEXT("Grapevine"), -683.f, 71.f, 114.f }, { TEXT("stringtown"), TEXT("Stringtown"), 41.f, -432.f, 105.f }, { TEXT("kilgore"), TEXT("Kilgore"), 972.f, 831.f, 118.f } };
		for (const FHamlet& Hamlet : Hamlets)
		{
			if (!Map->FindPlace(FName(Hamlet.Id)))
			{
				FBCMapPlace& Place = Map->Places.AddDefaulted_GetRef();
				Place.Id = FName(Hamlet.Id);
				Place.Type = TEXT("town");
				Place.Name = Hamlet.Name;
				Place.Position = FVector2f(Hamlet.X, Hamlet.Y);
				Place.Radius = Hamlet.Radius;
			}
		}
		const TArray<TSharedPtr<FJsonValue>>& World = Data->GetBucket(TEXT("world"));
		const TSharedPtr<FJsonObject>* Root = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Links = nullptr;
		if (World.Num() > 0 && World[0].IsValid() && World[0]->TryGetObject(Root) && (*Root)->TryGetArrayField(TEXT("roads"), Links))
		{
			for (const TSharedPtr<FJsonValue>& Link : *Links)
			{
				const TArray<TSharedPtr<FJsonValue>>* Parts = nullptr;
				if (!Link.IsValid() || !Link->TryGetArray(Parts) || Parts->Num() < 3)
				{
					continue;
				}
				const FBCMapPlace* From = Map->FindPlace(FName(*(*Parts)[0]->AsString()));
				const FBCMapPlace* To = Map->FindPlace(FName(*(*Parts)[1]->AsString()));
				if (From && To)
				{
					FBCMapLine& Line = Straight.AddDefaulted_GetRef();
					const FString Kind = (*Parts)[2]->AsString();
					Line.Kind = Kind == TEXT("highway") ? EBCMapLine::Highway : Kind == TEXT("dirt") ? EBCMapLine::Dirt : EBCMapLine::Road;
					Line.Points = { From->Position, To->Position };
					Bounds(Line.Points, Line.Min, Line.Max);
				}
			}
		}
	}

	return Async(EAsyncExecution::ThreadPool, [Map, Links = MoveTemp(Straight)]() -> TSharedPtr<FBCMapData>
	{
		if (const TSharedPtr<FJsonObject> Network = ReadFile(TEXT("network.json")))
		{
			ReadLines(*Map, *Network, TEXT("rivers"), EBCMapLine::River, false);
			ReadLines(*Map, *Network, TEXT("paths"), EBCMapLine::Path, false);
			ReadLines(*Map, *Network, TEXT("edges"), EBCMapLine::Road, true);
			ReadLines(*Map, *Network, TEXT("rail"), EBCMapLine::Rail, false);
		}
		if (Map->Lines.IsEmpty())
		{
			Map->Lines = Links;
		}
		const TSharedPtr<FJsonObject> Structures = ReadFile(TEXT("structures.json"));
		const TArray<TSharedPtr<FJsonValue>>* Waters = nullptr;
		if (Structures.IsValid() && Structures->TryGetArrayField(TEXT("lakes"), Waters))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Waters)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Object))
				{
					FBCMapLake Lake;
					(*Object)->TryGetStringField(TEXT("name"), Lake.Name);
					Lake.Outline = ReadPoints(**Object);
					if (Lake.Outline.Num() > 2)
					{
						Bounds(Lake.Outline, Lake.Min, Lake.Max);
						HatchLake(Lake);
						Map->Lakes.Add(MoveTemp(Lake));
					}
				}
			}
		}
		return Map;
	});
}

const FBCMapPlace* FBCMapData::FindTown(const FVector2f& Map) const
{
	const FBCMapPlace* Best = nullptr;
	float BestShare = 1.f;
	for (const FBCMapPlace& Place : Places)
	{
		const float Share = Place.Radius > 0.f ? FVector2f::Distance(Map, Place.Position) / Place.Radius : 2.f;
		if (Share < BestShare)
		{
			BestShare = Share;
			Best = &Place;
		}
	}
	return Best;
}

FString FBCMapData::FindStreet(const FVector2f& Map) const
{
	const FBCMapLine* Best = nullptr;
	float BestDistance = 14.f;
	for (const FBCMapLine& Line : Lines)
	{
		if (Line.Name.IsEmpty() || Line.Kind >= EBCMapLine::Path || Map.X < Line.Min.X - 14.f || Map.Y < Line.Min.Y - 14.f || Map.X > Line.Max.X + 14.f || Map.Y > Line.Max.Y + 14.f)
		{
			continue;
		}
		for (int32 Index = 1; Index < Line.Points.Num(); ++Index)
		{
			const float Distance = DistanceToSegment(Map, Line.Points[Index - 1], Line.Points[Index]);
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = &Line;
			}
		}
	}
	return Best ? Best->Name : FString();
}
