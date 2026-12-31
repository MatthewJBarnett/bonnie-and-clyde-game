#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateBrush.h"

struct FBCUIJobCard;
struct FEditableTextBoxStyle;
struct FScrollBarStyle;
struct FScrollBoxStyle;

/** Type, ink and pictures. Pictures come from /Game/Generated/UI when bc/ui.py has run, else straight from the PNG files in Content/Data/UI. */
namespace BCStyle
{
	enum class EFace : uint8
	{
		Text,
		Bold,
		/** Narrow wood type for headlines. */
		Head
	};

	inline const FLinearColor Ink(0.012f, 0.010f, 0.008f);
	inline const FLinearColor Faded(0.115f, 0.082f, 0.048f);
	inline const FLinearColor Paper(0.760f, 0.650f, 0.450f);
	inline const FLinearColor Cream(0.910f, 0.830f, 0.660f);
	inline const FLinearColor Red(0.335f, 0.022f, 0.014f);
	inline const FLinearColor Gold(0.620f, 0.330f, 0.060f);
	inline const FLinearColor Green(0.060f, 0.170f, 0.060f);
	inline const FLinearColor Blue(0.040f, 0.110f, 0.230f);

	// On the maps and the strip, always the same: the goal yellow, enemies red, friends blue, police blinking, shops small and white. Each has a shape of its own as well.
	inline const FLinearColor GoalYellow(1.f, 0.61f, 0.045f);
	inline const FLinearColor EnemyRed(0.80f, 0.03f, 0.02f);
	inline const FLinearColor FriendBlue(0.06f, 0.30f, 0.85f);
	inline FLinearColor PoliceBlink(bool bRed) { return bRed ? FLinearColor(0.85f, 0.04f, 0.03f) : FLinearColor(0.04f, 0.16f, 0.85f); }

	/** Size in points before the player's text size. */
	FSlateFontInfo Font(EFace Face, float Size);
	void SetTextScale(float Scale);
	float GetTextScale();

	/** Never null. The same pointer every time. */
	const FSlateBrush* Brush(FName Name);
	const FSlateBrush* Solid();
	/** Where one types: light paper and ink. The engine's own box is black. */
	const FEditableTextBoxStyle& TypeBox();
	bool HasPicture(FName Name);
	/** The mark of a job that can be had, the same on every map, in the street and in lists: a gold star, or blue and round with a dollar sign. Paint it white: the colours are in the picture. */
	FName JobIcon(bool bStory);
	/** A list on paper: no shadows, and a bar that is always seen where there is more. */
	const FScrollBoxStyle& ListStyle();
	const FScrollBarStyle& BarStyle();
	/** Loads what every session needs, so that nothing hitches later. */
	void Preload();

	/** The ink of a crew place 0 to 5. Told apart by brightness too, not only by hue. */
	FLinearColor CrewColour(int32 Slot);

	inline FVector2f V2(const FVector2D& V) { return FVector2f(static_cast<float>(V.X), static_cast<float>(V.Y)); }
	inline FVector2f V2(const FVector2f& V) { return V; }

	/** Width and height of one line. */
	FVector2f Measure(const FString& Text, const FSlateFontInfo& Font);

	FString Money(int64 Cents);
	/** 4:05 */
	FString Clock(float Seconds);
	FString Distance(double Centimetres);
}

/** Draws in the local space of a widget. */
struct FBCPainter
{
	const FGeometry& Geo;
	FSlateWindowElementList& Out;
	int32 Layer;
	float Opacity = 1.f;
	/** For tests: takes down every word that is painted. */
	static TArray<FString>* Heard;

	FBCPainter(const FGeometry& InGeo, FSlateWindowElementList& InOut, int32 InLayer) : Geo(InGeo), Out(InOut), Layer(InLayer) {}

	FLinearColor Tint(FLinearColor Colour) const { Colour.A *= Opacity; return Colour; }
	void Image(const FSlateBrush* Brush, FVector2f Position, FVector2f Size, const FLinearColor& Colour);
	/** Centred on Position, turned clockwise. */
	void Turned(const FSlateBrush* Brush, FVector2f Centre, FVector2f Size, float Degrees, const FLinearColor& Colour);
	void Box(FVector2f Position, FVector2f Size, const FLinearColor& Colour);
	/** Align 0 left, 0.5 middle, 1 right of Position. Returns the width. */
	float Text(const FString& Words, FVector2f Position, const FSlateFontInfo& Font, const FLinearColor& Colour, float Align = 0.f, bool bShadow = false);
	/** Several lines, broken at Width. Returns the height. */
	float Paragraph(const FString& Words, FVector2f Position, float Width, const FSlateFontInfo& Font, const FLinearColor& Colour, float Align = 0.f, bool bShadow = false);
	void Lines(TArray<FVector2f> Points, const FLinearColor& Colour, float Thickness);
	/** From is measured clockwise from straight up. */
	void Arc(FVector2f Centre, float Radius, float FromDegrees, float ToDegrees, const FLinearColor& Colour, float Thickness);
	void Bar(FVector2f Position, FVector2f Size, float Fraction, const FLinearColor& Colour);
	/** A typewriter key with its letter. Returns the width. */
	float Key(const FString& Label, FVector2f Position, float Height);
};

namespace BCStyle
{
	TArray<FString> Wrap(const FString& Text, float Width, const FSlateFontInfo& Font);

	inline constexpr float JobCardWidth = 300.f;
	/** The text of a goal without the stars that mark its yellow words. */
	inline FString Plain(const FString& Text) { return Text.Replace(TEXT("*"), TEXT("")); }
	/** Name, STORY or SIDE JOB, how far, what it pays, and why it cannot be had now. Kept inside of Size; At is its upper left corner. */
	void PaintJobCard(FBCPainter& P, const FBCUIJobCard& Card, const FString& Far, FVector2f At, const FVector2f& Size);
}
