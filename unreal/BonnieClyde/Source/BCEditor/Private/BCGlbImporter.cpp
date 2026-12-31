#include "BCGlbImporter.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "BCModelAsset.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "PhysicsEngine/ConvexElem.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/Package.h"

namespace BCGlb
{
	using FJsonPtr = TSharedPtr<FJsonObject>;
	using FJsonArray = TArray<TSharedPtr<FJsonValue>>;

	/** More meshes than this and the artist did not join them: only the ones known to move stay separate. */
	constexpr int32 MaxSeparateParts = 48;
	/** Stands for all parts together. */
	constexpr int32 WholePart = -2;

	int32 GetInt(const FJsonPtr& Object, const TCHAR* Name, int32 Default)
	{
		double Value = 0.0;
		return Object.IsValid() && Object->TryGetNumberField(Name, Value) ? static_cast<int32>(Value) : Default;
	}

	const FJsonArray& GetArray(const FJsonPtr& Object, const TCHAR* Name)
	{
		static const FJsonArray Empty;
		const FJsonArray* Found = nullptr;
		return Object.IsValid() && Object->TryGetArrayField(Name, Found) ? *Found : Empty;
	}

	FJsonPtr GetChild(const FJsonPtr& Object, const TCHAR* Name)
	{
		const FJsonPtr* Found = nullptr;
		return Object.IsValid() && Object->TryGetObjectField(Name, Found) ? *Found : FJsonPtr();
	}

	FJsonPtr GetEntry(const FJsonArray& Array, int32 Index)
	{
		const FJsonPtr* Found = nullptr;
		return Array.IsValidIndex(Index) && Array[Index].IsValid() && Array[Index]->TryGetObject(Found) ? *Found : FJsonPtr();
	}

	TArray<double> GetNumbers(const FJsonPtr& Object, const TCHAR* Name, int32 Count)
	{
		TArray<double> Numbers;
		for (const TSharedPtr<FJsonValue>& Value : GetArray(Object, Name))
		{
			double Number = 0.0;
			if (Value.IsValid())
			{
				Value->TryGetNumber(Number);
			}
			Numbers.Add(Number);
		}
		if (Numbers.Num() != Count)
		{
			Numbers.Reset();
		}
		return Numbers;
	}

	// glTF: metres, X left of the model as seen from behind it, Y up, front +Z. Unreal: centimetres, X front, Y right, Z up.
	FVector ToUnreal(double X, double Y, double Z)
	{
		return FVector(Z, -X, Y);
	}

	struct FNode
	{
		FString Name;
		int32 Parent = INDEX_NONE;
		TArray<int32> Children;
		int32 Mesh = INDEX_NONE;
		FTransform World;
		bool bCollision = false;
		bool bSkipped = false;
		/** This node or something below it has triangles that are drawn. */
		bool bHasGeometry = false;
		/** Index into the list of parts that this node belongs to. */
		int32 Part = INDEX_NONE;
	};

	struct FPart
	{
		FName Name;
		int32 Node = INDEX_NONE;
		int32 Parent = INDEX_NONE;
		/** Pivot in the space of the model, without scale. */
		FTransform Frame;
		TArray<int32> Nodes;
	};

	struct FPrimitive
	{
		TArray<float> Positions;
		TArray<float> Normals;
		TArray<float> Uvs[2];
		TArray<float> Colors;
		int32 ColorComponents = 0;
		TArray<uint32> Indices;
		FName Material;
	};

	/** The file: a JSON text and one block of bytes. */
	class FFile
	{
	public:
		bool Load(const FString& Path, FString& Error)
		{
			if (!FFileHelper::LoadFileToArray(Bytes, *Path))
			{
				Error = TEXT("cannot be read");
				return false;
			}
			const auto Word = [this](int64 Offset)
			{
				uint32 Value = 0;
				FMemory::Memcpy(&Value, Bytes.GetData() + Offset, sizeof(Value));
				return Value;
			};
			if (Bytes.Num() < 20 || Word(0) != 0x46546C67 || Word(4) != 2)
			{
				Error = TEXT("is not a GLB file (a Git LFS pointer? run git lfs pull)");
				return false;
			}
			const int64 JsonSize = Word(12);
			if (20 + JsonSize > Bytes.Num())
			{
				Error = TEXT("is cut off");
				return false;
			}
			const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + 20), static_cast<int32>(JsonSize));
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(FString::ConstructFromPtrSize(Text.Get(), Text.Length()));
			if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
			{
				Error = TEXT("has a damaged JSON part");
				return false;
			}
			const int64 BinHeader = 20 + JsonSize;
			if (BinHeader + 8 <= Bytes.Num())
			{
				BinStart = BinHeader + 8;
				BinSize = FMath::Min<int64>(Word(BinHeader), Bytes.Num() - BinStart);
			}
			for (const TSharedPtr<FJsonValue>& Extension : GetArray(Root, TEXT("extensionsRequired")))
			{
				const FString Name = Extension->AsString();
				if (Name != TEXT("KHR_mesh_quantization") && Name != TEXT("EXT_texture_webp") && Name != TEXT("KHR_texture_transform"))
				{
					Error = TEXT("needs the extension ") + Name;
					return false;
				}
			}
			return true;
		}

		/** Reads any accessor as floats. Components is what the file has. */
		bool ReadFloats(int32 Accessor, TArray<float>& Out, int32& Components) const
		{
			FSource Source;
			if (!Open(Accessor, Source))
			{
				return false;
			}
			Components = Source.Components;
			Out.SetNumUninitialized(Source.Count * Source.Components);
			float* Target = Out.GetData();
			for (int32 Item = 0; Item < Source.Count; ++Item)
			{
				const uint8* At = Source.Data + static_cast<int64>(Item) * Source.Stride;
				for (int32 Component = 0; Component < Source.Components; ++Component, At += Source.ComponentSize)
				{
					*Target++ = ReadComponent(At, Source.Type, Source.bNormalized);
				}
			}
			return true;
		}

		bool ReadIndices(int32 Accessor, TArray<uint32>& Out) const
		{
			FSource Source;
			if (!Open(Accessor, Source) || Source.Components != 1)
			{
				return false;
			}
			Out.SetNumUninitialized(Source.Count);
			for (int32 Item = 0; Item < Source.Count; ++Item)
			{
				const uint8* At = Source.Data + static_cast<int64>(Item) * Source.Stride;
				if (Source.Type == 5125)
				{
					FMemory::Memcpy(&Out[Item], At, sizeof(uint32));
				}
				else if (Source.Type == 5123)
				{
					uint16 Value = 0;
					FMemory::Memcpy(&Value, At, sizeof(Value));
					Out[Item] = Value;
				}
				else
				{
					Out[Item] = *At;
				}
			}
			return true;
		}

		FJsonPtr Root;

	private:
		struct FSource
		{
			const uint8* Data = nullptr;
			int32 Count = 0;
			int32 Components = 0;
			int32 ComponentSize = 0;
			int32 Stride = 0;
			int32 Type = 0;
			bool bNormalized = false;
		};

		bool Open(int32 Index, FSource& Out) const
		{
			const FJsonPtr Accessor = GetEntry(GetArray(Root, TEXT("accessors")), Index);
			const FJsonPtr View = GetEntry(GetArray(Root, TEXT("bufferViews")), GetInt(Accessor, TEXT("bufferView"), INDEX_NONE));
			if (!Accessor.IsValid() || !View.IsValid() || Accessor->HasField(TEXT("sparse")))
			{
				return false;
			}
			FString Shape;
			Accessor->TryGetStringField(TEXT("type"), Shape);
			Out.Components = Shape == TEXT("SCALAR") ? 1 : Shape == TEXT("VEC2") ? 2 : Shape == TEXT("VEC3") ? 3 : Shape == TEXT("VEC4") ? 4 : 0;
			Out.Type = GetInt(Accessor, TEXT("componentType"), 0);
			Out.ComponentSize = Out.Type == 5120 || Out.Type == 5121 ? 1 : Out.Type == 5122 || Out.Type == 5123 ? 2 : Out.Type == 5125 || Out.Type == 5126 ? 4 : 0;
			Out.Count = GetInt(Accessor, TEXT("count"), 0);
			Accessor->TryGetBoolField(TEXT("normalized"), Out.bNormalized);
			if (Out.Components == 0 || Out.ComponentSize == 0 || Out.Count <= 0)
			{
				return false;
			}
			Out.Stride = FMath::Max(GetInt(View, TEXT("byteStride"), 0), Out.Components * Out.ComponentSize);
			const int64 Offset = static_cast<int64>(GetInt(View, TEXT("byteOffset"), 0)) + GetInt(Accessor, TEXT("byteOffset"), 0);
			const int64 Size = static_cast<int64>(Out.Count - 1) * Out.Stride + Out.Components * Out.ComponentSize;
			if (Offset < 0 || Offset + Size > BinSize)
			{
				return false;
			}
			Out.Data = Bytes.GetData() + BinStart + Offset;
			return true;
		}

		static float ReadComponent(const uint8* At, int32 Type, bool bNormalized)
		{
			switch (Type)
			{
			case 5120:
			{
				const float Value = *reinterpret_cast<const int8*>(At);
				return bNormalized ? FMath::Max(Value / 127.f, -1.f) : Value;
			}
			case 5121:
				return bNormalized ? *At / 255.f : *At;
			case 5122:
			{
				int16 Value = 0;
				FMemory::Memcpy(&Value, At, sizeof(Value));
				return bNormalized ? FMath::Max(Value / 32767.f, -1.f) : Value;
			}
			case 5123:
			{
				uint16 Value = 0;
				FMemory::Memcpy(&Value, At, sizeof(Value));
				return bNormalized ? Value / 65535.f : Value;
			}
			case 5125:
			{
				uint32 Value = 0;
				FMemory::Memcpy(&Value, At, sizeof(Value));
				return static_cast<float>(Value);
			}
			default:
			{
				float Value = 0.f;
				FMemory::Memcpy(&Value, At, sizeof(Value));
				return Value;
			}
			}
		}

		TArray<uint8> Bytes;
		int64 BinStart = 0;
		int64 BinSize = 0;
	};

	FTransform ReadLocalTransform(const FJsonPtr& Node)
	{
		FVector Translation = FVector::ZeroVector;
		FVector Scale = FVector::OneVector;
		FQuat Rotation = FQuat::Identity;

		const TArray<double> Matrix = GetNumbers(Node, TEXT("matrix"), 16);
		if (Matrix.Num() == 16)
		{
			// Sixteen numbers in glTF's order are the rows of Unreal's row vector form.
			FMatrix Rows;
			for (int32 Index = 0; Index < 16; ++Index)
			{
				Rows.M[Index / 4][Index % 4] = Matrix[Index];
			}
			const FTransform Decomposed(Rows);
			Translation = Decomposed.GetTranslation();
			Rotation = Decomposed.GetRotation();
			Scale = Decomposed.GetScale3D();
		}
		else
		{
			const TArray<double> T = GetNumbers(Node, TEXT("translation"), 3);
			const TArray<double> R = GetNumbers(Node, TEXT("rotation"), 4);
			const TArray<double> S = GetNumbers(Node, TEXT("scale"), 3);
			if (T.Num() == 3)
			{
				Translation = FVector(T[0], T[1], T[2]);
			}
			if (R.Num() == 4)
			{
				Rotation = FQuat(R[0], R[1], R[2], R[3]);
			}
			if (S.Num() == 3)
			{
				Scale = FVector(S[0], S[1], S[2]);
			}
		}

		// The change of axes is a mirror, so the axis of a rotation also changes sign.
		const FVector Axis = -ToUnreal(Rotation.X, Rotation.Y, Rotation.Z);
		return FTransform(FQuat(Axis.X, Axis.Y, Axis.Z, Rotation.W).GetNormalized(), ToUnreal(Translation.X, Translation.Y, Translation.Z) * 100.0, FVector(Scale.Z, Scale.X, Scale.Y));
	}

	/** Blender numbers copies: Wheel.001. */
	FString StripCopyNumber(const FString& Name)
	{
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot) && Name.Len() - Dot == 4 && Name.Mid(Dot + 1).IsNumeric())
		{
			return Name.Left(Dot);
		}
		return Name;
	}

	bool IsMovingPart(const FString& Name)
	{
		static const TCHAR* const Prefixes[] = {
			TEXT("door"), TEXT("hood"), TEXT("trunk"), TEXT("wheel"), TEXT("steering"), TEXT("glass"), TEXT("lamp"), TEXT("tail"), TEXT("plate"),
			TEXT("window"), TEXT("slide"), TEXT("bolt"), TEXT("cylinder"), TEXT("magazine"), TEXT("hammer"), TEXT("trigger"), TEXT("pump"), TEXT("lever"),
			TEXT("rod"), TEXT("piston"), TEXT("drawer"), TEXT("lid"), TEXT("dial"), TEXT("handle"), TEXT("gate"), TEXT("blade"), TEXT("fan"), TEXT("stand") };
		for (const TCHAR* Prefix : Prefixes)
		{
			if (Name.StartsWith(Prefix))
			{
				return true;
			}
		}
		return false;
	}

	class FImport
	{
	public:
		FImport(const FBCGlbOptions& InOptions, const TMap<FName, UMaterialInterface*>& InMaterials, TArray<FString>& InMessages)
			: Options(InOptions), Materials(InMaterials), Messages(InMessages)
		{
		}

		UBCModelAsset* Run(const FString& Path)
		{
			FString Error;
			if (!File.Load(Path, Error))
			{
				Messages.Add(Path + TEXT(" ") + Error);
				return nullptr;
			}
			ReadNodes();
			ReadMaterialNames();
			if (!FindParts())
			{
				Messages.Add(Path + TEXT(" has nothing to import"));
				return nullptr;
			}

			UBCModelAsset* Model = FindOrCreate<UBCModelAsset>(TEXT("DA_") + Options.Model);
			Model->Modify();
			Model->Parts.Reset();
			Model->Sockets.Reset();
			Model->Bounds = FBox(ForceInit);
			Model->Tags = Options.Tags;
			Model->Notes = Options.Notes;

			for (int32 Index = 0; Index < Parts.Num(); ++Index)
			{
				BuildPart(Index, *Model);
			}
			if (Parts.Num() == 1)
			{
				Model->Whole = Model->Parts[0].Mesh;
			}
			else
			{
				Model->Whole = Options.bWhole ? BuildWhole() : nullptr;
			}
			AddSockets(*Model);
			Model->MarkPackageDirty();
			return Model;
		}

	private:
		// ------------------------------------------------------------ reading

		void ReadNodes()
		{
			const FJsonArray& List = GetArray(File.Root, TEXT("nodes"));
			Nodes.SetNum(List.Num());
			TArray<FTransform> Local;
			Local.SetNum(List.Num());
			for (int32 Index = 0; Index < List.Num(); ++Index)
			{
				const FJsonPtr Json = GetEntry(List, Index);
				FNode& Node = Nodes[Index];
				if (Json.IsValid())
				{
					Json->TryGetStringField(TEXT("name"), Node.Name);
				}
				Node.Mesh = GetInt(Json, TEXT("mesh"), INDEX_NONE);
				Node.bCollision = Node.Name.StartsWith(TEXT("UCX_")) || Node.Name.StartsWith(TEXT("UBX_"));
				Node.bSkipped = Node.Name.Contains(TEXT("_LOD")) || Node.Name.EndsWith(TEXT("_IMP"));
				Local[Index] = ReadLocalTransform(Json);
				for (const TSharedPtr<FJsonValue>& Child : GetArray(Json, TEXT("children")))
				{
					const int32 ChildIndex = static_cast<int32>(Child->AsNumber());
					if (List.IsValidIndex(ChildIndex) && ChildIndex != Index)
					{
						Node.Children.Add(ChildIndex);
						Nodes[ChildIndex].Parent = Index;
					}
				}
			}
			for (int32 Index = 0; Index < Nodes.Num(); ++Index)
			{
				if (Nodes[Index].Parent == INDEX_NONE)
				{
					Place(Index, FTransform::Identity, Local, 0);
				}
			}
			if (!Options.RootNode.IsEmpty())
			{
				Start = Nodes.IndexOfByPredicate([this](const FNode& Node) { return Node.Name == Options.RootNode; });
				if (Start == INDEX_NONE)
				{
					Messages.Add(Options.Model + TEXT(": no node called ") + Options.RootNode);
					return;
				}
				// Libraries lay their models out side by side.
				const FVector Offset = Nodes[Start].World.GetTranslation();
				for (FNode& Node : Nodes)
				{
					Node.World.AddToTranslation(-Offset);
				}
			}
		}

		void Place(int32 Index, const FTransform& Parent, const TArray<FTransform>& Local, int32 Depth)
		{
			if (Depth > 64)
			{
				return;
			}
			FNode& Node = Nodes[Index];
			Node.World = Local[Index] * Parent;
			Node.bHasGeometry = Node.Mesh != INDEX_NONE && !Node.bCollision && !Node.bSkipped;
			for (const int32 Child : Node.Children)
			{
				Nodes[Child].bSkipped |= Node.bSkipped;
				Place(Child, Node.World, Local, Depth + 1);
				Node.bHasGeometry |= Nodes[Child].bHasGeometry;
			}
		}

		void ReadMaterialNames()
		{
			for (const TSharedPtr<FJsonValue>& Value : GetArray(File.Root, TEXT("materials")))
			{
				const FJsonPtr* Json = nullptr;
				FString Name;
				if (Value.IsValid() && Value->TryGetObject(Json))
				{
					(*Json)->TryGetStringField(TEXT("name"), Name);
				}
				MaterialNames.Add(Name.IsEmpty() ? FName(TEXT("default")) : FName(*Name));
			}
		}

		bool ReadPrimitive(const FJsonPtr& Json, FPrimitive& Out)
		{
			const FJsonPtr Attributes = GetChild(Json, TEXT("attributes"));
			int32 Components = 0;
			if (GetInt(Json, TEXT("mode"), 4) != 4 || !File.ReadFloats(GetInt(Attributes, TEXT("POSITION"), INDEX_NONE), Out.Positions, Components) || Components != 3)
			{
				return false;
			}
			const int32 Count = Out.Positions.Num() / 3;
			if (!File.ReadFloats(GetInt(Attributes, TEXT("NORMAL"), INDEX_NONE), Out.Normals, Components) || Components != 3 || Out.Normals.Num() != Count * 3)
			{
				Out.Normals.Reset();
			}
			for (int32 Channel = 0; Channel < 2; ++Channel)
			{
				TArray<float>& Uv = Out.Uvs[Channel];
				if (!File.ReadFloats(GetInt(Attributes, Channel == 0 ? TEXT("TEXCOORD_0") : TEXT("TEXCOORD_1"), INDEX_NONE), Uv, Components) || Components != 2 || Uv.Num() != Count * 2)
				{
					Uv.Reset();
				}
			}
			if (!File.ReadFloats(GetInt(Attributes, TEXT("COLOR_0"), INDEX_NONE), Out.Colors, Out.ColorComponents) || Out.ColorComponents < 3 || Out.Colors.Num() != Count * Out.ColorComponents)
			{
				Out.Colors.Reset();
			}
			const int32 IndexAccessor = GetInt(Json, TEXT("indices"), INDEX_NONE);
			if (IndexAccessor == INDEX_NONE)
			{
				Out.Indices.SetNumUninitialized(Count);
				for (int32 Index = 0; Index < Count; ++Index)
				{
					Out.Indices[Index] = Index;
				}
			}
			else if (!File.ReadIndices(IndexAccessor, Out.Indices))
			{
				return false;
			}
			for (const uint32 Index : Out.Indices)
			{
				if (Index >= static_cast<uint32>(Count))
				{
					return false;
				}
			}
			const int32 Material = GetInt(Json, TEXT("material"), INDEX_NONE);
			Out.Material = MaterialNames.IsValidIndex(Material) ? MaterialNames[Material] : FName(TEXT("default"));
			return true;
		}

		// ------------------------------------------------------------ parts

		bool FindParts()
		{
			TArray<int32> Roots;
			if (!Options.RootNode.IsEmpty())
			{
				if (Start != INDEX_NONE)
				{
					Roots.Add(Start);
				}
			}
			else
			{
				for (int32 Index = 0; Index < Nodes.Num(); ++Index)
				{
					if (Nodes[Index].Parent == INDEX_NONE)
					{
						Roots.Add(Index);
					}
				}
			}

			int32 MeshCount = 0;
			for (const FNode& Node : Nodes)
			{
				MeshCount += Node.Mesh != INDEX_NONE && !Node.bCollision && !Node.bSkipped ? 1 : 0;
			}
			bOnlyMoving = MeshCount > MaxSeparateParts && !Options.bSeparate;
			if (bOnlyMoving)
			{
				Messages.Add(FString::Printf(TEXT("%s: %d separate meshes; everything that does not move was joined"), *Options.Model, MeshCount));
			}

			// The body is found first, so that it leads the list and loose pieces have something to join.
			int32 Body = INDEX_NONE;
			for (const int32 Root : Roots)
			{
				FindBody(Root, Body);
			}
			if (Body == INDEX_NONE)
			{
				for (int32 Index = 0; Index < Nodes.Num() && Body == INDEX_NONE; ++Index)
				{
					const bool bInside = Options.RootNode.IsEmpty() || IsBelow(Index, Start);
					if (bInside && Nodes[Index].Mesh != INDEX_NONE && !Nodes[Index].bCollision && !Nodes[Index].bSkipped)
					{
						Body = Index;
					}
				}
			}
			if (Body == INDEX_NONE)
			{
				return false;
			}
			AddPart(Body, INDEX_NONE, Options.bSeparate ? StripCopyNumber(Nodes[Body].Name) : FString(TEXT("body")));
			for (const int32 Root : Roots)
			{
				Visit(Root, INDEX_NONE, 0);
			}
			return true;
		}

		bool IsBelow(int32 Index, int32 Ancestor) const
		{
			for (int32 Limit = 0; Index != INDEX_NONE && Limit < 64; ++Limit, Index = Nodes[Index].Parent)
			{
				if (Index == Ancestor)
				{
					return true;
				}
			}
			return false;
		}

		void FindBody(int32 Index, int32& Body) const
		{
			const FNode& Node = Nodes[Index];
			const FString Name = StripCopyNumber(Node.Name);
			const bool bDrawn = Node.Mesh != INDEX_NONE && !Node.bCollision && !Node.bSkipped;
			if (bDrawn && (Name == TEXT("body") || (Body == INDEX_NONE && (Name == Options.Model || Name == Options.RootNode))))
			{
				Body = Index;
			}
			for (const int32 Child : Node.Children)
			{
				FindBody(Child, Body);
			}
		}

		int32 AddPart(int32 Node, int32 Parent, const FString& Name)
		{
			FString Unique = Name;
			for (int32 Number = 2; Parts.ContainsByPredicate([&Unique](const FPart& Part) { return Part.Name == FName(*Unique); }); ++Number)
			{
				Unique = FString::Printf(TEXT("%s_%d"), *Name, Number);
			}
			FPart& Part = Parts.AddDefaulted_GetRef();
			Part.Name = FName(*Unique);
			Part.Node = Node;
			Part.Parent = Parent;
			Part.Frame = FTransform(Nodes[Node].World.GetRotation(), Nodes[Node].World.GetTranslation());
			Nodes[Node].Part = Parts.Num() - 1;
			return Parts.Num() - 1;
		}

		void Visit(int32 Index, int32 Current, int32 Depth)
		{
			if (Depth > 64)
			{
				return;
			}
			FNode& Node = Nodes[Index];
			const bool bDrawn = Node.Mesh != INDEX_NONE && !Node.bCollision && !Node.bSkipped;
			if (Node.Part != INDEX_NONE)
			{
				// The body, already made.
				Current = Node.Part;
			}
			else if (Node.bHasGeometry && !Node.bCollision && !Node.bSkipped)
			{
				const FString Name = StripCopyNumber(Node.Name);
				// An empty that carries meshes is the pivot of what it carries: wheel_fl above wheel_fl_mesh. The outermost one is only a folder.
				const bool bFolder = !bDrawn && (Node.Parent == INDEX_NONE || Index == Start);
				const bool bGeometryOfPivot = Current != INDEX_NONE && Parts[Current].Node == Node.Parent && Nodes[Node.Parent].Mesh == INDEX_NONE && Name.EndsWith(TEXT("_mesh"));
				if (!bFolder && !bGeometryOfPivot && (!bOnlyMoving || IsMovingPart(Name)))
				{
					Current = AddPart(Index, Current, Name.IsEmpty() ? FString(TEXT("part")) : Name);
				}
			}
			const int32 Owner = Current == INDEX_NONE ? 0 : Current;
			Node.Part = Owner;
			if (bDrawn)
			{
				Parts[Owner].Nodes.AddUnique(Index);
			}
			for (const int32 Child : Node.Children)
			{
				Visit(Child, Current, Depth + 1);
			}
		}

		// ------------------------------------------------------------ building

		template <typename AssetType>
		AssetType* FindOrCreate(const FString& Name)
		{
			const FString PackageName = Options.Folder / Name;
			const FString ObjectPath = PackageName + TEXT(".") + Name;
			if (AssetType* Existing = LoadObject<AssetType>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				return Existing;
			}
			UPackage* Package = CreatePackage(*PackageName);
			AssetType* Asset = NewObject<AssetType>(Package, FName(*Name), RF_Public | RF_Standalone);
			FAssetRegistryModule::AssetCreated(Asset);
			return Asset;
		}

		void BuildPart(int32 Index, UBCModelAsset& Model)
		{
			const FPart& Part = Parts[Index];
			TArray<FPrimitive> Solid;
			TArray<FPrimitive> Transparent;
			for (const int32 NodeIndex : Part.Nodes)
			{
				ReadNodeMesh(Nodes[NodeIndex], Part.Frame, Solid, Transparent);
			}

			const bool bPlainName = Index == 0 && !Options.bSeparate && !(Options.bWhole && Parts.Num() > 1);
			const FString Base = TEXT("SM_") + Options.Model + (bPlainName ? FString() : TEXT("_") + Part.Name.ToString());
			FBCModelPart& Out = Model.Parts.AddDefaulted_GetRef();
			Out.Name = Part.Name;
			Out.Parent = Part.Parent == INDEX_NONE ? NAME_None : Parts[Part.Parent].Name;
			Out.Transform = Part.Parent == INDEX_NONE ? Part.Frame : Part.Frame.GetRelativeTransform(Parts[Part.Parent].Frame);
			FBox Bounds(ForceInit);
			if (Solid.Num() > 0)
			{
				Out.Mesh = BuildMesh(Base, Solid, Index, false, Bounds);
			}
			else if (Transparent.Num() > 0)
			{
				Out.Mesh = BuildMesh(Base, Transparent, Index, true, Bounds);
				Out.bTransparent = true;
			}
			if (Bounds.IsValid)
			{
				Model.Bounds += Bounds.TransformBy(Part.Frame);
			}
			if (Solid.Num() > 0 && Transparent.Num() > 0)
			{
				const FName PartName = Part.Name;
				FBCModelPart& Glass = Model.Parts.AddDefaulted_GetRef();
				Glass.Name = FName(*(PartName.ToString() + TEXT("_glass")));
				Glass.Parent = PartName;
				Glass.Mesh = BuildMesh(Base + TEXT("_glass"), Transparent, INDEX_NONE, true, Bounds);
				Glass.bTransparent = true;
			}
		}

		UStaticMesh* BuildWhole()
		{
			TArray<FPrimitive> Solid;
			TArray<FPrimitive> Transparent;
			for (const FPart& Part : Parts)
			{
				for (const int32 NodeIndex : Part.Nodes)
				{
					ReadNodeMesh(Nodes[NodeIndex], FTransform::Identity, Solid, Transparent);
				}
			}
			FBox Bounds(ForceInit);
			return Solid.Num() > 0 ? BuildMesh(TEXT("SM_") + Options.Model, Solid, WholePart, false, Bounds) : nullptr;
		}

		/** Reads the triangles of a node, in the space of its part. */
		void ReadNodeMesh(const FNode& Node, const FTransform& Frame, TArray<FPrimitive>& Solid, TArray<FPrimitive>& Transparent)
		{
			const FTransform ToPart = Node.World.GetRelativeTransform(Frame);
			const FVector Scale = ToPart.GetScale3D();
			const FVector NormalScale(1.0 / NonZero(Scale.X), 1.0 / NonZero(Scale.Y), 1.0 / NonZero(Scale.Z));
			const bool bMirrored = Scale.X * Scale.Y * Scale.Z < 0.0;

			for (const TSharedPtr<FJsonValue>& Value : GetArray(GetEntry(GetArray(File.Root, TEXT("meshes")), Node.Mesh), TEXT("primitives")))
			{
				const FJsonPtr* Json = nullptr;
				FPrimitive Primitive;
				if (!Value.IsValid() || !Value->TryGetObject(Json) || !ReadPrimitive(*Json, Primitive))
				{
					Messages.Add(FString::Printf(TEXT("%s: unreadable triangles in %s"), *Options.Model, *Node.Name));
					continue;
				}
				for (int32 Vertex = 0; Vertex + 2 < Primitive.Positions.Num(); Vertex += 3)
				{
					float* P = &Primitive.Positions[Vertex];
					const FVector Position = ToPart.TransformPosition(ToUnreal(P[0], P[1], P[2]) * 100.0);
					P[0] = static_cast<float>(Position.X);
					P[1] = static_cast<float>(Position.Y);
					P[2] = static_cast<float>(Position.Z);
				}
				for (int32 Vertex = 0; Vertex + 2 < Primitive.Normals.Num(); Vertex += 3)
				{
					float* N = &Primitive.Normals[Vertex];
					const FVector Normal = ToPart.GetRotation().RotateVector(ToUnreal(N[0], N[1], N[2]) * NormalScale).GetSafeNormal();
					N[0] = static_cast<float>(Normal.X);
					N[1] = static_cast<float>(Normal.Y);
					N[2] = static_cast<float>(Normal.Z);
				}
				if (bMirrored)
				{
					for (int32 Corner = 0; Corner + 2 < Primitive.Indices.Num(); Corner += 3)
					{
						Swap(Primitive.Indices[Corner + 1], Primitive.Indices[Corner + 2]);
					}
				}
				(Options.TransparentMaterials.Contains(Primitive.Material) ? Transparent : Solid).Add(MoveTemp(Primitive));
			}
		}

		static double NonZero(double Value)
		{
			return FMath::Abs(Value) < 1.e-8 ? 1.e-8 : Value;
		}

		/** PartIndex is the part whose UCX_ pieces belong to this mesh, WholePart for all of them, or none. */
		UStaticMesh* BuildMesh(const FString& Name, const TArray<FPrimitive>& Primitives, int32 PartIndex, bool bTransparent, FBox& Bounds)
		{
			UStaticMesh* Mesh = FindOrCreate<UStaticMesh>(Name);
			Mesh->Modify();
			Mesh->GetStaticMaterials().Reset();
			Mesh->Sockets.Reset();
			Mesh->GetSectionInfoMap().Clear();
			Mesh->GetOriginalSectionInfoMap().Clear();
			Mesh->SetNumSourceModels(0);

			bool bNormals = true;
			int32 UvChannels = 1;
			for (const FPrimitive& Primitive : Primitives)
			{
				bNormals &= Primitive.Normals.Num() > 0;
				UvChannels = Primitive.Uvs[1].Num() > 0 ? 2 : UvChannels;
			}

			FStaticMeshSourceModel& Source = Mesh->AddSourceModel();
			Source.BuildSettings.bRecomputeNormals = !bNormals;
			Source.BuildSettings.bRecomputeTangents = true;
			Source.BuildSettings.bUseMikkTSpace = true;
			Source.BuildSettings.bRemoveDegenerates = true;
			Source.BuildSettings.bGenerateLightmapUVs = false;
			Source.BuildSettings.bUseHighPrecisionTangentBasis = false;
			// Tiled surfaces run to many repeats, where half precision swims.
			Source.BuildSettings.bUseFullPrecisionUVs = true;

			FMeshDescription* Description = Mesh->CreateMeshDescription(0);
			FillDescription(*Description, Primitives, UvChannels, *Mesh, Bounds);
			Mesh->CommitMeshDescription(0);

			FMeshNaniteSettings& Nanite = Mesh->GetNaniteSettings();
			Nanite.bEnabled = !bTransparent;
			Nanite.ShapePreservation = Options.bFoliage ? ENaniteShapePreservation::PreserveArea : ENaniteShapePreservation::None;
			if (Options.MissingCollision == EBCMissingCollision::Mesh && Options.CollisionError > 0.f)
			{
				// In per cent of the extent of the mesh, as in BCWorldMeshWriter.cpp.
				Nanite.FallbackTarget = ENaniteFallbackTarget::RelativeError;
				Nanite.FallbackRelativeError = static_cast<float>(100.0 * Options.CollisionError / FMath::Max(100.0, Bounds.IsValid ? Bounds.GetExtent().GetMax() : 0.0));
			}

			AddCollision(*Mesh, PartIndex, Bounds);
			Mesh->Build(true);
			// One at a time: several million triangles in flight would not fit in a laptop's memory.
			FStaticMeshCompilingManager::Get().FinishAllCompilation();
			Mesh->GetBodySetup()->InvalidatePhysicsData();
			Mesh->GetBodySetup()->CreatePhysicsMeshes();
			Mesh->MarkPackageDirty();
			return Mesh;
		}

		void FillDescription(FMeshDescription& Description, const TArray<FPrimitive>& Primitives, int32 UvChannels, UStaticMesh& Mesh, FBox& Bounds)
		{
			FStaticMeshAttributes Attributes(Description);
			Attributes.Register();
			TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
			TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
			TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
			TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
			TPolygonGroupAttributesRef<FName> SlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
			Uvs.SetNumChannels(UvChannels);

			int32 VertexCount = 0;
			int32 TriangleCount = 0;
			for (const FPrimitive& Primitive : Primitives)
			{
				VertexCount += Primitive.Positions.Num() / 3;
				TriangleCount += Primitive.Indices.Num() / 3;
			}
			Description.ReserveNewVertices(VertexCount);
			Description.ReserveNewVertexInstances(VertexCount);
			Description.ReserveNewTriangles(TriangleCount);

			TMap<FVector3f, FVertexID> Welded;
			Welded.Reserve(VertexCount);
			TMap<FName, FPolygonGroupID> Groups;
			for (const FPrimitive& Primitive : Primitives)
			{
				FPolygonGroupID* Group = Groups.Find(Primitive.Material);
				if (!Group)
				{
					Group = &Groups.Add(Primitive.Material, Description.CreatePolygonGroup());
					SlotNames[*Group] = Primitive.Material;
					UMaterialInterface* const* Material = Materials.Find(Primitive.Material);
					if (!Material || !*Material)
					{
						Messages.Add(FString::Printf(TEXT("%s: no material for slot %s"), *Options.Model, *Primitive.Material.ToString()));
					}
					Mesh.GetStaticMaterials().Add(FStaticMaterial(Material && *Material ? *Material : UMaterial::GetDefaultMaterial(MD_Surface), Primitive.Material, Primitive.Material));
				}

				const int32 Count = Primitive.Positions.Num() / 3;
				TArray<FVertexInstanceID> Instances;
				Instances.SetNumUninitialized(Count);
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const FVector3f Position(Primitive.Positions[Index * 3], Primitive.Positions[Index * 3 + 1], Primitive.Positions[Index * 3 + 2]);
					Bounds += FVector(Position);
					FVertexID Vertex;
					if (const FVertexID* Existing = Welded.Find(Position))
					{
						Vertex = *Existing;
					}
					else
					{
						Vertex = Description.CreateVertex();
						Positions[Vertex] = Position;
						Welded.Add(Position, Vertex);
					}

					const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
					Instances[Index] = Instance;
					Normals[Instance] = Primitive.Normals.Num() > 0 ? FVector3f(Primitive.Normals[Index * 3], Primitive.Normals[Index * 3 + 1], Primitive.Normals[Index * 3 + 2]) : FVector3f::ZAxisVector;
					for (int32 Channel = 0; Channel < UvChannels; ++Channel)
					{
						const TArray<float>& Uv = Primitive.Uvs[Channel];
						Uvs.Set(Instance, Channel, Uv.Num() > 0 ? FVector2f(Uv[Index * 2], Uv[Index * 2 + 1]) : FVector2f::ZeroVector);
					}
					if (Primitive.Colors.Num() > 0)
					{
						const float* C = &Primitive.Colors[Index * Primitive.ColorComponents];
						const FColor Stored(ToByte(C[0]), ToByte(C[1]), ToByte(C[2]), Primitive.ColorComponents > 3 ? ToByte(C[3]) : 255);
						// The mesh builder encodes colours as sRGB. Undo that here, so that a material reads exactly the number in the file.
						Colors[Instance] = FVector4f(FLinearColor(Stored));
					}
					else
					{
						Colors[Instance] = FVector4f(1.f, 1.f, 1.f, 1.f);
					}
				}

				for (int32 Corner = 0; Corner + 2 < Primitive.Indices.Num(); Corner += 3)
				{
					const FVertexInstanceID Corners[3] = { Instances[Primitive.Indices[Corner]], Instances[Primitive.Indices[Corner + 1]], Instances[Primitive.Indices[Corner + 2]] };
					const FVertexID A = Description.GetVertexInstanceVertex(Corners[0]);
					const FVertexID B = Description.GetVertexInstanceVertex(Corners[1]);
					const FVertexID C = Description.GetVertexInstanceVertex(Corners[2]);
					if (A != B && B != C && A != C)
					{
						Description.CreateTriangle(*Group, MakeArrayView(Corners, 3));
					}
				}
			}
		}

		static uint8 ToByte(float Value)
		{
			return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Value * 255.f), 0, 255));
		}

		void AddCollision(UStaticMesh& Mesh, int32 PartIndex, const FBox& Bounds)
		{
			Mesh.CreateBodySetup();
			UBodySetup* Body = Mesh.GetBodySetup();
			Body->Modify();
			Body->RemoveSimpleCollision();
			Body->CollisionTraceFlag = CTF_UseDefault;

			int32 Pieces = 0;
			for (int32 Index = 0; Index < Nodes.Num() && PartIndex != INDEX_NONE; ++Index)
			{
				const FNode& Node = Nodes[Index];
				const int32 Part = Node.bCollision && Node.Mesh != INDEX_NONE ? FindCollisionPart(Index) : INDEX_NONE;
				if (Part != INDEX_NONE && (PartIndex == WholePart || Part == PartIndex))
				{
					TArray<FPrimitive> Solid;
					TArray<FPrimitive> Transparent;
					ReadNodeMesh(Node, PartIndex == WholePart ? FTransform::Identity : Parts[PartIndex].Frame, Solid, Transparent);
					Solid.Append(MoveTemp(Transparent));
					Pieces += AddConvex(*Body, Solid) ? 1 : 0;
				}
			}
			if (Pieces == 0 && Options.MissingCollision == EBCMissingCollision::Mesh)
			{
				Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
			}
			else if (Pieces == 0 && Options.MissingCollision == EBCMissingCollision::Box && Bounds.IsValid)
			{
				AddBox(*Body, Bounds);
			}
		}

		/** UCX_<mesh>_01 belongs to <mesh>; without such a mesh it belongs to the body. */
		int32 FindCollisionPart(int32 Collision) const
		{
			FString Name = StripCopyNumber(Nodes[Collision].Name).Mid(4);
			for (int32 Attempt = 0; Attempt < 2; ++Attempt)
			{
				// Also written as UCX_<model>_<part>_01.
				const FString Short = Name.StartsWith(Options.Model + TEXT("_")) ? Name.RightChop(Options.Model.Len() + 1) : Name;
				for (int32 Index = 0; Index < Parts.Num(); ++Index)
				{
					const FString Node = StripCopyNumber(Nodes[Parts[Index].Node].Name);
					if (Name == Node || Short == Node || Short == Parts[Index].Name.ToString())
					{
						return Index;
					}
				}
				int32 Underscore = INDEX_NONE;
				if (!Name.FindLastChar(TEXT('_'), Underscore) || !Name.Mid(Underscore + 1).IsNumeric())
				{
					break;
				}
				Name.LeftInline(Underscore);
			}
			// In a library file it may belong to a neighbour.
			return Options.RootNode.IsEmpty() || IsBelow(Collision, Start) ? 0 : INDEX_NONE;
		}

		static void AddBox(UBodySetup& Body, const FBox& Box)
		{
			const FVector Size = Box.GetSize();
			FKBoxElem Element(static_cast<float>(FMath::Max(Size.X, 0.5)), static_cast<float>(FMath::Max(Size.Y, 0.5)), static_cast<float>(FMath::Max(Size.Z, 0.5)));
			Element.Center = Box.GetCenter();
			Body.AggGeom.BoxElems.Add(Element);
		}

		static bool AddConvex(UBodySetup& Body, const TArray<FPrimitive>& Primitives)
		{
			TArray<FVector> Points;
			FBox Box(ForceInit);
			for (const FPrimitive& Primitive : Primitives)
			{
				for (int32 Index = 0; Index + 2 < Primitive.Positions.Num(); Index += 3)
				{
					const FVector Point(Primitive.Positions[Index], Primitive.Positions[Index + 1], Primitive.Positions[Index + 2]);
					Box += Point;
					if (!Points.ContainsByPredicate([&Point](const FVector& Other) { return Other.Equals(Point, 0.01); }))
					{
						Points.Add(Point);
					}
				}
			}
			if (Points.Num() < 4)
			{
				return false;
			}

			bool bBox = Points.Num() == 8;
			for (const FVector& Point : Points)
			{
				const bool bCorner = (FMath::IsNearlyEqual(Point.X, Box.Min.X, 0.02) || FMath::IsNearlyEqual(Point.X, Box.Max.X, 0.02))
					&& (FMath::IsNearlyEqual(Point.Y, Box.Min.Y, 0.02) || FMath::IsNearlyEqual(Point.Y, Box.Max.Y, 0.02))
					&& (FMath::IsNearlyEqual(Point.Z, Box.Min.Z, 0.02) || FMath::IsNearlyEqual(Point.Z, Box.Max.Z, 0.02));
				bBox &= bCorner;
			}
			if (bBox)
			{
				// Boxes are much cheaper than convex shapes, and most pieces are boxes.
				AddBox(Body, Box);
				return true;
			}
			FKConvexElem Convex;
			Convex.VertexData = MoveTemp(Points);
			Convex.UpdateElemBox();
			Body.AggGeom.ConvexElems.Add(Convex);
			return true;
		}

		void AddSockets(UBCModelAsset& Model)
		{
			for (int32 Index = 0; Index < Nodes.Num(); ++Index)
			{
				const FNode& Node = Nodes[Index];
				if (Node.Mesh != INDEX_NONE || Node.bHasGeometry || Node.bCollision || Node.bSkipped || Node.Name.IsEmpty() || Node.Name == Options.Model)
				{
					continue;
				}
				if (!Options.RootNode.IsEmpty() && (Index == Start || !IsBelow(Index, Start)))
				{
					continue;
				}
				FString Name = StripCopyNumber(Node.Name);
				Name.RemoveFromStart(TEXT("SOCKET_"));
				const FPart& Part = Parts[Node.Part == INDEX_NONE ? 0 : Node.Part];
				const FTransform Frame(Node.World.GetRotation(), Node.World.GetTranslation());

				FBCModelSocket& Out = Model.Sockets.AddDefaulted_GetRef();
				Out.Name = FName(*Name);
				Out.Part = Part.Name;
				Out.Transform = Frame.GetRelativeTransform(Part.Frame);

				const FBCModelPart* Built = Model.FindPart(Part.Name);
				UStaticMesh* PartMesh = Built ? Built->Mesh.Get() : nullptr;
				AddMeshSocket(PartMesh, Out.Name, Out.Transform);
				if (Model.Whole.Get() != PartMesh)
				{
					AddMeshSocket(Model.Whole.Get(), Out.Name, Frame);
				}
			}
		}

		static void AddMeshSocket(UStaticMesh* Mesh, FName Name, const FTransform& Transform)
		{
			if (Mesh)
			{
				UStaticMeshSocket* Socket = NewObject<UStaticMeshSocket>(Mesh);
				Socket->SocketName = Name;
				Socket->RelativeLocation = Transform.GetTranslation();
				Socket->RelativeRotation = Transform.Rotator();
				Mesh->AddSocket(Socket);
			}
		}

		const FBCGlbOptions& Options;
		const TMap<FName, UMaterialInterface*>& Materials;
		TArray<FString>& Messages;
		FFile File;
		TArray<FNode> Nodes;
		TArray<FName> MaterialNames;
		TArray<FPart> Parts;
		int32 Start = INDEX_NONE;
		bool bOnlyMoving = false;
	};
}

UBCModelAsset* UBCGlbImporter::ImportModel(const FString& File, const FBCGlbOptions& Options, const TMap<FName, UMaterialInterface*>& Materials, TArray<FString>& Messages)
{
	Messages.Reset();
	if (Options.Folder.IsEmpty() || Options.Model.IsEmpty())
	{
		Messages.Add(TEXT("ImportModel needs a folder and a model name"));
		return nullptr;
	}
	return BCGlb::FImport(Options, Materials, Messages).Run(File);
}
