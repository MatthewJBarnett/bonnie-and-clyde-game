#include "BCWorldBuilder.h"

#if WITH_EDITOR

#include "BCWorldBuild.h"
#include "BCWorldMeshWriter.h"
#include "Engine/World.h"
#include "Misc/ScopedSlowTask.h"

namespace BCRoads
{
	using namespace BCWorldBuild;

	enum class ESurface : uint8 { Asphalt, Brick, Concrete, Gravel, Dirt };

	ESurface SurfaceOf(const FString& Name)
	{
		if (Name == TEXT("asphalt")) { return ESurface::Asphalt; }
		if (Name == TEXT("brick")) { return ESurface::Brick; }
		if (Name == TEXT("concrete")) { return ESurface::Concrete; }
		if (Name == TEXT("gravel")) { return ESurface::Gravel; }
		return ESurface::Dirt;
	}

	FName MaterialOf(ESurface Surface)
	{
		switch (Surface)
		{
		case ESurface::Asphalt: return TEXT("Road_Asphalt");
		case ESurface::Brick: return TEXT("Road_Brick");
		case ESurface::Concrete: return TEXT("Road_Concrete");
		case ESurface::Gravel: return TEXT("Road_Gravel");
		default: return TEXT("Road_Dirt");
		}
	}

	/** How a surface has worn. Lengths in cm. */
	struct FWear
	{
		float Crown;
		float Rut;
		float Rough;
		/** Chance of a hole in each 3 m square. */
		float Holes;
		float HoleMin;
		float HoleMax;
		float HoleDepth;
		float Washboard;
		/** How far the edge wanders in and out. */
		float Ragged;
		float RowStep;
		float ColumnStep;
	};

	const FWear& WearOf(ESurface Surface)
	{
		static const FWear Table[] = {
			{ 7.f, 1.2f, 0.7f, 0.07f, 20.f, 60.f, 6.f, 0.f, 22.f, 50.f, 28.f },
			{ 8.f, 0.8f, 1.1f, 0.02f, 25.f, 60.f, 4.f, 0.f, 0.f, 60.f, 30.f },
			{ 5.f, 0.3f, 0.3f, 0.01f, 20.f, 45.f, 3.f, 0.f, 4.f, 80.f, 40.f },
			{ 9.f, 3.5f, 1.4f, 0.10f, 30.f, 85.f, 6.f, 1.3f, 38.f, 30.f, 24.f },
			{ 4.f, 7.5f, 2.2f, 0.08f, 50.f, 150.f, 7.f, 0.6f, 45.f, 34.f, 20.f },
		};
		return Table[static_cast<int32>(Surface)];
	}

	struct FArm
	{
		int32 Edge = INDEX_NONE;
		bool bStart = true;
		double Angle = 0.0;
		FVector2D Direction = FVector2D(1.0, 0.0);
		/** Where the carriageway hands over to the junction. */
		double Trim = 0.0;
		/** Where the pavement stops, on the right and on the left of someone leaving the junction. */
		double WalkTrim[2] = { 0.0, 0.0 };
	};

	double Wrap(double Angle)
	{
		Angle = FMath::Fmod(Angle, 2.0 * UE_DOUBLE_PI);
		return Angle < 0.0 ? Angle + 2.0 * UE_DOUBLE_PI : Angle;
	}

	TArray<FArm> ArmsOf(const FBCWorldData& Data, int32 NodeIndex)
	{
		TArray<FArm> Arms;
		const FBCRoadNodeData& Node = Data.Nodes[NodeIndex];
		for (const int32 EdgeIndex : Node.Edges)
		{
			const FBCRoadEdgeData& Edge = Data.Edges[EdgeIndex];
			for (int32 End = 0; End < 2; ++End)
			{
				if ((End == 0 ? Edge.A : Edge.B) != NodeIndex)
				{
					continue;
				}
				const int32 Far = FMath::Min(2, Edge.Points.Num() - 1);
				const FVector& From = End == 0 ? Edge.Points[0] : Edge.Points.Last();
				const FVector& To = End == 0 ? Edge.Points[Far] : Edge.Points[Edge.Points.Num() - 1 - Far];
				FArm& Arm = Arms.AddDefaulted_GetRef();
				Arm.Edge = EdgeIndex;
				Arm.bStart = End == 0;
				Arm.Direction = FVector2D(To.X - From.X, To.Y - From.Y).GetSafeNormal();
				Arm.Angle = FMath::Atan2(Arm.Direction.Y, Arm.Direction.X);
			}
		}
		Arms.Sort([](const FArm& L, const FArm& R) { return L.Angle < R.Angle; });
		if (Arms.Num() < 2)
		{
			return Arms;
		}

		for (int32 Index = 0; Index < Arms.Num(); ++Index)
		{
			FArm& Arm = Arms[Index];
			const FBCRoadEdgeData& Own = Data.Edges[Arm.Edge];
			double Trim = 100.0;
			for (int32 Other = 0; Other < Arms.Num(); ++Other)
			{
				if (Other == Index)
				{
					continue;
				}
				const FBCRoadEdgeData& Cross = Data.Edges[Arms[Other].Edge];
				double Gamma = Wrap(Arms[Other].Angle - Arm.Angle);
				Gamma = FMath::Min(Gamma, 2.0 * UE_DOUBLE_PI - Gamma);
				if (Gamma < 2.75)
				{
					Trim = FMath::Max(Trim, (Cross.Half + Own.Half * FMath::Cos(Gamma)) / FMath::Max(0.35, FMath::Sin(Gamma)) + 60.0);
				}
			}
			Arm.Trim = FMath::Min3(Trim, Own.Length * 0.45, 2500.0);

			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FArm& Next = Arms[(Index + (Side == 0 ? 1 : Arms.Num() - 1)) % Arms.Num()];
				const FBCRoadEdgeData& Cross = Data.Edges[Next.Edge];
				const double Gamma = Wrap(Side == 0 ? Next.Angle - Arm.Angle : Arm.Angle - Next.Angle);
				if (Gamma > 2.6)
				{
					Arm.WalkTrim[Side] = 0.0;
					continue;
				}
				// The pavement of the road that comes first in the file turns the corner; the other one stops against it.
				const bool bTurnsCorner = Cross.Walk <= 0.f || Arm.Edge < Next.Edge;
				const double Reach = Cross.Half + (bTurnsCorner ? 0.0 : Cross.Walk);
				Arm.WalkTrim[Side] = FMath::Clamp((Reach + Own.Half * FMath::Cos(Gamma)) / FMath::Max(0.4, FMath::Sin(Gamma)), 0.0, Own.Length * 0.45);
			}
		}
		return Arms;
	}

	/** Depth of the holes at a point: S along the road, U across it. */
	float HoleDepth(const FWear& Wear, int32 Seed, double S, double U, double Half)
	{
		if (FMath::Abs(U) > Half + 30.0)
		{
			return 0.f;
		}
		constexpr double Cell = 300.0;
		const int32 CellS = FMath::FloorToInt32(S / Cell);
		const int32 CellU = FMath::FloorToInt32(U / Cell);
		float Deepest = 0.f;
		for (int32 I = CellS - 1; I <= CellS + 1; ++I)
		{
			for (int32 J = CellU - 1; J <= CellU + 1; ++J)
			{
				if (Hash(I, J, Seed) > Wear.Holes)
				{
					continue;
				}
				const double CenterS = (I + Hash(I, J, Seed + 1)) * Cell;
				const double CenterU = (J + Hash(I, J, Seed + 2)) * Cell;
				const double Radius = FMath::Lerp(Wear.HoleMin, Wear.HoleMax, FMath::Square(Hash(I, J, Seed + 3)));
				const double Angle = FMath::Atan2(U - CenterU, S - CenterS);
				const double Edge = Radius * (1.0 + 0.22 * FMath::Sin(Angle * 3.0 + I) + 0.12 * FMath::Sin(Angle * 7.0 + J));
				const double Distance = FMath::Sqrt(FMath::Square((S - CenterS) / 1.25) + FMath::Square(U - CenterU));
				if (Distance < Edge)
				{
					const float Depth = Wear.HoleDepth * (0.55f + 0.6f * Hash(I, J, Seed + 4)) * Step01(1.f, 0.55f, static_cast<float>(Distance / Edge));
					Deepest = FMath::Max(Deepest, Depth);
				}
			}
		}
		return Deepest;
	}

	/** Height of the worn surface against the centre line, and what the material should paint there. Fade: 0 at a junction, 1 on the open road. */
	float Shape(ESurface Surface, const FWear& Wear, int32 Seed, double S, double U, double Half, float Fade, FLinearColor& OutColor)
	{
		const double Side = FMath::Abs(U);
		const double Across = Side / Half;
		float Z = -Wear.Crown * Fade * static_cast<float>(FMath::Square(FMath::Min(Across, 1.2)));

		// Two tracks for each way on wide roads; on narrow ones everybody drives down the middle.
		const bool bNarrow = Half < 310.0;
		const double Lane = bNarrow ? 0.0 : Half * 0.48;
		const double Wander = 14.0 * Noise(S, Seed * 100.0, 2600.0);
		const double FromTrack = FMath::Abs(FMath::Abs(Side - Lane) - 71.0 + Wander);
		const float Track = static_cast<float>(FMath::Exp(-FMath::Square(FromTrack / 24.0))) * Fade;
		const float Softness = 0.45f + 0.75f * Step01(-0.35f, 0.5f, Noise(S, Seed * 37.0, 3800.0));
		Z -= Wear.Rut * Track * Softness;
		if (Surface == ESurface::Dirt)
		{
			// Soil pushed up beside the ruts.
			Z += 0.35f * Wear.Rut * Softness * Fade * static_cast<float>(FMath::Exp(-FMath::Square((FromTrack - 42.0) / 16.0)));
		}
		if (Wear.Washboard > 0.f)
		{
			const float Patch = Step01(0.15f, 0.5f, Noise(S, Seed * 11.0, 5200.0)) * Fade;
			Z += Wear.Washboard * Patch * static_cast<float>(FMath::Sin(S / 65.0 * 2.0 * UE_DOUBLE_PI + 0.6 * FMath::Sin(U / 90.0))) * (1.f - 0.5f * static_cast<float>(FMath::Min(1.0, Across)));
		}
		Z += Wear.Rough * (0.7f * Noise(S, U + Seed * 977.0, 160.0) + 0.5f * Noise(S + 500.0, U + Seed * 313.0, 55.0));
		const float Hole = HoleDepth(Wear, Seed * 13 + 5, S, U, Half) * FMath::Max(0.35f, Fade);
		Z -= Hole;

		const float Grass = Surface == ESurface::Dirt && bNarrow ? static_cast<float>(FMath::Exp(-FMath::Square(U / 26.0))) * Step01(-0.1f, 0.35f, Noise(S, Seed * 71.0, 1700.0)) * Fade : 0.f;
		OutColor.R = FMath::Clamp(Track, 0.f, 1.f);
		OutColor.G = FMath::Clamp(Hole / FMath::Max(1.f, Wear.HoleDepth) + Track * Softness * (Surface == ESurface::Dirt ? 0.55f : 0.2f), 0.f, 1.f);
		OutColor.B = static_cast<float>(FMath::Clamp(Across, 0.0, 1.3) / 1.3);
		OutColor.A = Grass;
		return Z;
	}

	struct FSpan
	{
		double From;
		double To;
	};

	/** The stretches between two distances that no bridge covers. */
	TArray<FSpan> OpenSpans(const FBCWorldData& Data, FName Edge, FName Rail, const FBCCurve& Curve, double From, double To)
	{
		TArray<FSpan> Covered;
		for (const FBCBridgeData& Bridge : Data.Bridges)
		{
			const bool bMine = (!Edge.IsNone() && Bridge.Edges.Contains(Edge)) || (!Rail.IsNone() && Bridge.Rail == Rail);
			if (bMine && Bridge.Points.Num() > 1 && Bridge.Type != TEXT("low_water") && Bridge.Id != TEXT("eastham_culvert"))
			{
				const double A = Curve.Project(Bridge.Points[0]);
				const double B = Curve.Project(Bridge.Points.Last());
				Covered.Add({ FMath::Min(A, B), FMath::Max(A, B) });
			}
		}
		Covered.Sort([](const FSpan& L, const FSpan& R) { return L.From < R.From; });
		TArray<FSpan> Open;
		double At = From;
		for (const FSpan& Span : Covered)
		{
			if (Span.From > At + 50.0)
			{
				Open.Add({ At, FMath::Min(Span.From, To) });
			}
			At = FMath::Max(At, Span.To);
			if (At >= To)
			{
				break;
			}
		}
		if (To > At + 50.0)
		{
			Open.Add({ At, To });
		}
		return Open;
	}

	void AddCarriageway(FBCMeshWriter& Writer, const FBCRoadEdgeData& Edge, int32 Seed, const FBCCurve& Curve, double From, double To, double TrimA, double TrimB)
	{
		const ESurface Surface = SurfaceOf(Edge.Surface);
		const FWear& Wear = WearOf(Surface);
		// A street with kerbs stops just past them; a country road runs out under its shoulders.
		const double Skirt = Edge.Walk > 0.f ? 12.0 : 110.0;
		const double Outer = Edge.Half + Skirt;
		// Where a road just ends (no junction takes over, so nothing was trimmed), it runs out into the ground, which lies up to 20 cm lower. Otherwise one sees a step with a gap under it.
		const double RunOut = FMath::Min(700.0, Curve.Length * 0.4);
		const auto SinkAt = [&](double S, double U)
		{
			const double Left = FMath::Min(TrimA > 0.0 ? UE_DOUBLE_BIG_NUMBER : S, TrimB > 0.0 ? UE_DOUBLE_BIG_NUMBER : Curve.Length - S);
			if (Left >= RunOut)
			{
				return 0.0;
			}
			const double Out = FMath::Clamp(1.0 - Left / RunOut, 0.0, 1.0);
			// Ragged like the edges at the side, and well below the ground at the very end.
			return 42.0 * Out * Out + 5.0 * Out * Noise(S, U + Seed * 29.0, 170.0);
		};
		const int32 Columns = FMath::Max(9, FMath::CeilToInt32(2.0 * Outer / Wear.ColumnStep) + 1);
		const int32 Rows = FMath::Max(2, FMath::CeilToInt32((To - From) / Wear.RowStep) + 1);
		int32 First = INDEX_NONE;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const double S = FMath::Lerp(From, To, static_cast<double>(Row) / (Rows - 1));
			FVector Center;
			FVector Direction;
			Curve.At(S, Center, Direction);
			const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
			const float Fade = Step01(0.f, 350.f, static_cast<float>(FMath::Min(S - TrimA, Curve.Length - TrimB - S)));
			for (int32 Column = 0; Column < Columns; ++Column)
			{
				const double U = FMath::Lerp(-Outer, Outer, static_cast<double>(Column) / (Columns - 1));
				FLinearColor Color;
				double Z = Shape(Surface, Wear, Seed, S, U, Edge.Half, Fade, Color);
				if (Edge.Walk <= 0.f)
				{
					// The surface breaks up and sinks below the ground somewhere past its edge.
					const double Edge01 = FMath::Abs(U) - Edge.Half + Wear.Ragged * (Noise(S, (U > 0.0 ? 50.0 : -50.0) + Seed * 19.0, 210.0) + 0.5 * Noise(S, (U > 0.0 ? 90.0 : -90.0) + Seed * 7.0, 70.0));
					if (Edge01 > 0.0)
					{
						Z -= Surface == ESurface::Asphalt || Surface == ESurface::Concrete ? FMath::Min(Edge01 * 0.55, 6.0) + Edge01 * 0.3 : Edge01 * 0.34;
						Color.B = 1.f;
					}
				}
				Z -= SinkAt(S, U);
				const int32 New = Writer.Vertex(Center + Right * U + FVector(0.0, 0.0, Z), FVector2D(U, S) * 0.01, Color);
				if (First == INDEX_NONE)
				{
					First = New;
				}
			}
		}
		Writer.Sheet(First, Rows, Columns, FVector::UpVector, MaterialOf(Surface));
	}

	/** Kerb and pavement on one side. Sign: 1 right of the direction of the road, -1 left. */
	void AddPavement(FBCMeshWriter& Writer, const FBCRoadEdgeData& Edge, int32 Seed, const FBCCurve& Curve, double From, double To, double Sign)
	{
		const bool bBoards = Edge.Surface == TEXT("dirt") || Edge.Surface == TEXT("gravel");
		const double Inner = Edge.Half;
		const double Outer = Edge.Half + Edge.Walk;
		// Section from the gutter outwards: distance from the middle of the road, height, and whether the kerb stone reaches here.
		struct FCorner { double U; double Z; };
		const FCorner Stone[] = { { Inner - 1.0, -26.0 }, { Inner, 11.0 }, { Inner + 3.0, 14.0 }, { Inner + 17.0, 14.5 }, { Inner + 17.8, 13.6 } };
		const FCorner Slab[] = { { Inner + 17.8, 13.6 }, { Inner + 19.0, 14.6 }, { (Inner + Outer) * 0.5, 16.0 }, { Outer - 1.5, 17.0 }, { Outer, 15.5 }, { Outer + 1.0, -26.0 } };
		const FCorner Deck[] = { { Inner, -26.0 }, { Inner, 17.0 }, { Inner + 1.0, 18.0 }, { (Inner + Outer) * 0.5, 18.0 }, { Outer - 1.0, 18.0 }, { Outer, 17.0 }, { Outer, -26.0 } };

		const auto Strip = [&](const FCorner* Corners, int32 Num, FName Material, double Step, double Joint)
		{
			const int32 Count = FMath::Max(1, FMath::RoundToInt32((To - From) / Step));
			for (int32 Index = 0; Index + 1 < Num; ++Index)
			{
				int32 First = INDEX_NONE;
				int32 Rows = 0;
				for (int32 Piece = 0; Piece <= Count; ++Piece)
				{
					// Two rows at every joint: each slab, stone or board has settled by itself.
					for (int32 Edge01 = 0; Edge01 < 2; ++Edge01)
					{
						const double S = FMath::Clamp(FMath::Lerp(From, To, static_cast<double>(Piece) / Count) + (Edge01 ? Joint : -Joint) * 0.5, From, To);
						const int32 Slot = Piece - 1 + Edge01;
						FVector Center;
						FVector Direction;
						Curve.At(S, Center, Direction);
						const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal() * Sign;
						for (int32 K = 0; K < 2; ++K)
						{
							const FCorner& Corner = Corners[Index + K];
							const double Settle = Corner.Z > 0.0 ? (Hash(Slot, Seed, Num) - 0.5) * 1.1 : 0.0;
							const double Run = K == 0 ? 0.0 : FMath::Abs(Corners[Index + 1].U - Corners[Index].U) + FMath::Abs(Corners[Index + 1].Z - Corners[Index].Z);
							const FLinearColor Color(0.f, Hash(Slot, Seed + 3, Num), static_cast<float>((Corner.U - Inner) / FMath::Max(1.0, Outer - Inner)), 0.f);
							const int32 New = Writer.Vertex(Center + Right * Corner.U + FVector(0.0, 0.0, Corner.Z + Settle), FVector2D(Corners[Index].U + Run, S) * 0.01, Color);
							if (First == INDEX_NONE)
							{
								First = New;
							}
						}
						++Rows;
					}
				}
				FVector Center;
				FVector Direction;
				Curve.At((From + To) * 0.5, Center, Direction);
				const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal() * Sign;
				const FVector2D Along(Corners[Index + 1].U - Corners[Index].U, Corners[Index + 1].Z - Corners[Index].Z);
				Writer.Sheet(First, Rows, 2, Right * -Along.Y + FVector::UpVector * Along.X, Material);
			}
		};
		if (bBoards)
		{
			Strip(Deck, UE_ARRAY_COUNT(Deck), TEXT("Boardwalk"), 21.0, 1.2);
		}
		else
		{
			Strip(Stone, UE_ARRAY_COUNT(Stone), TEXT("Kerb"), 180.0, 0.8);
			Strip(Slab, UE_ARRAY_COUNT(Slab), TEXT("Pavement"), 150.0, 1.0);
		}

		// Closed ends.
		const FCorner* Corners = bBoards ? Deck : Slab;
		for (int32 End = 0; End < 2; ++End)
		{
			FVector Center;
			FVector Direction;
			Curve.At(End ? To : From, Center, Direction);
			const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal() * Sign;
			const FVector A = Center + Right * Inner;
			const FVector B = Center + Right * Outer;
			const FVector Up(0.0, 0.0, bBoards ? 17.5 : 14.5);
			const FVector Down(0.0, 0.0, Corners[0].Z < 0.0 ? Corners[0].Z : -26.0);
			Writer.Face(A + Down, B + Down, B + Up, A + Up, End ? Direction : -Direction, bBoards ? FName(TEXT("Boardwalk")) : FName(TEXT("Pavement")));
		}
	}

	/** The patch where roads meet: a fan of rings that follows every arm to where its own mesh begins. */
	void AddJunction(FBCMeshWriter& Writer, const FBCWorldData& Data, int32 NodeIndex, const TArray<FArm>& Arms, const TArray<TSharedPtr<FBCCurve>>& Curves)
	{
		constexpr int32 Spokes = 128;
		constexpr int32 Rings = 18;
		const FVector Center = Data.Nodes[NodeIndex].Position;
		int32 Widest = 0;
		for (int32 Index = 1; Index < Arms.Num(); ++Index)
		{
			const FBCRoadEdgeData& New = Data.Edges[Arms[Index].Edge];
			const FBCRoadEdgeData& Old = Data.Edges[Arms[Widest].Edge];
			if (New.Class < Old.Class || (New.Class == Old.Class && New.Half > Old.Half))
			{
				Widest = Index;
			}
		}
		const FBCRoadEdgeData& Main = Data.Edges[Arms[Widest].Edge];
		const ESurface Surface = SurfaceOf(Main.Surface);
		const FWear& Wear = WearOf(Surface);

		int32 First = INDEX_NONE;
		for (int32 Ring = 0; Ring <= Rings; ++Ring)
		{
			for (int32 Spoke = 0; Spoke <= Spokes; ++Spoke)
			{
				const double Angle = 2.0 * UE_DOUBLE_PI * (Spoke % Spokes) / Spokes;
				const FVector2D Ray(FMath::Cos(Angle), FMath::Sin(Angle));
				double Reach = 60.0;
				for (const FArm& Arm : Arms)
				{
					const FBCRoadEdgeData& Edge = Data.Edges[Arm.Edge];
					const double Forward = Ray.Dot(Arm.Direction);
					const double Sideways = FMath::Abs(Ray.X * -Arm.Direction.Y + Ray.Y * Arm.Direction.X);
					const double HalfWidth = Edge.Half + (Edge.Walk > 0.f ? 8.0 : 95.0);
					if (Forward > 0.01)
					{
						Reach = FMath::Max(Reach, FMath::Min((Arm.Trim + 25.0) / Forward, HalfWidth / FMath::Max(1.e-3, Sideways)));
					}
				}
				const FVector2D Offset = Ray * (Reach * Ring / Rings);
				double Weight = 0.0;
				double Height = 0.0;
				double Outside = TNumericLimits<double>::Max();
				for (const FArm& Arm : Arms)
				{
					const FBCRoadEdgeData& Edge = Data.Edges[Arm.Edge];
					const double Along = Offset.Dot(Arm.Direction);
					const double Sideways = FMath::Abs(Offset.X * -Arm.Direction.Y + Offset.Y * Arm.Direction.X);
					const double Past = FMath::Max(0.0, Sideways - Edge.Half);
					const double Behind = FMath::Max(0.0, -Along);
					FVector On;
					FVector Unused;
					const FBCCurve& Curve = *Curves[Arm.Edge];
					Curve.At(Arm.bStart ? FMath::Max(0.0, Along) : Curve.Length - FMath::Max(0.0, Along), On, Unused);
					const double W = 1.0 / FMath::Square(12.0 + Past + Behind);
					Weight += W;
					Height += W * On.Z;
					Outside = FMath::Min(Outside, FMath::Sqrt(Past * Past + Behind * Behind));
				}
				Height /= FMath::Max(1.e-12, Weight);
				const FVector2D World(Center.X + Offset.X, Center.Y + Offset.Y);
				const float Bump = Wear.Rough * (0.7f * Noise(World.X, World.Y, 160.0) + 0.5f * Noise(World.X, World.Y, 55.0));
				const float Hole = HoleDepth(Wear, NodeIndex * 29 + 11, World.X, World.Y, 1.e6) * 0.6f;
				const double Drop = Main.Walk > 0.f ? 0.0 : FMath::Max(0.0, Outside - 10.0) * 0.34;
				// The last ring tucks under the arms.
				const double Tuck = Ring == Rings ? 1.2 : 0.0;
				const FLinearColor Color(0.35f, FMath::Clamp(Hole / FMath::Max(1.f, Wear.HoleDepth), 0.f, 1.f), Outside > 1.0 ? 1.f : 0.25f, 0.f);
				const int32 New = Writer.Vertex(FVector(World.X, World.Y, Height + Bump - Hole - Drop - Tuck), World * 0.01, Color);
				if (First == INDEX_NONE)
				{
					First = New;
				}
			}
		}
		Writer.Sheet(First, Rings + 1, Spokes + 1, FVector::UpVector, MaterialOf(Surface));
	}

	/** One rail, 90-pound section, as a swept outline. Offset: from the middle of the track. */
	void AddRail(FBCMeshWriter& Writer, const FBCCurve& Curve, double From, double To, double Offset)
	{
		static const FVector2D Outline[] = { { -3.3, 0.0 }, { 3.3, 0.0 }, { 3.4, -2.6 }, { 0.9, -4.2 }, { 0.8, -11.4 }, { 6.6, -13.6 }, { 6.6, -14.6 }, { -6.6, -14.6 }, { -6.6, -13.6 }, { -0.8, -11.4 }, { -0.9, -4.2 }, { -3.4, -2.6 } };
		constexpr int32 Num = UE_ARRAY_COUNT(Outline);
		const int32 Rows = FMath::Max(2, FMath::CeilToInt32((To - From) / 200.0) + 1);
		for (int32 Side = 0; Side < Num; ++Side)
		{
			const FVector2D& A = Outline[Side];
			const FVector2D& B = Outline[(Side + 1) % Num];
			const FVector2D Normal2D(-(B.Y - A.Y), B.X - A.X);
			int32 First = INDEX_NONE;
			FVector Facing = FVector::UpVector;
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				const double S = FMath::Lerp(From, To, static_cast<double>(Row) / (Rows - 1));
				FVector Center;
				FVector Direction;
				Curve.At(S, Center, Direction);
				const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
				Facing = (Right * Normal2D.X + FVector::UpVector * Normal2D.Y).GetSafeNormal();
				// The outline runs clockwise from the top left, so its outward side is to the left of each step.
				for (const FVector2D* Corner : { &A, &B })
				{
					const int32 New = Writer.Vertex(Center + Right * (Offset + Corner->X) + FVector(0.0, 0.0, Corner->Y), FVector2D(Corner->X, S) * 0.01, FLinearColor(Side == 0 ? 1.f : 0.f, 0.f, 0.f, 0.f), Facing);
					First = First == INDEX_NONE ? New : First;
				}
			}
			Writer.Sheet(First, Rows, 2, Facing, TEXT("Rail"));
		}
	}

	void AddSleepers(FBCMeshWriter& Writer, const FBCCurve& Curve, double From, double To, int32 Seed)
	{
		for (int32 Index = FMath::CeilToInt32(From / 54.0); Index * 54.0 < To; ++Index)
		{
			FVector Center;
			FVector Direction;
			Curve.At(Index * 54.0 + (Hash(Index, Seed, 1) - 0.5) * 6.0, Center, Direction);
			FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
			Right = (Right + Direction * ((Hash(Index, Seed, 2) - 0.5) * 0.05)).GetSafeNormal();
			const double Length = 128.0 + 7.0 * Hash(Index, Seed, 3);
			const FVector Middle = Center - FVector(0.0, 0.0, 23.0 + 1.5 * Hash(Index, Seed, 4));
			Writer.Beam(Middle - Right * Length, Middle + Right * Length, 21.f + 3.f * Hash(Index, Seed, 5), 17.f, TEXT("Sleeper"), FVector::UpVector, FLinearColor(Hash(Index, Seed, 6), Hash(Index, Seed, 7), 0.f, 0.f));
		}
	}

	void AddBallast(FBCMeshWriter& Writer, const FBCCurve& Curve, double From, double To, int32 Seed)
	{
		const int32 Rows = FMath::Max(2, FMath::CeilToInt32((To - From) / 40.0) + 1);
		constexpr int32 Columns = 27;
		int32 First = INDEX_NONE;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const double S = FMath::Lerp(From, To, static_cast<double>(Row) / (Rows - 1));
			FVector Center;
			FVector Direction;
			Curve.At(S, Center, Direction);
			const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
			for (int32 Column = 0; Column < Columns; ++Column)
			{
				const double U = FMath::Lerp(-340.0, 340.0, static_cast<double>(Column) / (Columns - 1));
				const double Side = FMath::Max(0.0, FMath::Abs(U) - 165.0 + 14.0 * Noise(S, U > 0.0 ? 100.0 : 900.0, 240.0));
				const double Z = -20.0 - Side * 0.56 + 2.4 * Noise(S, U + Seed * 71.0, 60.0) + 1.4 * Noise(S, U, 24.0);
				const int32 New = Writer.Vertex(Center + Right * U + FVector(0.0, 0.0, Z), FVector2D(U, S) * 0.01, FLinearColor(0.f, 0.f, static_cast<float>(FMath::Abs(U) / 340.0), 0.f));
				First = First == INDEX_NONE ? New : First;
			}
		}
		Writer.Sheet(First, Rows, Columns, FVector::UpVector, TEXT("Ballast"));
	}
}

int32 UBCWorldBuilder::BuildRoads()
{
	using namespace BCRoads;
	using namespace BCWorldBuild;
	static const FName Step(TEXT("roads"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	Clear(World, Step);

	TArray<TSharedPtr<FBCCurve>> Curves;
	TArray<FArm> Ends;
	Ends.SetNum(Data->Edges.Num() * 2);
	for (const FBCRoadEdgeData& Edge : Data->Edges)
	{
		Curves.Add(MakeShared<FBCCurve>(Edge.Points));
	}

	FScopedSlowTask Progress(static_cast<float>(Data->Nodes.Num() + Data->Edges.Num()), NSLOCTEXT("BCWorldGen", "Roads", "Building roads"));
	int32 Made = 0;
	for (int32 Node = 0; Node < Data->Nodes.Num(); ++Node)
	{
		Progress.EnterProgressFrame();
		const TArray<FArm> Arms = ArmsOf(*Data, Node);
		for (const FArm& Arm : Arms)
		{
			Ends[Arm.Edge * 2 + (Arm.bStart ? 0 : 1)] = Arm;
		}
		if (Arms.Num() < 2 || !InRegion(Data->Nodes[Node].Position))
		{
			continue;
		}
		// On a bridge the deck is the junction.
		bool bOnBridge = false;
		for (const FBCBridgeData& Bridge : Data->Bridges)
		{
			if (Bridge.Edges.Num() > 0 && Bridge.Type != TEXT("low_water") && Bridge.Points.Num() > 1)
			{
				const FBCCurve Deck(Bridge.Points);
				FVector On;
				FVector Direction;
				const double S = Deck.Project(Data->Nodes[Node].Position);
				Deck.At(S, On, Direction);
				bOnBridge |= S > 100.0 && S < Deck.Length - 100.0 && FVector::Dist(On, Data->Nodes[Node].Position) < 100.0;
			}
		}
		if (!bOnBridge)
		{
			FBCMeshWriter Writer(Data->Nodes[Node].Position);
			AddJunction(Writer, *Data, Node, Arms, Curves);
			Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Junction_%03d"), Node), Step, true, true) ? 1 : 0;
		}
	}

	constexpr double Chunk = 16000.0;
	for (int32 Index = 0; Index < Data->Edges.Num(); ++Index)
	{
		Progress.EnterProgressFrame();
		const FBCRoadEdgeData& Edge = Data->Edges[Index];
		const FBCCurve& Curve = *Curves[Index];
		const FArm& Start = Ends[Index * 2];
		const FArm& End = Ends[Index * 2 + 1];
		int32 Part = 0;
		for (const FSpan& Span : OpenSpans(*Data, Edge.Id, NAME_None, Curve, Start.Trim, Curve.Length - End.Trim))
		{
			const int32 Pieces = FMath::Max(1, FMath::RoundToInt32((Span.To - Span.From) / Chunk));
			for (int32 Piece = 0; Piece < Pieces; ++Piece)
			{
				const double From = FMath::Lerp(Span.From, Span.To, static_cast<double>(Piece) / Pieces);
				const double To = FMath::Lerp(Span.From, Span.To, static_cast<double>(Piece + 1) / Pieces);
				FVector Middle;
				FVector Direction;
				Curve.At((From + To) * 0.5, Middle, Direction);
				if (!InRegion(Middle))
				{
					continue;
				}
				FBCMeshWriter Writer(Middle);
				AddCarriageway(Writer, Edge, Index, Curve, From, To, Start.Trim, End.Trim);
				Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Road_%s_%d"), *Edge.Id.ToString(), Part++), Step, true, true) ? 1 : 0;
			}
		}
		if (Edge.Walk > 0.f)
		{
			FVector Middle;
			FVector Direction;
			Curve.At(Curve.Length * 0.5, Middle, Direction);
			if (!InRegion(Middle))
			{
				continue;
			}
			FBCMeshWriter Writer(Middle);
			// Right of the road is right of the arm at its start, and left of the arm at its end.
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const double From = Start.WalkTrim[Side];
				const double To = Curve.Length - End.WalkTrim[1 - Side];
				if (To - From > 60.0)
				{
					AddPavement(Writer, Edge, Index * 2 + Side, Curve, From, To, Side == 0 ? 1.0 : -1.0);
				}
			}
			Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Pavement_%s"), *Edge.Id.ToString()), Step, true, true, 0.5f) ? 1 : 0;
		}
	}
	return Made;
}

int32 UBCWorldBuilder::BuildRail()
{
	using namespace BCRoads;
	using namespace BCWorldBuild;
	static const FName Step(TEXT("rail"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	Clear(World, Step);

	int32 Made = 0;
	constexpr double Chunk = 12000.0;
	constexpr double RailOffset = 143.5 * 0.5 + 3.3;
	for (int32 Index = 0; Index < Data->Rail.Num(); ++Index)
	{
		const FBCRailData& Track = Data->Rail[Index];
		const FBCCurve Curve(Track.Points);
		const TArray<FSpan> Ground = OpenSpans(*Data, NAME_None, Track.Id, Curve, 0.0, Curve.Length);
		const int32 Pieces = FMath::Max(1, FMath::RoundToInt32(Curve.Length / Chunk));
		for (int32 Piece = 0; Piece < Pieces; ++Piece)
		{
			const double From = Curve.Length * Piece / Pieces;
			const double To = Curve.Length * (Piece + 1) / Pieces;
			FVector Middle;
			FVector Direction;
			Curve.At((From + To) * 0.5, Middle, Direction);
			if (!InRegion(Middle))
			{
				continue;
			}
			FBCMeshWriter Writer(Middle);
			AddRail(Writer, Curve, From, To, -RailOffset);
			AddRail(Writer, Curve, From, To, RailOffset);
			AddSleepers(Writer, Curve, From, To, Index);
			for (const FSpan& Span : Ground)
			{
				const double A = FMath::Max(From, Span.From);
				const double B = FMath::Min(To, Span.To);
				if (B - A > 40.0)
				{
					AddBallast(Writer, Curve, A, B, Index);
				}
			}
			Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Rail_%s_%d"), *Track.Id.ToString(), Piece), Step, true, true, 0.5f) ? 1 : 0;
		}
	}

	// Planks to drive over, and a white crossbuck on each side.
	for (int32 Index = 0; Index < Data->Crossings.Num(); ++Index)
	{
		const FBCCrossingData& Crossing = Data->Crossings[Index];
		const int32 EdgeIndex = Data->FindEdge(Crossing.Edge);
		const FBCRailData* Track = Data->Rail.FindByPredicate([&Crossing](const FBCRailData& Entry) { return Entry.Id == Crossing.Rail; });
		if (EdgeIndex == INDEX_NONE || !Track || !InRegion(Crossing.Position))
		{
			continue;
		}
		const FBCCurve Curve(Track->Points);
		FVector Center;
		FVector Along;
		Curve.At(Curve.Project(Crossing.Position), Center, Along);
		const FVector Right = FVector(-Along.Y, Along.X, 0.0).GetSafeNormal();
		const FVector Road = FRotator(0.0, Crossing.Yaw, 0.0).Vector();
		const double Half = (Data->Edges[EdgeIndex].Half + 60.0) / FMath::Max(0.4, FMath::Abs(FVector::DotProduct(Road, Right)));
		FBCMeshWriter Writer(Center);
		for (const double Offset : { -124.0, -98.0, -48.0, -24.0, 0.0, 24.0, 48.0, 98.0, 124.0 })
		{
			const FVector Lift(0.0, 0.0, -4.2 + 1.2 * Hash(Index, static_cast<int32>(Offset), 8));
			Writer.Beam(Center + Right * Offset - Along * Half + Lift, Center + Right * Offset + Along * Half + Lift, 22.5f, 7.f, TEXT("Sleeper"), FVector::UpVector, FLinearColor(0.7f, Hash(Index, static_cast<int32>(Offset), 9), 0.f, 0.f));
		}
		for (const double Side : { -1.0, 1.0 })
		{
			const FVector RoadRight(-Road.Y, Road.X, 0.0);
			FVector Foot = Center + Road * (Side * 480.0) + RoadRight * (Side * -(Data->Edges[EdgeIndex].Half + 130.0));
			Foot.Z = Data->HeightAt(Foot.X, Foot.Y);
			const FVector Head = Foot + FVector(0.0, 0.0, 330.0);
			Writer.Beam(Foot - FVector(0.0, 0.0, 60.0), Head + FVector(0.0, 0.0, 35.0), 14.f, 14.f, TEXT("PaintedWood"), Road);
			for (const double Lean : { -1.0, 1.0 })
			{
				const FVector Arm = (RoadRight * 0.77 + FVector(0.0, 0.0, 0.64 * Lean)) * 92.0;
				Writer.Beam(Head - Arm + Road * (Side * (9.0 + Lean)), Head + Arm + Road * (Side * (9.0 + Lean)), 3.f, 23.f, TEXT("PaintedWood"), FVector::CrossProduct(Arm, Road).GetSafeNormal());
			}
		}
		Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Crossing_%02d"), Index), Step, true, true, 0.5f) ? 1 : 0;
	}
	return Made;
}

int32 UBCWorldBuilder::BuildFences()
{
	using namespace BCWorldBuild;
	static const FName Step(TEXT("fences"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	Clear(World, Step);

	// One mesh for each 128 m square, or thousands of posts would each be an actor.
	TMap<FIntPoint, TSharedPtr<FBCMeshWriter>> Writers;
	constexpr double Cell = 12800.0;
	for (int32 Line = 0; Line < Data->Fences.Num(); ++Line)
	{
		const FBCLineData& Fence = Data->Fences[Line];
		const bool bRails = Fence.Kind == TEXT("split_rail");
		const bool bBuried = Fence.Kind == TEXT("half_buried");
		const FName Wood = TEXT("FenceWood");
		TArray<FVector> Tops;
		TArray<bool> Standing;
		for (int32 Index = 0; Index < Fence.Points.Num(); ++Index)
		{
			FVector Foot = Fence.Points[Index];
			Foot.Z = Data->HeightAt(Foot.X, Foot.Y);
			const float Buried = bBuried ? 45.f + 40.f * Noise(Foot.X, Foot.Y, 2400.0) : 0.f;
			const FVector Lean((Hash(Line, Index, 1) - 0.5) * 0.18, (Hash(Line, Index, 2) - 0.5) * 0.18, 1.0);
			Tops.Add(Foot + Lean * (126.0 - Buried));
			Standing.Add(Hash(Line, Index, 3) > (bBuried ? 0.12f : 0.03f));
		}
		for (int32 Index = 0; Index < Fence.Points.Num(); ++Index)
		{
			const FVector& At = Fence.Points[Index];
			if (!InRegion(At))
			{
				continue;
			}
			const FIntPoint Key(FMath::FloorToInt32(At.X / Cell), FMath::FloorToInt32(At.Y / Cell));
			TSharedPtr<FBCMeshWriter>& Slot = Writers.FindOrAdd(Key);
			if (!Slot.IsValid())
			{
				Slot = MakeShared<FBCMeshWriter>(FVector((Key.X + 0.5) * Cell, (Key.Y + 0.5) * Cell, At.Z));
			}
			FBCMeshWriter& Writer = *Slot;
			const FVector Foot(At.X, At.Y, Data->HeightAt(At.X, At.Y));
			const FLinearColor Tint(Hash(Line, Index, 4), Hash(Line, Index, 5), 0.f, 0.f);
			if (Standing[Index])
			{
				const float Radius = 5.5f + 3.f * Hash(Line, Index, 6);
				const FVector Axis = Tops[Index] - Foot;
				Writer.Cylinder(Foot - Axis * 0.35, Foot + Axis * 1.04, Radius, Radius * 0.86f, 9, Wood, Tint);
			}
			if (Index + 1 >= Fence.Points.Num())
			{
				continue;
			}
			const FVector Next(Fence.Points[Index + 1].X, Fence.Points[Index + 1].Y, Data->HeightAt(Fence.Points[Index + 1].X, Fence.Points[Index + 1].Y));
			for (int32 Strand = 0; Strand < 3; ++Strand)
			{
				const double Height = bRails ? 0.32 + 0.31 * Strand : 0.42 + 0.25 * Strand;
				const FVector A = FMath::Lerp(Foot, Tops[Index], Height);
				const FVector B = FMath::Lerp(Next, Tops[Index + 1], Height);
				if (bRails)
				{
					if (Hash(Line, Index, 20 + Strand) > 0.07f)
					{
						const FVector Over = (B - A).GetSafeNormal() * 16.0;
						const double Drop = (Hash(Line, Index, 30 + Strand) - 0.5) * 12.0;
						Writer.Beam(A - Over + FVector(0.0, 0.0, Drop), B + Over - FVector(0.0, 0.0, Drop), 7.f + 3.f * Hash(Line, Index, 40 + Strand), 11.f + 3.f * Hash(Line, Index, 50 + Strand), Wood, FVector(0.25, 0.1, 1.0).GetSafeNormal(), Tint);
					}
				}
				else if (Hash(Line, Index, 20 + Strand) > (bBuried ? 0.2f : 0.03f))
				{
					// Slack wire, with a barb every 13 cm.
					FVector Before = A;
					const double Sag = 3.0 + 9.0 * Hash(Line, Index, 30 + Strand);
					for (int32 Piece = 1; Piece <= 4; ++Piece)
					{
						const double T = Piece / 4.0;
						const FVector Point = FMath::Lerp(A, B, T) - FVector(0.0, 0.0, Sag * 4.0 * T * (1.0 - T));
						Writer.Cylinder(Before, Point, 0.22f, 0.22f, 3, TEXT("Wire"), FLinearColor::Black, false);
						Before = Point;
					}
					const int32 Barbs = FMath::FloorToInt32(FVector::Dist(A, B) / 13.0);
					for (int32 Barb = 1; Barb < Barbs; ++Barb)
					{
						const double T = static_cast<double>(Barb) / Barbs;
						const FVector Point = FMath::Lerp(A, B, T) - FVector(0.0, 0.0, Sag * 4.0 * T * (1.0 - T));
						const double Turn = Hash(Barb, Index, Line) * 6.28;
						const FVector Spike = (FVector::UpVector * FMath::Cos(Turn) + FVector::CrossProduct(FVector::UpVector, (B - A).GetSafeNormal()) * FMath::Sin(Turn)) * 1.5;
						Writer.Cylinder(Point - Spike, Point + Spike, 0.12f, 0.12f, 3, TEXT("Wire"), FLinearColor::Black, false);
					}
				}
			}
		}
	}

	int32 Made = 0;
	for (const TPair<FIntPoint, TSharedPtr<FBCMeshWriter>>& Pair : Writers)
	{
		Made += SaveAndPlace(World, *Pair.Value, FString::Printf(TEXT("Fences_%d_%d"), Pair.Key.X + 50, Pair.Key.Y + 50), Step, true, true, 2.f) ? 1 : 0;
	}
	return Made;
}

#endif
