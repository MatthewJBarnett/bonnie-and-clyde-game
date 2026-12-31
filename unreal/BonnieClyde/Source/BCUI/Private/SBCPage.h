#pragma once

#include "BCUIStyle.h"
#include "CoreMinimal.h"
#include "Interfaces/BCUIInterface.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UBCUISubsystem;

enum class EBCButton : uint8
{
	/** A line of print that is marked when chosen. */
	Line,
	/** A red block with cream letters. */
	Block,
	/** Cream letters on a dark page. */
	Dark
};

/** A button for mouse, keys and gamepad alike. */
class SBCButton : public SButton
{
public:
	SLATE_BEGIN_ARGS(SBCButton) : _Look(EBCButton::Line), _On(false), _Padding(FMargin(14.f, 7.f)) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_ARGUMENT(EBCButton, Look)
		/** Chosen for good, such as the open tab. */
		SLATE_ARGUMENT(bool, On)
		SLATE_ARGUMENT(FMargin, Padding)
		SLATE_ARGUMENT(TFunction<void()>, Press)
		/** The pointer or the focus came to it. */
		SLATE_ARGUMENT(TFunction<void()>, Lit)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	FReply Pressed();
	FSlateColor GetBack() const;
	/** Some button of the page has the focus. */
	bool HasButtonTheKeys() const;

	TFunction<void()> Press;
	TFunction<void()> Lit;
	EBCButton Look = EBCButton::Line;
	bool bOn = false;
};

/** The paper of a page. It says each time that it is really painted. */
class SBCPaper : public SBorder
{
public:
	TWeakObjectPtr<UBCUISubsystem> Reader;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
};

/** Takes the focus from CommonUI and hands it to the page inside. */
class SBCFocusBox : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBCFocusBox) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) {}
	void SetContent(const TSharedRef<SWidget>& NewContent);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;

private:
	TWeakPtr<SWidget> Inside;
};

/** A page: builds itself from what the modules say, again whenever that changes, and keeps the focus where it was. */
class SBCPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBCPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, UBCUISubsystem& InOwner, EBCUIPage InKind);
	void Rebuild();
	/** The page was closed or covered. */
	virtual void Left() {}

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	/** Beside every button. Without this the click takes the keys away from the page. */
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	/** The wheel ends here: over the end of a list it must not reach the game behind the page. */
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

protected:
	using EFace = BCStyle::EFace;

	virtual void Prepare() {}
	virtual TSharedRef<SWidget> Build() = 0;
	/** Every frame. */
	virtual void Refresh(float DeltaTime) {}
	/** Shoulder buttons: the next or the previous tab. */
	virtual void Step(int32 Direction) {}
	virtual void Back();

	static TSharedRef<SWidget> Words(const FString& Text, EFace Face, float Size, const FLinearColor& Colour = BCStyle::Ink, ETextJustify::Type Justify = ETextJustify::Left, bool bWrap = false);
	/** Asked every frame. */
	static TSharedRef<SWidget> LiveWords(TFunction<FString()> Text, EFace Face, float Size, const FLinearColor& Colour = BCStyle::Ink, ETextJustify::Type Justify = ETextJustify::Left, bool bWrap = false);
	static TSharedRef<SWidget> Picture(FName Name, float Width, float Height, const FLinearColor& Tint = FLinearColor::White);
	/** One thick line, or a thick and a thin one. */
	static TSharedRef<SWidget> Rule(bool bDouble = false, const FLinearColor& Colour = BCStyle::Ink);
	/** Key is the button's name on this page: the focus finds it again after a rebuild. */
	TSharedRef<SWidget> Button(FName Key, const TSharedRef<SWidget>& Content, TFunction<void()> Press, bool bEnabled = true, EBCButton Look = EBCButton::Line, TFunction<void()> Lit = nullptr, bool bOn = false);
	TSharedRef<SWidget> TextButton(FName Key, const FString& Label, TFunction<void()> Press, bool bEnabled = true, EBCButton Look = EBCButton::Block, float Size = 15.f);
	/** A key as it looks on the keyboard. */
	static TSharedRef<SWidget> KeyCap(const FString& Label);
	/** Key and what it does. Back, next and previous can be clicked as well. */
	TSharedRef<SWidget> KeyHint(FName InputAction, const FString& Label);
	TSharedRef<SWidget> Tabs(const TArray<FString>& Names, int32 Now, TFunction<void(int32)> Pick);
	/** A sheet of paper in the middle of a darkened world, made smaller where the screen has no room for it. Footer may be the null widget. */
	TSharedRef<SWidget> Sheet(float Width, float Height, const FString& Title, const FString& Sub, const TSharedRef<SWidget>& Body, const TSharedRef<SWidget>& Footer, FName PaperName = TEXT("sheet")) const;
	/** A list with a bar that is seen, and "more" at its lower edge as long as it goes on. */
	TSharedRef<SScrollBox> Scroll();
	/** The same, and after a rebuild it stands where the one of this name stood before. */
	TSharedRef<SScrollBox> Scroll(FName Of);
	/** Which button gets the focus when the page opens. */
	void SetFirst(FName Key) { if (LastKey.IsNone()) { LastKey = Key; } }
	void FocusLater(FName Key) { LastKey = Key; bFocusSoon = true; }
	void RebuildLater() { bRebuildSoon = true; }

	UBCUISubsystem* UI() const { return Owner.Get(); }

	TWeakObjectPtr<UBCUISubsystem> Owner;
	EBCUIPage Kind = EBCUIPage::None;

private:
	TSharedPtr<SWidget> FindFocus() const;

	TMap<FName, TSharedPtr<SScrollBox>> Lists;
	/** All lists of this page as it stands. */
	TArray<TWeakPtr<SScrollBox>> Rolls;
	TMap<FName, TWeakPtr<SWidget>> Buttons;
	TArray<FName> Order;
	FName LastKey;
	bool bFocusSoon = false;
	bool bRebuildSoon = false;
	/** Seconds without the keys, although this page is on top. */
	float KeysLost = 0.f;
};

namespace BCPages
{
	TSharedRef<SBCPage> Make(EBCUIPage Page, UBCUISubsystem& Owner);

	// One file each
	TSharedPtr<SBCPage> MakeFront(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakeGame(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakeSettings(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakePhoto(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakeKeys(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakeAbout(EBCUIPage Page, UBCUISubsystem& Owner);
	TSharedPtr<SBCPage> MakeNote(EBCUIPage Page, UBCUISubsystem& Owner);
}
