#include "BCFilmPlayerComponent.h"

#include "BCFilmComponent.h"
#include "BCGameFramework.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FName FilmChoiceId(TEXT("film_choice"));
	constexpr int32 MostFiles = 600;

	/** The picture and what is written under it. Owns its brush. */
	class SBCFilmSheet : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBCFilmSheet) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, UTexture2D* Picture, const FString& Words)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
			if (Picture)
			{
				Brush.SetResourceObject(Picture);
				Brush.ImageSize = FVector2D(768.0, 512.0);
				Lines->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(26.f, 26.f, 26.f, 14.f)[ SNew(SImage).Image(&Brush) ];
			}
			Lines->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(30.f, Picture ? 0.f : 40.f, 30.f, 34.f)
			[
				SNew(STextBlock).Text(FText::FromString(Words)).Font(FCoreStyle::GetDefaultFontStyle("Italic", 18)).ColorAndOpacity(FLinearColor(0.05f, 0.045f, 0.04f)).WrapTextAt(760.f).Justification(ETextJustify::Center)
			];
			ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).MinDesiredWidth(560.f)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.72f, 0.67f, 0.56f))[ Lines ]
				]
			];
		}

	private:
		FSlateBrush Brush;
	};
}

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
	HideSheet();
	if (Lens)
	{
		Lens->DestroyComponent();
		Lens = nullptr;
	}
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

// ---------------------------------------------------------------- the lens

void UBCFilmPlayerComponent::Capture(const FVector& Eye, const FRotator& View, float Angle)
{
	UWorld* World = GetWorld();
	if (!GetLocal() || !World || !World->Scene)
	{
		return;
	}
	if (!Plate)
	{
		Plate = NewObject<UTextureRenderTarget2D>(this);
		Plate->ClearColor = FLinearColor::Black;
		Plate->InitCustomFormat(Wide, High, PF_B8G8R8A8, false);
		Plate->UpdateResourceImmediate(true);
	}
	if (!Lens)
	{
		Lens = NewObject<USceneCaptureComponent2D>(GetOwner());
		Lens->bCaptureEveryFrame = false;
		Lens->bCaptureOnMovement = false;
		Lens->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		Lens->TextureTarget = Plate;
		Lens->SetUsingAbsoluteLocation(true);
		Lens->SetUsingAbsoluteRotation(true);
		Lens->RegisterComponent();
	}
	Lens->SetWorldLocationAndRotation(Eye, View);
	Lens->FOVAngle = Angle;
	Lens->CaptureScene();
	FTextureRenderTargetResource* Resource = Plate->GameThread_GetRenderTargetResource();
	TArray<FColor> Pixels;
	// Waits for the graphics card once, at the moment of the shutter, when the finder is black anyway.
	if (!Resource || !Resource->ReadPixels(Pixels) || Pixels.Num() != Wide * High)
	{
		return;
	}
	Latent.SetNumUninitialized(Wide * High);
	for (int32 Index = 0; Index < Pixels.Num(); ++Index)
	{
		// Film of the time hardly saw red: lips and brick come out dark, skies white.
		const FColor& One = Pixels[Index];
		Latent[Index] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(0.12f * One.R + 0.5f * One.G + 0.38f * One.B), 0, 255));
	}
	bExposed = true;
}

FString UBCFilmPlayerComponent::FileOf(int32 Print) const
{
	const UBCFilmComponent* Film = GetFilm();
	const FString Stamp = Film ? Film->GetStamp() : FString();
	// The stamp comes from the server: letters and digits only, or it is no name for a file.
	for (const TCHAR Letter : Stamp)
	{
		if (!FChar::IsAlnum(Letter))
		{
			return FString();
		}
	}
	return Stamp.IsEmpty() || Stamp.Len() > 40 ? FString() : FPaths::ProjectSavedDir() / TEXT("Film") / FString::Printf(TEXT("%s_%d.grey"), *Stamp, Print);
}

void UBCFilmPlayerComponent::Keep(int32 Roll, int32 Frame, int32 Score)
{
	const FString File = FileOf(Roll * 10 + Frame);
	if (!bExposed || Latent.Num() != Wide * High || File.IsEmpty())
	{
		return;
	}
	bExposed = false;
	// Out of focus is out of focus: the worse the picture, the wider each point runs.
	for (int32 Pass = 0; Pass < FMath::Clamp((62 - Score) / 12, 0, 4); ++Pass)
	{
		const TArray<uint8> Before = Latent;
		for (int32 Y = 1; Y < High - 1; ++Y)
		{
			for (int32 X = 1; X < Wide - 1; ++X)
			{
				const int32 At = Y * Wide + X;
				Latent[At] = static_cast<uint8>((Before[At] * 4 + Before[At - 1] * 2 + Before[At + 1] * 2 + Before[At - Wide] * 2 + Before[At + Wide] * 2 + Before[At - Wide - 1] + Before[At - Wide + 1] + Before[At + Wide - 1] + Before[At + Wide + 1]) / 16);
			}
		}
	}
	TArray<FString> Old;
	const FString Folder = FPaths::GetPath(File);
	IFileManager::Get().FindFiles(Old, *(Folder / TEXT("*.grey")), true, false);
	if (Old.Num() < MostFiles)
	{
		FFileHelper::SaveArrayToFile(Latent, *File);
	}
}

// ---------------------------------------------------------------- looking at it

void UBCFilmPlayerComponent::ClientLook_Implementation(FName Item)
{
	ShowSheet(Item);
}

void UBCFilmPlayerComponent::ShowSheet(FName Item)
{
	const UBCFilmComponent* Film = GetFilm();
	UGameViewportClient* Viewport = GetLocal() && GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Film || !Viewport)
	{
		return;
	}
	HideSheet();
	Picture = nullptr;
	const int32 Print = BCFilm::NumberOf(Item);
	const FBCFilmRoll* Roll = Film->FindRoll(Print / 10);
	TArray<uint8> Grey;
	const FString File = Roll && BCFilm::BaseOf(Item) == UBCFilmComponent::PrintItem ? FileOf(Print) : FString();
	if (!File.IsEmpty() && FFileHelper::LoadFileToArray(Grey, *File, FILEREAD_Silent) && Grey.Num() == Wide * High)
	{
		Picture = UTexture2D::CreateTransient(Wide, High, PF_B8G8R8A8);
		if (Picture && Picture->GetPlatformData() && Picture->GetPlatformData()->Mips.Num() > 0)
		{
			FTexture2DMipMap& Mip = Picture->GetPlatformData()->Mips[0];
			const float Fog = Roll->Fog / 100.f;
			if (uint8* Pixels = static_cast<uint8*>(Mip.BulkData.Lock(LOCK_READ_WRITE)))
			{
				for (int32 Index = 0; Index < Grey.Num(); ++Index)
				{
					// Paper white, warm black, and a veil where the light got in.
					const float Value = FMath::Lerp(Grey[Index] / 255.f, 0.55f, Fog * 0.85f);
					Pixels[Index * 4 + 0] = static_cast<uint8>(FMath::RoundToInt32(18.f + 178.f * Value));
					Pixels[Index * 4 + 1] = static_cast<uint8>(FMath::RoundToInt32(22.f + 200.f * Value));
					Pixels[Index * 4 + 2] = static_cast<uint8>(FMath::RoundToInt32(27.f + 208.f * Value));
					Pixels[Index * 4 + 3] = 255;
				}
			}
			Mip.BulkData.Unlock();
			Picture->UpdateResource();
		}
	}
	const TSharedRef<SBCFilmSheet> Widget = SNew(SBCFilmSheet, Picture.Get(), Film->Describe(Item));
	Viewport->AddViewportWidgetContent(Widget, 1200);
	Sheet = Widget;
	SheetSince = FPlatformTime::Seconds();
	SheetUntil = SheetSince + 20.0;
}

void UBCFilmPlayerComponent::HideSheet()
{
	if (Sheet.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Sheet.ToSharedRef());
		}
		Sheet.Reset();
	}
}

void UBCFilmPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APlayerController* Controller = Sheet.IsValid() ? GetLocal() : nullptr;
	if (!Controller)
	{
		return;
	}
	const double Time = FPlatformTime::Seconds();
	// The page behind it may keep the keys for itself, so the mouse is asked directly.
	bool bDone = Time > SheetUntil || (Time > SheetSince + 0.35 && FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPressedMouseButtons().Num() > 0);
	for (const FKey& Key : { EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::Escape, EKeys::BackSpace, EKeys::Enter, EKeys::E, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right })
	{
		bDone |= Time > SheetSince + 0.35 && Controller->IsInputKeyDown(Key);
	}
	if (bDone)
	{
		HideSheet();
	}
}
