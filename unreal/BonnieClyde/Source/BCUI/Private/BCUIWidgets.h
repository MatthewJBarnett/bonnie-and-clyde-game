#pragma once

#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "CommonUserWidget.h"
#include "Components/Widget.h"
#include "CoreMinimal.h"
#include "Interfaces/BCUIInterface.h"
#include "BCUIWidgets.generated.h"

class SBCFocusBox;
class SBCPage;
class UBCUISubsystem;
class UCommonActivatableWidgetStack;

/** A place in the UMG tree for something drawn with Slate. CommonUI gives it the focus and it passes it on. */
UCLASS()
class UBCSlateHost : public UWidget
{
	GENERATED_BODY()

public:
	void SetContent(const TSharedRef<SWidget>& NewContent);

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SWidget> Content;
	TSharedPtr<SBCFocusBox> Box;
};

/** The instruments. Always there, so that the keys belong to the game when no page is open. */
UCLASS()
class UBCHudWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	explicit UBCHudWidget(const FObjectInitializer& ObjectInitializer);

	void SetOwnerSystem(UBCUISubsystem* InOwner);
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ShowInstruments();

	UPROPERTY(Transient) TObjectPtr<UBCSlateHost> Host;
	TWeakObjectPtr<UBCUISubsystem> Owner;
};

/** Any page. What it shows is an SBCPage. */
UCLASS()
class UBCPageWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	void Setup(UBCUISubsystem* InOwner, EBCUIPage InPage);
	EBCUIPage GetPageKind() const { return Page; }
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
	void ShowPage();

	UPROPERTY(Transient) TObjectPtr<UBCSlateHost> Host;
	TWeakObjectPtr<UBCUISubsystem> Owner;
	TSharedPtr<SBCPage> Content;
	EBCUIPage Page = EBCUIPage::None;
};

/** The whole screen of one player: instruments below, pages above. */
UCLASS()
class UBCRootLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	void Setup(UBCUISubsystem* InOwner);
	UBCPageWidget* PushPage(EBCUIPage Page);
	/** Takes the instruments away and puts them there again. */
	void RenewHud();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> HudStack;
	UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> PageStack;
	TWeakObjectPtr<UBCUISubsystem> Owner;
};
