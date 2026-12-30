#include "BCMinigamePainter.h"

#include "BCCards.h"
#include "BCMinigamePlayerComponent.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

FBCMinigamePainter::FBCMinigamePainter(FSlateWindowElementList& InOut, const FGeometry& InGeometry, int32 InLayer)
	: Out(InOut), Geometry(InGeometry), Layer(InLayer)
{
	const FVector2D Size(InGeometry.GetLocalSize());
	Scale = FMath::Max(0.1f, static_cast<float>(Size.Y) / 1080.f);
	Half = FVector2D(Size.X * 0.5 / Scale, 540.0);
}

void FBCMinigamePainter::Box(const FVector2D& Centre, const FVector2D& Size, const FLinearColor& Colour, float Corner, const FLinearColor& Edge, float EdgeWidth)
{
	// The element copies everything it needs from the brush except the pointer, so the brush has to live on: one per shape is enough.
	static TMap<uint32, TSharedPtr<FSlateRoundedBoxBrush>> Brushes;
	const float Radius = Corner * Scale;
	const float Width = EdgeWidth * Scale;
	const uint32 Key = HashCombine(HashCombine(GetTypeHash(FMath::RoundToInt32(Radius * 4.f)), GetTypeHash(FMath::RoundToInt32(Width * 4.f))), GetTypeHash(Edge.ToFColor(true).DWColor()));
	TSharedPtr<FSlateRoundedBoxBrush>& Brush = Brushes.FindOrAdd(Key);
	if (!Brush.IsValid())
	{
		Brush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, Radius, Edge, Width);
	}
	const FVector2f Local(static_cast<float>(Size.X * Scale), static_cast<float>(Size.Y * Scale));
	FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Local, FSlateLayoutTransform(Map(Centre) - Local * 0.5f)), Brush.Get(), ESlateDrawEffect::None, Colour);
	++Layer;
}

void FBCMinigamePainter::Disc(const FVector2D& Centre, float Radius, const FLinearColor& Colour, const FLinearColor& Edge, float EdgeWidth)
{
	Box(Centre, FVector2D(Radius * 2.f), Colour, Radius, Edge, EdgeWidth);
}

void FBCMinigamePainter::Line(const FVector2D& From, const FVector2D& To, const FLinearColor& Colour, float Width)
{
	Curve({ From, To }, Colour, Width);
}

void FBCMinigamePainter::Curve(const TArray<FVector2D>& Points, const FLinearColor& Colour, float Width)
{
	if (Points.Num() < 2)
	{
		return;
	}
	TArray<FVector2f> Local;
	Local.Reserve(Points.Num());
	for (const FVector2D& Point : Points)
	{
		Local.Add(Map(Point));
	}
	FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), MoveTemp(Local), ESlateDrawEffect::None, Colour, true, FMath::Max(1.f, Width * Scale));
	++Layer;
}

void FBCMinigamePainter::Arc(const FVector2D& Centre, float Radius, float From, float To, const FLinearColor& Colour, float Width)
{
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(FMath::Abs(To - From) / 6.f), 2, 64);
	TArray<FVector2D> Points;
	Points.Reserve(Steps + 1);
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Angle = FMath::DegreesToRadians(FMath::Lerp(From, To, static_cast<float>(Step) / Steps));
		Points.Add(Centre + FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * Radius);
	}
	Curve(Points, Colour, Width);
}

void FBCMinigamePainter::Triangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Colour)
{
	// A fan of thick lines from A: every edge is smooth and no vertex buffers are needed.
	const float Width = static_cast<float>(FVector2D::Distance(B, C));
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Width / 2.f), 3, 24);
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		Line(A, FMath::Lerp(B, C, static_cast<double>(Step) / Steps), Colour, Width / Steps + 0.8f);
	}
}

void FBCMinigamePainter::Text(const FVector2D& At, const FString& String, float Size, const FLinearColor& Colour, float Align, bool bBold)
{
	if (String.IsEmpty() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FMath::Max(6, FMath::RoundToInt32(Size * Scale * 0.75f)));
	const FVector2D Measured(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(String, Font));
	const FVector2f Extent(static_cast<float>(Measured.X), static_cast<float>(Measured.Y));
	const FVector2f Corner = Map(At) - FVector2f(Extent.X * Align, Extent.Y * 0.5f);
	FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(Extent, FSlateLayoutTransform(Corner)), String, Font, ESlateDrawEffect::None, Colour);
	++Layer;
}

float FBCMinigamePainter::Paragraph(const FVector2D& Top, const FString& String, float Size, float Width, const FLinearColor& Colour, float Align)
{
	TArray<FString> Words;
	String.ParseIntoArray(Words, TEXT(" "));
	const int32 PerLine = FMath::Max(8, FMath::FloorToInt32(Width / (Size * 0.5f)));
	float Y = Size * 0.6f;
	FString Current;
	for (const FString& Word : Words)
	{
		if (!Current.IsEmpty() && Current.Len() + 1 + Word.Len() > PerLine)
		{
			Text(Top + FVector2D(0.0, Y), Current, Size, Colour, Align);
			Y += Size * 1.35f;
			Current.Reset();
		}
		Current += Current.IsEmpty() ? Word : TEXT(" ") + Word;
	}
	Text(Top + FVector2D(0.0, Y), Current, Size, Colour, Align);
	return Y + Size * 0.8f;
}

void FBCMinigamePainter::Bar(const FVector2D& Centre, const FVector2D& Size, float Fill, const FLinearColor& Colour)
{
	Box(Centre, Size + FVector2D(4.0, 4.0), BCInk::Shade, 3.f, BCInk::Faint, 1.f);
	const float Part = FMath::Clamp(Fill, 0.f, 1.f);
	if (Part > 0.005f)
	{
		Box(Centre - FVector2D(Size.X * 0.5 * (1.0 - Part), 0.0), FVector2D(Size.X * Part, Size.Y), Colour, 2.f);
	}
}

void FBCMinigamePainter::Suit(const FVector2D& C, float S, int32 Which, const FLinearColor& Colour)
{
	const auto At = [&C, S](double X, double Y) { return C + FVector2D(X, Y) * S; };
	switch (Which)
	{
	case 0: // clubs
		Disc(At(0.0, -0.24), S * 0.23f, Colour);
		Disc(At(-0.25, 0.1), S * 0.23f, Colour);
		Disc(At(0.25, 0.1), S * 0.23f, Colour);
		Triangle(At(0.0, -0.1), At(-0.17, 0.48), At(0.17, 0.48), Colour);
		break;
	case 1: // diamonds
		Triangle(At(0.0, -0.5), At(-0.35, 0.0), At(0.35, 0.0), Colour);
		Triangle(At(0.0, 0.5), At(-0.35, 0.0), At(0.35, 0.0), Colour);
		break;
	case 2: // hearts
		Disc(At(-0.21, -0.18), S * 0.23f, Colour);
		Disc(At(0.21, -0.18), S * 0.23f, Colour);
		Triangle(At(0.0, 0.48), At(-0.42, -0.08), At(0.42, -0.08), Colour);
		break;
	default: // spades
		Triangle(At(0.0, -0.5), At(-0.42, 0.06), At(0.42, 0.06), Colour);
		Disc(At(-0.21, 0.13), S * 0.22f, Colour);
		Disc(At(0.21, 0.13), S * 0.22f, Colour);
		Triangle(At(0.0, 0.0), At(-0.15, 0.48), At(0.15, 0.48), Colour);
		break;
	}
}

void FBCMinigamePainter::Card(const FVector2D& Centre, float Height, int32 Which, bool bRaised, bool bDim)
{
	const FVector2D Size(Height * 0.69f, Height);
	const FVector2D At = Centre - FVector2D(0.0, bRaised ? Height * 0.14 : 0.0);
	Box(At + FVector2D(3.0, 4.0), Size, FLinearColor(0.f, 0.f, 0.f, 0.45f), Height * 0.05f);
	const FLinearColor Stock = bDim ? FLinearColor(0.33f, 0.3f, 0.25f, 1.f) : FLinearColor(0.8f, 0.75f, 0.63f, 1.f);
	Box(At, Size, Stock, Height * 0.05f, BCInk::Ink, 1.f);
	if (Which < 0)
	{
		Box(At, Size * 0.86, BCInk::Red, Height * 0.03f);
		for (int32 Row = -2; Row <= 2; ++Row)
		{
			for (int32 Column = -1; Column <= 1; ++Column)
			{
				Disc(At + FVector2D(Column * Size.X * 0.25, Row * Size.Y * 0.16), Height * 0.035f, Stock);
			}
		}
		return;
	}
	const int32 SuitOf = BCCards::SuitOf(Which);
	const FLinearColor Colour = SuitOf == 1 || SuitOf == 2 ? BCInk::Red : BCInk::Ink;
	const FString Rank = BCCards::RankName(BCCards::RankOf(Which));
	Text(At + FVector2D(-Size.X * 0.3, -Size.Y * 0.36), Rank, Height * 0.22f, Colour, 0.5f, true);
	Suit(At + FVector2D(-Size.X * 0.3, -Size.Y * 0.18), Height * 0.14f, SuitOf, Colour);
	Suit(At + FVector2D(Size.X * 0.1, Size.Y * 0.14), Height * 0.42f, SuitOf, Colour);
}

void FBCMinigamePainter::Die(const FVector2D& Centre, float Size, int32 Face)
{
	Box(Centre + FVector2D(3.0, 4.0), FVector2D(Size), FLinearColor(0.f, 0.f, 0.f, 0.45f), Size * 0.16f);
	Box(Centre, FVector2D(Size), FLinearColor(0.78f, 0.72f, 0.58f, 1.f), Size * 0.16f, BCInk::Ink, 1.f);
	const auto Pip = [this, &Centre, Size](double X, double Y) { Disc(Centre + FVector2D(X, Y) * Size * 0.27, Size * 0.09f, BCInk::Ink); };
	if (Face % 2 == 1)
	{
		Pip(0, 0);
	}
	if (Face >= 2)
	{
		Pip(-1, -1);
		Pip(1, 1);
	}
	if (Face >= 4)
	{
		Pip(1, -1);
		Pip(-1, 1);
	}
	if (Face == 6)
	{
		Pip(-1, 0);
		Pip(1, 0);
	}
}

void SBCMinigameOverlay::Construct(const FArguments& InArgs, UBCMinigamePlayerComponent* InOwner)
{
	Owner = InOwner;
	SetVisibility(EVisibility::HitTestInvisible);
	SetCanTick(false);
	ForceVolatile(true);
}

int32 SBCMinigameOverlay::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (const UBCMinigamePlayerComponent* Component = Owner.Get())
	{
		FBCMinigamePainter Painter(OutDrawElements, AllottedGeometry, LayerId);
		Component->Paint(Painter);
		return Painter.GetLayer();
	}
	return LayerId;
}
