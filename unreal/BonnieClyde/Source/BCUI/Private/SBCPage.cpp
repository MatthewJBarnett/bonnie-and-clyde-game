#include "SBCPage.h"

#include "BCInputSubsystem.h"
#include "BCUISubsystem.h"
#include "Brushes/SlateNoResource.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

// ---------------------------------------------------------------- button

void SBCButton::Construct(const FArguments& Args)
{
	Press = Args._Press;
	Lit = Args._Lit;
	Look = Args._Look;
	bOn = Args._On;

	static const FButtonStyle& Bare = *new FButtonStyle(FButtonStyle().SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f)));
	SButton::Construct(SButton::FArguments()
		.ButtonStyle(&Bare)
		.ContentPadding(FMargin(0.f))
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.OnClicked(this, &SBCButton::Pressed)
		[
			SNew(SBorder)
			.BorderImage(BCStyle::Brush(TEXT("block")))
			.BorderBackgroundColor(this, &SBCButton::GetBack)
			// The rough edge of a printed block takes some of the room.
			.Padding(Look == EBCButton::Block ? FMargin(24.f, 10.f) : Args._Padding)
			.VAlign(VAlign_Center)
			[
				Args._Content.Widget
			]
		]);
}

FReply SBCButton::Pressed()
{
	// The page may be rebuilt by this, and this button with it.
	const TFunction<void()> Run = Press;
	if (Run)
	{
		Run();
	}
	return FReply::Handled();
}

bool SBCButton::HasButtonTheKeys() const
{
	const TSharedPtr<SWidget> Marked = FSlateApplication::Get().GetUserFocusedWidget(0);
	return Marked.IsValid() && Marked->GetType() == GetType();
}

FSlateColor SBCButton::GetBack() const
{
	// One mark on a page: the button with the keys. The pointer alone counts only where no button has them, for instance while somebody types.
	const bool bLit = IsEnabled() && (HasAnyUserFocus().IsSet() || (IsHovered() && !HasButtonTheKeys()));
	switch (Look)
	{
	case EBCButton::Block:
		return FSlateColor(!IsEnabled() ? FLinearColor(0.20f, 0.17f, 0.13f, 0.7f) : bLit ? FLinearColor(0.60f, 0.06f, 0.03f) : BCStyle::Red);
	case EBCButton::Dark:
		return FSlateColor(bLit ? FLinearColor(0.45f, 0.20f, 0.03f, 0.85f) : bOn ? FLinearColor(0.20f, 0.10f, 0.03f, 0.8f) : FLinearColor(0.f, 0.f, 0.f, 0.f));
	default:
		return FSlateColor(bLit ? FLinearColor(0.70f, 0.36f, 0.05f, 0.62f) : bOn ? FLinearColor(0.30f, 0.17f, 0.05f, 0.30f) : FLinearColor(0.f, 0.f, 0.f, 0.f));
	}
}

FReply SBCButton::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	if (Lit)
	{
		Lit();
	}
	return SButton::OnFocusReceived(MyGeometry, InFocusEvent);
}

void SBCButton::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SButton::OnMouseEnter(MyGeometry, MouseEvent);
	// Not when the button came to a pointer at rest: somebody is using the keys.
	if (IsEnabled() && !BCStyle::V2(MouseEvent.GetCursorDelta()).IsNearlyZero())
	{
		if (Lit)
		{
			Lit();
		}
		if (HasButtonTheKeys() && !HasAnyUserFocus().IsSet())
		{
			// The mark comes along, and the keys go on from here.
			FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::Mouse);
		}
	}
}

// ---------------------------------------------------------------- focus box

void SBCFocusBox::SetContent(const TSharedRef<SWidget>& NewContent)
{
	Inside = NewContent;
	ChildSlot
	[
		NewContent
	];
}

FReply SBCFocusBox::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	const TSharedPtr<SWidget> Page = Inside.Pin();
	if (Page.IsValid() && Page->SupportsKeyboardFocus())
	{
		return FReply::Handled().SetUserFocus(Page.ToSharedRef(), InFocusEvent.GetCause());
	}
	return FReply::Handled();
}

int32 SBCPaper::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size = BCStyle::V2(AllottedGeometry.GetLocalSize());
	if (Reader.IsValid() && Size.X > 100.f && Size.Y > 100.f)
	{
		Reader->NotePaper();
	}
	return SBorder::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

// ---------------------------------------------------------------- page

namespace
{
	/** On a MacBook a page has 982 lines, and people sit at arm's length. */
	const float SmallestWords = 13.f;
}

void SBCPage::Construct(const FArguments& Args, UBCUISubsystem& InOwner, EBCUIPage InKind)
{
	Owner = &InOwner;
	Kind = InKind;
	Prepare();
	Rebuild();
}

void SBCPage::Rebuild()
{
	if (!Owner.IsValid())
	{
		return;
	}
	const bool bHadFocus = HasAnyUserFocus().IsSet() || HasFocusedDescendants();
	Buttons.Reset();
	Order.Reset();
	Rolls.Reset();
	bRebuildSoon = false;
	// The old page lets go first: some pages put the same widget into the new one.
	ChildSlot
	[
		SNullWidget::NullWidget
	];
	ChildSlot
	[
		Build()
	];
	// The new widgets have no place on the screen until they were laid out.
	bFocusSoon |= bHadFocus;
}

TSharedPtr<SWidget> SBCPage::FindFocus() const
{
	if (const TWeakPtr<SWidget>* Found = Buttons.Find(LastKey))
	{
		const TSharedPtr<SWidget> Widget = Found->Pin();
		if (Widget.IsValid() && Widget->IsEnabled())
		{
			return Widget;
		}
	}
	for (const FName Key : Order)
	{
		const TSharedPtr<SWidget> Widget = Buttons.FindRef(Key).Pin();
		if (Widget.IsValid() && Widget->IsEnabled())
		{
			return Widget;
		}
	}
	return nullptr;
}

FReply SBCPage::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	bFocusSoon = true;
	return FReply::Handled();
}

void SBCPage::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (!Owner.IsValid())
	{
		return;
	}
	// Esc closes every page, so the page on top must have the keys: a click into another window takes them away.
	const bool bNoKeys = Owner->GetPage() == Kind && FSlateApplication::Get().IsActive() && !HasAnyUserFocus().IsSet() && !HasFocusedDescendants();
	KeysLost = bNoKeys ? KeysLost + InDeltaTime : 0.f;
	if (KeysLost > 0.3f)
	{
		KeysLost = 0.f;
		if (const TSharedPtr<SWidget> Target = FindFocus())
		{
			FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
		}
		else
		{
			FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::SetDirectly);
		}
	}
	Refresh(InDeltaTime);
	// Not between pressing and letting go: the button under the pointer would be a new one, and the click lost.
	if (bRebuildSoon && FSlateApplication::Get().GetPressedMouseButtons().IsEmpty())
	{
		Rebuild();
		// This runs in the middle of painting. Without a size of its own the new content would be missing for one picture, and the page would blink.
		ChildSlot.GetWidget()->SlatePrepass(AllottedGeometry.GetAccumulatedLayoutTransform().GetScale());
		const TSharedPtr<SWidget> Target = bFocusSoon ? FindFocus() : nullptr;
		if (Target.IsValid())
		{
			// The marked line keeps its colour. Tried again in the next picture, in case it could not be reached yet.
			FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
		}
	}
	else if (bFocusSoon)
	{
		bFocusSoon = false;
		const TSharedPtr<SWidget> Target = FindFocus();
		if (Target.IsValid())
		{
			FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
		}
	}
}

FReply SBCPage::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
	{
		if (!InKeyEvent.IsRepeat())
		{
			Back();
		}
		return FReply::Handled();
	}
	if (Key == EKeys::PageUp || Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)
	{
		Step(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::PageDown || Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
	{
		Step(1);
		return FReply::Handled();
	}
	// The key that opened the page closes it.
	const FName Opener = Kind == EBCUIPage::Map ? BCInput::Map : Kind == EBCUIPage::Journal ? BCInput::Journal : Kind == EBCUIPage::Photo ? BCInput::PhotoMode : NAME_None;
	const UBCInputSubsystem* Keys = !Opener.IsNone() && UI() ? UBCInputSubsystem::Get(UI()->GetController()) : nullptr;
	if (Keys && !InKeyEvent.IsRepeat() && Keys->GetKey(Opener, Key.IsGamepadKey()) == Key)
	{
		Back();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SBCPage::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const TSharedPtr<SWidget> Target = FindFocus();
	const TSharedRef<SWidget> Ear = Target.IsValid() ? Target.ToSharedRef() : StaticCastSharedRef<SWidget>(AsShared());
	return FReply::Handled().SetUserFocus(Ear, EFocusCause::Mouse);
}

void SBCPage::Back()
{
	if (UI())
	{
		UI()->PlaySound(TEXT("ui_back"));
		UI()->PageClosed(Kind);
	}
}

TSharedRef<SWidget> SBCPage::Words(const FString& Text, EFace Face, float Size, const FLinearColor& Colour, ETextJustify::Type Justify, bool bWrap)
{
	return SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(BCStyle::Font(Face, FMath::Max(Size, SmallestWords)))
		.ColorAndOpacity(FSlateColor(Colour))
		.Justification(Justify)
		.AutoWrapText(bWrap);
}

TSharedRef<SWidget> SBCPage::LiveWords(TFunction<FString()> Text, EFace Face, float Size, const FLinearColor& Colour, ETextJustify::Type Justify, bool bWrap)
{
	return SNew(STextBlock)
		.Text_Lambda([Ask = MoveTemp(Text)]() { return FText::FromString(Ask()); })
		.Font(BCStyle::Font(Face, FMath::Max(Size, SmallestWords)))
		.ColorAndOpacity(FSlateColor(Colour))
		.Justification(Justify)
		.AutoWrapText(bWrap);
}

TSharedRef<SWidget> SBCPage::Picture(FName Name, float Width, float Height, const FLinearColor& Tint)
{
	return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SImage).Image(BCStyle::Brush(Name)).ColorAndOpacity(FSlateColor(Tint))
		];
}

TSharedRef<SWidget> SBCPage::Rule(bool bDouble, const FLinearColor& Colour)
{
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(bDouble ? 3.f : 1.5f)[ SNew(SImage).Image(BCStyle::Solid()).ColorAndOpacity(FSlateColor(Colour)) ]
		];
	if (bDouble)
	{
		Lines->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(1.f)[ SNew(SImage).Image(BCStyle::Solid()).ColorAndOpacity(FSlateColor(Colour)) ]
		];
	}
	return Lines;
}

TSharedRef<SWidget> SBCPage::Button(FName Key, const TSharedRef<SWidget>& Content, TFunction<void()> Press, bool bEnabled, EBCButton Look, TFunction<void()> Lit, bool bOn)
{
	const TWeakObjectPtr<UBCUISubsystem> WeakUI = Owner;
	const TWeakPtr<SWidget> WeakPage = AsWeak();
	TSharedRef<SBCButton> Made = SNew(SBCButton)
		.Look(Look)
		.On(bOn)
		.IsEnabled(bEnabled)
		.Press([WeakUI, Run = MoveTemp(Press)]()
		{
			if (WeakUI.IsValid() && Run)
			{
				WeakUI->PlaySound(TEXT("ui_click"));
				Run();
			}
		})
		.Lit([this, WeakPage, Key, Notice = MoveTemp(Lit)]()
		{
			if (!WeakPage.IsValid())
			{
				return;
			}
			if (LastKey != Key)
			{
				LastKey = Key;
				if (UI())
				{
					UI()->PlaySound(TEXT("ui_hover"));
				}
			}
			if (Notice)
			{
				Notice();
			}
		})
		[
			Content
		];
	Buttons.Add(Key, Made);
	Order.Add(Key);
	return Made;
}

TSharedRef<SWidget> SBCPage::TextButton(FName Key, const FString& Label, TFunction<void()> Press, bool bEnabled, EBCButton Look, float Size)
{
	const FLinearColor Colour = Look == EBCButton::Line ? (bEnabled ? BCStyle::Ink : BCStyle::Faded) : BCStyle::Cream;
	return Button(Key, Words(Label, Look == EBCButton::Line ? EFace::Text : EFace::Bold, Size, Colour, Look == EBCButton::Block ? ETextJustify::Center : ETextJustify::Left), MoveTemp(Press), bEnabled, Look);
}

TSharedRef<SWidget> SBCPage::KeyCap(const FString& Label)
{
	// One letter sits in a round key. A word needs room to the left and right of it, or it runs into the ring.
	const bool bRound = Label.Len() < 2;
	return SNew(SBox).MinDesiredWidth(bRound ? 32.f : 0.f).MinDesiredHeight(32.f)
		[
			SNew(SBorder).BorderImage(BCStyle::Brush(bRound ? TEXT("key_round") : TEXT("key_wide"))).Padding(FMargin(bRound ? 6.f : 20.f, 5.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				Words(Label, EFace::Bold, 13.f)
			]
		];
}

TSharedRef<SWidget> SBCPage::KeyHint(FName InputAction, const FString& Label)
{
	const bool bBack = InputAction == BCInput::MenuBack;
	const int32 Turn = InputAction == BCInput::MenuPrevious ? -1 : InputAction == BCInput::MenuNext ? 1 : 0;
	FString Key = UI() ? UI()->GetKeyLabel(InputAction) : FString();
	if (bBack && UI() && !UI()->IsGamepad())
	{
		// Every page listens to both; this is the one people try first.
		Key = UBCUISubsystem::GetKeyLabel(EKeys::Escape);
	}
	const TSharedRef<SWidget> Hint = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			KeyCap(Key)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.f, 0.f, 22.f, 0.f)
		[
			Words(Label, EFace::Text, 14.f)
		];
	if (!bBack && Turn == 0)
	{
		return Hint;
	}
	const TWeakPtr<SWidget> WeakPage = AsWeak();
	return SNew(SBorder).BorderImage(BCStyle::Solid()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(0.f)).Cursor(EMouseCursor::Hand)
		.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		.OnMouseButtonUp_Lambda([this, WeakPage, bBack, Turn](const FGeometry&, const FPointerEvent&)
		{
			if (WeakPage.IsValid())
			{
				if (bBack)
				{
					Back();
				}
				else
				{
					Step(Turn);
				}
			}
			return FReply::Handled();
		})
		[
			Hint
		];
}

TSharedRef<SWidget> SBCPage::Tabs(const TArray<FString>& Names, int32 Now, TFunction<void(int32)> Pick)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 4.f, 0.f)
		[
			Button(FName(*(TEXT("tab") + FString::FromInt(Index))), Words(Names[Index], Index == Now ? EFace::Bold : EFace::Text, 14.f), [Pick, Index]() { Pick(Index); }, true, EBCButton::Line, nullptr, Index == Now)
		];
	}
	return Row;
}

TSharedRef<SScrollBox> SBCPage::Scroll()
{
	// No pulling beyond the ends, and the wheel stays in the list: with two fingers on a trackpad both go on after the fingers have left.
	const TSharedRef<SScrollBox> Made = SNew(SScrollBox)
		.Style(&BCStyle::ListStyle())
		.ScrollBarStyle(&BCStyle::BarStyle())
		.ScrollBarThickness(FVector2f(10.f, 10.f))
		.AllowOverscroll(EAllowOverscroll::No)
		.ConsumeMouseWheel(EConsumeMouseWheel::Always)
		.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
		.NavigationDestination(EDescendantScrollDestination::IntoView);
	Rolls.Add(Made);
	return Made;
}

int32 SBCPage::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Top = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	// Whatever goes on below the edge of a list says so, on every page.
	for (const TWeakPtr<SScrollBox>& Weak : Rolls)
	{
		const TSharedPtr<SScrollBox> List = Weak.Pin();
		if (!List.IsValid() || List->GetScrollOffsetOfEnd() - List->GetScrollOffset() < 6.f)
		{
			continue;
		}
		const FGeometry& Place = List->GetPaintSpaceGeometry();
		const FVector2f Size = BCStyle::V2(Place.GetLocalSize());
		if (Size.X < 60.f || Size.Y < 60.f)
		{
			continue;
		}
		FBCPainter P(Place, OutDrawElements, Top + 1);
		const FVector2f Middle((Size.X - 10.f) * 0.5f, Size.Y - 15.f);
		P.Box(Middle - FVector2f(52.f, 13.f), FVector2f(104.f, 26.f), BCStyle::Red);
		P.Text(TEXT("more"), Middle + FVector2f(-10.f, -11.f), BCStyle::Font(EFace::Bold, 13.f / BCStyle::GetTextScale()), BCStyle::Cream, 0.5f);
		P.Lines({ Middle + FVector2f(20.f, -4.f), Middle + FVector2f(28.f, 4.f), Middle + FVector2f(36.f, -4.f) }, BCStyle::Cream, 2.5f);
		Top = FMath::Max(Top, P.Layer);
	}
	return Top;
}

TSharedRef<SScrollBox> SBCPage::Scroll(FName Of)
{
	const TSharedPtr<SScrollBox> Before = Lists.FindRef(Of);
	const TSharedRef<SScrollBox> Made = Scroll();
	if (Before.IsValid())
	{
		Made->SetScrollOffset(Before->GetScrollOffset());
	}
	Lists.Add(Of, Made);
	return Made;
}

TSharedRef<SWidget> SBCPage::Sheet(float Width, float Height, const FString& Title, const FString& Sub, const TSharedRef<SWidget>& Body, const TSharedRef<SWidget>& Footer, FName PaperName) const
{
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	if (!Title.IsEmpty())
	{
		Column->AddSlot().AutoHeight()
		[
			Words(Title, EFace::Head, 34.f)
		];
		if (!Sub.IsEmpty())
		{
			Column->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
			[
				Words(Sub, EFace::Text, 14.f, BCStyle::Faded, ETextJustify::Left, true)
			];
		}
		Column->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 12.f)
		[
			Rule(true)
		];
	}
	Column->AddSlot().FillHeight(1.f)
	[
		Body
	];
	if (Footer != SNullWidget::NullWidget)
	{
		Column->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			Footer
		];
	}
	// Larger letters get a larger sheet, so that everything still has its place on it. Where the screen is too small for that, the whole sheet is made smaller again:
	// better letters of the size they were than a button that nobody can see.
	const float Grow = FMath::Max(1.f, BCStyle::GetTextScale());
	const TSharedRef<SBCPaper> Paper = SNew(SBCPaper).BorderImage(BCStyle::Brush(PaperName)).Padding(FMargin(62.f, 52.f))
		[
			Column
		];
	Paper->Reader = Owner;
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(BCStyle::Solid()).ColorAndOpacity(FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)))
		]
		+ SOverlay::Slot().Padding(14.f)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).MaxDesiredWidth(Width * Grow).MaxDesiredHeight(Height * Grow).MinDesiredWidth(Width * Grow).MinDesiredHeight(Height * Grow)
				[
					Paper
				]
			]
		];
}

TSharedRef<SBCPage> BCPages::Make(EBCUIPage Page, UBCUISubsystem& Owner)
{
	TSharedPtr<SBCPage> Made = MakeFront(Page, Owner);
	if (!Made.IsValid())
	{
		Made = MakeGame(Page, Owner);
	}
	if (!Made.IsValid())
	{
		Made = MakeSettings(Page, Owner);
	}
	if (!Made.IsValid())
	{
		Made = MakePhoto(Page, Owner);
	}
	if (!Made.IsValid())
	{
		Made = MakeNote(Page, Owner);
	}
	if (!Made.IsValid())
	{
		Made = MakeKeys(Page, Owner);
	}
	if (!Made.IsValid())
	{
		Made = MakeAbout(Page, Owner);
	}
	checkf(Made.IsValid(), TEXT("No page %d"), static_cast<int32>(Page));
	return Made.ToSharedRef();
}
