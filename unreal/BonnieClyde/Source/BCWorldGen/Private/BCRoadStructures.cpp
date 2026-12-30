#include "BCWorldBuilder.h"

#if WITH_EDITOR

#include "BCWorldBuild.h"
#include "BCWorldMeshWriter.h"
#include "Engine/World.h"

namespace BCStructures
{
	using namespace BCWorldBuild;

	const FName Steel(TEXT("BridgeSteel"));
	const FName Timber(TEXT("BridgeTimber"));
	const FName Planks(TEXT("BridgePlanks"));
	const FName Concrete(TEXT("Concrete"));

	/** Position on the deck: S along, U to the right, Z up from the driving surface. */
	struct FDeck
	{
		explicit FDeck(const TArray<FVector>& Points) : Curve(Points) {}

		FVector At(double S, double U, double Z) const
		{
			FVector Center;
			FVector Direction;
			Curve.At(FMath::Clamp(S, 0.0, Curve.Length), Center, Direction);
			// Past the ends the deck runs on straight.
			Center += Direction * (S - FMath::Clamp(S, 0.0, Curve.Length));
			return Center + FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal() * U + FVector(0.0, 0.0, Z);
		}
		FVector Along(double S) const
		{
			FVector Center;
			FVector Direction;
			Curve.At(FMath::Clamp(S, 0.0, Curve.Length), Center, Direction);
			return Direction;
		}

		FBCCurve Curve;
	};

	FLinearColor Wear(int32 A, int32 B) { return FLinearColor(Hash(A, B, 61), Hash(A, B, 62), Hash(A, B, 63), 0.f); }

	void PlankDeck(FBCMeshWriter& Writer, const FDeck& Deck, double Half, int32 Seed)
	{
		for (int32 Index = 0; Index * 23.5 < Deck.Curve.Length + 40.0; ++Index)
		{
			const double S = Index * 23.5 - 20.0;
			const double End = 6.0 * Hash(Index, Seed, 1);
			const double Lift = 1.2 * Hash(Index, Seed, 2) - 4.2;
			Writer.Beam(Deck.At(S, -Half - End, Lift), Deck.At(S, Half + 6.0 * Hash(Index, Seed, 3), Lift), 22.4f, 7.5f, Planks, FVector::UpVector, Wear(Index, Seed));
		}
		// Running boards where the wheels go.
		for (const double U : { -92.0, -70.0, 70.0, 92.0 })
		{
			if (Half < 200.0)
			{
				break;
			}
			for (double S = 0.0; S < Deck.Curve.Length; S += 420.0)
			{
				const double To = FMath::Min(S + 417.0, Deck.Curve.Length);
				Writer.Beam(Deck.At(S, U, 1.2), Deck.At(To, U, 1.2), 20.f, 4.f, Planks, FVector::UpVector, Wear(static_cast<int32>(S), Seed + static_cast<int32>(U)));
			}
		}
	}

	void ConcreteDeck(FBCMeshWriter& Writer, const FDeck& Deck, double Half, double Thick, double Kerb)
	{
		struct FCorner { double U; double Z; };
		TArray<FCorner> Section;
		Section.Add({ -Half, -Thick });
		Section.Add({ -Half, Kerb });
		if (Kerb > 0.0)
		{
			Section.Add({ -Half + 45.0, Kerb });
			Section.Add({ -Half + 48.0, 0.0 });
			Section.Add({ 0.0, 3.0 });
			Section.Add({ Half - 48.0, 0.0 });
			Section.Add({ Half - 45.0, Kerb });
		}
		Section.Add({ Half, Kerb });
		Section.Add({ Half, -Thick });
		const int32 Rows = FMath::Max(2, FMath::CeilToInt32(Deck.Curve.Length / 100.0) + 1);
		for (int32 Index = 0; Index < Section.Num(); ++Index)
		{
			const FCorner& A = Section[Index];
			const FCorner& B = Section[(Index + 1) % Section.Num()];
			int32 First = INDEX_NONE;
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				const double S = FMath::Lerp(-30.0, Deck.Curve.Length + 30.0, static_cast<double>(Row) / (Rows - 1));
				const int32 New = Writer.Vertex(Deck.At(S, A.U, A.Z), FVector2D(A.U, S) * 0.01, FLinearColor(0.f, 0.3f, 0.f, 0.f));
				Writer.Vertex(Deck.At(S, B.U, B.Z), FVector2D(A.U + FMath::Abs(B.U - A.U) + FMath::Abs(B.Z - A.Z), S) * 0.01, FLinearColor(0.f, 0.3f, 0.f, 0.f));
				First = First == INDEX_NONE ? New : First;
			}
			const FVector Along = Deck.Along(Deck.Curve.Length * 0.5);
			const FVector Right = FVector(-Along.Y, Along.X, 0.0).GetSafeNormal();
			Writer.Sheet(First, Rows, 2, Right * -(B.Z - A.Z) + FVector::UpVector * (B.U - A.U), Concrete);
		}
	}

	/** A concrete or masonry pier from below the bed up to the deck. */
	void Pier(FBCMeshWriter& Writer, const FBCWorldData& Data, const FDeck& Deck, double S, double Half, double Top)
	{
		const FVector Middle = Deck.At(S, 0.0, 0.0);
		const double Ground = Data.HeightAt(Middle.X, Middle.Y);
		if (Middle.Z + Top - Ground < 60.0)
		{
			return;
		}
		const FVector Along = Deck.Along(S);
		const auto Point = [&](double U, double WorldZ) { FVector Out = Deck.At(S, U, 0.0); Out.Z = WorldZ; return Out; };
		const double Cap = Middle.Z + Top;
		Writer.Beam(Point(-Half, Cap - 45.0), Point(Half, Cap - 45.0), 110.f, 90.f, Concrete);
		for (const double U : { -Half * 0.62, Half * 0.62 })
		{
			Writer.Beam(Point(U, Ground - 180.0), Point(U, Cap - 80.0), 95.f, 95.f, Concrete, Along);
		}
		if (Cap - Ground > 380.0)
		{
			Writer.Beam(Point(-Half * 0.62, Ground + (Cap - Ground) * 0.42), Point(Half * 0.62, Ground + (Cap - Ground) * 0.42), 60.f, 75.f, Concrete);
		}
		// Footing, and driftwood-coloured scour line is painted by the material from world height.
		Writer.Beam(Point(-Half * 0.9, Ground - 20.0), Point(Half * 0.9, Ground - 20.0), 190.f, 120.f, Concrete);
	}

	void Abutment(FBCMeshWriter& Writer, const FBCWorldData& Data, const FDeck& Deck, bool bFar, double Half)
	{
		const double S = bFar ? Deck.Curve.Length : 0.0;
		const double Out = bFar ? 1.0 : -1.0;
		const FVector Middle = Deck.At(S, 0.0, 0.0);
		const double Bottom = FMath::Min(static_cast<double>(Data.HeightAt(Middle.X, Middle.Y)), Middle.Z - 150.0) - 260.0;
		const auto Point = [&](double Shift, double U, double WorldZ) { FVector P = Deck.At(S + Out * Shift, U, 0.0); P.Z = WorldZ; return P; };
		const double Height = Middle.Z - 22.0 - Bottom;
		Writer.Beam(Point(35.0, -Half - 40.0, Bottom + Height * 0.5), Point(35.0, Half + 40.0, Bottom + Height * 0.5), 90.f, static_cast<float>(Height), Concrete);
		for (const double Side : { -1.0, 1.0 })
		{
			// Wing walls hold the bank back.
			const FVector A = Point(20.0, Side * (Half + 30.0), Middle.Z - 40.0);
			const FVector B = Point(330.0, Side * (Half + 230.0), Middle.Z - 190.0);
			const FVector Down(0.0, 0.0, -340.0);
			const FVector Thick = FVector::CrossProduct((B - A).GetSafeNormal2D(), FVector::UpVector) * (Side * Out * 32.0);
			Writer.Face(A, B, B + Down, A + Down, -Thick, Concrete);
			Writer.Face(A + Thick, B + Thick, B + Thick + Down, A + Thick + Down, Thick, Concrete);
			Writer.Face(A, B, B + Thick, A + Thick, FVector::UpVector, Concrete);
			Writer.Face(B, B + Thick, B + Thick + Down, B + Down, (B - A).GetSafeNormal(), Concrete);
		}
	}

	void Girders(FBCMeshWriter& Writer, const FDeck& Deck, double Half, FName Material, double Depth, double Under)
	{
		const int32 Count = FMath::Max(2, FMath::RoundToInt32(2.0 * Half / 150.0) + 1);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double U = FMath::Lerp(-Half + 25.0, Half - 25.0, static_cast<double>(Index) / (Count - 1));
			for (double S = 0.0; S < Deck.Curve.Length; S += 400.0)
			{
				const double To = FMath::Min(S + 402.0, Deck.Curve.Length);
				const FLinearColor Color = Wear(Index, static_cast<int32>(S));
				if (Material == Steel)
				{
					// Rolled I-beam.
					Writer.Beam(Deck.At(S, U, -Under - 1.2), Deck.At(To, U, -Under - 1.2), 19.f, 2.4f, Steel, FVector::UpVector, Color);
					Writer.Beam(Deck.At(S, U, -Under - Depth * 0.5), Deck.At(To, U, -Under - Depth * 0.5), 1.6f, static_cast<float>(Depth), Steel, FVector::UpVector, Color);
					Writer.Beam(Deck.At(S, U, -Under - Depth + 1.2), Deck.At(To, U, -Under - Depth + 1.2), 19.f, 2.4f, Steel, FVector::UpVector, Color);
				}
				else
				{
					Writer.Beam(Deck.At(S, U, -Under - Depth * 0.5), Deck.At(To, U, -Under - Depth * 0.5), 22.f, static_cast<float>(Depth), Material, FVector::UpVector, Color);
				}
			}
		}
	}

	/** Two channels laced together, the way chords and posts were built up from small pieces. */
	void Laced(FBCMeshWriter& Writer, const FVector& A, const FVector& B, float Width, const FVector& Across, const FLinearColor& Color, bool bLacing)
	{
		const FVector Side = Across.GetSafeNormal() * (Width * 0.5 - 2.0);
		const FVector Along = (B - A).GetSafeNormal();
		const FVector Up = FVector::CrossProduct(Along, Side).GetSafeNormal();
		Writer.Beam(A - Side, B - Side, 3.f, Width * 0.8f, Steel, Up, Color);
		Writer.Beam(A + Side, B + Side, 3.f, Width * 0.8f, Steel, Up, Color);
		if (!bLacing)
		{
			Writer.Beam(A + Up * (Width * 0.4), B + Up * (Width * 0.4), Width, 1.6f, Steel, Up, Color);
			return;
		}
		const double Length = FVector::Dist(A, B);
		const int32 Bars = FMath::Max(2, FMath::RoundToInt32(Length / (Width * 1.1)));
		for (int32 Face = -1; Face <= 1; Face += 2)
		{
			for (int32 Bar = 0; Bar < Bars; ++Bar)
			{
				const FVector P = A + Along * (Length * Bar / Bars) + Up * (Face * Width * 0.4) + Side * (Bar % 2 ? 1.0 : -1.0);
				const FVector Q = A + Along * (Length * (Bar + 1) / Bars) + Up * (Face * Width * 0.4) + Side * (Bar % 2 ? -1.0 : 1.0);
				Writer.Beam(P, Q, 5.5f, 1.f, Steel, Up, Color);
			}
		}
	}

	void Gusset(FBCMeshWriter& Writer, const FVector& At, const FVector& Along, const FVector& Out, double Size, const FLinearColor& Color)
	{
		const FVector Up = FVector::UpVector;
		for (const double Side : { -1.0, 1.0 })
		{
			const FVector Center = At + Out * (Side * 17.0);
			Writer.Beam(Center - Along * Size, Center + Along * Size, 1.4f, static_cast<float>(Size * 1.3), Steel, Up, Color);
			for (int32 Rivet = 0; Rivet < 10; ++Rivet)
			{
				const FVector Head = Center + Along * (Size * (-0.85 + 0.425 * (Rivet % 5))) + Up * (Size * (Rivet < 5 ? 0.42 : -0.42));
				Writer.Cylinder(Head, Head + Out * (Side * 2.2), 1.9f, 1.1f, 7, Steel, Color);
			}
		}
	}

	/** Pratt trusses on both sides, in spans of up to 42 m. Height above the deck; a high one is tied together overhead. */
	void Trusses(FBCMeshWriter& Writer, const FBCWorldData& Data, const FDeck& Deck, double Half, double Height, bool bOverhead, TArray<double>& OutPiers)
	{
		const double Length = Deck.Curve.Length;
		const int32 Spans = FMath::Max(1, FMath::CeilToInt32(Length / 4200.0));
		const double Side = Half + 34.0;
		for (int32 Span = 0; Span < Spans; ++Span)
		{
			const double S0 = Length * Span / Spans + 25.0;
			const double S1 = Length * (Span + 1) / Spans - 25.0;
			const int32 Panels = FMath::Max(4, 2 * FMath::RoundToInt32((S1 - S0) / 1000.0));
			if (Span > 0)
			{
				OutPiers.Add(Length * Span / Spans);
			}
			const auto S = [&](int32 Panel) { return FMath::Lerp(S0, S1, static_cast<double>(Panel) / Panels); };
			for (const double Hand : { -1.0, 1.0 })
			{
				const double U = Hand * Side;
				for (int32 Panel = 0; Panel < Panels; ++Panel)
				{
					const FLinearColor Color = Wear(Span * 40 + Panel, static_cast<int32>(Hand) + 5);
					const FVector Low = Deck.At(S(Panel), U, -20.0);
					const FVector LowNext = Deck.At(S(Panel + 1), U, -20.0);
					const FVector High = Deck.At(S(Panel), U, Height);
					const FVector HighNext = Deck.At(S(Panel + 1), U, Height);
					const FVector Along = (LowNext - Low).GetSafeNormal();
					const FVector Out = FVector(-Along.Y, Along.X, 0.0).GetSafeNormal();
					Laced(Writer, Low, LowNext, 30.f, Out, Color, true);
					if (Panel == 0)
					{
						Laced(Writer, Low, HighNext, 34.f, Out, Color, false);
					}
					else if (Panel == Panels - 1)
					{
						Laced(Writer, High, LowNext, 34.f, Out, Color, false);
					}
					else
					{
						Laced(Writer, High, HighNext, 34.f, Out, Color, false);
						// Diagonals lean towards the middle: twin eye bars.
						const bool bNearHalf = Panel < Panels / 2;
						const FVector A = bNearHalf ? High : Low;
						const FVector B = bNearHalf ? LowNext : HighNext;
						Writer.Beam(A + Out * 6.0, B + Out * 6.0, 2.2f, 11.f, Steel, FVector::UpVector, Color);
						Writer.Beam(A - Out * 6.0, B - Out * 6.0, 2.2f, 11.f, Steel, FVector::UpVector, Color);
					}
					if (Panel > 0)
					{
						Laced(Writer, Low, High, 22.f, Out, Color, Height > 300.0);
						Gusset(Writer, High, Along, Out, 32.0, Color);
						Gusset(Writer, Low, Along, Out, 34.0, Color);
					}
					// Pipe rail for people.
					for (const double Rail : { 55.0, 105.0 })
					{
						Writer.Cylinder(Deck.At(S(Panel), U - Hand * 22.0, Rail), Deck.At(S(Panel + 1), U - Hand * 22.0, Rail), 2.6f, 2.6f, 8, Steel, Color, false);
					}
				}
			}
			for (int32 Panel = 0; Panel <= Panels; ++Panel)
			{
				const FLinearColor Color = Wear(Span * 40 + Panel, 9);
				Writer.Beam(Deck.At(S(Panel), -Side, -42.0), Deck.At(S(Panel), Side, -42.0), 18.f, 46.f, Steel, FVector::UpVector, Color);
				if (bOverhead && Panel > 0 && Panel < Panels)
				{
					const FVector Left = Deck.At(S(Panel), -Side, Height);
					const FVector Right = Deck.At(S(Panel), Side, Height);
					Laced(Writer, Left, Right, 22.f, Deck.Along(S(Panel)), Color, true);
					if (Panel + 1 < Panels)
					{
						Writer.Beam(Left, Deck.At(S(Panel + 1), Side, Height), 7.f, 7.f, Steel, FVector::UpVector, Color);
						Writer.Beam(Right, Deck.At(S(Panel + 1), -Side, Height), 7.f, 7.f, Steel, FVector::UpVector, Color);
					}
					for (const double Hand : { -1.0, 1.0 })
					{
						Writer.Beam(Deck.At(S(Panel), Hand * Side, Height - 120.0), Deck.At(S(Panel), Hand * (Side - 120.0), Height), 8.f, 8.f, Steel, FVector::UpVector, Color);
					}
				}
			}
		}
	}

	/** Driven piles with a cap and cross braces, every few metres. */
	void Bents(FBCMeshWriter& Writer, const FBCWorldData& Data, const FDeck& Deck, double Half, double Spacing, double Under, int32 Seed)
	{
		const int32 Count = FMath::Max(1, FMath::RoundToInt32(Deck.Curve.Length / Spacing));
		for (int32 Bent = 0; Bent <= Count; ++Bent)
		{
			const double S = FMath::Lerp(30.0, Deck.Curve.Length - 30.0, static_cast<double>(Bent) / Count);
			const FVector Middle = Deck.At(S, 0.0, 0.0);
			const double Top = Middle.Z - Under;
			const FVector Along = Deck.Along(S);
			const FLinearColor Color = Wear(Bent, Seed);
			const auto Point = [&](double U, double WorldZ) { FVector P = Deck.At(S, U, 0.0); P.Z = WorldZ; return P; };
			Writer.Beam(Point(-Half - 25.0, Top - 15.0), Point(Half + 25.0, Top - 15.0), 32.f, 30.f, Timber, FVector::UpVector, Color);
			double Lowest = Top;
			for (int32 Pile = 0; Pile < 4; ++Pile)
			{
				const double U = FMath::Lerp(-Half + 15.0, Half - 15.0, Pile / 3.0);
				const FVector Head = Point(U, Top - 28.0);
				const double Batter = (Pile == 0 ? -1.0 : Pile == 3 ? 1.0 : 0.0) * 0.14;
				const double Ground = Data.HeightAt(Head.X, Head.Y);
				const double Drop = FMath::Max(40.0, Top - Ground + 150.0);
				Writer.Cylinder(Head, Point(U + Batter * Drop, Top - 28.0 - Drop), 16.f, 14.f, 12, Timber, Wear(Bent * 4 + Pile, Seed + 1));
				Lowest = FMath::Min(Lowest, Ground);
			}
			if (Top - Lowest > 170.0)
			{
				const double Foot = FMath::Max(Lowest + 50.0, Top - 420.0);
				for (const double Face : { -1.0, 1.0 })
				{
					const FVector Shift = Along * (Face * 21.0);
					Writer.Beam(Point(-Half * Face, Top - 55.0) + Shift, Point(Half * Face, Foot) + Shift, 7.f, 24.f, Timber, FVector::UpVector, Color);
				}
			}
		}
	}

	void WoodRail(FBCMeshWriter& Writer, const FDeck& Deck, double Half, int32 Seed)
	{
		const int32 Posts = FMath::Max(2, FMath::RoundToInt32(Deck.Curve.Length / 210.0));
		for (const double Side : { -1.0, 1.0 })
		{
			const double U = Side * (Half + 4.0);
			for (int32 Post = 0; Post <= Posts; ++Post)
			{
				const double S = Deck.Curve.Length * Post / Posts;
				const FLinearColor Color = Wear(Post, Seed + static_cast<int32>(Side));
				Writer.Beam(Deck.At(S, U, -30.0), Deck.At(S, U + Side * 3.0 * Hash(Post, Seed, 5), 98.0), 13.f, 13.f, Timber, Deck.Along(S), Color);
				if (Post < Posts && Hash(Post, Seed, 6) > 0.05f)
				{
					const double Next = Deck.Curve.Length * (Post + 1) / Posts;
					Writer.Beam(Deck.At(S - 8.0, U - Side * 9.0, 88.0), Deck.At(Next + 8.0, U - Side * 9.0, 88.0 - 3.0 * Hash(Post, Seed, 7)), 5.f, 19.f, Timber, FVector::UpVector, Color);
					Writer.Beam(Deck.At(S - 8.0, U - Side * 9.0, 48.0), Deck.At(Next + 8.0, U - Side * 9.0, 48.0), 5.f, 15.f, Timber, FVector::UpVector, Color);
				}
			}
			Writer.Beam(Deck.At(0.0, Side * (Half - 14.0), 9.0), Deck.At(Deck.Curve.Length, Side * (Half - 14.0), 9.0), 15.f, 15.f, Timber, FVector::UpVector, Wear(1, Seed));
		}
	}

	/** Solid parapet with recessed panels and, on the city viaduct, lamp posts. */
	void Parapet(FBCMeshWriter& Writer, const FDeck& Deck, double Half, bool bLamps)
	{
		const int32 Bays = FMath::Max(1, FMath::RoundToInt32(Deck.Curve.Length / 300.0));
		for (const double Side : { -1.0, 1.0 })
		{
			const double U = Side * (Half - 14.0);
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const double A = Deck.Curve.Length * Bay / Bays;
				const double B = Deck.Curve.Length * (Bay + 1) / Bays;
				Writer.Beam(Deck.At(A, U, 15.0), Deck.At(A, U, 112.0), 34.f, 34.f, Concrete, Deck.Along(A));
				Writer.Beam(Deck.At(A, U, 104.0), Deck.At(B, U, 104.0), 26.f, 14.f, Concrete);
				Writer.Beam(Deck.At(A, U, 22.0), Deck.At(B, U, 22.0), 24.f, 16.f, Concrete);
				constexpr int32 Balusters = 11;
				for (int32 Index = 1; Index < Balusters; ++Index)
				{
					const double S = FMath::Lerp(A + 17.0, B - 17.0, static_cast<double>(Index) / Balusters);
					Writer.Beam(Deck.At(S, U, 28.0), Deck.At(S, U, 99.0), 13.f, 12.f, Concrete, Deck.Along(S));
				}
				if (bLamps && Bay % 8 == 4)
				{
					const FVector Foot = Deck.At(A, U, 112.0);
					Writer.Cylinder(Foot, Foot + FVector(0.0, 0.0, 40.0), 13.f, 9.f, 12, TEXT("CastIron"));
					Writer.Cylinder(Foot + FVector(0.0, 0.0, 40.0), Foot + FVector(0.0, 0.0, 380.0), 7.f, 5.f, 12, TEXT("CastIron"));
					Writer.Cylinder(Foot + FVector(0.0, 0.0, 380.0), Foot + FVector(0.0, 0.0, 392.0), 5.f, 15.f, 12, TEXT("CastIron"));
					Writer.Cylinder(Foot + FVector(0.0, 0.0, 392.0), Foot + FVector(0.0, 0.0, 436.0), 14.f, 19.f, 14, TEXT("LampGlobe"));
					Writer.Cylinder(Foot + FVector(0.0, 0.0, 436.0), Foot + FVector(0.0, 0.0, 452.0), 20.f, 3.f, 14, TEXT("CastIron"));
				}
			}
			Writer.Beam(Deck.At(Deck.Curve.Length, U, 15.0), Deck.At(Deck.Curve.Length, U, 112.0), 34.f, 34.f, Concrete, Deck.Along(Deck.Curve.Length));
		}
	}

	/** Open-spandrel arches under the city viaduct. */
	void Arches(FBCMeshWriter& Writer, const FBCWorldData& Data, const FDeck& Deck, double Half, TArray<double>& OutPiers)
	{
		const int32 Spans = FMath::Max(2, FMath::RoundToInt32(Deck.Curve.Length / 2300.0));
		for (int32 Span = 0; Span < Spans; ++Span)
		{
			const double S0 = Deck.Curve.Length * Span / Spans;
			const double S1 = Deck.Curve.Length * (Span + 1) / Spans;
			if (Span > 0)
			{
				OutPiers.Add(S0);
			}
			const FVector Middle = Deck.At((S0 + S1) * 0.5, 0.0, 0.0);
			const double Rise = FMath::Clamp(Middle.Z - Data.HeightAt(Middle.X, Middle.Y) - 330.0, 120.0, 420.0);
			const auto Drop = [&](double T) { return -120.0 - Rise * FMath::Square(2.0 * T - 1.0); };
			constexpr int32 Pieces = 28;
			for (const double U : { -Half * 0.7, 0.0, Half * 0.7 })
			{
				TArray<FVector> Arch;
				for (int32 Piece = 0; Piece <= Pieces; ++Piece)
				{
					const double T = static_cast<double>(Piece) / Pieces;
					Arch.Add(Deck.At(FMath::Lerp(S0, S1, T), U, Drop(T)));
				}
				Writer.Sweep(Arch, 85.f, 62.f, Concrete);
				for (int32 Post = 1; Post < 10; ++Post)
				{
					const double T = Post / 10.0;
					if (Drop(T) < -165.0)
					{
						const double S = FMath::Lerp(S0, S1, T);
						Writer.Beam(Deck.At(S, U, Drop(T)), Deck.At(S, U, -40.0), 38.f, 38.f, Concrete, Deck.Along(S));
					}
				}
			}
		}
	}

	void BuildBridge(FBCMeshWriter& Writer, const FBCWorldData& Data, const FBCBridgeData& Bridge, int32 Seed)
	{
		const FDeck Deck(Bridge.Points);
		const double Half = Bridge.Half;
		TArray<double> Piers;
		const FString Type = Bridge.Type.ToString();
		if (Type == TEXT("truss_through"))
		{
			PlankDeck(Writer, Deck, Half, Seed);
			Girders(Writer, Deck, Half, Steel, 38.0, 8.0);
			Trusses(Writer, Data, Deck, Half, 620.0, true, Piers);
		}
		else if (Type == TEXT("truss_pony"))
		{
			PlankDeck(Writer, Deck, Half, Seed);
			Girders(Writer, Deck, Half, Steel, 34.0, 8.0);
			Trusses(Writer, Data, Deck, Half, 210.0, false, Piers);
		}
		else if (Type == TEXT("viaduct"))
		{
			ConcreteDeck(Writer, Deck, Half + 30.0, 40.0, 18.0);
			Arches(Writer, Data, Deck, Half + 30.0, Piers);
			Parapet(Writer, Deck, Half + 30.0, true);
		}
		else if (Type == TEXT("concrete"))
		{
			ConcreteDeck(Writer, Deck, Half + 20.0, 45.0, 16.0);
			Girders(Writer, Deck, Half, Concrete, 55.0, 44.0);
			Parapet(Writer, Deck, Half + 20.0, false);
			if (Deck.Curve.Length > 1400.0)
			{
				for (int32 Index = 1; Index * 1000.0 < Deck.Curve.Length - 300.0; ++Index)
				{
					Piers.Add(Index * 1000.0);
				}
			}
		}
		else if (Type == TEXT("low_water"))
		{
			// A slab the creek runs over after rain, with pipes under it.
			ConcreteDeck(Writer, Deck, Half + 25.0, 60.0, 0.0);
			for (double S = 200.0; S < Deck.Curve.Length - 150.0; S += 240.0)
			{
				Writer.Cylinder(Deck.At(S, -Half - 32.0, -34.0), Deck.At(S, Half + 32.0, -34.0), 24.f, 24.f, 18, TEXT("DarkPipe"));
			}
			return;
		}
		else if (Type == TEXT("rail_truss"))
		{
			Girders(Writer, Deck, 130.0, Steel, 60.0, 33.0);
			Trusses(Writer, Data, Deck, Half + 30.0, 690.0, true, Piers);
		}
		else if (Type == TEXT("timber_trestle"))
		{
			Girders(Writer, Deck, 125.0, Timber, 42.0, 33.0);
			Bents(Writer, Data, Deck, 170.0, 430.0, 76.0, Seed);
		}
		else
		{
			PlankDeck(Writer, Deck, Half, Seed);
			Girders(Writer, Deck, Half, Timber, 34.0, 8.0);
			Bents(Writer, Data, Deck, Half, 480.0, 43.0, Seed);
			WoodRail(Writer, Deck, Half, Seed);
		}
		const double Under = Type == TEXT("viaduct") ? -90.0 : Type == TEXT("rail_truss") ? -95.0 : Type == TEXT("concrete") ? -100.0 : -66.0;
		for (const double S : Piers)
		{
			Pier(Writer, Data, Deck, S, Half + 40.0, Under);
		}
		Abutment(Writer, Data, Deck, false, Half);
		Abutment(Writer, Data, Deck, true, Half);
	}

	/** Cross section of a tunnel at a distance: points from the floor round over the roof and back, as offsets right and up. */
	constexpr int32 RingPoints = 33;

	struct FBore
	{
		const FBCTunnelData* Tunnel;
		FBCCurve Curve;
		TArray<double> ChamberS;

		explicit FBore(const FBCTunnelData& In) : Tunnel(&In), Curve(In.Info.Points)
		{
			for (const TPair<FVector, float>& Chamber : In.Chambers)
			{
				ChamberS.Add(Curve.Project(Chamber.Key));
			}
		}

		/** Chambers swell the bore. */
		double Swell(double S) const
		{
			double Extra = 0.0;
			for (int32 Index = 0; Index < ChamberS.Num(); ++Index)
			{
				const double Radius = Tunnel->Chambers[Index].Value;
				const double Away = FMath::Abs(S - ChamberS[Index]);
				if (Away < Radius)
				{
					Extra = FMath::Max(Extra, FMath::Sqrt(Radius * Radius - Away * Away) - Tunnel->Info.HalfWidth);
				}
			}
			return FMath::Max(0.0, Extra);
		}

		bool Contains(const FVector& Point, double Margin) const
		{
			const double S = Curve.Project(Point);
			FVector Center;
			FVector Direction;
			Curve.At(S, Center, Direction);
			const double Swollen = Swell(S);
			return FVector::Dist2D(Point, Center) < Tunnel->Info.HalfWidth + Swollen - Margin && Point.Z > Center.Z - 40.0 && Point.Z < Center.Z + Tunnel->Info.Height + Swollen * 0.45;
		}
	};

	FVector2D Section(FName Kind, double Half, double Height, int32 Index)
	{
		const double T = static_cast<double>(Index) / (RingPoints - 1);
		constexpr double FloorPart = 0.3;
		if (T <= FloorPart)
		{
			// The floor, from left to right.
			const double F = T / FloorPart;
			const double U = FMath::Lerp(-Half, Half, F);
			const double Channel = Kind == TEXT("storm_drain") ? -22.0 * (1.0 - FMath::Square(2.0 * F - 1.0)) : 0.0;
			return FVector2D(U, Channel);
		}
		// Walls and a round roof, from right to left.
		const double F = (T - FloorPart) / (1.0 - FloorPart);
		const double Angle = F * UE_DOUBLE_PI;
		const double Power = Kind == TEXT("mine") ? 0.42 : Kind == TEXT("cave") ? 0.8 : 0.72;
		const double Cos = FMath::Cos(Angle);
		return FVector2D(Half * FMath::Sign(Cos) * FMath::Pow(FMath::Abs(Cos), Power), Height * FMath::Pow(FMath::Max(0.0, FMath::Sin(Angle)), Power));
	}

	void BuildTunnel(UWorld* World, const FBCTunnelData& Tunnel, const TArray<TSharedPtr<FBore>>& Bores, FName Step, int32 Seed, int32& Made)
	{
		const FBore Bore(Tunnel);
		const FBCCurve& Curve = Bore.Curve;
		const FName Kind = Tunnel.Info.Kind;
		const bool bDrain = Kind == TEXT("storm_drain");
		const bool bMine = Kind == TEXT("mine");
		const FName Wall = bDrain ? FName(TEXT("DrainBrick")) : FName(TEXT("MineRock"));
		const FName Floor = bDrain ? FName(TEXT("DrainFloor")) : FName(TEXT("MineFloor"));
		const double Rough = bDrain ? 1.5 : bMine ? 26.0 : 55.0;
		const double RowStep = bDrain ? 100.0 : 45.0;
		constexpr double Chunk = 6000.0;
		const int32 Parts = FMath::Max(1, FMath::RoundToInt32(Curve.Length / Chunk));

		const auto Skip = [&](const FVector& Point)
		{
			for (const TSharedPtr<FBore>& Other : Bores)
			{
				const bool bRelated = Other->Tunnel != &Tunnel && (Other->Tunnel->Info.Id == Tunnel.Joins || Other->Tunnel->Joins == Tunnel.Info.Id);
				if (bRelated && Other->Contains(Point, 8.0))
				{
					return true;
				}
			}
			for (const TPair<FVector, FVector>& Ladder : Tunnel.Ladders)
			{
				if (FVector::Dist2D(Ladder.Key, Point) < 55.0 && Point.Z > Ladder.Key.Z + 120.0)
				{
					return true;
				}
			}
			return false;
		};

		for (int32 Part = 0; Part < Parts; ++Part)
		{
			const double From = Curve.Length * Part / Parts;
			const double To = Curve.Length * (Part + 1) / Parts;
			FVector Middle;
			FVector Direction;
			Curve.At((From + To) * 0.5, Middle, Direction);
			FBCMeshWriter Writer(Middle);
			const int32 Rows = FMath::Max(2, FMath::CeilToInt32((To - From) / RowStep) + 1);
			TArray<FVector> Ring;
			TArray<int32> Indices;
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				const double S = FMath::Lerp(From, To, static_cast<double>(Row) / (Rows - 1));
				FVector Center;
				Curve.At(S, Center, Direction);
				const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
				const double Swollen = Bore.Swell(S);
				const double Half = Tunnel.Info.HalfWidth + Swollen;
				const double Height = Tunnel.Info.Height + Swollen * 0.45;
				// Mouths stay clean so that they meet their portals.
				const double Loose = Rough * Step01(0.f, 300.f, static_cast<float>(FMath::Min(S, Curve.Length - S))) * (1.0 + Swollen / 500.0);
				double Around = 0.0;
				FVector Before = FVector::ZeroVector;
				for (int32 Index = 0; Index < RingPoints; ++Index)
				{
					FVector2D Offset = Section(Kind, Half, Height, Index);
					const bool bFloor = Index <= (RingPoints - 1) * 3 / 10;
					const FVector2D Outward = FVector2D(Offset.X, Offset.Y - Height * 0.4).GetSafeNormal();
					const double Bump = Loose * (bFloor ? 0.22 : 1.0) * (0.7 * FMath::PerlinNoise3D(FVector(S / 230.0, Offset.X / 140.0 + Seed * 3.7, Offset.Y / 140.0)) + 0.45 * FMath::PerlinNoise3D(FVector(S / 74.0, Offset.X / 61.0 + Seed * 5.1, Offset.Y / 61.0)));
					Offset += Outward * Bump;
					const FVector At = Center + Right * Offset.X + FVector(0.0, 0.0, Offset.Y);
					Around += Index ? FVector::Dist(At, Before) : 0.0;
					Before = At;
					Ring.Add(At);
					Indices.Add(Writer.Vertex(At, FVector2D(Around, S) * 0.01, FLinearColor(0.f, bFloor ? 0.8f : 0.25f, static_cast<float>(FMath::Clamp(Offset.Y / FMath::Max(1.0, Height), 0.0, 1.0)), 0.f)));
				}
			}
			for (int32 Row = 0; Row + 1 < Rows; ++Row)
			{
				const double S = FMath::Lerp(From, To, (Row + 0.5) / (Rows - 1));
				FVector Center;
				Curve.At(S, Center, Direction);
				Center.Z += Tunnel.Info.Height * 0.45;
				for (int32 Index = 0; Index < RingPoints; ++Index)
				{
					const int32 Next = (Index + 1) % RingPoints;
					const int32 A = Row * RingPoints + Index;
					const int32 B = Row * RingPoints + Next;
					const FVector Face = (Ring[A] + Ring[B] + Ring[A + RingPoints] + Ring[B + RingPoints]) * 0.25;
					if (!Skip(Face))
					{
						Writer.Quad(Indices[A], Indices[B], Indices[B + RingPoints], Indices[A + RingPoints], Center - Face, Index < (RingPoints - 1) * 3 / 10 ? Floor : Wall);
					}
				}
			}

			if (bMine)
			{
				// Timber sets, a few of them giving way, and narrow rails for the ore carts.
				for (int32 Set = FMath::CeilToInt32(From / 260.0); Set * 260.0 < To; ++Set)
				{
					const double S = Set * 260.0;
					if (Bore.Swell(S) > 60.0 || Hash(Set, Seed, 2) < 0.06f)
					{
						continue;
					}
					FVector Center;
					Curve.At(S, Center, Direction);
					const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
					const double Half = Tunnel.Info.HalfWidth - 24.0;
					const double Top = Tunnel.Info.Height - 34.0;
					const FLinearColor Color = Wear(Set, Seed);
					const double Sag = Hash(Set, Seed, 3) > 0.85f ? 16.0 : 0.0;
					for (const double Side : { -1.0, 1.0 })
					{
						Writer.Cylinder(Center + Right * (Side * (Half + 6.0)) - FVector(0.0, 0.0, 12.0), Center + Right * (Side * Half) + FVector(0.0, 0.0, Top - (Side > 0.0 ? Sag : 0.0)), 11.f, 10.f, 11, Timber, Color);
					}
					Writer.Cylinder(Center - Right * (Half + 22.0) + FVector(0.0, 0.0, Top + 9.0), Center + Right * (Half + 22.0) + FVector(0.0, 0.0, Top + 9.0 - Sag), 12.f, 12.f, 11, Timber, Color);
					FVector NextCenter;
					FVector NextDirection;
					Curve.At(FMath::Min(S + 260.0, Curve.Length), NextCenter, NextDirection);
					for (int32 Board = 0; Board < 5; ++Board)
					{
						const FVector U = Right * FMath::Lerp(-Half, Half, (Board + 0.5) / 5.0) + FVector(0.0, 0.0, Top + 23.0);
						if (Hash(Set, Board, Seed) > 0.18f)
						{
							Writer.Beam(Center + U, NextCenter + U, 24.f, 4.f, Timber, FVector::UpVector, Wear(Set * 5 + Board, Seed));
						}
					}
				}
				for (int32 Tie = FMath::CeilToInt32(From / 70.0); Tie * 70.0 < To; ++Tie)
				{
					FVector Center;
					Curve.At(Tie * 70.0, Center, Direction);
					const FVector Right = FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal();
					Writer.Beam(Center - Right * 48.0 + FVector(0.0, 0.0, 3.0), Center + Right * 48.0 + FVector(0.0, 0.0, 3.0), 12.f, 9.f, Timber, FVector::UpVector, Wear(Tie, Seed + 4));
				}
				for (const double Side : { -30.5, 30.5 })
				{
					for (double S = From; S < To; S += 150.0)
					{
						FVector A;
						FVector B;
						FVector AlongA;
						FVector AlongB;
						Curve.At(S, A, AlongA);
						Curve.At(FMath::Min(S + 150.0, To), B, AlongB);
						Writer.Beam(A + FVector(-AlongA.Y, AlongA.X, 0.0) * Side + FVector(0.0, 0.0, 11.0), B + FVector(-AlongB.Y, AlongB.X, 0.0) * Side + FVector(0.0, 0.0, 11.0), 4.f, 7.f, TEXT("RustySteel"));
					}
				}
			}

			for (const TPair<FVector, FVector>& Ladder : Tunnel.Ladders)
			{
				const double S = Curve.Project(Ladder.Key);
				if (S < From || S >= To)
				{
					continue;
				}
				// A shaft up to just under the street, with iron rungs. The cover on top is a door that belongs to interaction.
				const double Bottom = Ladder.Key.Z + Tunnel.Info.Height - 30.0;
				const double Top = Ladder.Value.Z - 12.0;
				constexpr int32 Sides = 20;
				TArray<int32> Shaft;
				for (int32 Index = 0; Index <= Sides; ++Index)
				{
					const double Angle = 2.0 * UE_DOUBLE_PI * Index / Sides;
					const FVector Out(FMath::Cos(Angle) * 52.0, FMath::Sin(Angle) * 52.0, 0.0);
					Shaft.Add(Writer.Vertex(FVector(Ladder.Key.X, Ladder.Key.Y, Bottom) + Out, FVector2D(Angle * 0.52, 0.0), FLinearColor(0.f, 0.3f, 0.5f, 0.f), -Out.GetSafeNormal()));
					Shaft.Add(Writer.Vertex(FVector(Ladder.Key.X, Ladder.Key.Y, Top) + Out, FVector2D(Angle * 0.52, (Top - Bottom) * 0.01), FLinearColor(0.f, 0.1f, 1.f, 0.f), -Out.GetSafeNormal()));
				}
				for (int32 Index = 0; Index < Sides; ++Index)
				{
					const double Angle = 2.0 * UE_DOUBLE_PI * (Index + 0.5) / Sides;
					Writer.Quad(Shaft[Index * 2], Shaft[Index * 2 + 1], Shaft[Index * 2 + 3], Shaft[Index * 2 + 2], FVector(-FMath::Cos(Angle), -FMath::Sin(Angle), 0.0), Wall);
				}
				for (double Z = Ladder.Key.Z + 30.0; Z < Top - 20.0; Z += 32.0)
				{
					Writer.Beam(FVector(Ladder.Key.X - 22.0, Ladder.Key.Y - 42.0, Z), FVector(Ladder.Key.X + 22.0, Ladder.Key.Y - 42.0, Z), 2.6f, 2.6f, TEXT("RustySteel"));
				}
				for (const double Side : { -22.0, 22.0 })
				{
					Writer.Beam(FVector(Ladder.Key.X + Side, Ladder.Key.Y - 42.0, Ladder.Key.Z), FVector(Ladder.Key.X + Side, Ladder.Key.Y - 42.0, Top - 15.0), 4.f, 1.4f, TEXT("RustySteel"), FVector::RightVector);
				}
			}
			Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Tunnel_%s_%d"), *Tunnel.Info.Id.ToString(), Part), Step, true, true, 2.f) ? 1 : 0;
		}

		for (int32 Index = 0; Index < Tunnel.Portals.Num(); ++Index)
		{
			const FBCPortalData& Portal = Tunnel.Portals[Index];
			FBCMeshWriter Writer(Portal.Position);
			// Portals look out along their yaw; closed ends look back down the tunnel.
			const bool bOpen = Portal.Type == TEXT("outfall") || Portal.Type == TEXT("adit") || Portal.Type == TEXT("cave_mouth");
			const double S = Curve.Project(Portal.Position);
			FVector Center;
			FVector Direction;
			Curve.At(S, Center, Direction);
			const bool bFarEnd = S > Curve.Length * 0.5;
			const FVector Out = (bFarEnd ? Direction : -Direction).GetSafeNormal2D();
			const FVector Right = FVector(-Out.Y, Out.X, 0.0);
			const double Half = Tunnel.Info.HalfWidth;
			const double Height = Tunnel.Info.Height;
			const FVector Facing = bOpen ? Out : -Out;
			const FVector Front = Center + Facing * 18.0;
			if (bOpen)
			{
				// The landscape is cut away to a metre and a half in front of the mouth: a floor bridges it.
				const FVector Lift(0.0, 0.0, 4.0);
				const FVector Far = Out * 300.0;
				const FVector Edge = Right * (Half + 150.0);
				Writer.Face(Center - Edge + Lift, Center + Edge + Lift, Center + Edge + Far + Lift, Center - Edge + Far + Lift, FVector::UpVector, Floor, FLinearColor(0.f, 0.6f, 0.f, 0.f));
				Writer.Face(Center - Edge + Far + Lift, Center + Edge + Far + Lift, Center + Edge + Far * 1.25 - Lift * 5.0, Center - Edge + Far * 1.25 - Lift * 5.0, FVector::UpVector, Floor, FLinearColor(0.f, 0.6f, 0.f, 0.f));

				// It is also cut away for some metres behind the headwall. Earth over the bore, on the height of the landscape round it.
				const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
				constexpr int32 EarthRows = 15;
				constexpr int32 EarthColumns = 15;
				const double Side = Half + 280.0;
				int32 FirstEarth = INDEX_NONE;
				for (int32 Row = 0; Row < EarthRows; ++Row)
				{
					const double Back = 700.0 * Row / (EarthRows - 1);
					for (int32 Column = 0; Column < EarthColumns; ++Column)
					{
						const double U = FMath::Lerp(-Side, Side, static_cast<double>(Column) / (EarthColumns - 1));
						// The first metre and a half was dug out for the approach: take the height from behind it.
						const FVector From = Center - Out * FMath::Max(Back, 160.0) + Right * U;
						const FVector At = Center - Out * Back + Right * U;
						const bool bRim = Row == EarthRows - 1 || Column == 0 || Column == EarthColumns - 1;
						const double Z = FMath::Max(static_cast<double>(Data->HeightAt(From.X, From.Y)) + (bRim ? -12.0 : 5.0), FMath::Abs(U) < Half + 60.0 ? Center.Z + Height + 12.0 : -1.e9);
						const int32 New = Writer.Vertex(FVector(At.X, At.Y, Z), FVector2D(U, Back) * 0.01);
						FirstEarth = FirstEarth == INDEX_NONE ? New : FirstEarth;
					}
				}
				Writer.Sheet(FirstEarth, EarthRows, EarthColumns, FVector::UpVector, bDrain ? FName(TEXT("Bank")) : FName(TEXT("MineRock")));
			}
			if (bOpen && Portal.Type != TEXT("cave_mouth"))
			{
				// A wall with the bore left open: each point of the outline is joined to the frame round it.
				const FName Material = bDrain ? Concrete : Timber;
				const double Wide = Half + 210.0;
				const double Tall = Height + 130.0;
				const auto Frame = [&](const FVector2D& Inner) -> FVector2D
				{
					const FVector2D FromMiddle(Inner.X, Inner.Y - Height * 0.4);
					const double Reach = FMath::Min(Wide / FMath::Max(1.e-3, FMath::Abs(FromMiddle.X)), (FromMiddle.Y > 0.0 ? Tall - Height * 0.4 : Height * 0.4 + 160.0) / FMath::Max(1.e-3, FMath::Abs(FromMiddle.Y)));
					return FVector2D(FromMiddle.X * Reach, FromMiddle.Y * Reach + Height * 0.4);
				};
				for (int32 Point = 0; Point < RingPoints; ++Point)
				{
					const FVector2D A = Section(Kind, Half, Height, Point);
					const FVector2D B = Section(Kind, Half, Height, (Point + 1) % RingPoints);
					const FVector2D FA = Frame(A);
					const FVector2D FB = Frame(B);
					const auto Place = [&](const FVector2D& P, double Depth) { return Center + Out * Depth + Right * P.X + FVector(0.0, 0.0, P.Y); };
					Writer.Face(Place(A, 30.0), Place(B, 30.0), Place(FB, 30.0), Place(FA, 30.0), Out, Material);
					Writer.Face(Place(A, 30.0), Place(B, 30.0), Place(B, -30.0), Place(A, -30.0), Right * -A.X + FVector(0.0, 0.0, Height * 0.4 - A.Y), Material);
				}
				const auto Corner = [&](double U, double Z) { return Center + Right * U + FVector(0.0, 0.0, Z); };
				Writer.Beam(Corner(-Wide - 20.0, Tall + 14.0), Corner(Wide + 20.0, Tall + 14.0), 95.f, 30.f, Material);
				for (const double Side : { -1.0, 1.0 })
				{
					// Side walls of the cutting.
					Writer.Beam(Corner(Side * (Half + 60.0), Height * 0.35) + Out * 30.0, Corner(Side * (Half + 190.0), -10.0) + Out * 420.0, 34.f, static_cast<float>(Height * 0.9), Material);
				}
				if (bDrain)
				{
					// An iron grille, bent open at one side: the way in.
					for (int32 Bar = 0; Bar < 9; ++Bar)
					{
						const double U = FMath::Lerp(-Half * 0.92, Half * 0.25, Bar / 8.0);
						const double Top = Height * FMath::Pow(FMath::Max(0.0, 1.0 - FMath::Square(U / Half)), 0.42);
						const double Bend = Bar > 6 ? -24.0 * (Bar - 6) : 0.0;
						Writer.Cylinder(Corner(U, -20.0) + Out * 12.0, Corner(U + Bend * 0.6, Top * 0.5) + Out * 14.0, 1.6f, 1.6f, 9, TEXT("RustySteel"));
						Writer.Cylinder(Corner(U + Bend * 0.6, Top * 0.5) + Out * 14.0, Corner(U + Bend * 0.2, Top) + Out * 12.0, 1.6f, 1.6f, 9, TEXT("RustySteel"));
					}
				}
			}
			else if (!bOpen)
			{
				// The end wall of a cellar or manhole branch.
				const int32 Middle = Writer.Vertex(Front - Facing * 18.0 + FVector(0.0, 0.0, Height * 0.4), FVector2D(0.0, Height * 0.004), FLinearColor(0.f, 0.25f, 0.4f, 0.f), Facing);
				int32 Previous = INDEX_NONE;
				for (int32 Point = 0; Point <= RingPoints; ++Point)
				{
					const FVector2D P = Section(Kind, Half, Height, Point % RingPoints);
					const int32 New = Writer.Vertex(Center + Right * P.X + FVector(0.0, 0.0, P.Y), P * 0.01, FLinearColor(0.f, 0.25f, static_cast<float>(P.Y / Height), 0.f), Facing);
					if (Previous != INDEX_NONE)
					{
						Writer.Triangle(Middle, Previous, New, Facing, Wall);
					}
					Previous = New;
				}
			}
			else
			{
				// A cave mouth: boulders that lean on each other round the opening.
				for (int32 Rock = 0; Rock < 15; ++Rock)
				{
					const double Angle = UE_DOUBLE_PI * (Rock + 0.5) / 15.0;
					const FVector At = Center + Out * (20.0 + 90.0 * Hash(Rock, Seed, 1)) + Right * (FMath::Cos(Angle) * (Half + 95.0)) + FVector(0.0, 0.0, FMath::Sin(Angle) * (Height + 70.0) - 20.0);
					const double Size = 95.0 + 70.0 * Hash(Rock, Seed, 2);
					constexpr int32 Bands = 14;
					constexpr int32 Slices = 20;
					int32 First = INDEX_NONE;
					for (int32 Band = 0; Band <= Bands; ++Band)
					{
						for (int32 Slice = 0; Slice <= Slices; ++Slice)
						{
							const double Polar = UE_DOUBLE_PI * Band / Bands;
							const double Turn = 2.0 * UE_DOUBLE_PI * (Slice % Slices) / Slices;
							const FVector Ball(FMath::Sin(Polar) * FMath::Cos(Turn), FMath::Sin(Polar) * FMath::Sin(Turn), FMath::Cos(Polar));
							const double Radius = Size * (1.0 + 0.45 * FMath::PerlinNoise3D(Ball * 1.3 + FVector(Rock * 7.0)) + 0.16 * FMath::PerlinNoise3D(Ball * 4.1 + FVector(Rock * 3.0)));
							const int32 New = Writer.Vertex(At + Ball * Radius, FVector2D(Turn, Polar) * (Size * 0.01), FLinearColor(0.f, 0.3f, 0.5f, 0.f));
							First = First == INDEX_NONE ? New : First;
						}
					}
					for (int32 Band = 0; Band < Bands; ++Band)
					{
						for (int32 Slice = 0; Slice < Slices; ++Slice)
						{
							const double Polar = UE_DOUBLE_PI * (Band + 0.5) / Bands;
							const double Turn = 2.0 * UE_DOUBLE_PI * (Slice + 0.5) / Slices;
							const int32 A = First + Band * (Slices + 1) + Slice;
							Writer.Quad(A, A + 1, A + Slices + 2, A + Slices + 1, FVector(FMath::Sin(Polar) * FMath::Cos(Turn), FMath::Sin(Polar) * FMath::Sin(Turn), FMath::Cos(Polar)), Wall);
						}
					}
				}
			}
			Made += SaveAndPlace(World, Writer, FString::Printf(TEXT("Portal_%s_%d"), *Tunnel.Info.Id.ToString(), Index), Step, true, true, 1.f) ? 1 : 0;
		}
	}
}

int32 UBCWorldBuilder::BuildBridges()
{
	static const FName Step(TEXT("bridges"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	BCWorldBuild::Clear(World, Step);
	int32 Made = 0;
	for (int32 Index = 0; Index < Data->Bridges.Num(); ++Index)
	{
		const FBCBridgeData& Bridge = Data->Bridges[Index];
		if (Bridge.Points.Num() < 2 || !BCWorldBuild::InRegion(Bridge.Points[Bridge.Points.Num() / 2]))
		{
			continue;
		}
		FBCMeshWriter Writer(Bridge.Points[Bridge.Points.Num() / 2]);
		if (Bridge.Id == TEXT("eastham_culvert"))
		{
			// The road carries on over this one: a pipe big enough to hide in, and its headwalls.
			const FVector Along = (Bridge.Points.Last() - Bridge.Points[0]).GetSafeNormal2D();
			const FVector Right(-Along.Y, Along.X, 0.0);
			const FVector Middle = Bridge.Points[Bridge.Points.Num() / 2] - FVector(0.0, 0.0, 170.0);
			constexpr int32 Sides = 24;
			constexpr double Radius = 85.0;
			const double Reach = Bridge.Half + 160.0;
			for (int32 Side = 0; Side < Sides; ++Side)
			{
				const double A = 2.0 * UE_DOUBLE_PI * Side / Sides;
				const double B = 2.0 * UE_DOUBLE_PI * (Side + 1) / Sides;
				const auto Rim = [&](double Angle, double Size) { return Along * (FMath::Cos(Angle) * Size) + FVector(0.0, 0.0, FMath::Sin(Angle) * Size); };
				const FVector Inward = -Rim((A + B) * 0.5, 1.0);
				Writer.Face(Middle - Right * Reach + Rim(A, Radius), Middle + Right * Reach + Rim(A, Radius), Middle + Right * Reach + Rim(B, Radius), Middle - Right * Reach + Rim(B, Radius), Inward, TEXT("Concrete"));
				for (const double End : { -1.0, 1.0 })
				{
					const auto Square = [&](double Angle) { const double C = FMath::Cos(Angle); const double S = FMath::Sin(Angle); return Rim(Angle, FMath::Min(230.0 / FMath::Max(1.e-3, FMath::Abs(C)), 140.0 / FMath::Max(1.e-3, FMath::Abs(S)))); };
					const FVector Face = Middle + Right * (End * Reach);
					Writer.Face(Face + Rim(A, Radius), Face + Rim(B, Radius), Face + Square(B), Face + Square(A), Right * End, TEXT("Concrete"));
				}
			}
			for (const double End : { -1.0, 1.0 })
			{
				Writer.Beam(Middle + Right * (End * Reach) - Along * 235.0 + FVector(0.0, 0.0, 148.0), Middle + Right * (End * Reach) + Along * 235.0 + FVector(0.0, 0.0, 148.0), 34.f, 24.f, TEXT("Concrete"));
			}
		}
		else
		{
			BCStructures::BuildBridge(Writer, *Data, Bridge, Index + 1);
		}
		// Seen from far off, and few: always loaded.
		Made += BCWorldBuild::SaveAndPlace(World, Writer, TEXT("Bridge_") + Bridge.Id.ToString(), Step, false, true, 1.f) ? 1 : 0;
	}
	return Made;
}

int32 UBCWorldBuilder::BuildTunnels()
{
	static const FName Step(TEXT("tunnels"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	BCWorldBuild::Clear(World, Step);
	TArray<TSharedPtr<BCStructures::FBore>> Bores;
	for (const FBCTunnelData& Tunnel : Data->Tunnels)
	{
		Bores.Add(MakeShared<BCStructures::FBore>(Tunnel));
	}
	int32 Made = 0;
	for (int32 Index = 0; Index < Data->Tunnels.Num(); ++Index)
	{
		if (Data->Tunnels[Index].Info.Points.Num() < 2 || !BCWorldBuild::InRegion(Data->Tunnels[Index].Info.Points[0]))
		{
			continue;
		}
		BCStructures::BuildTunnel(World, Data->Tunnels[Index], Bores, Step, Index + 1, Made);
	}
	return Made;
}

#endif
