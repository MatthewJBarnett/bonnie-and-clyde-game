// One card with the keys that matter. It asks the key table each time, so it changes with the settings. docs/unreal/keys-card.md is made from the same rows: tools/ui-shots/keys_card.py

#include "BCInputSubsystem.h"
#include "BCUISubsystem.h"
#include "SBCPage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

using namespace BCStyle;

namespace
{
	/** What it does, and the bindings of BCInputSubsystem.cpp, with a space between them. */
	struct FKeyRow
	{
		const TCHAR* What;
		const TCHAR* Bindings;
	};

	// What a player has to know, and no more. Twelve lines at the most in each column: more is not read.
	const FKeyRow OnFoot[] = {
		{ TEXT("Walk"), TEXT("Move.Forward Move.Left Move.Back Move.Right") },
		{ TEXT("Look around"), TEXT("Look") },
		{ TEXT("Talk, doors, take, use, get in"), TEXT("Interact") },
		{ TEXT("Run"), TEXT("Sprint") },
		{ TEXT("Jump"), TEXT("Jump") },
		{ TEXT("Crouch"), TEXT("Crouch") },
		{ TEXT("Shoot"), TEXT("Fire") },
		{ TEXT("Aim"), TEXT("Aim") },
		{ TEXT("Reload"), TEXT("Reload") },
		{ TEXT("Weapons (again: put it away)"), TEXT("Weapon1 Weapon2 Weapon3 Weapon4") },
		{ TEXT("All your weapons (hold)"), TEXT("WeaponWheel") },
	};
	const FKeyRow InACar[] = {
		{ TEXT("Drive"), TEXT("Throttle Steer.Left Brake Steer.Right") },
		{ TEXT("Handbrake"), TEXT("Handbrake") },
		{ TEXT("Get out"), TEXT("ExitVehicle") },
		{ TEXT("Horn, without a gun in your hand"), TEXT("Horn") },
	};
	const FKeyRow Anywhere[] = {
		{ TEXT("Map"), TEXT("Map") },
		{ TEXT("Menu, back"), TEXT("Menu") },
		{ TEXT("Keys at the side of the screen"), TEXT("Help") },
	};
	// Nobody needs these. The first column works all the time, the others only when they are turned on: IsExtra in BCInputSubsystem.cpp.
	const FKeyRow AlwaysOn[] = {
		{ TEXT("Get into a car, second key"), TEXT("EnterVehicle") },
		{ TEXT("Hit"), TEXT("Melee") },
		{ TEXT("Put the gun away (hold: mask)"), TEXT("Holster") },
		{ TEXT("Something to throw"), TEXT("Throw") },
		{ TEXT("Change seats"), TEXT("ChangeSeat") },
		{ TEXT("Headlights"), TEXT("Headlights") },
		{ TEXT("Journal"), TEXT("Journal") },
		{ TEXT("Tell us what's wrong"), TEXT("TellUs") },
	};
	const FKeyRow ExtraAlone[] = {
		{ TEXT("Put your hands up"), TEXT("HandsUp") },
		{ TEXT("Hide behind something"), TEXT("Cover") },
		{ TEXT("Walk slowly"), TEXT("Walk") },
		{ TEXT("Change the camera"), TEXT("CameraMode") },
		{ TEXT("Look over the other shoulder"), TEXT("ShoulderSwap") },
		{ TEXT("Single shot or automatic"), TEXT("FireMode") },
		{ TEXT("Your special skill"), TEXT("Special") },
		{ TEXT("Cover your ears"), TEXT("CoverEars") },
		{ TEXT("Take a photograph"), TEXT("PhotoMode") },
	};
	const FKeyRow ExtraOthers[] = {
		{ TEXT("Point (hold: say something)"), TEXT("Ping") },
		{ TEXT("Talk into the microphone (hold)"), TEXT("PushToTalk") },
		{ TEXT("Tell your partner what to do"), TEXT("OrderPartner") },
		{ TEXT("Play as your partner"), TEXT("SwitchCharacter") },
		{ TEXT("Look back in a car (hold)"), TEXT("LookBack") },
		{ TEXT("Engine on or off"), TEXT("Engine") },
		{ TEXT("Next radio station"), TEXT("RadioNext") },
	};

	class SBCKeysPage : public SBCPage
	{
	protected:
		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const TSharedRef<SVerticalBox> Right = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Column(TEXT("IN A CAR"), InACar, UE_ARRAY_COUNT(InACar)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 26.f, 0.f, 0.f)[ Column(TEXT("ANYWHERE"), Anywhere, UE_ARRAY_COUNT(Anywhere)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 26.f, 0.f, 0.f)[ TextButton(TEXT("more"), TEXT("More keys"), [Weak]() { Weak->OpenPage(EBCUIPage::MoreKeys); }) ];
			const TSharedRef<SHorizontalBox> Card = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 40.f, 0.f)[ Column(TEXT("ON FOOT"), OnFoot, UE_ARRAY_COUNT(OnFoot)) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Right ];
			const bool bTrackpad = !UI()->IsGamepad() && FMath::RoundToInt32(UI()->GetSetting(TEXT("input.play"), 0.f)) == 1;
			return Sheet(1100.f, 820.f, TEXT("KEYS"), !bTrackpad ? FString(TEXT("This is all you need. You can change the keys in the settings, under Keys."))
				: FString::Printf(TEXT("[%s] starts and stops aiming. [%s] shoots while you aim, and jumps when you don't. The trackpad or the arrow keys look around."), *UI()->GetKeyLabel(FName(TEXT("Aim"))), *UI()->GetKeyLabel(FName(TEXT("Fire")))),
				Card, KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

		TSharedRef<SWidget> Column(const TCHAR* Title, const FKeyRow* Rows, int32 Count) const
		{
			const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Words(Title, EFace::Head, 20.f, Red) ];
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FKeyRow& Row = Rows[Index];
				TArray<FString> Names;
				FString(Row.Bindings).ParseIntoArray(Names, TEXT(" "), true);
				const TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox);
				for (const FString& Name : Names)
				{
					Keys->AddSlot().AutoWidth().Padding(3.f, 0.f, 0.f, 0.f)[ KeyCap(Label(FName(*Name))) ];
				}
				Lines->AddSlot().AutoHeight().Padding(0.f, 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Row.What, EFace::Text, 14.f, Ink, ETextJustify::Left, true) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Keys ]
				];
			}
			return Lines;
		}

	private:
		/** Also of a key that is turned off, or this page would be full of question marks. */
		FString Label(FName Binding) const
		{
			const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(UI()->GetPlayWorld());
			const FKey Off = Keys && !UI()->HasKey(Binding) && Binding != BCInput::Horn ? Keys->GetKey(Binding, UI()->IsGamepad(), true) : FKey();
			return Off.IsValid() ? UBCUISubsystem::GetKeyLabel(Off) : UI()->GetKeyLabel(Binding);
		}
	};

	class SBCMoreKeysPage : public SBCKeysPage
	{
	protected:
		virtual TSharedRef<SWidget> Build() override
		{
			const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(UI()->GetPlayWorld());
			const bool bOn = Keys && Keys->AreMoreKeysOn();
			const TSharedRef<SHorizontalBox> Card = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 26.f, 0.f)[ Column(TEXT("ALWAYS ON"), AlwaysOn, UE_ARRAY_COUNT(AlwaysOn)) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 26.f, 0.f)[ Column(TEXT("EXTRA, FOR YOU"), ExtraAlone, UE_ARRAY_COUNT(ExtraAlone)) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Column(TEXT("EXTRA, FRIENDS AND CARS"), ExtraOthers, UE_ARRAY_COUNT(ExtraOthers)) ];
			const TSharedRef<SVerticalBox> All = SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f)[ Card ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
				[
					TextButton(TEXT("switch"), bOn ? TEXT("Turn the extra keys off") : TEXT("Turn the extra keys on"), [this]()
					{
						if (UBCInputSubsystem* Table = UBCInputSubsystem::Get(UI()->GetPlayWorld()))
						{
							Table->SetMoreKeys(!Table->AreMoreKeysOn());
							RebuildLater();
						}
					})
				];
			return Sheet(1500.f, 780.f, TEXT("MORE KEYS"), bOn ? TEXT("You never need any of these. The extra keys are on.") : TEXT("You never need any of these. The extra keys are off now: they do nothing until you turn them on."), All, KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}
	};
}

TSharedPtr<SBCPage> BCPages::MakeKeys(EBCUIPage Page, UBCUISubsystem& Owner)
{
	if (Page == EBCUIPage::MoreKeys)
	{
		return SNew(SBCMoreKeysPage, Owner, Page);
	}
	return Page == EBCUIPage::Keys ? TSharedPtr<SBCPage>(SNew(SBCKeysPage, Owner, Page)) : nullptr;
}
