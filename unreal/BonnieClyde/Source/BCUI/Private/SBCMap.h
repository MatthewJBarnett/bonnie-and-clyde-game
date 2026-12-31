#pragma once

#include "BCMapData.h"
#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class UBCUISubsystem;

/** The paper road map: small in the corner of the screen, and as a whole page to pan and zoom. */
class SBCMap : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBCMap) : _Small(false) {}
		SLATE_ARGUMENT(bool, Small)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, UBCUISubsystem& InOwner);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D(300.0, 300.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	virtual bool SupportsKeyboardFocus() const override { return !bSmall; }
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;

	void CentreOn(const FVector& World);
	/** What the pointer, or the middle of the page with a gamepad, is on. */
	FString GetUnderPointer() const { return UnderPointer; }

private:
	FVector2f ToLocal(const FVector2f& Map, const FVector2f& Size) const;
	FVector2f ToMap(const FVector2f& Local, const FVector2f& Size) const;
	void ZoomBy(float Factor, const FVector2f& Around, const FVector2f& Size);
	void SetWaypointAt(const FVector2f& Local, const FVector2f& Size);
	/** The page never leaves the printed sheet. With a gamepad its middle is the pointer, which has to reach the edges. */
	void StayOnSheet(const FVector2f& Size, bool bPointerInMiddle);

	TWeakObjectPtr<UBCUISubsystem> Owner;
	bool bSmall = false;
	/** The big map of the game with one town: names only for the goal and for what one points at. */
	bool bOneTown = false;
	/** Map metres in the middle. */
	FVector2f Centre = FVector2f::ZeroVector;
	/** Pixels to a metre. */
	float Scale = 0.35f;
	/** Degrees the map is turned, for a map that turns with the view. */
	float Turn = 0.f;
	bool bPressed = false;
	bool bDragged = false;
	FVector2f PressedAt = FVector2f::ZeroVector;
	FVector2f Pointer = FVector2f(-1.f, -1.f);
	FVector2f Stick = FVector2f::ZeroVector;
	float ZoomStick = 0.f;
	TSet<FKey> Held;
	FString UnderPointer;
};
