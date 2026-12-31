// Settings: a table of values, and the keys.

#include "BCGameUserSettings.h"
#include "BCInputSubsystem.h"
#include "BCUISettings.h"
#include "BCUISubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "SBCPage.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"

using namespace BCStyle;

namespace
{
	class SBCSettingsPage : public SBCPage
	{
	public:
		virtual void Left() override
		{
			// A picture nobody confirmed is not kept.
			if (Confirm > 0.f)
			{
				Revert();
			}
		}

		virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			if (Capturing != INDEX_NONE)
			{
				Capture(InKeyEvent.GetKey());
				return FReply::Handled();
			}
			return SBCPage::OnPreviewKeyDown(MyGeometry, InKeyEvent);
		}

		virtual FReply OnPreviewMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			if (Capturing != INDEX_NONE)
			{
				Capture(MouseEvent.GetEffectingButton());
				return FReply::Handled();
			}
			return SBCPage::OnPreviewMouseButtonDown(MyGeometry, MouseEvent);
		}

		virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			if (Capturing != INDEX_NONE)
			{
				Capture(MouseEvent.GetWheelDelta() > 0.f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
				return FReply::Handled();
			}
			return SBCPage::OnMouseWheel(MyGeometry, MouseEvent);
		}

		virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			// Left and right change the value of the line that is marked.
			const FKey Key = InKeyEvent.GetKey();
			const bool bLess = Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
			const bool bMore = Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
			if ((bLess || bMore) && !Marked.IsNone())
			{
				Change(Marked, bMore ? 1 : -1, false);
				return FReply::Handled();
			}
			return SBCPage::OnKeyDown(MyGeometry, InKeyEvent);
		}

	protected:
		virtual void Refresh(float DeltaTime) override
		{
			if (Capturing != INDEX_NONE)
			{
				CaptureTime += DeltaTime;
				if (CaptureTime > 8.f)
				{
					Capturing = INDEX_NONE;
					RebuildLater();
				}
			}
			if (Confirm > 0.f)
			{
				Confirm -= DeltaTime;
				if (Confirm <= 0.f)
				{
					Revert();
					RebuildLater();
				}
			}
		}

		virtual void Step(int32 Direction) override
		{
			const int32 Num = TabNames().Num();
			Tab = (Tab + Num + Direction % Num) % Num;
			Marked = NAME_None;
			Help.Reset();
			List.Reset();
			FocusLater(NAME_None);
			RebuildLater();
		}

		virtual void Back() override
		{
			if (Capturing != INDEX_NONE)
			{
				Capturing = INDEX_NONE;
				RebuildLater();
				return;
			}
			SBCPage::Back();
		}

		static const TArray<FString>& TabNames()
		{
			static const TArray<FString> Names = { TEXT("Most used"), TEXT("Picture"), TEXT("Sound"), TEXT("Controls"), TEXT("Keys"), TEXT("Screen"), TEXT("Reading and seeing") };
			return Names;
		}

		/** What nearly everybody looks for, on the first tab. */
		static const TArray<FName>& MostUsed()
		{
			static const TArray<FName> Keys = { FName(TEXT("input.play")), FName(TEXT("audio.master")), FName(TEXT("camera.sensitivity")), FName(TEXT("text.size")), FName(TEXT("subtitles.on")), FName(TEXT("picture.brightness")) };
			return Keys;
		}

		/** Only where the name is not enough. */
		static FString HelpFor(FName Key)
		{
			static const TMap<FName, FString> Words = {
				{ FName(TEXT("gfx.preset")), TEXT("Is the game slow? Choose a lower one.") }, { FName(TEXT("gfx.scale")), TEXT("Lower is faster.") },
				{ FName(TEXT("access.flash")), TEXT("Turn this down if flashes hurt your eyes.") }, { FName(TEXT("input.aim_assist")), TEXT("Not for the mouse.") }, { FName(TEXT("audio.mono")), TEXT("If you hear with one ear.") } };
			const FString* Found = Words.Find(Key);
			return Found ? *Found : FString();
		}

		void Revert()
		{
			Confirm = 0.f;
			if (UBCGameUserSettings* Graphics = UBCGameUserSettings::Get())
			{
				Graphics->RevertVideoMode();
				Graphics->ApplyResolutionSettings(false);
			}
		}

		/** bRound: the last value is followed by the first, for a mouse that can only press. */
		void Change(FName Key, int32 Direction, bool bRound)
		{
			UBCUISettings* Settings = UBCUISettings::Get();
			const FBCSettingDef* Def = UBCUISettings::FindDef(Key);
			if (!Def)
			{
				return;
			}
			const float Max = Settings->GetMax(*Def);
			const float Old = Settings->GetValue(Key, Def->Default);
			float New = Old + Def->Step * Direction;
			if (bRound && New > Max + 0.01f)
			{
				New = Def->Min;
			}
			New = FMath::Clamp(New, Def->Min, Max);
			if (FMath::IsNearlyEqual(New, Old))
			{
				return;
			}
			Settings->SetValue(Key, New);
			if (Key == TEXT("gfx.window") || Key == TEXT("gfx.size"))
			{
				if (Confirm <= 0.f)
				{
					RebuildLater(); // for the question and its button
				}
				Confirm = 12.f;
			}
			UI()->SettingsChanged();
			UI()->PlaySound(TEXT("ui_hover"));
			// No rebuilding: the lines read their values themselves, and the page would blink.
		}

		void Capture(FKey Key)
		{
			UBCInputSubsystem* Keys = UBCInputSubsystem::Get(UI()->GetController());
			const TArray<FBCInputBinding> Bindings = Keys ? Keys->GetBindings() : TArray<FBCInputBinding>();
			const int32 Index = Capturing;
			Capturing = INDEX_NONE;
			RebuildLater();
			if (!Bindings.IsValidIndex(Index) || Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right)
			{
				return;
			}
			const FBCInputBinding& Binding = Bindings[Index];
			if (Binding.bGamepad && UI()->IsGamepad() && Key == EKeys::LeftMouseButton)
			{
				// CommonUI turns the accept button into a click before anybody else sees it.
				Key = EKeys::Gamepad_FaceButton_Bottom;
			}
			if (Key.IsGamepadKey() != Binding.bGamepad)
			{
				Notice = Binding.bGamepad ? TEXT("Press a gamepad button for this one.") : TEXT("Press a key or a mouse button for this one.");
				UI()->PlaySound(TEXT("ui_error"));
				return;
			}
			const FName Swapped = Keys->SetKey(Binding.Binding, Binding.bGamepad, Key);
			Notice = Swapped.IsNone() ? FString() : FString::Printf(TEXT("That key was already used for: %s. The two have been swapped."), *Name(Swapped));
			UI()->PlaySound(TEXT("ui_click"));
		}

		/** What a key does, in plain words. Without an entry "Fire.Mode" becomes "Fire mode". */
		static FString Name(FName Binding)
		{
			static const TMap<FName, FString> Plain = {
				{ TEXT("Look"), TEXT("Look around") },
				{ TEXT("Menu"), TEXT("Pause and menu") },
				{ TEXT("PhotoMode"), TEXT("Photo mode") },
				{ TEXT("PushToTalk"), TEXT("Talk to your friends (hold)") },
				{ TEXT("Look.Up"), TEXT("Look up") },
				{ TEXT("Look.Down"), TEXT("Look down") },
				{ TEXT("Look.Left"), TEXT("Look left") },
				{ TEXT("Look.Right"), TEXT("Look right") },
				{ TEXT("Ping"), TEXT("Point at something (hold: say something)") },
				{ TEXT("Ping.Mouse"), TEXT("Point at something, with the mouse") },
				{ TEXT("TellUs"), TEXT("Tell us what's wrong") },
				{ TEXT("CameraMode"), TEXT("Change the camera") },
				{ TEXT("SwitchCharacter"), TEXT("Change to your partner") },
				{ TEXT("CoverEars"), TEXT("Cover your ears") },
				{ TEXT("Move"), TEXT("Walk") },
				{ TEXT("Move.Forward"), TEXT("Walk forward") },
				{ TEXT("Move.Back"), TEXT("Walk back") },
				{ TEXT("Move.Left"), TEXT("Walk left") },
				{ TEXT("Move.Right"), TEXT("Walk right") },
				{ TEXT("Walk"), TEXT("Walk slowly") },
				{ TEXT("Sprint"), TEXT("Run") },
				{ TEXT("Jump"), TEXT("Jump or climb") },
				{ TEXT("Cover"), TEXT("Hide behind something") },
				{ TEXT("Interact"), TEXT("Use, talk, get in") },
				{ TEXT("Special"), TEXT("Your character's special skill") },
				{ TEXT("Melee"), TEXT("Hit") },
				{ TEXT("HandsUp"), TEXT("Put your hands up") },
				{ TEXT("OrderPartner"), TEXT("Tell your partner what to do") },
				{ TEXT("Fire"), TEXT("Shoot") },
				{ TEXT("Fire.Key"), TEXT("Shoot, without a mouse") },
				{ TEXT("Aim.Key"), TEXT("Aim, without a mouse") },
				{ TEXT("Holster"), TEXT("Put the gun away (hold: mask)") },
				{ TEXT("ShoulderSwap"), TEXT("Look over the other shoulder") },
				{ TEXT("FireMode"), TEXT("Single shot or automatic") },
				{ TEXT("Weapon1"), TEXT("Take your gun out, put it away") },
				{ TEXT("Weapon2"), TEXT("Second weapon") },
				{ TEXT("Weapon3"), TEXT("Third weapon") },
				{ TEXT("Weapon4"), TEXT("Fourth weapon") },
				{ TEXT("Throttle"), TEXT("Drive forward") },
				{ TEXT("Brake"), TEXT("Brake and reverse") },
				{ TEXT("ExitVehicle"), TEXT("Get out") },
				{ TEXT("ExitVehicle.F"), TEXT("Get out, second key") },
				{ TEXT("EnterVehicle"), TEXT("Get into a car, second key") },
				{ TEXT("ChangeSeat"), TEXT("Change seat") },
				{ TEXT("Handbrake"), TEXT("Handbrake (passenger: help somebody)") },
				{ TEXT("LookBack"), TEXT("Look back (hold)") },
				{ TEXT("RadioNext"), TEXT("Next radio station") },
				{ TEXT("Engine"), TEXT("Engine on or off") },
				{ TEXT("MenuMove"), TEXT("Move") },
				{ TEXT("MenuMove.Up"), TEXT("Up") },
				{ TEXT("MenuMove.Down"), TEXT("Down") },
				{ TEXT("MenuMove.Left"), TEXT("Left") },
				{ TEXT("MenuMove.Right"), TEXT("Right") },
				{ TEXT("MenuAccept"), TEXT("Choose") },
				{ TEXT("MenuBack"), TEXT("Back") },
				{ TEXT("MenuPrevious"), TEXT("Previous page") },
				{ TEXT("MenuNext"), TEXT("Next page") },
				{ TEXT("SkipScene"), TEXT("Skip the scene (hold)") } };
			if (const FString* Found = Plain.Find(Binding))
			{
				return *Found;
			}
			FString Text = FName::NameToDisplayString(Binding.ToString().Replace(TEXT("."), TEXT(" ")), false).ToLower();
			if (Text.Len() > 0)
			{
				Text[0] = FChar::ToUpper(Text[0]);
			}
			return Text;
		}

		/** How far along its bar a value is, 0 to 1. Asked every frame, so that a change needs no new page. */
		static float ShareOf(FName Key)
		{
			const UBCUISettings* Settings = UBCUISettings::Get();
			const FBCSettingDef* Def = UBCUISettings::FindDef(Key);
			const float Max = Settings && Def ? Settings->GetMax(*Def) : 0.f;
			return Def && Max > Def->Min ? FMath::Clamp((Settings->GetValue(Key, Def->Default) - Def->Min) / (Max - Def->Min), 0.f, 1.f) : 0.f;
		}

		static FString ValueOf(FName Key)
		{
			const UBCUISettings* Settings = UBCUISettings::Get();
			const FBCSettingDef* Def = UBCUISettings::FindDef(Key);
			return Settings && Def ? Settings->Describe(*Def) : FString();
		}

		/** The list of this tab. After a rebuild it stays where it was scrolled to. */
		TSharedRef<SScrollBox> KeepScroll()
		{
			const float Offset = List.IsValid() ? List->GetScrollOffset() : 0.f;
			const TSharedRef<SScrollBox> Made = Scroll();
			Made->SetScrollOffset(Offset);
			List = Made;
			return Made;
		}

		TSharedRef<SWidget> BuildValues()
		{
			const TSharedRef<SScrollBox> Lines = KeepScroll();
			for (const FBCSettingDef& Def : UBCUISettings::Defs())
			{
				if (Tab == 0 ? !MostUsed().Contains(FName(Def.Key)) : TabNames()[Tab] != Def.Tab)
				{
					continue;
				}
				const FName Key(Def.Key);
				const FString About = HelpFor(Key);
				const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Def.Label, EFace::Bold, 16.f) ];
				if (!Def.Options && Key != TEXT("gfx.size"))
				{
					Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 14.f, 0.f)
					[
						SNew(SBox).WidthOverride(180.f).HeightOverride(8.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([Key]() { return FMath::Max(0.001f, ShareOf(Key)); }))[ SNew(SImage).Image(Solid()).ColorAndOpacity(FSlateColor(Red)) ]
							+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([Key]() { return FMath::Max(0.001f, 1.f - ShareOf(Key)); }))[ SNew(SImage).Image(Solid()).ColorAndOpacity(FSlateColor(FLinearColor(0.12f, 0.08f, 0.05f, 0.35f))) ]
						]
					];
				}
				Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(230.f)[ LiveWords([Key]() { return TEXT("\u2190  ") + ValueOf(Key) + TEXT("  \u2192"); }, EFace::Bold, 15.f, Ink, ETextJustify::Center) ]
				];
				Lines->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)
				[
					Button(Key, Row, [this, Key]() { Change(Key, 1, true); }, true, EBCButton::Line, [this, Key, About]() { Marked = Key; Help = About; })
				];
				SetFirst(Key);
			}
			return Lines;
		}

		TSharedRef<SWidget> BuildKeys()
		{
			const TSharedRef<SScrollBox> Lines = KeepScroll();
			const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(UI()->GetController());
			const TArray<FBCInputBinding> Bindings = Keys ? Keys->GetBindings() : TArray<FBCInputBinding>();
			if (Capturing != INDEX_NONE)
			{
				// The wheel is a key as well while one is being chosen, not a way to scroll.
				Lines->SetVisibility(EVisibility::HitTestInvisible);
			}
			FName Section;
			for (int32 Index = 0; Index < Bindings.Num(); ++Index)
			{
				const FBCInputBinding& Binding = Bindings[Index];
				if (Binding.bGamepad != bPadKeys)
				{
					continue;
				}
				if (Binding.Context != Section)
				{
					Section = Binding.Context;
					const FString Title = Section == BCInput::ContextFoot ? TEXT("On foot") : Section == BCInput::ContextWeapon ? TEXT("Weapons") : Section == BCInput::ContextVehicle ? TEXT("Driving") : Section == BCInput::ContextMenu ? TEXT("Menus and small games") : TEXT("At all times");
					Lines->AddSlot().Padding(0.f, 10.f, 0.f, 2.f)[ Words(Title, EFace::Head, 19.f, Red) ];
				}
				const FName Key(*FString::Printf(TEXT("key%d"), Index));
				Lines->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)
				[
					Button(Key,
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Name(Binding.Binding) + (Binding.bCanChange ? TEXT("") : TEXT(" (always the same)")), EFace::Text, 15.f, Binding.bCanChange ? Ink : Faded) ]
						+ SHorizontalBox::Slot().AutoWidth()[ Words(Capturing == Index ? FString(TEXT("Press the new key...")) : UBCUISubsystem::GetKeyLabel(Binding.Key), EFace::Bold, 15.f, Capturing == Index ? Red : Ink) ],
						[this, Index]()
						{
							Capturing = Index;
							CaptureTime = 0.f;
							Notice.Reset();
							RebuildLater();
						}, Binding.bCanChange, EBCButton::Line, [this]() { Marked = NAME_None; Help = FString::Printf(TEXT("Click a line, then press the key you want for it. [%s] keeps the old key."), *UI()->GetKeyLabel(BCInput::Menu)); })
				];
				if (Binding.bCanChange)
				{
					SetFirst(Key);
				}
			}
			return Lines;
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const bool bKeys = TabNames()[Tab] == TEXT("Keys");
			const bool bPicture = TabNames()[Tab] == TEXT("Picture");
			const TSharedRef<SVerticalBox> Side = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).MinDesiredHeight(150.f)[ LiveWords([this, WeakPage = AsWeak()]() { return WeakPage.IsValid() ? Help : FString(); }, EFace::Text, 15.f, Ink, ETextJustify::Left, true) ] ];
			if (Confirm > 0.f)
			{
				Side->AddSlot().AutoHeight()[ LiveWords([this, WeakPage = AsWeak()]() { return WeakPage.IsValid() ? FString::Printf(TEXT("Does the picture look right? If you do nothing, the old settings come back in %d seconds."), FMath::CeilToInt32(Confirm)) : FString(); }, EFace::Bold, 15.f, Red, ETextJustify::Left, true) ];
				Side->AddSlot().AutoHeight().Padding(0.f, 8.f)
				[
					TextButton(TEXT("keep"), TEXT("Keep this picture"), [this]()
					{
						Confirm = 0.f;
						if (UBCGameUserSettings* Graphics = UBCGameUserSettings::Get())
						{
							Graphics->ConfirmVideoMode();
							Graphics->SaveSettings();
						}
						RebuildLater();
					})
				];
			}
			if (bPicture)
			{
				// For setting the brightness: a star just above black
				Side->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 6.f)
				[
					SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(FLinearColor::Black).Padding(FMargin(48.f, 22.f))[ Picture(TEXT("i_star"), 56.f, 56.f, FLinearColor(0.004f, 0.004f, 0.004f)) ]
				];
			}
			if (bKeys)
			{
				Side->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Words(Notice, EFace::Bold, 14.f, Red, ETextJustify::Left, true) ];
				Side->AddSlot().AutoHeight()[ TextButton(TEXT("device"), bPadKeys ? TEXT("Show keyboard and mouse") : TEXT("Show the gamepad"), [this]() { bPadKeys = !bPadKeys; List.Reset(); Capturing = INDEX_NONE; RebuildLater(); }) ];
			}
			Side->AddSlot().FillHeight(1.f)[ SNullWidget::NullWidget ];
			if (Tab > 0)
			{
				Side->AddSlot().AutoHeight()
				[
					TextButton(TEXT("reset"), bReset ? TEXT("Sure?") : TEXT("Reset"), [this, bKeys]()
					{
						if (!bReset)
						{
							bReset = true;
						}
						else
						{
							bReset = false;
							if (bKeys)
							{
								if (UBCInputSubsystem* Keys = UBCInputSubsystem::Get(UI()->GetController()))
								{
									Keys->ResetKeys();
								}
							}
							else
							{
								UBCUISettings::Get()->ResetTab(TabNames()[Tab]);
							}
							UI()->SettingsChanged();
						}
						RebuildLater();
					}, true, EBCButton::Line, 14.f)
				];
			}

			return Sheet(1260.f, 860.f, TEXT("Settings"), bKeys ? FString(TEXT("Click a line, then press the new key.")) : FString(),
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Tabs(TabNames(), Tab, [this](int32 Index) { Step(Index - Tab); }) ]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.68f).Padding(0.f, 0.f, 24.f, 0.f)[ bKeys ? BuildKeys() : BuildValues() ]
					+ SHorizontalBox::Slot().FillWidth(0.32f)[ Side ]
				],
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuPrevious"), TEXT("Previous page")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuNext"), TEXT("Next page")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Back")) ]);
		}

	private:
		int32 Tab = 0;
		FName Marked;
		FString Help;
		FString Notice;
		float Confirm = 0.f;
		int32 Capturing = INDEX_NONE;
		float CaptureTime = 0.f;
		bool bPadKeys = false;
		bool bReset = false;
		TSharedPtr<SScrollBox> List;
	};
}

TSharedPtr<SBCPage> BCPages::MakeSettings(EBCUIPage Page, UBCUISubsystem& Owner)
{
	return Page == EBCUIPage::Settings ? TSharedPtr<SBCPage>(SNew(SBCSettingsPage, Owner, Page)) : nullptr;
}
