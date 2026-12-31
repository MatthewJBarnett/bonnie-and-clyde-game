// "Tell us what's wrong here": one line to type in.

#include "BCNotes.h"
#include "BCUISubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "SBCPage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

using namespace BCStyle;

namespace
{
	class SBCNotePage : public SBCPage
	{
	public:
		virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			if (InKeyEvent.GetKey() == EKeys::BackSpace)
			{
				// Here it takes back a letter, never the page.
				return FReply::Handled();
			}
			return SBCPage::OnKeyDown(MyGeometry, InKeyEvent);
		}

	protected:
		virtual void Refresh(float DeltaTime) override
		{
			// The page puts the focus on a button first. One wants to type at once.
			if (Tries < 30 && Box.IsValid())
			{
				++Tries;
				if (Tries > 2 && !Box->HasFocusedDescendants() && !Box->HasKeyboardFocus())
				{
					FSlateApplication::Get().SetAllUserFocus(Box, EFocusCause::SetDirectly);
				}
				else if (Tries > 6)
				{
					Tries = 30;
				}
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedPtr<FBCNotes> Notes = UI()->GetNotes();
			const bool bCrash = Notes.IsValid() && Notes->IsAboutCrash();
			const TWeakPtr<FBCNotes> Weak = Notes;
			const TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					Words(bCrash ? TEXT("What did you do just before? A few words are enough.") : TEXT("What is wrong, or what bothers you? A few words are enough."), EFace::Text, 17.f, Ink, ETextJustify::Left, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 14.f)
				[
					SNew(SBox).HeightOverride(52.f)
					[
						SAssignNew(Box, SEditableTextBox).Style(&TypeBox()).Text(FText::FromString(Said)).Font(Font(EFace::Text, 19.f)).HintText(FText::FromString(FString::Printf(TEXT("Type here, then press [%s]"), *UBCUISubsystem::GetKeyLabel(EKeys::Enter))))
						.OnTextChanged_Lambda([this](const FText& Text) { Said = Text.ToString().Left(600); })
						.OnTextCommitted_Lambda([this, Weak](const FText& Text, ETextCommit::Type How)
						{
							if (How == ETextCommit::OnEnter)
							{
								Said = Text.ToString().Left(600);
								Send(Weak);
							}
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 14.f, 0.f)[ TextButton(TEXT("keep"), TEXT("Keep this note"), [this, Weak]() { Send(Weak); }, true, EBCButton::Block, 17.f) ]
					+ SHorizontalBox::Slot().AutoWidth()[ TextButton(TEXT("no"), TEXT("Never mind"), [this]() { Back(); }, true, EBCButton::Line, 17.f) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
				[
					Words(bCrash ? TEXT("The game writes down where you were and what happened last. The note stays on your computer, on the desktop, in the folder Grapevine notes. Nothing is sent.")
						: TEXT("The game adds a picture, where you are and what just happened. The note stays on your computer, on the desktop, in the folder Grapevine notes. Nothing is sent."), EFace::Text, 14.f, Faded, ETextJustify::Left, true)
				];
			SetFirst(TEXT("keep"));
			return Sheet(860.f, 460.f, bCrash ? TEXT("THE GAME STOPPED LAST TIME") : TEXT("TELL US WHAT'S WRONG HERE"), FString(), Body, KeyHint(TEXT("MenuBack"), TEXT("Never mind")));
		}

	private:
		void Send(const TWeakPtr<FBCNotes>& Weak)
		{
			const TSharedPtr<FBCNotes> Notes = Weak.Pin();
			if (Notes.IsValid() && !bSent)
			{
				// Closing the page takes the focus from the line, which counts as a second time.
				bSent = true;
				Notes->Keep(Said);
			}
		}

		TSharedPtr<SEditableTextBox> Box;
		FString Said;
		int32 Tries = 0;
		bool bSent = false;
	};
}

TSharedPtr<SBCPage> BCPages::MakeNote(EBCUIPage Page, UBCUISubsystem& Owner)
{
	return Page == EBCUIPage::Note ? TSharedPtr<SBCPage>(SNew(SBCNotePage, Owner, Page)) : nullptr;
}
