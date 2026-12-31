#include "BCUIWidgets.h"

#include "BCUISubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/EngineBaseTypes.h"
#include "Input/CommonUIInputTypes.h"
#include "SBCHud.h"
#include "SBCPage.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

// ---------------------------------------------------------------- host

void UBCSlateHost::SetContent(const TSharedRef<SWidget>& NewContent)
{
	Content = NewContent;
	if (Box.IsValid())
	{
		Box->SetContent(NewContent);
	}
}

TSharedRef<SWidget> UBCSlateHost::RebuildWidget()
{
	Box = SNew(SBCFocusBox);
	if (Content.IsValid())
	{
		Box->SetContent(Content.ToSharedRef());
	}
	return Box.ToSharedRef();
}

void UBCSlateHost::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Box.Reset();
}

// ---------------------------------------------------------------- HUD

UBCHudWidget::UBCHudWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bAutoActivate = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

TOptional<FUIInputConfig> UBCHudWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
}

TSharedRef<SWidget> UBCHudWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Host = WidgetTree->ConstructWidget<UBCSlateHost>(UBCSlateHost::StaticClass(), TEXT("Host"));
		WidgetTree->RootWidget = Host;
	}
	ShowInstruments();
	return Super::RebuildWidget();
}

void UBCHudWidget::SetOwnerSystem(UBCUISubsystem* InOwner)
{
	Owner = InOwner;
	// The stack takes its widgets from a pool, and the pool builds them before anybody can say whose they are: RebuildWidget had no owner yet, and it is not
	// called again. Until 31 December 2026 the HUD was an empty box because of that.
	ShowInstruments();
}

void UBCHudWidget::ShowInstruments()
{
	if (Host && Owner.IsValid())
	{
		Host->SetContent(SNew(SBCHud, *Owner.Get()));
	}
}

// ---------------------------------------------------------------- pages

void UBCPageWidget::Setup(UBCUISubsystem* InOwner, EBCUIPage InPage)
{
	// Widgets are used again after a page closed, for any other page.
	Owner = InOwner;
	Page = InPage;
	Content.Reset();
}

TOptional<FUIInputConfig> UBCPageWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

TSharedRef<SWidget> UBCPageWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Host = WidgetTree->ConstructWidget<UBCSlateHost>(UBCSlateHost::StaticClass(), TEXT("Host"));
		WidgetTree->RootWidget = Host;
	}
	ShowPage();
	return Super::RebuildWidget();
}

void UBCPageWidget::ShowPage()
{
	if (Host && Owner.IsValid() && Page != EBCUIPage::None)
	{
		if (!Content.IsValid())
		{
			Content = BCPages::Make(Page, *Owner.Get());
			Host->SetContent(Content.ToSharedRef());
		}
		else
		{
			// Back from a page above: what it shows may have changed.
			Content->Rebuild();
		}
	}
}

void UBCPageWidget::NativeOnActivated()
{
	ShowPage();
	Super::NativeOnActivated();
}

void UBCPageWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	if (Content.IsValid())
	{
		Content->Left();
	}
}

UWidget* UBCPageWidget::NativeGetDesiredFocusTarget() const
{
	return Host;
}

// ---------------------------------------------------------------- layout

void UBCRootLayout::Setup(UBCUISubsystem* InOwner)
{
	Owner = InOwner;
}

TSharedRef<SWidget> UBCRootLayout::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;
		HudStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("HudStack"));
		PageStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("PageStack"));
		for (UCommonActivatableWidgetStack* Stack : { HudStack.Get(), PageStack.Get() })
		{
			// No cross-fade: during one, a gamepad has nothing in focus.
			Stack->SetTransitionDuration(0.f);
			if (UOverlaySlot* Place = Root->AddChildToOverlay(Stack))
			{
				Place->SetHorizontalAlignment(HAlign_Fill);
				Place->SetVerticalAlignment(VAlign_Fill);
			}
		}
	}
	return Super::RebuildWidget();
}

void UBCRootLayout::NativeConstruct()
{
	Super::NativeConstruct();
	if (HudStack && HudStack->GetNumWidgets() == 0)
	{
		HudStack->AddWidget<UBCHudWidget>(UBCHudWidget::StaticClass(), [this](UBCHudWidget& Widget) { Widget.SetOwnerSystem(Owner.Get()); });
	}
}

void UBCRootLayout::RenewHud()
{
	if (HudStack)
	{
		HudStack->ClearWidgets();
		HudStack->AddWidget<UBCHudWidget>(UBCHudWidget::StaticClass(), [this](UBCHudWidget& Widget) { Widget.SetOwnerSystem(Owner.Get()); });
	}
}

UBCPageWidget* UBCRootLayout::PushPage(EBCUIPage Page)
{
	return PageStack ? PageStack->AddWidget<UBCPageWidget>(UBCPageWidget::StaticClass(), [this, Page](UBCPageWidget& Widget) { Widget.Setup(Owner.Get(), Page); }) : nullptr;
}
