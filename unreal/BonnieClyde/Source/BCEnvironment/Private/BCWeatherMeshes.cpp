#include "BCWeatherMeshes.h"

#include "BCClimate.h"
#include "BCStars.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
	/** Collects quads and turns them into a static mesh without collision, Nanite or ray tracing. */
	class FQuadMesh
	{
	public:
		explicit FQuadMesh(int32 Quads)
			: Attributes(Description)
		{
			Attributes.Register();
			Attributes.GetVertexInstanceUVs().SetNumChannels(3);
			Group = Description.CreatePolygonGroup();
			Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Weather");
			Description.ReserveNewVertices(Quads * 4);
			Description.ReserveNewVertexInstances(Quads * 4);
			Description.ReserveNewTriangles(Quads * 2);
			Description.ReserveNewEdges(Quads * 5);
		}

		void Add(const FVector3f& Centre, const FVector3f& Right, const FVector3f& Up, const FVector2f& First, const FVector2f& Second)
		{
			TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
			TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();
			TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
			TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
			TVertexInstanceAttributesRef<float> Signs = Attributes.GetVertexInstanceBinormalSigns();
			const FVector3f Normal = FVector3f::CrossProduct(Right, Up).GetSafeNormal();
			FVertexInstanceID Corners[4];
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const float U = (Corner == 1 || Corner == 2) ? 1.f : 0.f;
				const float V = Corner >= 2 ? 1.f : 0.f;
				const FVertexID Vertex = Description.CreateVertex();
				Positions[Vertex] = Centre + Right * (U * 2.f - 1.f) + Up * (V * 2.f - 1.f);
				Corners[Corner] = Description.CreateVertexInstance(Vertex);
				UVs.Set(Corners[Corner], 0, FVector2f(U, V));
				UVs.Set(Corners[Corner], 1, First);
				UVs.Set(Corners[Corner], 2, Second);
				Normals[Corners[Corner]] = Normal;
				Tangents[Corners[Corner]] = Right.GetSafeNormal();
				Signs[Corners[Corner]] = 1.f;
			}
			const FVertexInstanceID Lower[3] = {Corners[0], Corners[1], Corners[2]};
			const FVertexInstanceID Upper[3] = {Corners[0], Corners[2], Corners[3]};
			Description.CreateTriangle(Group, MakeArrayView(Lower, 3));
			Description.CreateTriangle(Group, MakeArrayView(Upper, 3));
		}

		UStaticMesh* Build(UObject* Outer, UMaterialInterface* Material)
		{
			UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer, NAME_None, RF_Transient);
			Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Weather"), TEXT("Weather")));
			Mesh->NeverStream = true;
			Mesh->bSupportRayTracing = false;
			UStaticMesh::FBuildMeshDescriptionsParams Params;
			Params.bMarkPackageDirty = false;
			Params.bBuildSimpleCollision = false;
			Params.bCommitMeshDescription = false;
			Params.bFastBuild = true;
			TArray<const FMeshDescription*> Descriptions;
			Descriptions.Add(&Description);
			Mesh->BuildFromMeshDescriptions(Descriptions, Params);
			return Mesh;
		}

	private:
		FMeshDescription Description;
		FStaticMeshAttributes Attributes;
		FPolygonGroupID Group;
	};

	/** From the equinox of 2000 to 1933, which is 0.9 degrees along the zodiac. Good to a hundredth of a degree. */
	FVector Precess(const FVector& Star)
	{
		constexpr double Centuries = -0.668;
		const double M = FMath::DegreesToRadians(1.2812) * Centuries;
		const double N = FMath::DegreesToRadians(0.5567) * Centuries;
		return FVector(Star.X - M * Star.Y - N * Star.Z, Star.Y + M * Star.X, Star.Z + N * Star.X).GetSafeNormal();
	}

	void AddStar(FQuadMesh& Mesh, const FVector& J2000, double Magnitude, double ColourIndex)
	{
		const FVector Sky = Precess(J2000);
		// Mirrored: the sky is right handed, Unreal is not.
		const FVector Direction(Sky.X, -Sky.Y, Sky.Z);
		const FVector Right = FVector::CrossProduct(FMath::Abs(Direction.Z) > 0.95 ? FVector::ForwardVector : FVector::UpVector, Direction).GetSafeNormal();
		const FVector Up = FVector::CrossProduct(Direction, Right);
		const double Size = BCWeatherMeshes::StarRadius * BCWeatherMeshes::StarHalfAngle;
		const double Kelvin = 4600.0 * (1.0 / (0.92 * ColourIndex + 1.7) + 1.0 / (0.92 * ColourIndex + 0.62));
		FLinearColor Colour = FLinearColor::MakeFromColorTemperature(static_cast<float>(FMath::Clamp(Kelvin, 2600.0, 14000.0)));
		Colour *= 1.f / FMath::Max(0.01f, Colour.GetLuminance());
		const double LogLux = (-14.18 - Magnitude) / 2.5;
		Mesh.Add(FVector3f(Direction * BCWeatherMeshes::StarRadius), FVector3f(Right * Size), FVector3f(Up * Size), FVector2f(static_cast<float>(LogLux / 10.0 + 1.0), Colour.R), FVector2f(Colour.G, Colour.B));
	}
}

UStaticMesh* BCWeatherMeshes::BuildDrops(UObject* Outer, UMaterialInterface* Material, int32 Count)
{
	FQuadMesh Mesh(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const uint32 Number = static_cast<uint32>(Index);
		const float X = static_cast<float>(BCClimate::Dice(5, Number, 1));
		const float Y = static_cast<float>(BCClimate::Dice(5, Number, 2));
		const float Z = static_cast<float>(BCClimate::Dice(5, Number, 3));
		const float Any = static_cast<float>(BCClimate::Dice(5, Number, 4));
		Mesh.Add((FVector3f(X, Y, Z) - FVector3f(0.5f)) * DropsCube, FVector3f(0.f, 4.f, 0.f), FVector3f(0.f, 0.f, 4.f), FVector2f(X, Y), FVector2f(Z, Any));
	}
	return Mesh.Build(Outer, Material);
}

UStaticMesh* BCWeatherMeshes::BuildStars(UObject* Outer, UMaterialInterface* Material)
{
	constexpr int32 Faint = 4600;
	FQuadMesh Mesh(Faint + static_cast<int32>(UE_ARRAY_COUNT(GBCStars)));
	for (const FBCStar& Star : GBCStars)
	{
		const double Right = FMath::DegreesToRadians(Star.Right * 15.0);
		const double Declination = FMath::DegreesToRadians(static_cast<double>(Star.Declination));
		AddStar(Mesh, FVector(FMath::Cos(Declination) * FMath::Cos(Right), FMath::Cos(Declination) * FMath::Sin(Right), FMath::Sin(Declination)), Star.Magnitude, Star.Colour);
	}
	// The thousands of faint ones have no names: right in number and brightness, and crowded along the Milky Way as the real ones are.
	const FVector GalacticPole(-0.8676661, -0.1980764, 0.4559838);
	uint32 Drawn = 0;
	int32 Made = 0;
	while (Made < Faint && Drawn < 200000)
	{
		++Drawn;
		const double Height = BCClimate::Dice(11, Drawn, 1) * 2.0 - 1.0;
		const double Around = BCClimate::Dice(11, Drawn, 2) * UE_DOUBLE_TWO_PI;
		const double Flat = FMath::Sqrt(1.0 - Height * Height);
		const FVector Direction(Flat * FMath::Cos(Around), Flat * FMath::Sin(Around), Height);
		const double GalacticLatitude = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(Direction, GalacticPole), -1.0, 1.0)));
		if (BCClimate::Dice(11, Drawn, 3) * 3.2 > 1.0 + 2.2 * FMath::Exp(-FMath::Abs(GalacticLatitude) / 15.0))
		{
			continue;
		}
		// Every magnitude fainter has three times as many.
		const double Magnitude = 6.4 + FMath::LogX(10.0, FMath::Max(1.0e-4, BCClimate::Dice(11, Drawn, 4))) / 0.5;
		AddStar(Mesh, Direction, FMath::Max(3.9, Magnitude), -0.1 + 1.6 * BCClimate::Dice(11, Drawn, 5));
		++Made;
	}
	return Mesh.Build(Outer, Material);
}
