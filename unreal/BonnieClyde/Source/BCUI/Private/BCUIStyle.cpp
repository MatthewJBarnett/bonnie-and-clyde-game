#include "BCUIStyle.h"

#include "BCLog.h"
#include "BCReady.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Interfaces/BCUIInterface.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	float GTextScale = 1.f;

	FString DataFile(const FString& Name)
	{
		return FPaths::ProjectContentDir() / TEXT("Data") / TEXT("UI") / Name;
	}

	/** Kept for the life of the program: a hundred small pictures, shared by all windows of a test session. */
	TMap<FName, TSharedPtr<FSlateBrush>>& Brushes()
	{
		static TMap<FName, TSharedPtr<FSlateBrush>>& Map = *new TMap<FName, TSharedPtr<FSlateBrush>>();
		return Map;
	}

	TSharedPtr<const FCompositeFont> LoadFace(const TCHAR* File)
	{
		const FString Path = DataFile(File);
		if (!IFileManager::Get().FileExists(*Path))
		{
			UE_LOG(LogBC, Warning, TEXT("No typeface %s: run assets-src/ui/fonts.py"), *Path);
			return FCoreStyle::GetDefaultFont();
		}
		return MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}

	UTexture2D* LoadPicture(FName Name)
	{
		// Lower case: a name keeps the spelling of whoever used it first, but files are found by exact spelling on some systems.
		const FString File = Name.ToString().ToLower();
		const FString Asset = FString::Printf(TEXT("/Game/Generated/UI/T_UI_%s.T_UI_%s"), *File, *File);
		UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Asset, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Texture)
		{
			const FString Path = DataFile(File + TEXT(".png"));
			if (IFileManager::Get().FileExists(*Path))
			{
				Texture = FImageUtils::ImportFileAsTexture2D(Path);
			}
		}
		if (Texture)
		{
			Texture->AddToRoot();
		}
		else
		{
			BCReady::Silent(FName(*(TEXT("picture ") + File)), TEXT("A plain rectangle or nothing stands in its place in the instruments and pages."));
		}
		return Texture;
	}
}

namespace BCStyle
{
	void SetTextScale(float Scale)
	{
		GTextScale = FMath::Clamp(Scale, 0.8f, 1.6f);
	}

	float GetTextScale()
	{
		return GTextScale;
	}

	FSlateFontInfo Font(EFace Face, float Size)
	{
		static TSharedPtr<const FCompositeFont> Faces[3];
		TSharedPtr<const FCompositeFont>& Chosen = Faces[static_cast<int32>(Face)];
		if (!Chosen.IsValid())
		{
			const TCHAR* Files[] = { TEXT("BCText.ttf"), TEXT("BCTextBold.ttf"), TEXT("BCHead.ttf") };
			Chosen = LoadFace(Files[static_cast<int32>(Face)]);
		}
		return FSlateFontInfo(Chosen, Size * GTextScale);
	}

	const FSlateBrush* Solid()
	{
		static const FSlateBrush& White = *new FSlateColorBrush(FLinearColor::White);
		return &White;
	}

	const FEditableTextBoxStyle& TypeBox()
	{
		static const FSlateBrush& Page = *new FSlateColorBrush(FLinearColor(0.93f, 0.87f, 0.74f));
		static const FEditableTextBoxStyle& Style = *new FEditableTextBoxStyle(FEditableTextBoxStyle(FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
			.SetBackgroundImageNormal(Page).SetBackgroundImageHovered(Page).SetBackgroundImageFocused(Page).SetBackgroundImageReadOnly(Page)
			.SetForegroundColor(FSlateColor(Ink)).SetFocusedForegroundColor(FSlateColor(Ink)).SetPadding(FMargin(12.f, 4.f)));
		return Style;
	}

	const FSlateBrush* Brush(FName Name)
	{
		if (const TSharedPtr<FSlateBrush>* Found = Brushes().Find(Name))
		{
			return Found->IsValid() ? Found->Get() : Solid();
		}
		UTexture2D* Texture = LoadPicture(Name);
		TSharedPtr<FSlateBrush> New;
		if (Texture)
		{
			New = MakeShared<FSlateBrush>();
			New->SetResourceObject(Texture);
			New->ImageSize = FVector2f(static_cast<float>(Texture->GetSizeX()), static_cast<float>(Texture->GetSizeY()));
			New->DrawAs = ESlateBrushDrawType::Image;
			static const TSet<FName> Tiled = { TEXT("paper"), TEXT("newsprint"), TEXT("ink") };
			static const TMap<FName, FMargin> Stretched = {
				{ TEXT("sheet"), FMargin(0.125f) }, { TEXT("block"), FMargin(0.1f, 0.2f) }, { TEXT("frame"), FMargin(0.1f, 0.2f) }, { TEXT("stamp"), FMargin(0.1f, 0.2f) }, { TEXT("key_wide"), FMargin(0.33f, 0.49f) } };
			if (Tiled.Contains(Name))
			{
				New->Tiling = ESlateBrushTileType::Both;
			}
			else if (const FMargin* Margin = Stretched.Find(Name))
			{
				New->DrawAs = ESlateBrushDrawType::Box;
				New->Margin = *Margin;
			}
		}
		Brushes().Add(Name, New);
		return New.IsValid() ? New.Get() : Solid();
	}

	FName JobIcon(bool bStory)
	{
		return bStory ? FName(TEXT("i_job_story")) : FName(TEXT("i_job_side"));
	}

	const FScrollBoxStyle& ListStyle()
	{
		static const FScrollBoxStyle& Style = *new FScrollBoxStyle(FScrollBoxStyle().SetTopShadowBrush(FSlateNoResource()).SetBottomShadowBrush(FSlateNoResource())
			.SetLeftShadowBrush(FSlateNoResource()).SetRightShadowBrush(FSlateNoResource()));
		return Style;
	}

	const FScrollBarStyle& BarStyle()
	{
		static const FSlateColorBrush Groove(FLinearColor(0.10f, 0.07f, 0.04f, 0.28f));
		static const FSlateColorBrush Thumb(FLinearColor(0.335f, 0.022f, 0.014f));
		static const FSlateColorBrush Lit(FLinearColor(0.60f, 0.06f, 0.03f));
		static const FScrollBarStyle& Style = *new FScrollBarStyle(FScrollBarStyle().SetVerticalBackgroundImage(Groove).SetHorizontalBackgroundImage(Groove)
			.SetVerticalTopSlotImage(FSlateNoResource()).SetVerticalBottomSlotImage(FSlateNoResource()).SetHorizontalTopSlotImage(FSlateNoResource()).SetHorizontalBottomSlotImage(FSlateNoResource())
			.SetNormalThumbImage(Thumb).SetHoveredThumbImage(Lit).SetDraggedThumbImage(Lit));
		return Style;
	}

	bool HasPicture(FName Name)
	{
		return !Name.IsNone() && Brush(Name) != Solid();
	}

	void Preload()
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *DataFile(TEXT("*.png")), true, false);
		for (const FString& File : Files)
		{
			Brush(FName(*FPaths::GetBaseFilename(File)));
		}
	}

	FLinearColor CrewColour(int32 Slot)
	{
		static const FLinearColor Colours[] = {
			FLinearColor(0.75f, 0.42f, 0.04f), FLinearColor(0.10f, 0.36f, 0.62f), FLinearColor(0.60f, 0.10f, 0.06f),
			FLinearColor(0.16f, 0.42f, 0.12f), FLinearColor(0.42f, 0.16f, 0.46f), FLinearColor(0.78f, 0.74f, 0.62f) };
		return Colours[FMath::Clamp(Slot, 0, 5)];
	}

	FVector2f Measure(const FString& Text, const FSlateFontInfo& Font)
	{
		return V2(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
	}

	FString Money(int64 Cents)
	{
		const int64 Amount = FMath::Abs(Cents);
		const FString Dollars = FText::AsNumber(Amount / 100).ToString();
		return FString::Printf(TEXT("%s$%s.%02d"), Cents < 0 ? TEXT("-") : TEXT(""), *Dollars, static_cast<int32>(Amount % 100));
	}

	FString Clock(float Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::CeilToInt32(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}

	FString Distance(double Centimetres)
	{
		const double Yards = Centimetres / 91.44;
		return Yards < 880.0 ? FString::Printf(TEXT("%d yd"), FMath::RoundToInt32(Yards / 5.0) * 5) : FString::Printf(TEXT("%.1f mi"), Yards / 1760.0);
	}

	TArray<FString> Wrap(const FString& Text, float Width, const FSlateFontInfo& Font)
	{
		TArray<FString> Result;
		TArray<FString> Paragraphs;
		Text.ParseIntoArrayLines(Paragraphs, false);
		for (const FString& Paragraph : Paragraphs)
		{
			TArray<FString> Words;
			Paragraph.ParseIntoArray(Words, TEXT(" "), true);
			FString Line;
			for (const FString& Word : Words)
			{
				const FString Longer = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
				if (!Line.IsEmpty() && Measure(Longer, Font).X > Width)
				{
					Result.Add(Line);
					Line = Word;
				}
				else
				{
					Line = Longer;
				}
			}
			Result.Add(Line);
		}
		return Result;
	}
}

void FBCPainter::Image(const FSlateBrush* Brush, FVector2f Position, FVector2f Size, const FLinearColor& Colour)
{
	FSlateDrawElement::MakeBox(Out, Layer++, Geo.ToPaintGeometry(Size, FSlateLayoutTransform(Position)), Brush, ESlateDrawEffect::None, Tint(Colour));
}

void FBCPainter::Turned(const FSlateBrush* Brush, FVector2f Centre, FVector2f Size, float Degrees, const FLinearColor& Colour)
{
	const FSlateRenderTransform Turn{ FQuat2f(FMath::DegreesToRadians(Degrees)) };
	FSlateDrawElement::MakeBox(Out, Layer++, Geo.ToPaintGeometry(Size, FSlateLayoutTransform(Centre - Size * 0.5f), Turn, FVector2f(0.5f, 0.5f)), Brush, ESlateDrawEffect::None, Tint(Colour));
}

void FBCPainter::Box(FVector2f Position, FVector2f Size, const FLinearColor& Colour)
{
	Image(BCStyle::Solid(), Position, Size, Colour);
}

TArray<FString>* FBCPainter::Heard = nullptr;

float FBCPainter::Text(const FString& Words, FVector2f Position, const FSlateFontInfo& Font, const FLinearColor& Colour, float Align, bool bShadow)
{
	if (Words.IsEmpty())
	{
		return 0.f;
	}
	if (Heard && Opacity > 0.3f)
	{
		Heard->Add(Words);
	}
	const FVector2f Size = BCStyle::Measure(Words, Font);
	Position.X -= Size.X * Align;
	FSlateFontInfo Edged = Font;
	if (bShadow)
	{
		// An even dark edge keeps cream letters readable on snow and against a white evening sky. In one go: letters over their own shadow look grey as soon as they are a little transparent.
		Edged.OutlineSettings = FFontOutlineSettings(2, Tint(FLinearColor(0.f, 0.f, 0.f, Colour.A)));
	}
	FSlateDrawElement::MakeText(Out, Layer++, Geo.ToPaintGeometry(Size, FSlateLayoutTransform(Position)), Words, Edged, ESlateDrawEffect::None, Tint(Colour));
	return Size.X;
}

float FBCPainter::Paragraph(const FString& Words, FVector2f Position, float Width, const FSlateFontInfo& Font, const FLinearColor& Colour, float Align, bool bShadow)
{
	const float Height = BCStyle::Measure(TEXT("Ag"), Font).Y;
	float Y = 0.f;
	for (const FString& Line : BCStyle::Wrap(Words, Width, Font))
	{
		Text(Line, Position + FVector2f(Width * Align, Y), Font, Colour, Align, bShadow);
		Y += Height;
	}
	return Y;
}

void FBCPainter::Lines(TArray<FVector2f> Points, const FLinearColor& Colour, float Thickness)
{
	if (Points.Num() > 1)
	{
		FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), MoveTemp(Points), ESlateDrawEffect::None, Tint(Colour), true, Thickness);
	}
}

void FBCPainter::Arc(FVector2f Centre, float Radius, float FromDegrees, float ToDegrees, const FLinearColor& Colour, float Thickness)
{
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(FMath::Abs(ToDegrees - FromDegrees) / 9.f), 1, 48);
	TArray<FVector2f> Points;
	Points.Reserve(Steps + 1);
	for (int32 Index = 0; Index <= Steps; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(FMath::Lerp(FromDegrees, ToDegrees, static_cast<float>(Index) / Steps));
		Points.Add(Centre + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Radius);
	}
	Lines(MoveTemp(Points), Colour, Thickness);
}

void FBCPainter::Bar(FVector2f Position, FVector2f Size, float Fraction, const FLinearColor& Colour)
{
	Box(Position - FVector2f(2.f, 2.f), Size + FVector2f(4.f, 4.f), FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Box(Position, FVector2f(Size.X * FMath::Clamp(Fraction, 0.f, 1.f), Size.Y), Colour);
}

float FBCPainter::Key(const FString& Label, FVector2f Position, float Height)
{
	using namespace BCStyle;
	const FSlateFontInfo Letters = Font(EFace::Bold, Height * 0.36f / GetTextScale());
	const FVector2f Size = Measure(Label, Letters);
	const bool bRound = Size.X < Height * 0.55f;
	const float Width = bRound ? Height : Size.X + Height * 1.2f;
	Image(Brush(bRound ? TEXT("key_round") : TEXT("key_wide")), Position, FVector2f(Width, Height), FLinearColor::White);
	Text(Label, Position + FVector2f(Width * 0.5f, (Height - Size.Y) * 0.5f), Letters, Ink, 0.5f);
	return Width;
}

namespace BCStyle
{
	void PaintJobCard(FBCPainter& P, const FBCUIJobCard& Card, const FString& How, const FString& Far, FVector2f At, const FVector2f& Size)
	{
		struct FRow
		{
			FString Words;
			FSlateFontInfo Letters;
			FLinearColor Colour;
			float Above = 0.f;
		};
		constexpr float Edge = 20.f;
		const float Room = JobCardWidth - 2.f * Edge;
		const FSlateFontInfo Plain = Font(EFace::Text, 14.f);
		const FSlateFontInfo Strong = Font(EFace::Bold, 14.f);
		TArray<FRow> Rows;
		const auto Add = [&Rows](const FString& Words, const FSlateFontInfo& Letters, const FLinearColor& Colour, float Above)
		{
			if (!Words.IsEmpty())
			{
				Rows.Add(FRow{ Words, Letters, Colour, Above });
			}
		};
		Add(Card.Giver + (Card.Where.IsEmpty() ? FString() : TEXT(", ") + Card.Where) + (Far.IsEmpty() ? FString() : TEXT(". ") + Far), Strong, Ink, 6.f);
		Add(Card.About, Plain, Ink, 6.f);
		Add(Card.Length.IsEmpty() ? FString() : TEXT("Takes ") + Card.Length, Plain, Faded, 6.f);
		Add(Card.Pay.IsEmpty() ? FString() : TEXT("Pays ") + Card.Pay, Strong, Green, 0.f);
		Add(Card.WhyNot.IsEmpty() ? How : FString(), Strong, Ink, 6.f);
		Add(Card.WhyNot, Strong, Red, 6.f);

		const FSlateFontInfo Head = Font(EFace::Head, 21.f);
		const FSlateFontInfo Sort = Font(EFace::Bold, 13.f);
		const float SortHigh = Measure(TEXT("Ag"), Sort).Y;
		const float HeadHigh = Measure(TEXT("Ag"), Head).Y;
		const float HeadRoom = Room - 46.f;
		float High = 2.f * Edge + SortHigh + HeadHigh * Wrap(Card.Title, HeadRoom, Head).Num();
		for (const FRow& Row : Rows)
		{
			High += Row.Above + Measure(TEXT("Ag"), Row.Letters).Y * Wrap(Row.Words, Room, Row.Letters).Num();
		}
		At.X = FMath::Clamp(At.X, 8.f, FMath::Max(8.f, Size.X - JobCardWidth - 8.f));
		At.Y = FMath::Clamp(At.Y, 8.f, FMath::Max(8.f, Size.Y - High - 8.f));
		P.Box(At + FVector2f(4.f, 5.f), FVector2f(JobCardWidth, High), FLinearColor(0.f, 0.f, 0.f, 0.45f));
		P.Image(Brush(TEXT("newsprint")), At, FVector2f(JobCardWidth, High), FLinearColor(1.f, 0.97f, 0.90f, 0.98f));
		P.Box(At, FVector2f(JobCardWidth, 5.f), Card.bStory ? FLinearColor(0.85f, 0.50f, 0.03f) : FLinearColor(0.02f, 0.14f, 0.55f));
		P.Image(Brush(JobIcon(Card.bStory)), At + FVector2f(Edge, Edge), FVector2f(38.f, 38.f), FLinearColor::White);
		P.Text(Card.bStory ? TEXT("STORY") : TEXT("SIDE JOB"), At + FVector2f(Edge + 46.f, Edge - 2.f), Sort, Card.bStory ? Red : Blue);
		float Y = Edge + SortHigh;
		Y += P.Paragraph(Card.Title, At + FVector2f(Edge + 46.f, Y), HeadRoom, Head, Ink);
		for (const FRow& Row : Rows)
		{
			Y += Row.Above;
			Y += P.Paragraph(Row.Words, At + FVector2f(Edge, Y), Room, Row.Letters, Row.Colour);
		}
	}
}
