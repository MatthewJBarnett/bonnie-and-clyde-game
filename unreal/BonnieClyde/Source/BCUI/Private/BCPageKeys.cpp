// One card with the keys that matter. It asks the key table each time, so it changes with the settings. docs/unreal/keys-card.md is made from the same rows: tools/ui-shots/keys_card.py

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

	// Twelve lines at the most in each column: more is not read.
	const FKeyRow OnFoot[] = {
		{ TEXT("Walk"), TEXT("Move.Forward Move.Left Move.Back Move.Right") },
		{ TEXT("Run"), TEXT("Sprint") },
		{ TEXT("Crouch"), TEXT("Crouch") },
		{ TEXT("Jump or climb"), TEXT("Jump") },
		{ TEXT("Hide behind something"), TEXT("Cover") },
		{ TEXT("Use, talk, get in"), TEXT("Interact") },
		{ TEXT("Aim"), TEXT("Aim") },
		{ TEXT("Shoot"), TEXT("Fire") },
		{ TEXT("Reload"), TEXT("Reload") },
		{ TEXT("Choose a weapon"), TEXT("WeaponWheel") },
		{ TEXT("Put the gun away (hold: mask)"), TEXT("Holster") },
		{ TEXT("Put your hands up"), TEXT("HandsUp") },
	};
	const FKeyRow AtTheWheel[] = {
		{ TEXT("Drive forward"), TEXT("Throttle") },
		{ TEXT("Brake and reverse"), TEXT("Brake") },
		{ TEXT("Steer"), TEXT("Steer.Left Steer.Right") },
		{ TEXT("Handbrake"), TEXT("Handbrake") },
		{ TEXT("Look back"), TEXT("LookBack") },
		{ TEXT("Get out"), TEXT("ExitVehicle") },
		{ TEXT("Change seats"), TEXT("ChangeSeat") },
		{ TEXT("Horn"), TEXT("Horn") },
		{ TEXT("Headlights"), TEXT("Headlights") },
		{ TEXT("Engine on or off"), TEXT("Engine") },
		{ TEXT("Next radio station"), TEXT("RadioNext") },
		{ TEXT("Aim and shoot out the window"), TEXT("Aim Fire") },
	};
	const FKeyRow WithFriends[] = {
		{ TEXT("Point at something"), TEXT("Ping") },
		{ TEXT("Say something (hold)"), TEXT("Ping") },
		{ TEXT("Talk into the microphone (hold)"), TEXT("PushToTalk") },
		{ TEXT("Map, and a flag for everybody"), TEXT("Map") },
		{ TEXT("Journal"), TEXT("Journal") },
		{ TEXT("Your special skill"), TEXT("Special") },
		{ TEXT("Cover your ears"), TEXT("CoverEars") },
		{ TEXT("Tell your partner what to do"), TEXT("OrderPartner") },
		{ TEXT("Play as your partner"), TEXT("SwitchCharacter") },
		{ TEXT("Take a photograph"), TEXT("PhotoMode") },
		{ TEXT("Tell us what's wrong"), TEXT("TellUs") },
		{ TEXT("Menu"), TEXT("Menu") },
	};

	class SBCKeysPage : public SBCPage
	{
	protected:
		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedRef<SHorizontalBox> Card = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 26.f, 0.f)[ Column(TEXT("ON FOOT"), OnFoot, UE_ARRAY_COUNT(OnFoot)) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 26.f, 0.f)[ Column(TEXT("AT THE WHEEL"), AtTheWheel, UE_ARRAY_COUNT(AtTheWheel)) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Column(TEXT("WITH FRIENDS, ANYWHERE"), WithFriends, UE_ARRAY_COUNT(WithFriends)) ];
			return Sheet(1500.f, 780.f, TEXT("KEYS"), UI()->IsGamepad() ? FString(TEXT("You can change them in the settings, under Keys."))
				: FMath::RoundToInt32(UI()->GetSetting(TEXT("input.play"), 0.f)) == 1 ? FString::Printf(TEXT("%s starts and stops aiming. %s shoots while you aim, and jumps when you don't. The trackpad or the arrow keys look around."), *UI()->GetKeyLabel(FName(TEXT("Aim"))), *UI()->GetKeyLabel(FName(TEXT("Fire"))))
				: FString::Printf(TEXT("You can change them in the settings, under Keys. Without a mouse: the arrow keys look around, %s aims, %s shoots."), *UI()->GetKeyLabel(FName(TEXT("Aim.Key"))), *UI()->GetKeyLabel(FName(TEXT("Fire.Key")))), Card, KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

	private:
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
					Keys->AddSlot().AutoWidth().Padding(3.f, 0.f, 0.f, 0.f)[ KeyCap(UI()->GetKeyLabel(FName(*Name))) ];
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
	};
}

TSharedPtr<SBCPage> BCPages::MakeKeys(EBCUIPage Page, UBCUISubsystem& Owner)
{
	return Page == EBCUIPage::Keys ? TSharedPtr<SBCPage>(SNew(SBCKeysPage, Owner, Page)) : nullptr;
}
