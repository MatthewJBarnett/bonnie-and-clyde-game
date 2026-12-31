#include "BCFilmPlayerComponent.h"

#include "Async/Async.h"
#include "BCDarkroom.h"
#include "BCFilmComponent.h"
#include "BCGameFramework.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "BCLog.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FName FilmChoiceId(TEXT("film_choice"));
	/** Negatives on this disk, about half a megabyte each. */
	constexpr int32 MostNegatives = 400;
	/** Frames behind the closed shutter before the picture is taken: the new angle, the depth of field and the powder have to settle. */
	constexpr int32 SettleFrames = 5;
	constexpr double LongestShutter = 0.7;

	/** The oldest go first, and those of other saved games before those of this one. On any thread. */
	void ThinOut(const FString& Folder, const FString& Mine)
	{
		TArray<FString> Found;
		IFileManager::Get().FindFiles(Found, *(Folder / TEXT("*.neg")), true, false);
		if (Found.Num() <= MostNegatives)
		{
			return;
		}
		TArray<TPair<FDateTime, FString>> Files;
		for (const FString& Name : Found)
		{
			const FDateTime Time = IFileManager::Get().GetTimeStamp(*(Folder / Name));
			Files.Emplace(Name.StartsWith(Mine) ? Time + FTimespan::FromDays(36500.0) : Time, Name);
		}
		Files.Sort([](const TPair<FDateTime, FString>& A, const TPair<FDateTime, FString>& B) { return A.Key < B.Key; });
		for (int32 Index = 0; Index < Files.Num() - MostNegatives; ++Index)
		{
			IFileManager::Get().Delete(*(Folder / Files[Index].Value), false, true, true);
		}
	}

	bool WriteNegative(const BCDarkroom::FNegative& Negative, const FString& File)
	{
		TArray<FColor> Pixels;
		Pixels.SetNumUninitialized(Negative.Grey.Num());
		for (int32 Index = 0; Index < Pixels.Num(); ++Index)
		{
			const uint8 Value = Negative.Grey[Index];
			Pixels[Index] = FColor(Value, Value, Value, 255);
		}
		TArray64<uint8> Packed;
		return FImageUtils::CompressImage(Packed, TEXT("jpg"), FImageView(Pixels.GetData(), Negative.Wide, Negative.High, EGammaSpace::sRGB), 93) && FFileHelper::SaveArrayToFile(Packed, *File);
	}

	BCDarkroom::FNegative ReadNegative(const FString& File)
	{
		BCDarkroom::FNegative Out;
		TArray<uint8> Packed;
		FImage Image;
		if (!FFileHelper::LoadFileToArray(Packed, *File, FILEREAD_Silent) || !FImageUtils::DecompressImage(Packed.GetData(), Packed.Num(), Image) || Image.SizeX > 4096 || Image.SizeY > 4096)
		{
			return Out;
		}
		Image.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		const TArrayView64<FColor> Pixels = Image.AsBGRA8();
		Out.Wide = Image.SizeX;
		Out.High = Image.SizeY;
		Out.Grey.SetNumUninitialized(Out.Wide * Out.High);
		for (int32 Index = 0; Index < Out.Grey.Num(); ++Index)
		{
			Out.Grey[Index] = Pixels[Index].G;
		}
		return Out;
	}

	/** Name of a file of this saved game. The stamp comes from the server: letters and digits only, or there is no file. */
	FString NegativeFile(const UBCFilmComponent* Film, int32 Print)
	{
		const FString Folder = Film ? Film->GetFolder() : FString();
		return Folder.IsEmpty() ? Folder : Folder / FString::Printf(TEXT("%s_%d.neg"), *Film->GetStamp(), Print);
	}
}

/** A photograph held up to the light, as large as the screen allows, and what one can make out on it. */
class SBCFilmSheet : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBCFilmSheet) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UBCFilmPlayerComponent* InOwner)
	{
		Owner = InOwner;
		Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
		ChildSlot
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.006f, 0.005f, 0.004f, 0.93f)).Padding(FMargin(40.f, 34.f, 40.f, 24.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[ SAssignNew(Image, SImage).Image(&Brush) ]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 18.f, 0.f, 0.f)
				[
					SAssignNew(Words, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Italic", 17)).ColorAndOpacity(FLinearColor(0.78f, 0.71f, 0.58f)).WrapTextAt(1100.f).Justification(ETextJustify::Center)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 0.f)
				[
					SAssignNew(Keys, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FLinearColor(0.42f, 0.38f, 0.31f))
				]
			]
		];
	}

	void SetWords(const FString& Text, const FString& Below)
	{
		Words->SetText(FText::FromString(Text));
		Keys->SetText(FText::FromString(Below));
	}

	/** Null while it is being printed, and when there is none. */
	void SetPicture(UTexture2D* Texture)
	{
		Brush.SetResourceObject(Texture);
		Brush.DrawAs = Texture ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
		Brush.ImageSize = Texture ? FVector2D(Texture->GetSizeX(), Texture->GetSizeY()) : FVector2D(1.0, 1.0);
		Image->SetImage(&Brush);
		Image->Invalidate(EInvalidateWidgetReason::Layout);
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		UBCFilmPlayerComponent* Hands = Owner.Get();
		const FKey Key = InKeyEvent.GetKey();
		if (!Hands || InKeyEvent.IsRepeat())
		{
			return FReply::Handled();
		}
		if (Key == EKeys::F || Key == EKeys::Gamepad_FaceButton_Top)
		{
			Hands->SaveCopy();
		}
		else if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
		{
			Hands->CloseSheet();
		}
		else if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left)
		{
			Hands->Turn(-1);
		}
		else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::E || Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			Hands->Turn(1);
		}
		// Whoever looks at a picture does not walk.
		return FReply::Handled();
	}

private:
	TWeakObjectPtr<UBCFilmPlayerComponent> Owner;
	FSlateBrush Brush;
	TSharedPtr<SImage> Image;
	TSharedPtr<STextBlock> Words;
	TSharedPtr<STextBlock> Keys;
};

UBCFilmPlayerComponent::UBCFilmPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// The pocket page stops the world of somebody who plays alone. The picture must go away all the same.
	PrimaryComponentTick.bTickEvenWhenPaused = true;
	SetIsReplicatedByDefault(true);
}

void UBCFilmPlayerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCFilmPlayerComponent, Choice, Params);
}

APlayerController* UBCFilmPlayerComponent::GetLocal() const
{
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

const UBCFilmComponent* UBCFilmPlayerComponent::GetFilm() const
{
	return UBCFilmComponent::Find(this);
}

void UBCFilmPlayerComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	OpenShutter();
	CloseSheet();
	Waiting.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- the choice

void UBCFilmPlayerComponent::OpenChoice(FName Item, const TArray<FName>& Ids, const TArray<FString>& Labels)
{
	Choice.Item = Ids.IsEmpty() ? FName() : Item;
	Choice.Ids = Ids;
	Choice.Labels = Labels;
	++Choice.Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCFilmPlayerComponent, Choice, this);
	OnRep_Choice();
}

void UBCFilmPlayerComponent::OnRep_Choice()
{
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(GetLocal());
	if (!Screen)
	{
		return;
	}
	if (!Choice.Item.IsNone() && Screen->GetPage() != EBCUIPage::Choice)
	{
		Screen->OpenPage(EBCUIPage::Choice);
		bPageOpen = true;
	}
	else if (Choice.Item.IsNone() && bPageOpen)
	{
		bPageOpen = false;
		Screen->ClosePage(EBCUIPage::Choice);
	}
}

void UBCFilmPlayerComponent::ServerChoose_Implementation(uint8 Serial, FName Option)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ABCPlayerState* Player = Controller ? Controller->GetPlayerState<ABCPlayerState>() : nullptr;
	if (Serial != Choice.Serial || Choice.Item.IsNone() || Time - LastAsked < 0.2)
	{
		return;
	}
	LastAsked = Time;
	const FName Item = Choice.Item;
	const bool bOffered = Choice.Ids.Contains(Option);
	OpenChoice(NAME_None, TArray<FName>(), TArray<FString>());
	UBCFilmComponent* Film = UBCFilmComponent::Find(this);
	if (bOffered && Film && Player)
	{
		Film->Choose(Player, Item, Option);
	}
}

bool UBCFilmPlayerComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	if (!Player || Player != GetLocal() || Choice.Item.IsNone())
	{
		return false;
	}
	const UBCFilmComponent* Film = GetFilm();
	Out.Id = FilmChoiceId;
	Out.Question = Film ? Film->Describe(Choice.Item) : FString();
	Out.Options = Choice.Labels;
	Out.Revision = Choice.Serial;
	return true;
}

bool UBCFilmPlayerComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (Player && Player == GetLocal() && Action == TEXT("screen.close"))
	{
		// The photograph has the keys as a rule. This is for the time when it has lost them.
		const bool bOpen = Sheet.IsValid();
		CloseSheet();
		return bOpen;
	}
	if (!Player || Player != GetLocal() || Id != FilmChoiceId || (Action != TEXT("choice.pick") && Action != TEXT("choice.leave")))
	{
		return false;
	}
	ServerChoose(Choice.Serial, Action == TEXT("choice.pick") && Choice.Ids.IsValidIndex(Amount) ? Choice.Ids[Amount] : FName(TEXT("back")));
	return true;
}

void UBCFilmPlayerComponent::GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const
{
	const UBCFilmComponent* Film = GetFilm();
	const IBCWalletInterface* Wallet = Player && Player == GetLocal() ? IBCWalletInterface::Get(Player->PlayerState) : nullptr;
	if (!Film || !Wallet)
	{
		return;
	}
	for (const FBCItemStack& Stack : Wallet->GetItems())
	{
		if (BCFilm::NumberOf(Stack.Item) == INDEX_NONE || !Film->IsFilm(Stack.Item))
		{
			continue;
		}
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = Stack.Item;
		Entry.Kind = EBCUIJournalKind::Paper;
		Entry.State = EBCUIJournalState::Done;
		const FName Base = BCFilm::BaseOf(Stack.Item);
		Entry.Title = Base == UBCFilmComponent::FilmItem ? TEXT("A roll of film") : Base == UBCFilmComponent::NegativeItem ? TEXT("Negatives") : TEXT("A photograph");
		Entry.Body = Film->Describe(Stack.Item);
	}
}

// ---------------------------------------------------------------- the shutter

void UBCFilmPlayerComponent::Capture(float Focus, bool bFlash)
{
	APlayerController* Controller = GetLocal();
	UWorld* World = GetWorld();
	if (!Controller || !World || !World->GetGameViewport() || bClosed || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	bClosed = true;
	bAskedScreen = false;
	ClosedFrames = 0;
	ClosedAt = FPlatformTime::Seconds();
	++Exposure;
	Latent.Reset();
	LatentPrint = 0;
	// The threads that pack and unpack pictures may use this module, but not load it.
	FModuleManager::Get().LoadModule(TEXT("ImageWrapper"));

	if (!Glass)
	{
		Glass = NewObject<UPostProcessComponent>(GetOwner());
		Glass->bUnbound = true;
		Glass->Priority = 5000.f;
		Glass->BlendWeight = 1.f;
		Glass->RegisterComponent();
	}
	// The lens of a folding camera, 105 mm for this film: f/8, and wide open by flash. What lies before and behind the distance on the ring is as soft as it would be.
	FPostProcessSettings& Lens = Glass->Settings;
	Lens = FPostProcessSettings();
	Lens.bOverride_DepthOfFieldFstop = true;
	Lens.DepthOfFieldFstop = bFlash ? 6.3f : 8.f;
	Lens.bOverride_DepthOfFieldFocalDistance = true;
	Lens.DepthOfFieldFocalDistance = FMath::Clamp(Focus, 0.7f, 50.f) * 100.f;
	Lens.bOverride_DepthOfFieldSensorWidth = true;
	Lens.DepthOfFieldSensorWidth = 2.f * 105.f * FMath::Tan(FMath::DegreesToRadians(ShutterView * 0.5f));
	// Grain and dark corners belong to the paper, not to the light.
	Lens.bOverride_FilmGrainIntensity = true;
	Lens.FilmGrainIntensity = 0.f;
	Lens.bOverride_VignetteIntensity = true;
	Lens.VignetteIntensity = 0.f;
	Lens.bOverride_SceneFringeIntensity = true;
	Lens.SceneFringeIntensity = 0.f;
	Glass->bEnabled = true;

	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Controller->PlayerState);
	if (bFlash && Person)
	{
		// The same powder as in ABCPhotoGame, burnt here at once: the one that everybody sees comes when the server has heard of it.
		Powder = NewObject<UPointLightComponent>(GetOwner());
		Powder->SetMobility(EComponentMobility::Movable);
		Powder->SetUsingAbsoluteLocation(true);
		Powder->RegisterComponent();
		Powder->SetWorldLocation(Person->GetActorLocation() + Person->GetActorForwardVector() * 30.0 + FVector(0.0, 0.0, 110.0));
		Powder->SetIntensityUnits(ELightUnits::Candelas);
		Powder->SetIntensity(60000.f);
		Powder->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
		Powder->SetAttenuationRadius(3000.f);
		Powder->SetSourceRadius(12.f);
		// Eyes get used to the dark, film does not: exposed for the light that falls where the lens is focused.
		const float Lux = 60000.f / FMath::Square(FMath::Clamp(Focus, 1.2f, 9.f));
		Lens.bOverride_AutoExposureMethod = true;
		Lens.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
		Lens.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Lens.AutoExposureApplyPhysicalCameraExposure = false;
		Lens.bOverride_AutoExposureBias = true;
		Lens.AutoExposureBias = -FMath::Log2(Lux / 2.5f);
	}
	// Whoever takes the picture is not in it, on this screen and for these frames.
	if (Person)
	{
		TArray<AActor*> Mine;
		Person->GetAttachedActors(Mine, true, true);
		Mine.Add(const_cast<APawn*>(Person));
		for (AActor* One : Mine)
		{
			if (One && !Controller->HiddenActors.Contains(One))
			{
				Controller->HiddenActors.Add(One);
				Hidden.Add(One);
			}
		}
	}
	// Bound only now: while anybody listens, the engine writes no screenshots of its own, and photo mode wants them.
	ScreenHandle = UGameViewportClient::OnScreenshotCaptured().AddUObject(this, &UBCFilmPlayerComponent::OnScreen);
}

void UBCFilmPlayerComponent::TickShutter()
{
	if (!bClosed)
	{
		return;
	}
	const APlayerController* Controller = GetLocal();
	if (!Controller || FPlatformTime::Seconds() > ClosedAt + LongestShutter)
	{
		OpenShutter();
		return;
	}
	if (Controller->PlayerCameraManager)
	{
		// The last picture of a roll ends the game with the camera at once. The angle stays until this one is taken.
		Controller->PlayerCameraManager->SetFOV(ShutterView);
	}
	if (++ClosedFrames == SettleFrames && !bAskedScreen)
	{
		bAskedScreen = true;
		FScreenshotRequest::RequestScreenshot(TEXT("BCFilm.png"), false, false);
	}
}

void UBCFilmPlayerComponent::OpenShutter()
{
	if (!bClosed)
	{
		return;
	}
	bClosed = false;
	UGameViewportClient::OnScreenshotCaptured().Remove(ScreenHandle);
	ScreenHandle.Reset();
	if (Glass)
	{
		Glass->bEnabled = false;
	}
	if (Powder)
	{
		Powder->DestroyComponent();
		Powder = nullptr;
	}
	if (APlayerController* Controller = Cast<APlayerController>(GetOwner()))
	{
		for (const TWeakObjectPtr<AActor>& One : Hidden)
		{
			Controller->HiddenActors.Remove(One.Get());
		}
		if (Controller->PlayerCameraManager)
		{
			// Whoever is still looking through the finder gets its angle back in the same frame, from the game with the camera.
			Controller->PlayerCameraManager->UnlockFOV();
		}
	}
	Hidden.Reset();
}

void UBCFilmPlayerComponent::OnScreen(int32 ScreenWide, int32 ScreenHigh, const TArray<FColor>& Colours)
{
	if (!bClosed || !bAskedScreen)
	{
		return;
	}
	const int32 Number = Exposure;
	const TWeakObjectPtr<UBCFilmPlayerComponent> Weak(this);
	Async(EAsyncExecution::ThreadPool, [Weak, Number, ScreenWide, ScreenHigh, Screen = Colours]()
	{
		const TSharedRef<BCDarkroom::FNegative> Negative = MakeShared<BCDarkroom::FNegative>(BCDarkroom::Expose(Screen, ScreenWide, ScreenHigh));
		AsyncTask(ENamedThreads::GameThread, [Weak, Number, Negative]()
		{
			UBCFilmPlayerComponent* Hands = Weak.Get();
			if (Hands && Hands->Exposure == Number && Negative->IsValid())
			{
				Hands->Latent = Negative;
				Hands->Store();
			}
		});
	});
	OpenShutter();
}

void UBCFilmPlayerComponent::Keep(int32 Roll, int32 Frame)
{
	LatentPrint = Roll * 10 + Frame;
	Store();
}

void UBCFilmPlayerComponent::Store()
{
	const UBCFilmComponent* Film = GetFilm();
	const FString File = NegativeFile(Film, LatentPrint);
	if (!Latent.IsValid() || LatentPrint <= 0 || File.IsEmpty())
	{
		return;
	}
	const TSharedRef<BCDarkroom::FNegative> Negative = Latent.ToSharedRef();
	const int32 Print = LatentPrint;
	Latent.Reset();
	LatentPrint = 0;
	const TWeakObjectPtr<UBCFilmPlayerComponent> Weak(this);
	Async(EAsyncExecution::ThreadPool, [Weak, Negative, File, Print, Folder = Film->GetFolder(), Stamp = Film->GetStamp()]()
	{
		if (!WriteNegative(*Negative, File))
		{
			UE_LOG(LogBCMinigames, Warning, TEXT("The negative %s could not be written"), *File);
		}
		ThinOut(Folder, Stamp);
		AsyncTask(ENamedThreads::GameThread, [Weak, Print, Small = BCDarkroom::Shrink(*Negative)]()
		{
			if (UBCFilmPlayerComponent* Hands = Weak.Get())
			{
				FParcel& Parcel = Hands->Sending.AddDefaulted_GetRef();
				Parcel.Print = Print;
				Parcel.Bytes = Small;
			}
		});
	});
}

// ---------------------------------------------------------------- the small one, for friends

void UBCFilmPlayerComponent::TickParcels()
{
	const double Time = FPlatformTime::Seconds();
	if (Sending.IsEmpty() || Time < NextPart)
	{
		return;
	}
	// Ten kilobytes a second, and only while there is something to send. Up when this machine took the picture, down when the server passes one on.
	NextPart = Time + 0.1;
	FParcel& Parcel = Sending[0];
	const bool bWhole = Parcel.Bytes.Num() == BCDarkroom::SmallBytes;
	if (bWhole)
	{
		const TArray<uint8> Bytes(Parcel.Bytes.GetData() + Parcel.Next * PartBytes, PartBytes);
		if (GetOwner()->HasAuthority() && !GetLocal())
		{
			ClientPart(Parcel.Print, static_cast<uint8>(Parcel.Next), Bytes);
		}
		else
		{
			ServerPart(Parcel.Print, static_cast<uint8>(Parcel.Next), Bytes);
		}
	}
	if (!bWhole || ++Parcel.Next >= Parts)
	{
		Sending.RemoveAt(0);
	}
}

void UBCFilmPlayerComponent::ServerPart_Implementation(int32 Print, uint8 Part, const TArray<uint8>& Bytes)
{
	UBCFilmComponent* Film = UBCFilmComponent::Find(this);
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const ABCPlayerState* Player = Controller ? Controller->GetPlayerState<ABCPlayerState>() : nullptr;
	if (!Film || !Player || Bytes.Num() != PartBytes || Part >= Parts || (Part > 0 && (Receiving.Print != Print || Receiving.Next != Part)))
	{
		Receiving = FParcel();
		return;
	}
	if (Part == 0)
	{
		// Only a picture this very player has taken, and each only once.
		Receiving = FParcel();
		if (!Film->MayStore(Player, Print))
		{
			return;
		}
		Receiving.Print = Print;
	}
	Receiving.Bytes.Append(Bytes);
	if (++Receiving.Next == Parts)
	{
		Film->StoreSmall(Player, Print, Receiving.Bytes);
		Receiving = FParcel();
	}
}

void UBCFilmPlayerComponent::ServerWant_Implementation(int32 Print)
{
	const UBCFilmComponent* Film = UBCFilmComponent::Find(this);
	const double Time = FPlatformTime::Seconds();
	const bool bAllowed = Film && Time >= NextWant && Sending.Num() < 24 && !Sending.ContainsByPredicate([Print](const FParcel& One) { return One.Print == Print; });
	NextWant = Time + 0.05;
	FParcel Parcel;
	Parcel.Print = Print;
	if (!bAllowed || !Film->FindSmall(Print, Parcel.Bytes))
	{
		ClientPart(Print, 255, TArray<uint8>());
		return;
	}
	Sending.Add(MoveTemp(Parcel));
}

void UBCFilmPlayerComponent::ClientPart_Implementation(int32 Print, uint8 Part, const TArray<uint8>& Bytes)
{
	TArray<uint8> Whole;
	if (Part != 255)
	{
		if (Bytes.Num() != PartBytes || Part >= Parts || (Part > 0 && (Receiving.Print != Print || Receiving.Next != Part)))
		{
			return;
		}
		if (Part == 0)
		{
			Receiving = FParcel();
			Receiving.Print = Print;
		}
		Receiving.Bytes.Append(Bytes);
		if (++Receiving.Next < Parts)
		{
			return;
		}
		Whole = MoveTemp(Receiving.Bytes);
		Receiving = FParcel();
		while (Received.Num() >= 64 && !Received.Contains(Print))
		{
			// The lowest number is the oldest. The host still has it, and sends it again.
			int32 Oldest = MAX_int32;
			for (const TPair<int32, TArray<uint8>>& Pair : Received)
			{
				Oldest = FMath::Min(Oldest, Pair.Key);
			}
			Received.Remove(Oldest);
		}
		Received.Add(Print, Whole);
	}
	Asked.Remove(Print);
	const TArray<FWish> Before = MoveTemp(Waiting);
	Waiting.Reset();
	for (const FWish& Wish : Before)
	{
		if (Wish.Print != Print)
		{
			Waiting.Add(Wish);
		}
		else if (Whole.IsEmpty())
		{
			Wish.Done(nullptr);
		}
		else
		{
			MakePrint(Wish, FString(), Whole);
		}
	}
}

// ---------------------------------------------------------------- making prints

bool UBCFilmPlayerComponent::Want(int32 Print, int32 Smaller, TFunction<void(UTexture2D*)> Done)
{
	const UBCFilmComponent* Film = GetFilm();
	const FBCFilmRoll* Roll = Film ? Film->FindRoll(Print / 10) : nullptr;
	if (!Roll || !Roll->bDeveloped || !GetLocal())
	{
		return false;
	}
	FWish Wish;
	Wish.Print = Print;
	Wish.Smaller = Smaller;
	Wish.Done = MoveTemp(Done);
	const FString File = NegativeFile(Film, Print);
	TArray<uint8> Small;
	if (!File.IsEmpty() && IFileManager::Get().FileExists(*File))
	{
		MakePrint(Wish, File, Small);
	}
	else if (const TArray<uint8>* Mine = Received.Find(Print))
	{
		MakePrint(Wish, FString(), *Mine);
	}
	else if (GetOwner()->HasAuthority())
	{
		// The host has them all at hand.
		if (Film->FindSmall(Print, Small))
		{
			MakePrint(Wish, FString(), Small);
		}
		else
		{
			Wish.Done(nullptr);
		}
	}
	else
	{
		Waiting.Add(Wish);
		if (!Asked.Contains(Print))
		{
			Asked.Add(Print);
			ServerWant(Print);
		}
	}
	return true;
}

void UBCFilmPlayerComponent::MakePrint(const FWish& Wish, const FString& File, const TArray<uint8>& Small)
{
	const UBCFilmComponent* Film = GetFilm();
	const FBCFilmRoll* Roll = Film ? Film->FindRoll(Wish.Print / 10) : nullptr;
	const int32 Fog = Roll ? Roll->Fog : 0;
	FModuleManager::Get().LoadModule(TEXT("ImageWrapper"));
	const TWeakObjectPtr<UBCFilmPlayerComponent> Weak(this);
	Async(EAsyncExecution::ThreadPool, [Weak, Wish, File, Small, Fog]()
	{
		const BCDarkroom::FNegative Negative = File.IsEmpty() ? BCDarkroom::Enlarge(Small) : ReadNegative(File);
		// A small picture is small already.
		const int32 Smaller = File.IsEmpty() ? FMath::Max(1, Wish.Smaller - 1) : Wish.Smaller;
		const TSharedRef<BCDarkroom::FPrint> Print = MakeShared<BCDarkroom::FPrint>(BCDarkroom::Print(Negative, Fog, Wish.Print, Smaller));
		AsyncTask(ENamedThreads::GameThread, [Weak, Wish, Print]()
		{
			if (UBCFilmPlayerComponent* Hands = Weak.Get())
			{
				if (Wish.Smaller == 1)
				{
					Hands->LastPrint = Print;
				}
				Wish.Done(Hands->MakeTexture(*Print));
			}
		});
	});
}

UTexture2D* UBCFilmPlayerComponent::MakeTexture(const BCDarkroom::FPrint& Print)
{
	UTexture2D* Texture = Print.IsValid() ? UTexture2D::CreateTransient(Print.Wide, Print.High, PF_B8G8R8A8) : nullptr;
	if (!Texture || !Texture->GetPlatformData() || Texture->GetPlatformData()->Mips.IsEmpty())
	{
		return nullptr;
	}
	FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
	if (void* Target = Mip.BulkData.Lock(LOCK_READ_WRITE))
	{
		FMemory::Memcpy(Target, Print.Pixels.GetData(), static_cast<SIZE_T>(Print.Pixels.Num()) * sizeof(FColor));
	}
	Mip.BulkData.Unlock();
	Texture->UpdateResource();
	return Texture;
}

// ---------------------------------------------------------------- looking at them

void UBCFilmPlayerComponent::ClientLook_Implementation(FName Item)
{
	ClientEnvelope_Implementation({ BCFilm::NumberOf(Item) });
}

void UBCFilmPlayerComponent::ClientEnvelope_Implementation(const TArray<int32>& Prints)
{
	UGameViewportClient* Viewport = GetLocal() && GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || Prints.IsEmpty() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	CloseSheet();
	Deck = Prints;
	DeckAt = 0;
	const TSharedRef<SBCFilmSheet> Widget = SNew(SBCFilmSheet, this);
	Viewport->AddViewportWidgetContent(Widget, 1200);
	Sheet = Widget;
	FocusBefore = FSlateApplication::Get().GetKeyboardFocusedWidget();
	FSlateApplication::Get().SetKeyboardFocus(Widget);
	bMouseWasDown = true;
	ShowCard();
}

void UBCFilmPlayerComponent::ShowCard()
{
	if (!Sheet.IsValid() || !Deck.IsValidIndex(DeckAt))
	{
		return;
	}
	const int32 Print = Deck[DeckAt];
	const UBCFilmComponent* Film = GetFilm();
	Picture = nullptr;
	LastPrint.Reset();
	Sheet->SetPicture(nullptr);
	const FString Count = Deck.Num() > 1 ? FString::Printf(TEXT("%d of %d      "), DeckAt + 1, Deck.Num()) : FString();
	Sheet->SetWords(Film && Film->FindRoll(Print / 10) ? Film->Describe(BCFilm::Numbered(UBCFilmComponent::PrintItem, Print)) : FString(), Count + TEXT("Click or E: next      A: back      F: keep a copy as a file      Esc: put it away"));
	const TWeakObjectPtr<UBCFilmPlayerComponent> Weak(this);
	// The envelope can be here before the news of what is on the roll. Then it is asked again every frame, for a few seconds.
	DeckSince = bDeckWaits ? DeckSince : FPlatformTime::Seconds();
	bDeckWaits = !Want(Print, 1, [Weak, Print](UTexture2D* Texture)
	{
		UBCFilmPlayerComponent* Hands = Weak.Get();
		if (Hands && Texture && Hands->Sheet.IsValid() && Hands->Deck.IsValidIndex(Hands->DeckAt) && Hands->Deck[Hands->DeckAt] == Print)
		{
			Hands->Picture = Texture;
			Hands->Sheet->SetPicture(Texture);
		}
	});
}

void UBCFilmPlayerComponent::Turn(int32 Step)
{
	const int32 Next = DeckAt + Step;
	if (Next >= Deck.Num())
	{
		CloseSheet();
		return;
	}
	if (Next >= 0)
	{
		DeckAt = Next;
		bDeckWaits = false;
		ShowCard();
	}
}

void UBCFilmPlayerComponent::CloseSheet()
{
	bDeckWaits = false;
	Deck.Reset();
	if (Sheet.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Sheet.ToSharedRef());
		}
		Sheet.Reset();
		if (FSlateApplication::IsInitialized())
		{
			// Back to the page that was open, or to the game.
			if (const TSharedPtr<SWidget> Before = FocusBefore.Pin())
			{
				FSlateApplication::Get().SetKeyboardFocus(Before);
			}
			else
			{
				FSlateApplication::Get().SetAllUserFocusToGameViewport();
			}
		}
		FocusBefore.Reset();
	}
	Picture = nullptr;
	LastPrint.Reset();
}

void UBCFilmPlayerComponent::SaveCopy()
{
	const UBCFilmComponent* Film = GetFilm();
	if (!LastPrint.IsValid() || !LastPrint->IsValid() || !Film || !Sheet.IsValid() || !Deck.IsValidIndex(DeckAt))
	{
		return;
	}
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Photographs") / FString::Printf(TEXT("Print_%d_%s.jpg"), Deck[DeckAt], *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))));
	const FString Words = Film->Describe(BCFilm::Numbered(UBCFilmComponent::PrintItem, Deck[DeckAt]));
	const TWeakObjectPtr<UBCFilmPlayerComponent> Weak(this);
	Async(EAsyncExecution::ThreadPool, [Weak, File, Words, Print = LastPrint.ToSharedRef()]()
	{
		TArray64<uint8> Packed;
		const bool bDone = FImageUtils::CompressImage(Packed, TEXT("jpg"), FImageView(Print->Pixels.GetData(), Print->Wide, Print->High, EGammaSpace::sRGB), 95) && FFileHelper::SaveArrayToFile(Packed, *File);
		AsyncTask(ENamedThreads::GameThread, [Weak, File, Words, Print, bDone]()
		{
			UBCFilmPlayerComponent* Hands = Weak.Get();
			if (Hands && Hands->Sheet.IsValid() && Hands->LastPrint == Print)
			{
				Hands->Sheet->SetWords(Words, bDone ? TEXT("Kept in ") + File : FString(TEXT("It couldn't be saved to the disk")));
			}
		});
	});
}

void UBCFilmPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickShutter();
	TickParcels();
	if (!Sheet.IsValid())
	{
		return;
	}
	const APlayerController* Mine = GetLocal();
	const IBCCombatantInterface* Holder = IBCCombatantInterface::Get(Mine ? ToRawPtr(Mine->GetPawn()) : nullptr);
	if (Holder && (Holder->GetCondition() == EBCCondition::Dead || Holder->GetCondition() == EBCCondition::Down))
	{
		UE_LOG(LogBC, Display, TEXT("Film: taken away: the photograph of somebody who was shot."));
		CloseSheet();
		return;
	}
	if (bDeckWaits && FPlatformTime::Seconds() < DeckSince + 6.0)
	{
		ShowCard();
	}
	// Clicks go to whatever holds the mouse, so the button itself is asked.
	const bool bMouse = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPressedMouseButtons().Num() > 0;
	if (bMouse && !bMouseWasDown)
	{
		Turn(1);
	}
	bMouseWasDown = bMouse;
}
