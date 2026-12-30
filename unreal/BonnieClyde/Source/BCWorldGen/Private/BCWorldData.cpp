#include "BCWorldData.h"

#include "BCWorldFile.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY(LogBCWorldGen);

namespace
{
	FString WorldDataFile(const FString& Name)
	{
		return FPaths::ProjectContentDir() / TEXT("Data") / TEXT("World") / Name;
	}

	/** The editor asked for the files to be read again: what other modules read a moment ago does not count. */
	bool GReadAgain = false;

	TSharedPtr<FJsonObject> LoadWorldJson(const TCHAR* Name)
	{
		if (!GReadAgain && FCString::Strcmp(Name, TEXT("network.json")) == 0)
		{
			// Traffic and the vehicles want the same megabyte at the same moment.
			if (const TSharedPtr<FJsonObject> Shared = BCReadWorldFile(Name))
			{
				return Shared;
			}
		}
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (!FFileHelper::LoadFileToString(Text, *WorldDataFile(Name)))
		{
			UE_LOG(LogBCWorldGen, Error, TEXT("Missing Content/Data/World/%s. Run tools/worldgen/gen.py."), Name);
			return nullptr;
		}
		const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			UE_LOG(LogBCWorldGen, Error, TEXT("Content/Data/World/%s is not valid JSON."), Name);
			return nullptr;
		}
		return Root;
	}

	FString JsonText(const FJsonObject& Object, const TCHAR* Key)
	{
		FString Out;
		Object.TryGetStringField(Key, Out);
		return Out;
	}

	FName JsonId(const FJsonObject& Object, const TCHAR* Key)
	{
		const FString Value = JsonText(Object, Key);
		return Value.IsEmpty() ? NAME_None : FName(*Value);
	}

	float JsonNumber(const FJsonObject& Object, const TCHAR* Key, float Default = 0.f)
	{
		double Out = Default;
		Object.TryGetNumberField(Key, Out);
		return static_cast<float>(Out);
	}

	bool JsonFlag(const FJsonObject& Object, const TCHAR* Key)
	{
		bool bOut = false;
		Object.TryGetBoolField(Key, bOut);
		return bOut;
	}

	FVector ToVector(const TArray<TSharedPtr<FJsonValue>>& Values)
	{
		return Values.Num() < 3 ? FVector::ZeroVector : FVector(Values[0]->AsNumber(), Values[1]->AsNumber(), Values[2]->AsNumber());
	}

	FVector JsonVector(const FJsonObject& Object, const TCHAR* Key)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		return Object.TryGetArrayField(Key, Values) ? ToVector(*Values) : FVector::ZeroVector;
	}

	TArray<FVector> JsonPoints(const FJsonObject& Object, const TCHAR* Key = TEXT("pts"))
	{
		TArray<FVector> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object.TryGetArrayField(Key, Values))
		{
			Out.Reserve(Values->Num());
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				Out.Add(ToVector(Value->AsArray()));
			}
		}
		return Out;
	}

	TArray<float> JsonNumbers(const FJsonObject& Object, const TCHAR* Key)
	{
		TArray<float> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object.TryGetArrayField(Key, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				Out.Add(static_cast<float>(Value->AsNumber()));
			}
		}
		return Out;
	}

	void JsonForEach(const FJsonObject& Root, const TCHAR* Key, TFunctionRef<void(const FJsonObject&)> Visit)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Root.TryGetArrayField(Key, Values))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Object) && Object->IsValid())
			{
				Visit(**Object);
			}
		}
	}

	FBCLineData JsonLine(const FJsonObject& Object)
	{
		FBCLineData Out;
		Out.Id = JsonId(Object, TEXT("id"));
		Out.Kind = JsonId(Object, TEXT("kind"));
		Out.Half = JsonNumber(Object, TEXT("half"));
		Out.Points = JsonPoints(Object);
		return Out;
	}

	EBCRoadClass ParseRoadClass(const FString& Kind)
	{
		if (Kind == TEXT("highway")) { return EBCRoadClass::Highway; }
		if (Kind == TEXT("dirt")) { return EBCRoadClass::Dirt; }
		if (Kind == TEXT("street")) { return EBCRoadClass::Street; }
		if (Kind == TEXT("alley")) { return EBCRoadClass::Alley; }
		return EBCRoadClass::Road;
	}
}

bool FBCGrid::Load(const FString& Name)
{
	TArray<uint8> File;
	if (!FFileHelper::LoadFileToArray(File, *WorldDataFile(Name + TEXT(".bcz"))))
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("Missing Content/Data/World/%s.bcz. Run tools/worldgen/gen.py."), *Name);
		return false;
	}

	constexpr int32 HeaderBytes = 28;
	int32 Header[6] = {};
	if (File.Num() < HeaderBytes || FMemory::Memcmp(File.GetData(), "BCZ1", 4) != 0)
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("%s.bcz has the wrong header."), *Name);
		return false;
	}
	FMemory::Memcpy(Header, File.GetData() + 4, sizeof(Header));
	Width = Header[0];
	Height = Header[1];
	BytesPerSample = Header[2];
	const bool bDelta = Header[3] == 1;
	const int32 RawSize = Header[4];
	const int32 PackedSize = Header[5];
	if (Width <= 0 || Height <= 0 || (BytesPerSample != 1 && BytesPerSample != 2) || static_cast<int64>(Width) * Height * BytesPerSample != RawSize || PackedSize != File.Num() - HeaderBytes)
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("%s.bcz is damaged."), *Name);
		return false;
	}

	Bytes.SetNumUninitialized(RawSize);
	if (!FCompression::UncompressMemory(NAME_Zlib, Bytes.GetData(), RawSize, File.GetData() + HeaderBytes, PackedSize))
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("%s.bcz could not be unpacked."), *Name);
		Bytes.Empty();
		return false;
	}

	if (bDelta)
	{
		for (int32 Row = 0; Row < Height; ++Row)
		{
			if (BytesPerSample == 2)
			{
				uint16* Samples = reinterpret_cast<uint16*>(Bytes.GetData()) + static_cast<int64>(Row) * Width;
				for (int32 Index = 1; Index < Width; ++Index)
				{
					Samples[Index] = static_cast<uint16>(Samples[Index] + Samples[Index - 1]);
				}
			}
			else
			{
				uint8* Samples = Bytes.GetData() + static_cast<int64>(Row) * Width;
				for (int32 Index = 1; Index < Width; ++Index)
				{
					Samples[Index] = static_cast<uint8>(Samples[Index] + Samples[Index - 1]);
				}
			}
		}
	}
	return true;
}

struct FBCWorldDataHolder
{
	static TSharedPtr<FBCWorldData, ESPMode::ThreadSafe>& Instance()
	{
		static TSharedPtr<FBCWorldData, ESPMode::ThreadSafe> Shared;
		return Shared;
	}
};

TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> FBCWorldData::Get()
{
	check(IsInGameThread());
	TSharedPtr<FBCWorldData, ESPMode::ThreadSafe>& Shared = FBCWorldDataHolder::Instance();
	if (!Shared.IsValid())
	{
		Shared = MakeShared<FBCWorldData, ESPMode::ThreadSafe>();
		Shared->Load();
	}
	return Shared.ToSharedRef();
}

void FBCWorldData::Reload()
{
	FBCWorldDataHolder::Instance().Reset();
	GReadAgain = true;
}

void FBCWorldData::Load()
{
	const double Start = FPlatformTime::Seconds();
	bValid = LoadNetwork();
	GReadAgain = false;
	bValid &= LoadLots();
	bValid &= LoadStructures();
	bValid &= LoadScatter();
	bValid &= LoadPlants();
	bValid &= HeightGrid.Load(TEXT("height")) && HeightGrid.Width == GridSize && HeightGrid.Height == GridSize && HeightGrid.BytesPerSample == 2;
	bValid &= CoverGrid.Load(TEXT("cover")) && CoverGrid.Width == GridSize && CoverGrid.Height == GridSize && CoverGrid.BytesPerSample == 1;
	UE_LOG(LogBCWorldGen, Log, TEXT("World data %s in %.2f s: %d roads, %d lots, %d plants."), bValid ? TEXT("read") : TEXT("incomplete"), FPlatformTime::Seconds() - Start, Edges.Num(), Lots.Num(), Plants.Num());
}

void FBCWorldData::AddSegment(TMap<FIntPoint, TArray<FSegment>>& Cells, const FVector& From, const FVector& To, float Reach, int32 Line, int32 Point)
{
	const FIntPoint Min = CellOf(FMath::Min(From.X, To.X) - Reach, FMath::Min(From.Y, To.Y) - Reach);
	const FIntPoint Max = CellOf(FMath::Max(From.X, To.X) + Reach, FMath::Max(From.Y, To.Y) + Reach);
	for (int32 CellX = Min.X; CellX <= Max.X; ++CellX)
	{
		for (int32 CellY = Min.Y; CellY <= Max.Y; ++CellY)
		{
			Cells.FindOrAdd(FIntPoint(CellX, CellY)).Add({ Line, Point });
		}
	}
}

bool FBCWorldData::LoadNetwork()
{
	const TSharedPtr<FJsonObject> Root = LoadWorldJson(TEXT("network.json"));
	if (!Root.IsValid())
	{
		return false;
	}

	JsonForEach(*Root, TEXT("nodes"), [this](const FJsonObject& Object)
	{
		FBCRoadNodeData& Node = Nodes.AddDefaulted_GetRef();
		Node.Position = JsonVector(Object, TEXT("pos"));
		Node.Place = JsonId(Object, TEXT("place"));
	});
	JsonForEach(*Root, TEXT("edges"), [this](const FJsonObject& Object)
	{
		FBCRoadEdgeData Edge;
		Edge.Id = JsonId(Object, TEXT("id"));
		Edge.Name = JsonText(Object, TEXT("name"));
		Edge.Surface = JsonText(Object, TEXT("surface"));
		Edge.Town = JsonId(Object, TEXT("town"));
		Edge.Class = ParseRoadClass(JsonText(Object, TEXT("kind")));
		Edge.A = static_cast<int32>(JsonNumber(Object, TEXT("a"), -1.f));
		Edge.B = static_cast<int32>(JsonNumber(Object, TEXT("b"), -1.f));
		Edge.Half = JsonNumber(Object, TEXT("half"), 300.f);
		Edge.Walk = JsonNumber(Object, TEXT("walk"));
		Edge.SpeedMph = JsonNumber(Object, TEXT("speed"), 25.f);
		Edge.Points = JsonPoints(Object);
		if (!Nodes.IsValidIndex(Edge.A) || !Nodes.IsValidIndex(Edge.B) || Edge.Points.Num() < 2)
		{
			UE_LOG(LogBCWorldGen, Warning, TEXT("network.json: road %s is broken and was left out."), *Edge.Id.ToString());
			return;
		}

		const int32 Index = Edges.Num();
		for (int32 Point = 0; Point + 1 < Edge.Points.Num(); ++Point)
		{
			Edge.Length += static_cast<float>(FVector::Dist(Edge.Points[Point], Edge.Points[Point + 1]));
			AddSegment(RoadCells, Edge.Points[Point], Edge.Points[Point + 1], 0.f, Index, Point);
		}
		Nodes[Edge.A].Edges.Add(Index);
		if (Edge.B != Edge.A)
		{
			Nodes[Edge.B].Edges.Add(Index);
		}
		EdgeIndex.Add(Edge.Id, Index);
		Edges.Add(MoveTemp(Edge));
	});
	JsonForEach(*Root, TEXT("rail"), [this](const FJsonObject& Object)
	{
		FBCRailData& Track = Rail.AddDefaulted_GetRef();
		Track.Id = JsonId(Object, TEXT("id"));
		Track.Points = JsonPoints(Object);
		JsonForEach(Object, TEXT("stations"), [&Track](const FJsonObject& Station)
		{
			Track.Stations.Emplace(JsonId(Station, TEXT("place")), JsonNumber(Station, TEXT("s")));
		});
	});
	JsonForEach(*Root, TEXT("rivers"), [this](const FJsonObject& Object)
	{
		FBCRiverData River;
		River.Id = JsonId(Object, TEXT("id"));
		River.Name = JsonText(Object, TEXT("name"));
		River.Color = JsonId(Object, TEXT("color"));
		River.bDry = JsonFlag(Object, TEXT("dry"));
		River.Points = JsonPoints(Object);
		River.Half = JsonNumbers(Object, TEXT("half"));
		River.Depth = JsonNumbers(Object, TEXT("depth"));
		River.Speed = JsonNumbers(Object, TEXT("speed"));
		if (River.Points.Num() < 2 || River.Half.Num() != River.Points.Num() || River.Depth.Num() != River.Points.Num() || River.Speed.Num() != River.Points.Num())
		{
			UE_LOG(LogBCWorldGen, Warning, TEXT("network.json: river %s is broken and was left out."), *River.Id.ToString());
			return;
		}
		const int32 Index = Rivers.Num();
		for (int32 Point = 0; Point + 1 < River.Points.Num(); ++Point)
		{
			AddSegment(RiverCells, River.Points[Point], River.Points[Point + 1], FMath::Max(River.Half[Point], River.Half[Point + 1]) * 1.25f + 100.f, Index, Point);
		}
		Rivers.Add(MoveTemp(River));
	});
	JsonForEach(*Root, TEXT("paths"), [this](const FJsonObject& Object) { Paths.Add(JsonLine(Object)); });
	JsonForEach(*Root, TEXT("fences"), [this](const FJsonObject& Object) { Fences.Add(JsonLine(Object)); });
	return Edges.Num() > 0;
}

bool FBCWorldData::LoadLots()
{
	const TSharedPtr<FJsonObject> Root = LoadWorldJson(TEXT("lots.json"));
	if (!Root.IsValid())
	{
		return false;
	}
	JsonForEach(*Root, TEXT("lots"), [this](const FJsonObject& Object)
	{
		FBCLot& Lot = Lots.AddDefaulted_GetRef();
		Lot.Id = JsonId(Object, TEXT("id"));
		Lot.Location = JsonId(Object, TEXT("location"));
		Lot.Town = JsonId(Object, TEXT("town"));
		Lot.District = JsonId(Object, TEXT("district"));
		Lot.Zone = JsonId(Object, TEXT("zone"));
		Lot.Kind = JsonId(Object, TEXT("kind"));
		Lot.Street = JsonText(Object, TEXT("street"));
		Lot.Edge = JsonId(Object, TEXT("edge"));
		Lot.Position = JsonVector(Object, TEXT("pos"));
		Lot.Front = JsonVector(Object, TEXT("front"));
		Lot.Yaw = JsonNumber(Object, TEXT("yaw"));
		Lot.Width = JsonNumber(Object, TEXT("w"));
		Lot.Depth = JsonNumber(Object, TEXT("d"));
		Lot.Floors = static_cast<int32>(JsonNumber(Object, TEXT("floors"), 1.f));
		Lot.bCorner = JsonFlag(Object, TEXT("corner"));
	});
	return Lots.Num() > 0;
}

bool FBCWorldData::LoadStructures()
{
	const TSharedPtr<FJsonObject> Root = LoadWorldJson(TEXT("structures.json"));
	if (!Root.IsValid())
	{
		return false;
	}
	const auto AddBridge = [this](const FJsonObject& Object)
	{
		FBCBridgeData& Bridge = Bridges.AddDefaulted_GetRef();
		Bridge.Id = JsonId(Object, TEXT("id"));
		Bridge.Type = JsonId(Object, TEXT("type"));
		TArray<FString> RoadIds;
		if (Object.TryGetStringArrayField(TEXT("edges"), RoadIds))
		{
			for (const FString& Name : RoadIds)
			{
				Bridge.Edges.Add(FName(*Name));
			}
		}
		else if (Object.HasField(TEXT("edge")))
		{
			Bridge.Edges.Add(JsonId(Object, TEXT("edge")));
		}
		Bridge.Rail = JsonId(Object, TEXT("rail"));
		Bridge.Half = JsonNumber(Object, TEXT("half"), 300.f);
		Bridge.WaterZ = JsonNumber(Object, TEXT("deck"));
		Bridge.Points = JsonPoints(Object);
	};
	JsonForEach(*Root, TEXT("bridges"), AddBridge);
	JsonForEach(*Root, TEXT("culverts"), AddBridge);
	JsonForEach(*Root, TEXT("levees"), [this](const FJsonObject& Object) { Levees.Add(JsonLine(Object)); });
	JsonForEach(*Root, TEXT("crossings"), [this](const FJsonObject& Object)
	{
		FBCCrossingData& Crossing = Crossings.AddDefaulted_GetRef();
		Crossing.Position = JsonVector(Object, TEXT("pos"));
		Crossing.Yaw = JsonNumber(Object, TEXT("yaw"));
		Crossing.Edge = JsonId(Object, TEXT("edge"));
		Crossing.Rail = JsonId(Object, TEXT("rail"));
	});
	JsonForEach(*Root, TEXT("tunnels"), [this](const FJsonObject& Object)
	{
		FBCTunnelData& Tunnel = Tunnels.AddDefaulted_GetRef();
		Tunnel.Info.Id = JsonId(Object, TEXT("id"));
		Tunnel.Info.Kind = JsonId(Object, TEXT("kind"));
		Tunnel.Info.Name = JsonText(Object, TEXT("name"));
		Tunnel.Info.HalfWidth = JsonNumber(Object, TEXT("half"), 150.f);
		Tunnel.Info.Height = JsonNumber(Object, TEXT("height"), 250.f);
		Tunnel.Info.Points = JsonPoints(Object);
		Tunnel.Joins = JsonId(Object, TEXT("joins"));
		JsonForEach(Object, TEXT("portals"), [&Tunnel](const FJsonObject& Portal)
		{
			FBCPortalData& Out = Tunnel.Portals.AddDefaulted_GetRef();
			Out.Type = JsonId(Portal, TEXT("type"));
			Out.Position = JsonVector(Portal, TEXT("pos"));
			Out.Top = Portal.HasField(TEXT("top")) ? JsonVector(Portal, TEXT("top")) : Out.Position;
			Out.Yaw = JsonNumber(Portal, TEXT("yaw"));
			Tunnel.Info.Entrances.Add(Out.Position);
			Tunnel.Info.Tops.Add(Out.Top);
		});
		JsonForEach(Object, TEXT("ladders"), [&Tunnel](const FJsonObject& Ladder)
		{
			const FVector Bottom = JsonVector(Ladder, TEXT("bottom"));
			const FVector Top = JsonVector(Ladder, TEXT("top"));
			Tunnel.Ladders.Emplace(Bottom, Top);
			Tunnel.Info.Entrances.Add(Bottom);
			Tunnel.Info.Tops.Add(Top);
		});
		JsonForEach(Object, TEXT("chambers"), [&Tunnel](const FJsonObject& Chamber)
		{
			Tunnel.Chambers.Emplace(JsonVector(Chamber, TEXT("pos")), JsonNumber(Chamber, TEXT("r"), 400.f));
		});
		TunnelInfos.Add(Tunnel.Info);
	});
	JsonForEach(*Root, TEXT("lakes"), [this](const FJsonObject& Object)
	{
		FBCLakeData& Lake = Lakes.AddDefaulted_GetRef();
		Lake.Id = JsonId(Object, TEXT("id"));
		Lake.Name = JsonText(Object, TEXT("name"));
		Lake.Color = JsonId(Object, TEXT("color"));
		Lake.bSwamp = JsonFlag(Object, TEXT("swamp"));
		Lake.Level = JsonNumber(Object, TEXT("level"));
		Lake.Depth = JsonNumber(Object, TEXT("depth"));
		Lake.Points = JsonPoints(Object);
		for (const FVector& Point : Lake.Points)
		{
			Lake.Bounds += FVector2D(Point.X, Point.Y);
		}
	});
	return true;
}

bool FBCWorldData::LoadScatter()
{
	const TSharedPtr<FJsonObject> Root = LoadWorldJson(TEXT("scatter.json"));
	if (!Root.IsValid())
	{
		return false;
	}
	JsonForEach(*Root, TEXT("plants"), [this](const FJsonObject& Object)
	{
		FBCPlantSpecies& Entry = Species.AddDefaulted_GetRef();
		Entry.Id = JsonId(Object, TEXT("id"));
		Entry.Trunk = JsonNumber(Object, TEXT("trunk"));
		Entry.Cull = JsonNumber(Object, TEXT("cull"));
		Entry.Sink = JsonNumber(Object, TEXT("sink"));
		Entry.Tilt = JsonNumber(Object, TEXT("tilt"));
		Entry.bCanFall = JsonNumber(Object, TEXT("fell")) > 0.f;
		Entry.bSolid = JsonText(Object, TEXT("solid")) == TEXT("full");
		Object.TryGetStringArrayField(TEXT("models"), Entry.Models);
	});
	JsonForEach(*Root, TEXT("cover"), [this](const FJsonObject& Object)
	{
		FBCGroundMix& Mix = Ground.AddDefaulted_GetRef();
		Mix.Id = JsonId(Object, TEXT("id"));
		JsonForEach(Object, TEXT("items"), [&Mix](const FJsonObject& Source)
		{
			FBCGroundItem& Item = Mix.Items.AddDefaulted_GetRef();
			Item.Model = JsonId(Source, TEXT("model"));
			Item.PerSquareMetre = JsonNumber(Source, TEXT("n"));
			Item.Patch = JsonNumber(Source, TEXT("patch"));
			Item.Rows = JsonNumber(Source, TEXT("rows"));
			Item.Tilt = JsonNumber(Source, TEXT("tilt"));
			const TArray<float> Range = JsonNumbers(Source, TEXT("h"));
			if (Range.Num() == 2)
			{
				Item.MinScale = Range[0];
				Item.MaxScale = Range[1];
			}
		});
	});
	return Species.Num() > 0 && Ground.Num() > 0;
}

bool FBCWorldData::LoadPlants()
{
	TArray<uint8> File;
	if (!FFileHelper::LoadFileToArray(File, *WorldDataFile(TEXT("trees.bin"))) || File.Num() < 16 || FMemory::Memcmp(File.GetData(), "BCT1", 4) != 0)
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("Content/Data/World/trees.bin is missing or damaged."));
		return false;
	}
	int32 Header[3] = {};
	FMemory::Memcpy(Header, File.GetData() + 4, sizeof(Header));
	const int64 Starts = static_cast<int64>(Header[2]) * Header[2] + 1;
	const int64 Expected = 16 + Starts * 4 + static_cast<int64>(Header[0]) * sizeof(FBCPlant);
	if (Header[0] < 0 || Header[1] <= 0 || Header[2] <= 0 || Expected != File.Num())
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("Content/Data/World/trees.bin has the wrong size."));
		return false;
	}
	TileSize = Header[1];
	TilesPerSide = Header[2];
	TileStart.SetNumUninitialized(static_cast<int32>(Starts));
	FMemory::Memcpy(TileStart.GetData(), File.GetData() + 16, Starts * 4);
	Plants.SetNumUninitialized(Header[0]);
	FMemory::Memcpy(Plants.GetData(), File.GetData() + 16 + Starts * 4, static_cast<int64>(Header[0]) * sizeof(FBCPlant));
	for (FBCPlant& Plant : Plants)
	{
		Plant.Species = static_cast<uint8>(FMath::Min<int32>(Plant.Species, FMath::Max(0, Species.Num() - 1)));
	}
	return true;
}

float FBCWorldData::HeightAt(double X, double Y) const
{
	if (!HeightGrid.IsValid())
	{
		return 0.f;
	}
	const double U = FMath::Clamp((X - Origin) / 100.0, 0.0, GridSize - 1.0001);
	const double V = FMath::Clamp((Y - Origin) / 100.0, 0.0, GridSize - 1.0001);
	const int32 IX = static_cast<int32>(U);
	const int32 IY = static_cast<int32>(V);
	const double FX = U - IX;
	const double FY = V - IY;
	const double H00 = HeightGrid.At16(IX, IY);
	const double H10 = HeightGrid.At16(IX + 1, IY);
	const double H01 = HeightGrid.At16(IX, IY + 1);
	const double H11 = HeightGrid.At16(IX + 1, IY + 1);
	return static_cast<float>(((H00 * (1.0 - FX) + H10 * FX) * (1.0 - FY) + (H01 * (1.0 - FX) + H11 * FX) * FY) * (100.0 / 256.0));
}

FVector FBCWorldData::NormalAt(double X, double Y) const
{
	const double DX = HeightAt(X - 75.0, Y) - HeightAt(X + 75.0, Y);
	const double DY = HeightAt(X, Y - 75.0) - HeightAt(X, Y + 75.0);
	return FVector(DX, DY, 150.0).GetSafeNormal();
}

uint8 FBCWorldData::CoverAt(double X, double Y) const
{
	if (!CoverGrid.IsValid())
	{
		return 0;
	}
	const int32 IX = FMath::Clamp(FMath::RoundToInt32((X - Origin) / 100.0), 0, GridSize - 1);
	const int32 IY = FMath::Clamp(FMath::RoundToInt32((Y - Origin) / 100.0), 0, GridSize - 1);
	return CoverGrid.At8(IX, IY);
}

bool FBCWorldData::WaterAt(double X, double Y, FBCWaterSample& Out) const
{
	const float GroundZ = HeightAt(X, Y);
	bool bFound = false;
	const auto Offer = [&](FName Id, float Surface, const FVector& Flow)
	{
		if (Surface > GroundZ + 1.f && (!bFound || Surface > Out.SurfaceZ))
		{
			Out.Id = Id;
			Out.SurfaceZ = Surface;
			Out.Depth = Surface - GroundZ;
			Out.Flow = Flow;
			bFound = true;
		}
	};

	if (const TArray<FSegment>* Segments = RiverCells.Find(CellOf(X, Y)))
	{
		// The closest stretch decides, or a bend could lend its level to the wrong bank.
		double Best = TNumericLimits<double>::Max();
		const FBCRiverData* BestRiver = nullptr;
		int32 BestPoint = 0;
		double BestAlpha = 0.0;
		for (const FSegment& Segment : *Segments)
		{
			const FBCRiverData& River = Rivers[Segment.Line];
			const FVector2D From(River.Points[Segment.Point]);
			const FVector2D To(River.Points[Segment.Point + 1]);
			const FVector2D Along = To - From;
			const double Alpha = FMath::Clamp((FVector2D(X, Y) - From).Dot(Along) / FMath::Max(1.0, Along.SizeSquared()), 0.0, 1.0);
			const double Distance = FVector2D::Distance(FVector2D(X, Y), From + Along * Alpha) / FMath::Max(1.0, FMath::Lerp<double>(River.Half[Segment.Point], River.Half[Segment.Point + 1], Alpha));
			if (Distance < Best)
			{
				Best = Distance;
				BestRiver = &River;
				BestPoint = Segment.Point;
				BestAlpha = Alpha;
			}
		}
		if (BestRiver && Best < 1.25 && !BestRiver->bDry)
		{
			const FVector& From = BestRiver->Points[BestPoint];
			const FVector& To = BestRiver->Points[BestPoint + 1];
			const FVector Direction = (To - From).GetSafeNormal2D();
			// Fastest in the middle, slack along the banks.
			const double Speed = BestRiver->Speed[BestPoint] * FMath::Max(0.0, 1.0 - FMath::Square(Best));
			Offer(BestRiver->Id, static_cast<float>(FMath::Lerp(From.Z, To.Z, BestAlpha)), Direction * Speed);
		}
	}

	for (const FBCLakeData& Lake : Lakes)
	{
		const FVector2D Point(X, Y);
		if (!Lake.Bounds.IsInside(Point))
		{
			continue;
		}
		bool bInside = false;
		for (int32 Index = 0, Last = Lake.Points.Num() - 1; Index < Lake.Points.Num(); Last = Index++)
		{
			const FVector& A = Lake.Points[Index];
			const FVector& B = Lake.Points[Last];
			if ((A.Y > Y) != (B.Y > Y) && X < (B.X - A.X) * (Y - A.Y) / (B.Y - A.Y) + A.X)
			{
				bInside = !bInside;
			}
		}
		if (bInside)
		{
			Offer(Lake.Id, Lake.Level, FVector::ZeroVector);
		}
	}
	return bFound;
}

bool FBCWorldData::NearestRoad(const FVector& Location, float MaxDistance, FBCRoadPoint& Out) const
{
	double Best = FMath::Square(static_cast<double>(MaxDistance));
	bool bFound = false;
	const FVector2D Point(Location.X, Location.Y);
	const FIntPoint Center = CellOf(Location.X, Location.Y);
	const int32 Rings = FMath::Min(80, FMath::CeilToInt32(MaxDistance / CellSize));
	for (int32 Ring = 0; Ring <= Rings; ++Ring)
	{
		// Anything in this ring is at least this far away.
		if (bFound && FMath::Square(FMath::Max(0, Ring - 1) * CellSize) > Best)
		{
			break;
		}
		for (int32 DX = -Ring; DX <= Ring; ++DX)
		{
			const int32 Step = FMath::Abs(DX) == Ring ? 1 : FMath::Max(1, 2 * Ring);
			for (int32 DY = -Ring; DY <= Ring; DY += Step)
			{
				const TArray<FSegment>* Segments = RoadCells.Find(FIntPoint(Center.X + DX, Center.Y + DY));
				if (!Segments)
				{
					continue;
				}
				for (const FSegment& Segment : *Segments)
				{
					const FBCRoadEdgeData& Edge = Edges[Segment.Line];
					const FVector& From = Edge.Points[Segment.Point];
					const FVector& To = Edge.Points[Segment.Point + 1];
					const FVector2D Along(To - From);
					const double Alpha = FMath::Clamp((Point - FVector2D(From)).Dot(Along) / FMath::Max(1.0, Along.SizeSquared()), 0.0, 1.0);
					const FVector OnRoad = FMath::Lerp(From, To, Alpha);
					const double Distance = FVector2D::DistSquared(Point, FVector2D(OnRoad));
					if (Distance < Best)
					{
						Best = Distance;
						bFound = true;
						Out.Edge = Segment.Line;
						Out.Position = OnRoad;
						Out.Direction = (To - From).GetSafeNormal();
					}
				}
			}
		}
	}
	if (bFound)
	{
		const FBCRoadEdgeData& Edge = Edges[Out.Edge];
		Out.Id = Edge.Id;
		Out.Name = Edge.Name;
		Out.Class = Edge.Class;
		Out.HalfWidth = Edge.Half;
		Out.SpeedMph = Edge.SpeedMph;
		Out.Distance = static_cast<float>(FMath::Sqrt(Best));
	}
	return bFound;
}

int32 FBCWorldData::FindEdge(FName Id) const
{
	const int32* Found = EdgeIndex.Find(Id);
	return Found ? *Found : INDEX_NONE;
}

int32 FBCWorldData::CoverClass(FName Id) const
{
	return Ground.IndexOfByPredicate([Id](const FBCGroundMix& Mix) { return Mix.Id == Id; });
}
