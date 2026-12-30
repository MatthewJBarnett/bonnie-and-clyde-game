#include "BCWorldMeshWriter.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "BCWorldData.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

int32 FBCMeshWriter::SlotOf(FName Material)
{
	return Slots.AddUnique(Material);
}

int32 FBCMeshWriter::Vertex(const FVector& World, const FVector2D& UV, const FLinearColor& Color, const FVector& Normal)
{
	FVertex& Out = Vertices.AddDefaulted_GetRef();
	Out.Position = FVector3f(World - Pivot);
	Out.Normal = FVector3f(Normal);
	Out.UV = FVector2f(static_cast<float>(UV.X), static_cast<float>(UV.Y));
	Out.Color = FVector4f(Color.R, Color.G, Color.B, Color.A);
	return Vertices.Num() - 1;
}

void FBCMeshWriter::Triangle(int32 A, int32 B, int32 C, const FVector& Facing, FName Material)
{
	const FVector3f& P0 = Vertices[A].Position;
	// Left-handed axes: the front of 0 1 2 looks along (P2 - P0) x (P1 - P0).
	const FVector3f Front = FVector3f::CrossProduct(Vertices[C].Position - P0, Vertices[B].Position - P0);
	if (Front.SizeSquared() < 1.e-6f)
	{
		return;
	}
	const bool bFlip = FVector3f::DotProduct(Front, FVector3f(Facing)) < 0.f;
	FTriangleData& Out = Triangles.AddDefaulted_GetRef();
	Out.V[0] = A;
	Out.V[1] = bFlip ? C : B;
	Out.V[2] = bFlip ? B : C;
	Out.Slot = SlotOf(Material);
}

void FBCMeshWriter::Quad(int32 A, int32 B, int32 C, int32 D, const FVector& Facing, FName Material)
{
	Triangle(A, B, C, Facing, Material);
	Triangle(A, C, D, Facing, Material);
}

void FBCMeshWriter::Face(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Facing, FName Material, const FLinearColor& Color, float MetresPerTile)
{
	FVector Normal = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
	if (Normal.IsNearlyZero())
	{
		Normal = FVector::CrossProduct(D - A, C - A).GetSafeNormal();
	}
	if (FVector::DotProduct(Normal, Facing) < 0.0)
	{
		Normal = -Normal;
	}
	const FVector U = (B - A).GetSafeNormal();
	const FVector V = FVector::CrossProduct(Normal, U);
	const double Scale = 0.01 / FMath::Max(0.01f, MetresPerTile);
	const auto Corner = [&](const FVector& Point) { return Vertex(Point, FVector2D(FVector::DotProduct(Point - A, U), FVector::DotProduct(Point - A, V)) * Scale, Color, Normal); };
	const int32 IA = Corner(A);
	const int32 IB = Corner(B);
	const int32 IC = Corner(C);
	const int32 ID = Corner(D);
	Quad(IA, IB, IC, ID, Normal, Material);
}

void FBCMeshWriter::Beam(const FVector& A, const FVector& B, float Width, float Height, FName Material, const FVector& Up, const FLinearColor& Color)
{
	const FVector Along = (B - A).GetSafeNormal();
	if (Along.IsNearlyZero())
	{
		return;
	}
	FVector Side = FVector::CrossProduct(Up, Along).GetSafeNormal();
	if (Side.IsNearlyZero())
	{
		Side = FVector::CrossProduct(FVector::ForwardVector, Along).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}
	}
	const FVector Top = FVector::CrossProduct(Along, Side).GetSafeNormal();
	const double W = Width * 0.5;
	const double H = Height * 0.5;
	const double Bevel = FMath::Min3(1.5, W * 0.18, H * 0.18);

	// Eight corners of a bevelled section, in order.
	const FVector2D Section[8] = { { W - Bevel, H }, { W, H - Bevel }, { W, -H + Bevel }, { W - Bevel, -H }, { -W + Bevel, -H }, { -W, -H + Bevel }, { -W, H - Bevel }, { -W + Bevel, H } };
	FVector Near[8];
	FVector Far[8];
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const FVector Offset = Side * Section[Index].X + Top * Section[Index].Y;
		Near[Index] = A + Offset;
		Far[Index] = B + Offset;
	}
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const int32 Next = (Index + 1) % 8;
		const FVector2D Middle = (Section[Index] + Section[Next]) * 0.5;
		Face(Near[Index], Far[Index], Far[Next], Near[Next], Side * Middle.X * (H + 0.01) + Top * Middle.Y * (W + 0.01), Material, Color);
	}
	Face(Near[0], Near[2], Near[4], Near[6], -Along, Material, Color);
	Face(Far[0], Far[2], Far[4], Far[6], Along, Material, Color);
	Face(Near[0], Near[1], Near[2], Near[2], -Along, Material, Color);
	Face(Near[2], Near[3], Near[4], Near[4], -Along, Material, Color);
	Face(Near[4], Near[5], Near[6], Near[6], -Along, Material, Color);
	Face(Near[6], Near[7], Near[0], Near[0], -Along, Material, Color);
	Face(Far[0], Far[1], Far[2], Far[2], Along, Material, Color);
	Face(Far[2], Far[3], Far[4], Far[4], Along, Material, Color);
	Face(Far[4], Far[5], Far[6], Far[6], Along, Material, Color);
	Face(Far[6], Far[7], Far[0], Far[0], Along, Material, Color);
}

void FBCMeshWriter::Sweep(const TArray<FVector>& Points, float Width, float Height, FName Material, const FLinearColor& Color)
{
	if (Points.Num() < 2)
	{
		return;
	}
	TArray<FVector> Rings[4];
	TArray<double> Lengths;
	double Length = 0.0;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FVector Before = Points[FMath::Max(0, Index - 1)];
		const FVector After = Points[FMath::Min(Points.Num() - 1, Index + 1)];
		const FVector Along = (After - Before).GetSafeNormal();
		FVector Side = FVector::CrossProduct(FVector::UpVector, Along).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}
		const FVector Top = FVector::CrossProduct(Along, Side).GetSafeNormal();
		const FVector S = Side * (Width * 0.5);
		const FVector T = Top * (Height * 0.5);
		Rings[0].Add(Points[Index] + S + T);
		Rings[1].Add(Points[Index] + S - T);
		Rings[2].Add(Points[Index] - S - T);
		Rings[3].Add(Points[Index] - S + T);
		Length += Index ? FVector::Dist(Points[Index - 1], Points[Index]) : 0.0;
		Lengths.Add(Length);
	}
	for (int32 Face4 = 0; Face4 < 4; ++Face4)
	{
		const TArray<FVector>& A = Rings[Face4];
		const TArray<FVector>& B = Rings[(Face4 + 1) % 4];
		const double Across = FVector::Dist(A[0], B[0]) * 0.01;
		int32 First = INDEX_NONE;
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			// Vertices of each side are its own, so the edges stay sharp and the length is smooth.
			const int32 New = Vertex(A[Index], FVector2D(0.0, Lengths[Index] * 0.01), Color);
			Vertex(B[Index], FVector2D(Across, Lengths[Index] * 0.01), Color);
			First = First == INDEX_NONE ? New : First;
		}
		for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
		{
			const int32 Base = First + Index * 2;
			const FVector Out = (A[Index] + B[Index] + A[Index + 1] + B[Index + 1]) * 0.25 - (Points[Index] + Points[Index + 1]) * 0.5;
			Quad(Base, Base + 1, Base + 3, Base + 2, Out, Material);
		}
	}
	Face(Rings[0][0], Rings[1][0], Rings[2][0], Rings[3][0], Points[0] - Points[1], Material, Color);
	const int32 Last = Points.Num() - 1;
	Face(Rings[0][Last], Rings[1][Last], Rings[2][Last], Rings[3][Last], Points[Last] - Points[Last - 1], Material, Color);
}

void FBCMeshWriter::Cylinder(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FName Material, const FLinearColor& Color, bool bCaps)
{
	const FVector Along = (B - A).GetSafeNormal();
	if (Along.IsNearlyZero() || Sides < 3)
	{
		return;
	}
	FVector U;
	FVector V;
	Along.FindBestAxisVectors(U, V);
	const double Length = FVector::Dist(A, B) * 0.01;
	const int32 First = Vertices.Num();
	for (int32 Index = 0; Index <= Sides; ++Index)
	{
		const double Angle = 2.0 * UE_DOUBLE_PI * Index / Sides;
		const FVector Out = U * FMath::Cos(Angle) + V * FMath::Sin(Angle);
		const double Around = Angle * RadiusA * 0.01;
		Vertex(A + Out * RadiusA, FVector2D(Around, 0.0), Color, Out);
		Vertex(B + Out * RadiusB, FVector2D(Around, Length), Color, Out);
	}
	for (int32 Index = 0; Index < Sides; ++Index)
	{
		const int32 Base = First + Index * 2;
		Quad(Base, Base + 1, Base + 3, Base + 2, FVector(Vertices[Base].Normal + Vertices[Base + 2].Normal), Material);
	}
	if (bCaps)
	{
		for (int32 End = 0; End < 2; ++End)
		{
			const FVector Center = End ? B : A;
			const FVector Facing = End ? Along : -Along;
			const float Radius = End ? RadiusB : RadiusA;
			const int32 Middle = Vertex(Center, FVector2D::ZeroVector, Color, Facing);
			for (int32 Index = 0; Index <= Sides; ++Index)
			{
				const double Angle = 2.0 * UE_DOUBLE_PI * Index / Sides;
				const FVector2D Around(FMath::Cos(Angle), FMath::Sin(Angle));
				const int32 New = Vertex(Center + (U * Around.X + V * Around.Y) * Radius, Around * Radius * 0.01, Color, Facing);
				if (Index > 0)
				{
					Triangle(Middle, New - 1, New, Facing, Material);
				}
			}
		}
	}
}

void FBCMeshWriter::Sheet(int32 First, int32 Rows, int32 Columns, const FVector& Facing, FName Material)
{
	for (int32 Row = 0; Row + 1 < Rows; ++Row)
	{
		for (int32 Column = 0; Column + 1 < Columns; ++Column)
		{
			const int32 A = First + Row * Columns + Column;
			Quad(A, A + 1, A + Columns + 1, A + Columns, Facing, Material);
		}
	}
}

UStaticMesh* FBCMeshWriter::Save(const FString& Name, bool bCollision, float FallbackError) const
{
	if (IsEmpty())
	{
		return nullptr;
	}

	TArray<FVector3f> Normals;
	Normals.SetNumZeroed(Vertices.Num());
	for (const FTriangleData& Tri : Triangles)
	{
		const FVector3f& P0 = Vertices[Tri.V[0]].Position;
		const FVector3f Front = FVector3f::CrossProduct(Vertices[Tri.V[2]].Position - P0, Vertices[Tri.V[1]].Position - P0);
		for (const int32 Index : Tri.V)
		{
			Normals[Index] += Front;
		}
	}
	for (int32 Index = 0; Index < Vertices.Num(); ++Index)
	{
		Normals[Index] = Vertices[Index].Normal.IsNearlyZero() ? Normals[Index].GetSafeNormal(UE_SMALL_NUMBER, FVector3f::UpVector) : Vertices[Index].Normal.GetSafeNormal();
	}

	const FString AssetName = TEXT("SM_") + Name;
	const FString PackageName = TEXT("/Game/Generated/World/Meshes/") + AssetName;
	UPackage* Package = CreatePackage(*PackageName);
	Package->FullyLoad();
	UStaticMesh* Mesh = FindObject<UStaticMesh>(Package, *AssetName);
	const bool bNew = Mesh == nullptr;
	if (bNew)
	{
		Mesh = NewObject<UStaticMesh>(Package, *AssetName, RF_Public | RF_Standalone);
	}
	else
	{
		Mesh->PreEditChange(nullptr);
	}

	TArray<FStaticMaterial> Materials;
	for (const FName Slot : Slots)
	{
		const FString MaterialName = TEXT("MI_World_") + Slot.ToString();
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Generated/World/Materials/%s.%s"), *MaterialName, *MaterialName), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Material)
		{
			UE_LOG(LogBCWorldGen, Warning, TEXT("%s: no material %s."), *AssetName, *MaterialName);
		}
		Materials.Add(FStaticMaterial(Material, Slot, Slot));
	}
	Mesh->SetStaticMaterials(Materials);

	Mesh->SetNumSourceModels(1);
	FStaticMeshSourceModel& Source = Mesh->GetSourceModel(0);
	Source.BuildSettings.bRecomputeNormals = false;
	Source.BuildSettings.bRecomputeTangents = true;
	Source.BuildSettings.bUseMikkTSpace = true;
	Source.BuildSettings.bGenerateLightmapUVs = false;
	Source.BuildSettings.bRemoveDegenerates = true;
	Source.BuildSettings.bUseFullPrecisionUVs = true;

	FMeshDescription* Description = Mesh->CreateMeshDescription(0);
	check(Description);
	FStaticMeshAttributes Attributes(*Description);
	Attributes.Register();
	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> InstanceNormals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector2f> InstanceUVs = Attributes.GetVertexInstanceUVs();
	TVertexInstanceAttributesRef<FVector4f> InstanceColors = Attributes.GetVertexInstanceColors();
	TPolygonGroupAttributesRef<FName> SlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
	InstanceUVs.SetNumChannels(1);

	Description->ReserveNewVertices(Vertices.Num());
	Description->ReserveNewVertexInstances(Triangles.Num() * 3);
	Description->ReserveNewTriangles(Triangles.Num());
	TArray<FVertexID> VertexIds;
	VertexIds.Reserve(Vertices.Num());
	for (const FVertex& Vertex : Vertices)
	{
		const FVertexID NewVertex = Description->CreateVertex();
		Positions[NewVertex] = Vertex.Position;
		VertexIds.Add(NewVertex);
	}
	TArray<FPolygonGroupID> Groups;
	for (const FName Slot : Slots)
	{
		const FPolygonGroupID Group = Description->CreatePolygonGroup();
		SlotNames[Group] = Slot;
		Groups.Add(Group);
	}
	for (const FTriangleData& Tri : Triangles)
	{
		FVertexInstanceID Corners[3];
		for (int32 Corner = 0; Corner < 3; ++Corner)
		{
			const int32 Index = Tri.V[Corner];
			Corners[Corner] = Description->CreateVertexInstance(VertexIds[Index]);
			InstanceNormals[Corners[Corner]] = Normals[Index];
			InstanceUVs.Set(Corners[Corner], 0, Vertices[Index].UV);
			InstanceColors[Corners[Corner]] = Vertices[Index].Color;
		}
		Description->CreateTriangle(Groups[Tri.Slot], MakeArrayView(Corners, 3));
	}
	Mesh->CommitMeshDescription(0);

	FMeshNaniteSettings Nanite = Mesh->GetNaniteSettings();
	Nanite.bEnabled = true;
	Nanite.FallbackTarget = ENaniteFallbackTarget::RelativeError;
	Nanite.FallbackRelativeError = 0.f;
	if (FallbackError > 0.f)
	{
		// Relative to the size of the mesh, in per cent of its extent.
		const FBox Box = Description->ComputeBoundingBox();
		Nanite.FallbackRelativeError = static_cast<float>(100.0 * FallbackError / FMath::Max(100.0, Box.GetExtent().GetMax()));
	}
	Mesh->SetNaniteSettings(Nanite);

	Mesh->CreateBodySetup();
	if (UBodySetup* Body = Mesh->GetBodySetup())
	{
		Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
		Body->DefaultInstance.SetCollisionProfileName(FName(bCollision ? TEXT("BCBuilding") : TEXT("NoCollision")));
		Body->bNeverNeedsCookedCollisionData = !bCollision;
	}
	Mesh->Build(true);
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	if (bNew)
	{
		FAssetRegistryModule::AssetCreated(Mesh);
	}
	return Mesh;
}

#endif
