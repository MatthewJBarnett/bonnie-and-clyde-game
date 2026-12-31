// Photo mode: a camera on a leash. The world goes on, unless the player is alone.

#include "BCUISubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Misc/Paths.h"
#include "SBCPage.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

using namespace BCStyle;

namespace
{
	/** No further than this from the person: it is a camera, not a scout. */
	constexpr double Leash = 900.0;

	class SBCPhotoPage : public SBCPage
	{
	public:
		virtual ~SBCPhotoPage() override
		{
			Finish();
		}

		virtual void Left() override
		{
			Finish();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
			{
				bTurning = true;
				return FReply::Handled().UseHighPrecisionMouseMovement(SharedThis(this));
			}
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton && bTurning)
			{
				bTurning = false;
				return FReply::Handled().ReleaseMouseCapture();
			}
			return FReply::Handled();
		}

		virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			if (bTurning)
			{
				const FVector2f Delta = V2(MouseEvent.GetCursorDelta());
				Yaw += Delta.X * 0.09f * Fov / 60.f;
				Pitch = FMath::Clamp(Pitch - Delta.Y * 0.09f * Fov / 60.f, -80.f, 80.f);
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

		virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			Fov = FMath::Clamp(Fov * FMath::Pow(0.92f, FMath::Clamp(MouseEvent.GetWheelDelta(), -1.f, 1.f)), 12.f, 95.f);
			return FReply::Handled();
		}

		virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			const FKey Key = InKeyEvent.GetKey();
			static const TSet<FKey> Moves = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Q, EKeys::E, EKeys::LeftShift, EKeys::Z, EKeys::C, EKeys::I, EKeys::J, EKeys::K, EKeys::L, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder };
			if (Moves.Contains(Key))
			{
				Held.Add(Key);
				return FReply::Handled();
			}
			if (InKeyEvent.IsRepeat())
			{
				return FReply::Handled();
			}
			if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
			{
				Shoot();
				return FReply::Handled();
			}
			if (Key == EKeys::Tab || Key == EKeys::H || Key == EKeys::Gamepad_FaceButton_Top)
			{
				bNotes = !bNotes;
				return FReply::Handled();
			}
			if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) { Row = (Row + 6) % 7; return FReply::Handled(); }
			if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) { Row = (Row + 1) % 7; return FReply::Handled(); }
			if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) { Adjust(-1); return FReply::Handled(); }
			if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) { Adjust(1); return FReply::Handled(); }
			static const TSet<FKey> Sticks = { EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right,
				EKeys::Gamepad_RightStick_Up, EKeys::Gamepad_RightStick_Down, EKeys::Gamepad_RightStick_Left, EKeys::Gamepad_RightStick_Right };
			return Sticks.Contains(Key) ? FReply::Handled() : SBCPage::OnKeyDown(MyGeometry, InKeyEvent);
		}

		virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			return Held.Remove(InKeyEvent.GetKey()) > 0 ? FReply::Handled() : FReply::Unhandled();
		}

		virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override
		{
			const FKey Key = InAnalogInputEvent.GetKey();
			const float Value = FMath::Abs(InAnalogInputEvent.GetAnalogValue()) < 0.16f ? 0.f : InAnalogInputEvent.GetAnalogValue();
			if (Key == EKeys::Gamepad_LeftX) { Stick.X = Value; }
			else if (Key == EKeys::Gamepad_LeftY) { Stick.Y = Value; }
			else if (Key == EKeys::Gamepad_RightX) { Look.X = Value; }
			else if (Key == EKeys::Gamepad_RightY) { Look.Y = Value; }
			else if (Key == EKeys::Gamepad_LeftTriggerAxis) { Lift.X = Value; }
			else if (Key == EKeys::Gamepad_RightTriggerAxis) { Lift.Y = Value; }
			else { return FReply::Unhandled(); }
			return FReply::Handled();
		}

		virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override
		{
			Held.Reset();
			Stick = Look = Lift = FVector2f::ZeroVector;
			SBCPage::OnFocusLost(InFocusEvent);
		}

	protected:
		virtual void Prepare() override
		{
			APlayerController* Controller = UI()->GetController();
			UWorld* World = UI()->GetPlayWorld();
			const APawn* Person = UI()->GetPerson();
			if (!Controller || !World || !Person)
			{
				return;
			}
			FVector Place;
			FRotator View;
			Controller->GetPlayerViewPoint(Place, View);
			if (FVector::Dist(Place, Person->GetActorLocation()) > Leash)
			{
				Place = Person->GetActorLocation() + FVector(0.0, 0.0, 60.0);
			}
			Yaw = static_cast<float>(View.Yaw);
			Pitch = static_cast<float>(View.Pitch);

			// Only on this machine: nobody else sees or hears it.
			FActorSpawnParameters Spawn;
			Spawn.ObjectFlags |= RF_Transient;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACameraActor* Made = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Place, View, Spawn);
			if (!Made)
			{
				return;
			}
			Made->GetCameraComponent()->bConstrainAspectRatio = false;
			Camera = Made;
			if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
			{
				Player->SetCameraOverride(Made, 0.f);
			}
			else
			{
				Controller->SetViewTargetWithBlend(Made, 0.f);
			}
			bActive = true;
			UI()->SetPhotoMode(true);
			StartHealth = UI()->GetHud().Health;
			LastTime = FPlatformTime::Seconds();
		}

		virtual void Refresh(float) override
		{
			ACameraActor* Actor = Camera.Get();
			const APawn* Person = UI()->GetPerson();
			const FBCHudData& Hud = UI()->GetHud();
			// Hurt or caught: back to the game at once.
			if (!Actor || !Person || Hud.Health < StartHealth - 0.005f || Hud.Condition != EBCCondition::Able || Hud.Custody != EBCCustody::Free)
			{
				Back();
				return;
			}
			StartHealth = Hud.Health;
			// Real time, because the world may stand still.
			const double Now = FPlatformTime::Seconds();
			const float DeltaTime = static_cast<float>(FMath::Clamp(Now - LastTime, 0.0, 0.05));
			LastTime = Now;

			const auto Down = [this](const FKey& Key) { return Held.Contains(Key) ? 1.f : 0.f; };
			Yaw += (Look.X + Down(EKeys::L) - Down(EKeys::J)) * 80.f * DeltaTime * Fov / 60.f;
			Pitch = FMath::Clamp(Pitch + (Look.Y + Down(EKeys::I) - Down(EKeys::K)) * 60.f * DeltaTime * Fov / 60.f, -80.f, 80.f);
			Roll = FMath::Clamp(Roll + (Down(EKeys::C) + Down(EKeys::Gamepad_RightShoulder) - Down(EKeys::Z) - Down(EKeys::Gamepad_LeftShoulder)) * 25.f * DeltaTime, -45.f, 45.f);

			const FRotator Level(0.0, Yaw, 0.0);
			const FVector Wish = FRotator(Pitch, Yaw, 0.0).Vector() * (Down(EKeys::W) - Down(EKeys::S) + Stick.Y) + FRotationMatrix(Level).GetUnitAxis(EAxis::Y) * (Down(EKeys::D) - Down(EKeys::A) + Stick.X)
				+ FVector::UpVector * (Down(EKeys::E) - Down(EKeys::Q) + Lift.Y - Lift.X);
			const double Speed = Held.Contains(EKeys::LeftShift) ? 520.0 : 210.0;
			FVector Place = Actor->GetActorLocation();
			FVector Goal = Place + Wish.GetClampedToMaxSize(1.0) * Speed * DeltaTime;
			const FVector Middle = Person->GetActorLocation() + FVector(0.0, 0.0, 40.0);
			Goal = Middle + (Goal - Middle).GetClampedToMaxSize(Leash);
			// Walls stop it, so that it cannot look into rooms the person cannot see.
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCPhoto), false, Person);
			if (Person->GetAttachParentActor())
			{
				Query.AddIgnoredActor(Person->GetAttachParentActor());
			}
			FHitResult Hit;
			if (UI()->GetPlayWorld()->SweepSingleByChannel(Hit, Place, Goal, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.f), Query))
			{
				Goal = Hit.bStartPenetrating ? Middle : Hit.Location;
			}
			Actor->SetActorLocationAndRotation(Goal, FRotator(Pitch, Yaw, Roll));
			ApplyLens(*Actor->GetCameraComponent(), FVector::Dist(Goal, Middle));

			if (Shutter > 0)
			{
				--Shutter;
				if (Shutter == 4)
				{
					// The notes are gone from the screen by now.
					const FString Folder = FPaths::ProjectSavedDir() / TEXT("Photographs");
					IFileManager::Get().MakeDirectory(*Folder, true);
					File = Folder / FString::Printf(TEXT("BC_%s.png"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
					FScreenshotRequest::RequestScreenshot(File, true, false);
				}
				if (Shutter == 0)
				{
					Said = TEXT("Kept in ") + FPaths::ConvertRelativePathToFull(File);
					SaidAt = Now;
				}
			}
		}

		void ApplyLens(UCameraComponent& Lens, double PersonDistance)
		{
			Lens.SetFieldOfView(Fov);
			FPostProcessSettings& Look2 = Lens.PostProcessSettings;
			Lens.PostProcessBlendWeight = 1.f;
			Look2.bOverride_AutoExposureBias = true;
			Look2.AutoExposureBias = Exposure;
			Look2.bOverride_DepthOfFieldFstop = Blur > 0;
			Look2.bOverride_DepthOfFieldFocalDistance = Blur > 0;
			Look2.DepthOfFieldFstop = Blur == 3 ? 1.4f : Blur == 2 ? 2.8f : 5.6f;
			Look2.DepthOfFieldFocalDistance = static_cast<float>(FMath::Max(40.0, Focus > 0.f ? Focus : PersonDistance));
			// Film: as it is, tinted card, newsreel, faded colour
			Look2.bOverride_ColorSaturation = Film > 0;
			Look2.bOverride_ColorGain = Film == 1 || Film == 3;
			Look2.bOverride_ColorContrast = Film > 0;
			Look2.bOverride_FilmGrainIntensity = Film > 0;
			Look2.bOverride_VignetteIntensity = Film > 0;
			Look2.ColorSaturation = FVector4(1.0, 1.0, 1.0, Film == 3 ? 0.55 : 0.0);
			Look2.ColorGain = Film == 1 ? FVector4(1.12, 0.96, 0.74, 1.0) : FVector4(1.05, 1.0, 0.90, 1.0);
			Look2.ColorContrast = FVector4(1.0, 1.0, 1.0, Film == 2 ? 1.25 : 1.06);
			Look2.FilmGrainIntensity = Film == 2 ? 0.8f : 0.4f;
			Look2.VignetteIntensity = Film == 2 ? 0.8f : 0.55f;
		}

		void Adjust(int32 Direction)
		{
			switch (Row)
			{
			case 0: Fov = FMath::Clamp(Fov - Direction * 4.f, 12.f, 95.f); break;
			case 1: Blur = (Blur + 4 + Direction) % 4; break;
			case 2: Focus = FMath::Clamp((Focus <= 0.f ? 200.f : Focus) * (Direction > 0 ? 1.2f : 1.f / 1.2f), 40.f, 20000.f); break;
			case 3: Exposure = FMath::Clamp(Exposure + Direction * 0.25f, -3.f, 3.f); break;
			case 4: Film = (Film + 4 + Direction) % 4; break;
			case 5: Frame = (Frame + 3 + Direction) % 3; break;
			default: Roll = 0.f; Focus = 0.f; Exposure = 0.f; break;
			}
			UI()->PlaySound(TEXT("ui_hover"));
		}

		FString Describe(int32 Index) const
		{
			static const TCHAR* Blurs[] = { TEXT("everything sharp"), TEXT("a little"), TEXT("soft"), TEXT("very soft") };
			static const TCHAR* Films[] = { TEXT("as it is"), TEXT("brown card"), TEXT("newsreel"), TEXT("faded") };
			static const TCHAR* Frames[] = { TEXT("none"), TEXT("snapshot"), TEXT("wide") };
			switch (Index)
			{
			case 0: return FString::Printf(TEXT("Lens  %d mm"), FMath::RoundToInt32(18.f / FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f))));
			case 1: return FString::Printf(TEXT("Background  %s"), Blurs[Blur]);
			case 2: return Focus > 0.f ? FString::Printf(TEXT("Sharp at  %.1f ft"), Focus / 30.48f) : FString(TEXT("Sharp at  yourself"));
			case 3: return FString::Printf(TEXT("Light  %+.2f"), Exposure);
			case 4: return FString::Printf(TEXT("Film  %s"), Films[Film]);
			case 5: return FString::Printf(TEXT("Frame  %s"), Frames[Frame]);
			default: return TEXT("Straighten everything");
			}
		}

		void Shoot()
		{
			if (Shutter == 0)
			{
				Shutter = 6;
				UI()->PlaySound(TEXT("camera"));
			}
		}

		void Finish()
		{
			// Once: this also runs when the page is destroyed, and by then another one may have the camera.
			if (!bActive)
			{
				return;
			}
			bActive = false;
			ACameraActor* Actor = Camera.Get();
			Camera.Reset();
			if (UBCUISubsystem* System = UI())
			{
				System->SetPhotoMode(false);
				APlayerController* Controller = System->GetController();
				if (Actor && Controller)
				{
					if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
					{
						Player->SetCameraOverride(nullptr, 0.f);
					}
					else
					{
						Controller->SetViewTargetWithBlend(Controller->GetPawn(), 0.f);
					}
				}
			}
			if (Actor)
			{
				Actor->Destroy();
			}
		}

		EVisibility NotesVisibility() const
		{
			return bNotes && Shutter == 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		}

		FOptionalSize BorderSize(bool bSide) const
		{
			const FVector2f Size = V2(GetTickSpaceGeometry().GetLocalSize());
			if (Frame == 1)
			{
				// A print from a folding camera: 116 film, cream edge
				const float High = Size.Y * 0.90f;
				return bSide ? FMath::Max(0.f, (Size.X - High * 1.62f) * 0.5f) : Size.Y * 0.05f;
			}
			return Frame == 2 && !bSide ? FMath::Max(0.f, (Size.Y - Size.X / 2.39f) * 0.5f) : 0.f;
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedRef<SVerticalBox> Notes = SNew(SVerticalBox);
			for (int32 Index = 0; Index < 7; ++Index)
			{
				Notes->AddSlot().AutoHeight()
				[
					LiveWords([this, WeakPage = AsWeak(), Index]() { return WeakPage.IsValid() ? (Index == Row ? TEXT("\u261e ") : TEXT("     ")) + Describe(Index) : FString(); }, EFace::Text, 15.f, Cream)
				];
			}
			Notes->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
			[
				Words(UI()->IsGamepad() ? TEXT("Sticks move and turn, triggers go up and down, bumpers tilt. The D-pad changes the lines. A takes the picture, Y hides this, B goes back.")
					: TEXT("W A S D, Q and E move. Hold the right mouse button or press I J K L to turn, use the wheel to zoom, Z and C tilt. Arrow keys change the lines. Enter takes the picture, H hides this, Esc goes back."), EFace::Text, 13.f, Cream, ETextJustify::Left, true)
			];
			Notes->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
			[
				LiveWords([this, WeakPage = AsWeak()]() { return WeakPage.IsValid() && FPlatformTime::Seconds() - SaidAt < 6.0 ? Said : FString(); }, EFace::Bold, 13.f, FLinearColor(0.88f, 0.66f, 0.30f), ETextJustify::Left, true)
			];

			const auto Edge = [this](bool bSide)
			{
				const TSharedRef<SBox> Strip = SNew(SBox)[ SNew(SImage).Image(Solid()).ColorAndOpacity_Lambda([this]() { return Frame == 1 ? FLinearColor(0.80f, 0.74f, 0.60f) : FLinearColor::Black; }) ];
				const TAttribute<FOptionalSize> Size = TAttribute<FOptionalSize>::CreateSP(this, &SBCPhotoPage::BorderSize, bSide);
				if (bSide)
				{
					Strip->SetWidthOverride(Size);
				}
				else
				{
					Strip->SetHeightOverride(Size);
				}
				return Strip;
			};
			return SNew(SOverlay)
				+ SOverlay::Slot().VAlign(VAlign_Top)[ Edge(false) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ Edge(false) ]
				+ SOverlay::Slot().HAlign(HAlign_Left)[ Edge(true) ]
				+ SOverlay::Slot().HAlign(HAlign_Right)[ Edge(true) ]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(44.f)
				[
					SNew(SBox).WidthOverride(430.f)
					[
						SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.72f)).Padding(FMargin(22.f, 18.f)).Visibility(this, &SBCPhotoPage::NotesVisibility)[ Notes ]
					]
				];
		}

	private:
		TWeakObjectPtr<ACameraActor> Camera;
		TSet<FKey> Held;
		FVector2f Stick = FVector2f::ZeroVector;
		FVector2f Look = FVector2f::ZeroVector;
		FVector2f Lift = FVector2f::ZeroVector;
		float Yaw = 0.f;
		float Pitch = 0.f;
		float Roll = 0.f;
		float Fov = 60.f;
		float Exposure = 0.f;
		/** Centimetres; 0 follows the person. */
		float Focus = 0.f;
		int32 Blur = 0;
		int32 Film = 0;
		int32 Frame = 0;
		int32 Row = 0;
		int32 Shutter = 0;
		bool bNotes = true;
		bool bTurning = false;
		bool bActive = false;
		float StartHealth = 1.f;
		double LastTime = 0.0;
		double SaidAt = -100.0;
		FString Said;
		FString File;
	};
}

TSharedPtr<SBCPage> BCPages::MakePhoto(EBCUIPage Page, UBCUISubsystem& Owner)
{
	return Page == EBCUIPage::Photo ? TSharedPtr<SBCPage>(SNew(SBCPhotoPage, Owner, Page)) : nullptr;
}
