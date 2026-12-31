// About this game: what is true, what is invented, and whose work is in it. The words are in Content/Data/about.json (src/content/about/about.js).

#include "BCDataSubsystem.h"
#include "BCUISubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "SBCPage.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace BCStyle;

namespace
{
	class SBCAboutPage : public SBCPage
	{
	protected:
		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedRef<SScrollBox> List = Scroll();
			FString Heading = TEXT("About this game");
			bool bFirst = true;
			UBCDataSubsystem* Data = UBCDataSubsystem::Get(UI()->GetWorld());
			const TArray<TSharedPtr<FJsonValue>> Parts = Data ? Data->GetBucket(TEXT("about")) : TArray<TSharedPtr<FJsonValue>>();
			for (const TSharedPtr<FJsonValue>& Value : Parts)
			{
				const TSharedPtr<FJsonObject> Part = Value.IsValid() ? Value->AsObject() : nullptr;
				const TArray<TSharedPtr<FJsonValue>>* Texts = nullptr;
				if (!Part.IsValid() || !Part->TryGetArrayField(TEXT("text"), Texts) || Texts->IsEmpty())
				{
					// Nothing to say yet.
					continue;
				}
				FString Title;
				Part->TryGetStringField(TEXT("title"), Title);
				if (bFirst)
				{
					Heading = Title;
				}
				else
				{
					List->AddSlot().Padding(0.f, 14.f, 14.f, 2.f)[ Words(Title, EFace::Head, 20.f, Red) ];
				}
				bool bExact = false;
				Part->TryGetBoolField(TEXT("exact"), bExact);
				for (const TSharedPtr<FJsonValue>& Paragraph : *Texts)
				{
					if (bExact)
					{
						// Word for word, with a sign that our letters do not have: in the letters of the engine.
						List->AddSlot().Padding(0.f, 0.f, 14.f, 6.f)
						[
							SNew(STextBlock).Text(FText::FromString(Paragraph->AsString())).Font(FCoreStyle::GetDefaultFontStyle("Regular", FMath::RoundToInt32(13.f * GetTextScale()))).ColorAndOpacity(FSlateColor(Ink)).AutoWrapText(true)
						];
						continue;
					}
					List->AddSlot().Padding(0.f, 0.f, 14.f, 6.f)[ Words(Paragraph->AsString(), EFace::Text, bFirst ? 17.f : 15.f, Ink, ETextJustify::Left, true) ];
				}
				const TArray<TSharedPtr<FJsonValue>>* Names = nullptr;
				if (Part->TryGetArrayField(TEXT("names"), Names) && Names->Num() > 0)
				{
					FString All;
					for (const TSharedPtr<FJsonValue>& Name : *Names)
					{
						All += (All.IsEmpty() ? TEXT("") : TEXT(", ")) + Name->AsString();
					}
					List->AddSlot().Padding(0.f, 0.f, 14.f, 6.f)[ Words(All, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
				}
				bFirst = false;
			}
			return Sheet(980.f, 860.f, Heading.ToUpper(), FString(), List, KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}
	};
}

TSharedPtr<SBCPage> BCPages::MakeAbout(EBCUIPage Page, UBCUISubsystem& Owner)
{
	return Page == EBCUIPage::About ? TSharedPtr<SBCPage>(SNew(SBCAboutPage, Owner, Page)) : nullptr;
}
