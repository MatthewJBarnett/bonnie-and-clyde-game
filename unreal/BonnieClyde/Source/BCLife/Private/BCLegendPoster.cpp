// A wanted poster: set in type, printed into a texture, nailed to a wall.

#include "BCLegendPoster.h"

#include "CanvasItem.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace BCLegendPrint
{
	constexpr int32 Wide = 640;
	constexpr int32 High = 896;
	const FLinearColor PaperColour(0.62f, 0.54f, 0.40f);
	const FLinearColor InkColour(0.018f, 0.014f, 0.012f);
	const FLinearColor PencilColour(0.12f, 0.12f, 0.13f);

	static FString DataFile(const FString& Name)
	{
		return FPaths::ProjectContentDir() / TEXT("Data") / TEXT("UI") / Name;
	}

	/** The same faces as the newspaper pages. Kept for the life of the program. */
	static TSharedPtr<const FCompositeFont> Face(const TCHAR* File)
	{
		static TMap<FString, TSharedPtr<const FCompositeFont>> Faces;
		TSharedPtr<const FCompositeFont>& Found = Faces.FindOrAdd(FString(File));
		if (!Found.IsValid())
		{
			const FString Path = DataFile(File);
			if (IFileManager::Get().FileExists(*Path))
			{
				Found = MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			}
			else
			{
				Found = FCoreStyle::GetDefaultFont();
			}
		}
		return Found;
	}

	static UTexture2D* Portrait(FName CastId)
	{
		const FString File = TEXT("p_") + CastId.ToString().ToLower();
		const FString Asset = FString::Printf(TEXT("/Game/Generated/UI/T_UI_%s.T_UI_%s"), *File, *File);
		if (UTexture2D* Made = LoadObject<UTexture2D>(nullptr, *Asset, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return Made;
		}
		const FString Path = DataFile(File + TEXT(".png"));
		return IFileManager::Get().FileExists(*Path) ? FImageUtils::ImportFileAsTexture2D(Path) : nullptr;
	}

	static FVector2D Measure(const FString& Text, const FSlateFontInfo& Font)
	{
		return FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
	}

	/** Centred, smaller when it does not fit. Returns the height used. */
	static float Line(UCanvas& Canvas, const FString& Text, const TCHAR* File, float Size, float Y, const FLinearColor& Colour)
	{
		FSlateFontInfo Font(Face(File), Size);
		FVector2D Extent = Measure(Text, Font);
		const double Room = Wide - 70.0;
		if (Extent.X > Room)
		{
			Font.Size = static_cast<float>(Size * Room / Extent.X);
			Extent = Measure(Text, Font);
		}
		FCanvasTextItem Item(FVector2D((Wide - Extent.X) * 0.5, Y), FText::FromString(Text), Font, Colour);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas.DrawItem(Item);
		return static_cast<float>(Extent.Y);
	}

	/** Several lines, broken between words. */
	static float Block(UCanvas& Canvas, const FString& Text, const TCHAR* File, float Size, float Y, const FLinearColor& Colour)
	{
		const FSlateFontInfo Font(Face(File), Size);
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		FString Row;
		float Used = 0.f;
		for (const FString& Word : Words)
		{
			const FString Longer = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
			if (!Row.IsEmpty() && Measure(Longer, Font).X > Wide - 100.0)
			{
				Used += Line(Canvas, Row, File, Size, Y + Used, Colour);
				Row = Word;
			}
			else
			{
				Row = Longer;
			}
		}
		return Row.IsEmpty() ? Used : Used + Line(Canvas, Row, File, Size, Y + Used, Colour);
	}

	static void Bar(UCanvas& Canvas, float X, float Y, float Width, float Height, const FLinearColor& Colour)
	{
		FCanvasTileItem Tile(FVector2D(X, Y), FVector2D(Width, Height), Colour);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas.DrawItem(Tile);
	}
}

ABCLegendPoster::ABCLegendPoster()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(12000.f));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Sheet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sheet"));
	Sheet->SetupAttachment(RootComponent);
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheet->SetCastShadow(false);
	// The engine's plane is a metre wide, looks up, and its picture runs along X and Y: stood up here so that it reads from the street. 34 by 48 cm.
	Sheet->SetRelativeRotation(FRotationMatrix::MakeFromXY(FVector(0.0, -1.0, 0.0), FVector(0.0, 0.0, -1.0)).Rotator());
	Sheet->SetRelativeScale3D(FVector(0.34, 0.476, 1.0));
	Sheet->SetRelativeLocation(FVector(0.6, 0.0, 0.0));
}

void ABCLegendPoster::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLegendPoster, Bill, Params);
}

void ABCLegendPoster::Show(const FBCLegendBill& NewBill)
{
	Bill = NewBill;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLegendPoster, Bill, this);
	if (HasActorBegunPlay())
	{
		Print();
	}
}

void ABCLegendPoster::Tear()
{
	if (!Bill.bTorn)
	{
		Bill.bTorn = true;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLegendPoster, Bill, this);
		Print();
		ForceNetUpdate();
	}
}

void ABCLegendPoster::BeginPlay()
{
	Super::BeginPlay();
	Print();
}

void ABCLegendPoster::OnRep_Bill()
{
	if (HasActorBegunPlay())
	{
		Print();
	}
}

void ABCLegendPoster::Print()
{
	using namespace BCLegendPrint;
	if (GetNetMode() == NM_DedicatedServer || Bill.Note == 0 || !FSlateApplication::IsInitialized())
	{
		return;
	}
	if (!Ink)
	{
		Sheet->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		UMaterialInterface* Made = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Generated/Life/M_BC_Poster.M_BC_Poster"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Made)
		{
			// Until bc/life.py has made ours: a material of the engine that shows a picture. It takes no light, so it looks too bright at night.
			Made = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
		}
		Ink = Made ? UMaterialInstanceDynamic::Create(Made, this) : nullptr;
		if (!Ink)
		{
			return;
		}
		Sheet->SetMaterial(0, Ink);
	}
	Ink->SetScalarParameterValue(TEXT("Torn"), Bill.bTorn ? 1.f : 0.f);
	if (Bill.Note == Printed)
	{
		return;
	}
	Printed = Bill.Note;
	if (!Paper)
	{
		Paper = UKismetRenderingLibrary::CreateRenderTarget2D(this, Wide, High, RTF_RGBA8_SRGB, PaperColour, false);
	}
	if (!Paper)
	{
		return;
	}
	UCanvas* Canvas = nullptr;
	FVector2D Extent;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::ClearRenderTarget2D(this, Paper, PaperColour);
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Paper, Canvas, Extent, Context);
	if (Canvas)
	{
		// A double rule, as the county printer has always done it.
		for (const float In : { 14.f, 22.f })
		{
			const float Thick = In < 20.f ? 5.f : 1.5f;
			Bar(*Canvas, In, In, Wide - 2.f * In, Thick, InkColour);
			Bar(*Canvas, In, High - In - Thick, Wide - 2.f * In, Thick, InkColour);
			Bar(*Canvas, In, In, Thick, High - 2.f * In, InkColour);
			Bar(*Canvas, Wide - In - Thick, In, Thick, High - 2.f * In, InkColour);
		}
		float Y = 34.f;
		Y += Line(*Canvas, Bill.Head, TEXT("BCHead.ttf"), 74.f, Y, InkColour) - 6.f;
		UTexture2D* Photograph = Bill.Picture.IsNone() ? nullptr : Portrait(Bill.Picture);
		if (Photograph)
		{
			const float Size = 220.f;
			Bar(*Canvas, (Wide - Size) * 0.5f - 4.f, Y - 4.f, Size + 8.f, Size * 1.25f + 8.f, InkColour);
			Canvas->K2_DrawTexture(Photograph, FVector2D((Wide - Size) * 0.5f, Y), FVector2D(Size, Size * 1.25f), FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor(0.80f, 0.72f, 0.58f), BLEND_Opaque);
			Y += Size * 1.25f + 14.f;
		}
		Y += Line(*Canvas, Bill.Name, TEXT("BCHead.ttf"), 46.f, Y, InkColour) + 6.f;
		Bar(*Canvas, Wide * 0.5f - 90.f, Y, 180.f, 2.f, InkColour);
		Y += 12.f;
		for (const FString& Text : Bill.Lines)
		{
			if (Y < High - 210.f)
			{
				Y += Block(*Canvas, Text, TEXT("BCText.ttf"), Photograph ? 19.f : 24.f, Y, InkColour) + 6.f;
			}
		}
		Line(*Canvas, Bill.Reward, TEXT("BCHead.ttf"), 44.f, High - 176.f, InkColour);
		Block(*Canvas, Bill.Office, TEXT("BCTextBold.ttf"), 15.f, High - 106.f, InkColour);
		if (!Bill.Pencil.IsEmpty())
		{
			Line(*Canvas, Bill.Pencil, TEXT("BCText.ttf"), 20.f, High - 66.f, PencilColour);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
	Ink->SetTextureParameterValue(TEXT("Print"), Paper);
	Ink->SetTextureParameterValue(TEXT("SlateUI"), Paper);
}
