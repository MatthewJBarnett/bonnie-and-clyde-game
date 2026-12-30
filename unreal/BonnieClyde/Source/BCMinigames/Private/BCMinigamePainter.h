#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

class UBCMinigamePlayerComponent;

/** Colours of the overlay: lamplight on brass, bone and green baize. */
namespace BCInk
{
	inline const FLinearColor Paper(0.86f, 0.78f, 0.62f, 1.f);
	inline const FLinearColor Faint(0.86f, 0.78f, 0.62f, 0.45f);
	inline const FLinearColor Shade(0.012f, 0.009f, 0.007f, 0.72f);
	inline const FLinearColor Ink(0.02f, 0.017f, 0.015f, 1.f);
	inline const FLinearColor Brass(0.62f, 0.4f, 0.13f, 1.f);
	inline const FLinearColor Steel(0.3f, 0.31f, 0.32f, 1.f);
	inline const FLinearColor Red(0.52f, 0.035f, 0.025f, 1.f);
	inline const FLinearColor Good(0.2f, 0.42f, 0.16f, 1.f);
	inline const FLinearColor Baize(0.018f, 0.085f, 0.045f, 0.9f);
	/** Darker and just as solid. Multiplying a colour also makes it transparent. */
	inline FLinearColor Dim(const FLinearColor& Colour, float Part) { return FLinearColor(Colour.R * Part, Colour.G * Part, Colour.B * Part, Colour.A); }
}

/**
 * Draws the overlay in a space that is always 1080 units high, with the origin in the middle of the screen, x right and y down.
 * Shape as well as colour tells things apart everywhere, for players who see colours differently.
 */
class FBCMinigamePainter
{
public:
	FBCMinigamePainter(FSlateWindowElementList& InOut, const FGeometry& InGeometry, int32 InLayer);

	int32 GetLayer() const { return Layer; }
	float HalfWidth() const { return Half.X; }
	static constexpr float HalfHeight = 540.f;

	void Box(const FVector2D& Centre, const FVector2D& Size, const FLinearColor& Colour, float Corner = 0.f, const FLinearColor& Edge = FLinearColor::Transparent, float EdgeWidth = 0.f);
	void Disc(const FVector2D& Centre, float Radius, const FLinearColor& Colour, const FLinearColor& Edge = FLinearColor::Transparent, float EdgeWidth = 0.f);
	void Line(const FVector2D& From, const FVector2D& To, const FLinearColor& Colour, float Width = 2.f);
	void Curve(const TArray<FVector2D>& Points, const FLinearColor& Colour, float Width = 2.f);
	/** Degrees, 0 is up, clockwise. */
	void Arc(const FVector2D& Centre, float Radius, float From, float To, const FLinearColor& Colour, float Width = 2.f);
	void Triangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Colour);
	/** Align 0 starts at X, 0.5 is centred, 1 ends there. Y is the middle of the line. */
	void Text(const FVector2D& At, const FString& String, float Size, const FLinearColor& Colour, float Align = 0.5f, bool bBold = false);
	/** Breaks the text into lines of at most Width. Returns the height. */
	float Paragraph(const FVector2D& Top, const FString& String, float Size, float Width, const FLinearColor& Colour, float Align = 0.5f);
	void Bar(const FVector2D& Centre, const FVector2D& Size, float Fill, const FLinearColor& Colour);
	/** Card 0 to 51, or negative for the back. */
	void Card(const FVector2D& Centre, float Height, int32 Card, bool bRaised, bool bDim);
	void Suit(const FVector2D& Centre, float Size, int32 Suit, const FLinearColor& Colour);
	void Die(const FVector2D& Centre, float Size, int32 Face);
	void Panel(const FVector2D& Centre, const FVector2D& Size) { Box(Centre, Size, BCInk::Shade, 10.f, BCInk::Faint * 0.4f, 1.5f); }

private:
	FVector2f Map(const FVector2D& Point) const { return FVector2f(static_cast<float>((Point.X + Half.X) * Scale), static_cast<float>((Point.Y + Half.Y) * Scale)); }

	FSlateWindowElementList& Out;
	const FGeometry& Geometry;
	int32 Layer;
	float Scale = 1.f;
	FVector2D Half;
};

/** Full screen, never takes clicks: the games read keys and mouse movement directly. */
class SBCMinigameOverlay : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBCMinigameOverlay) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UBCMinigamePlayerComponent* InOwner);
	virtual FVector2D ComputeDesiredSize(float LayoutScale) const override { return FVector2D(100.0, 100.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TWeakObjectPtr<UBCMinigamePlayerComponent> Owner;
};
