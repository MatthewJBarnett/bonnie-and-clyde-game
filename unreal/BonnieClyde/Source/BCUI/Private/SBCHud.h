#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class UBCUISubsystem;
struct FBCPainter;

/** Everything on the screen while playing, except the small map. Drawn at once from FBCHudData. */
class SBCInstruments : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBCInstruments) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, UBCUISubsystem& InOwner);
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D(1920.0, 1080.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void PaintHurt(FBCPainter& P, const FVector2f& Size) const;
	void PaintReticle(FBCPainter& P, const FVector2f& Size) const;
	void PaintSigns(FBCPainter& P, const FVector2f& Size) const;
	/** The strip with the compass in the middle of the top. Nothing else stands there. */
	void PaintStrip(FBCPainter& P, const FVector2f& Size) const;
	void PaintBody(FBCPainter& P, const FVector2f& Size) const;
	void PaintWeapon(FBCPainter& P, const FVector2f& Size) const;
	void PaintCar(FBCPainter& P, const FVector2f& Size) const;
	void PaintLaw(FBCPainter& P, const FVector2f& Size) const;
	void PaintCrew(FBCPainter& P, const FVector2f& Size) const;
	/** Returns where it ends. */
	float PaintTask(FBCPainter& P, const FVector2f& Size) const;
	/** The keys, below the task. */
	void PaintKeys(FBCPainter& P, const FVector2f& Size) const;
	/** Text whose words between stars are yellow. */
	void PaintMarked(FBCPainter& P, const FString& Text, const FVector2f& At, float Width, const FSlateFontInfo& Letters, float Align) const;
	void PaintPrompts(FBCPainter& P, const FVector2f& Size) const;
	void PaintNews(FBCPainter& P, const FVector2f& Size, float Below) const;
	void PaintCards(FBCPainter& P, const FVector2f& Size) const;
	void PaintWheel(FBCPainter& P, const FVector2f& Size) const;
	void PaintSubtitles(FBCPainter& P, const FVector2f& Size) const;
	/** Over the curtain, while a map opens. */
	void PaintStill(FBCPainter& P, const FVector2f& Size, const struct FBCStill& Still) const;
	void PaintConnection(FBCPainter& P, const FVector2f& Size) const;
	/** Dark plate for people who need strong contrast. */
	void Plate(FBCPainter& P, const FVector2f& Position, const FVector2f& Size) const;

	TWeakObjectPtr<UBCUISubsystem> Owner;
};

class SBCHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBCHud) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, UBCUISubsystem& InOwner);

private:
	EVisibility GetMapVisibility() const;

	TWeakObjectPtr<UBCUISubsystem> Owner;
};

namespace BCWeapons
{
	/** Names and places in the wheel; the ids are those of the combat module. */
	FString Name(FName Weapon);
	int32 WheelPlace(FName Weapon);
	bool HasRounds(FName Weapon);
	bool IsThrown(FName Weapon);
}
