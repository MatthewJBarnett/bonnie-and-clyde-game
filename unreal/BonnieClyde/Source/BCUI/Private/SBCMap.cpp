#include "SBCMap.h"

#include "BCTestMap.h"
#include "BCUIStyle.h"
#include "BCUISubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"

namespace
{
	/** Metres from the middle of the world to its edge, which is also the edge of roadmap.png (tools/worldgen/roadmap.py). */
	constexpr float WorldHalf = 2520.f;
	constexpr float LargestScale = 8.f;

	float SmallestScale(const FVector2f& Size)
	{
		// The whole sheet from north to south.
		return FMath::Clamp(Size.Y / (2.f * WorldHalf), 0.1f, 1.f);
	}

	/** Dark letters with an edge of paper, readable on woods and houses. */
	FSlateFontInfo Printed(BCStyle::EFace Face, float Points)
	{
		FSlateFontInfo Font = BCStyle::Font(Face, Points);
		Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.80f, 0.71f, 0.50f, 0.85f));
		return Font;
	}
	constexpr float SmallScale = 0.92f;

	/** The sign printed for a place. */
	FName SignFor(FName Type)
	{
		static const TMap<FName, FName> Signs = {
			{ TEXT("bank"), TEXT("i_bank") }, { TEXT("store"), TEXT("i_shop") }, { TEXT("market"), TEXT("i_shop") }, { TEXT("cafe"), TEXT("i_food") }, { TEXT("roadside"), TEXT("i_food") },
			{ TEXT("speakeasy"), TEXT("i_drink") }, { TEXT("dancehall"), TEXT("i_drink") }, { TEXT("still"), TEXT("i_drink") }, { TEXT("safehouse"), TEXT("i_safehouse") }, { TEXT("camp"), TEXT("i_safehouse") },
			{ TEXT("police"), TEXT("i_police") }, { TEXT("prison"), TEXT("i_police") }, { TEXT("courthouse"), TEXT("i_police") }, { TEXT("fence"), TEXT("i_money") }, { TEXT("church"), TEXT("i_church") },
			{ TEXT("train_station"), TEXT("i_station") }, { TEXT("hotel"), TEXT("i_bed") }, { TEXT("motel"), TEXT("i_bed") }, { TEXT("garage"), TEXT("i_garage") }, { TEXT("racetrack"), TEXT("i_car") },
			{ TEXT("gunsmith"), TEXT("i_gun") }, { TEXT("armory"), TEXT("i_gun") }, { TEXT("clothing"), TEXT("i_wear") }, { TEXT("barber"), TEXT("i_wear") }, { TEXT("hospital"), TEXT("i_doctor") },
			{ TEXT("doctor"), TEXT("i_doctor") }, { TEXT("newspaper"), TEXT("i_news") }, { TEXT("radio"), TEXT("i_phone") }, { TEXT("ranch"), TEXT("i_horse") }, { TEXT("jewelry"), TEXT("i_valuable") } };
		return Signs.FindRef(Type);
	}

	float LineWidth(const FBCMapLine& Line, float Scale)
	{
		const float Real = Line.Width * Scale;
		switch (Line.Kind)
		{
		case EBCMapLine::Highway: return FMath::Clamp(Real, 3.6f, 30.f);
		case EBCMapLine::Road: return FMath::Clamp(Real, 2.4f, 26.f);
		case EBCMapLine::Dirt: return FMath::Clamp(Real * 0.7f, 1.4f, 14.f);
		case EBCMapLine::Street: return FMath::Clamp(Real, 1.f, 26.f);
		case EBCMapLine::Alley: return FMath::Clamp(Real, 0.6f, 12.f);
		case EBCMapLine::River: return FMath::Clamp(Real, 1.6f, 120.f);
		case EBCMapLine::Rail: return 1.6f;
		default: return 0.9f;
		}
	}
}

void SBCMap::Construct(const FArguments& Args, UBCUISubsystem& InOwner)
{
	Owner = &InOwner;
	bSmall = Args._Small;
	SetClipping(EWidgetClipping::ClipToBounds);
	SetCanTick(true);
	ForceVolatile(true);
	// In the game of one town the big map opens on that town, not on the county.
	Scale = bSmall ? SmallScale : BCTestMap::IsTownGame(InOwner.GetPlayWorld()) ? 1.7f : 0.42f;
	Centre = FBCMapData::FromWorld(InOwner.GetHud().Place);
	bOneTown = !bSmall && BCTestMap::IsTownGame(InOwner.GetPlayWorld());
	if (bOneTown && InOwner.GetHud().Shops.Num() > 2)
	{
		// The middle of the town is where its shops are. The one farm shop outside does not pull it away.
		TArray<float> X;
		TArray<float> Y;
		for (const FBCShopSign& Shop : InOwner.GetHud().Shops)
		{
			const FVector2f At = FBCMapData::FromWorld(Shop.Place);
			X.Add(At.X);
			Y.Add(At.Y);
		}
		X.Sort();
		Y.Sort();
		const FVector2f Town(X[X.Num() / 2], Y[Y.Num() / 2]);
		if (FVector2f::Distance(Town, Centre) < 160.f)
		{
			Centre = Town;
			Scale = 4.6f;
		}
	}
}

FVector2f SBCMap::ToLocal(const FVector2f& Map, const FVector2f& Size) const
{
	FVector2f D = (Map - Centre) * Scale;
	if (Turn != 0.f)
	{
		float S, C;
		FMath::SinCos(&S, &C, FMath::DegreesToRadians(-Turn));
		D = FVector2f(D.X * C - D.Y * S, D.X * S + D.Y * C);
	}
	return Size * 0.5f + D;
}

FVector2f SBCMap::ToMap(const FVector2f& Local, const FVector2f& Size) const
{
	FVector2f D = Local - Size * 0.5f;
	if (Turn != 0.f)
	{
		float S, C;
		FMath::SinCos(&S, &C, FMath::DegreesToRadians(Turn));
		D = FVector2f(D.X * C - D.Y * S, D.X * S + D.Y * C);
	}
	return Centre + D / Scale;
}

void SBCMap::CentreOn(const FVector& World)
{
	Centre = FBCMapData::FromWorld(World);
}

void SBCMap::ZoomBy(float Factor, const FVector2f& Around, const FVector2f& Size)
{
	const FVector2f Before = ToMap(Around, Size);
	Scale = FMath::Clamp(Scale * Factor, SmallestScale(Size), LargestScale);
	Centre += Before - ToMap(Around, Size);
}

void SBCMap::StayOnSheet(const FVector2f& Size, bool bPointerInMiddle)
{
	Scale = FMath::Clamp(Scale, SmallestScale(Size), LargestScale);
	const FVector2f Room(WorldHalf - Size.X * 0.5f / Scale, WorldHalf - Size.Y * 0.5f / Scale);
	const float RoomX = bPointerInMiddle ? WorldHalf : FMath::Max(0.f, Room.X);
	const float RoomY = bPointerInMiddle ? WorldHalf : FMath::Max(0.f, Room.Y);
	Centre.X = FMath::Clamp(Centre.X, -RoomX, RoomX);
	Centre.Y = FMath::Clamp(Centre.Y, -RoomY, RoomY);
}

void SBCMap::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	UBCUISubsystem* UI = Owner.Get();
	if (!UI)
	{
		return;
	}
	const FBCHudData& Hud = UI->GetHud();
	const FVector2f Size = BCStyle::V2(AllottedGeometry.GetLocalSize());
	if (bSmall)
	{
		Centre = FBCMapData::FromWorld(Hud.Place);
		Turn = UI->GetSetting(TEXT("hud.map"), 1.f) < 1.5f ? Hud.ViewYaw : 0.f;
		// Further ahead at speed.
		const float Wanted = Hud.bInCar ? FMath::GetMappedRangeValueClamped(FVector2f(400.f, 2800.f), FVector2f(0.72f, 0.40f), FMath::Abs(Hud.Car.Speed)) : SmallScale;
		Scale = FMath::FInterpTo(Scale, Wanted, InDeltaTime, 1.5f);
		return;
	}

	FVector2f Move = Stick;
	const auto Down = [this](const FKey& A, const FKey& B) { return Held.Contains(A) || Held.Contains(B) ? 1.f : 0.f; };
	Move.X += Down(EKeys::Right, EKeys::D) - Down(EKeys::Left, EKeys::A);
	Move.Y += Down(EKeys::Down, EKeys::S) - Down(EKeys::Up, EKeys::W);
	Centre += Move * (620.f * InDeltaTime / Scale);
	const float Zoom = ZoomStick + Down(EKeys::Add, EKeys::Equals) - Down(EKeys::Subtract, EKeys::Hyphen);
	if (Zoom != 0.f)
	{
		ZoomBy(FMath::Pow(3.f, Zoom * InDeltaTime), Size * 0.5f, Size);
	}
	StayOnSheet(Size, UI->IsGamepad());

	// What is under the pointer
	UnderPointer.Reset();
	const FVector2f At = UI->IsGamepad() || Pointer.X < 0.f ? Size * 0.5f : Pointer;
	if (const TSharedPtr<FBCMapData>& Map = UI->GetMap(); Map.IsValid())
	{
		float Best = 22.f;
		for (const FBCMapPlace& Place : Map->Places)
		{
			const float Distance = FVector2f::Distance(ToLocal(Place.Position, Size), At);
			if (Distance < Best && Place.Radius <= 0.f && BCTestMap::IsPlaceHere(UI->GetPlayWorld(), Place.Id))
			{
				Best = Distance;
				UnderPointer = Place.Name;
			}
		}
		const FVector2f Here = ToMap(At, Size);
		if (UnderPointer.IsEmpty())
		{
			UnderPointer = Map->FindStreet(Here);
		}
		if (const FBCMapPlace* Town = Map->FindTown(Here))
		{
			UnderPointer = UnderPointer.IsEmpty() ? Town->Name : UnderPointer + TEXT(", ") + Town->Name;
		}
	}
}

int32 SBCMap::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace BCStyle;
	const UBCUISubsystem* UI = Owner.Get();
	if (!UI)
	{
		return LayerId;
	}
	const FBCHudData& Hud = UI->GetHud();
	const FVector2f Size = V2(AllottedGeometry.GetLocalSize());
	FBCPainter P(AllottedGeometry, OutDrawElements, LayerId);
	P.Opacity = InWidgetStyle.GetColorAndOpacityTint().A;
	if (bSmall)
	{
		UI->NoteMapPainted();
	}
	else
	{
		// The big map has no paper of its own: it is the page.
		UI->NotePaper();
	}

	P.Image(Brush(TEXT("paper")), FVector2f::ZeroVector, Size, bSmall ? FLinearColor(0.80f, 0.78f, 0.74f, 0.96f) : FLinearColor(0.95f, 0.93f, 0.88f));

	// Land, woods, water and houses are one printed picture; roads, names and signs are drawn over it and stay sharp.
	const FName Sheet(TEXT("roadmap"));
	const bool bSheet = HasPicture(Sheet);
	if (bSheet)
	{
		const FVector2f Whole(2.f * WorldHalf * Scale, 2.f * WorldHalf * Scale);
		P.Turned(Brush(Sheet), ToLocal(FVector2f::ZeroVector, Size), Whole, -Turn, bSmall ? FLinearColor(0.88f, 0.87f, 0.85f, 0.97f) : FLinearColor::White);
		if (!bSmall)
		{
			const FVector2f A = ToLocal(FVector2f(-WorldHalf, -WorldHalf), Size);
			const FVector2f C = ToLocal(FVector2f(WorldHalf, WorldHalf), Size);
			P.Lines({ A, FVector2f(C.X, A.Y), C, FVector2f(A.X, C.Y), A }, FLinearColor(0.10f, 0.07f, 0.045f), 2.f);
			++P.Layer;
		}
	}

	if (bOneTown && Scale > 2.f)
	{
		// From close up the printed picture is soft: the houses once more, sharp, over their print.
		for (const FBCMapHouse& House : Hud.Houses)
		{
			const FVector2f At = ToLocal(House.Middle, Size);
			const FVector2f Wide = House.Size * Scale;
			if (At.X > -Wide.X && At.Y > -Wide.Y && At.X < Size.X + Wide.X && At.Y < Size.Y + Wide.Y)
			{
				P.Turned(Solid(), At, Wide + FVector2f(3.f, 3.f), House.Yaw - Turn, FLinearColor(0.13f, 0.035f, 0.025f));
				P.Turned(Solid(), At, Wide - FVector2f(3.f, 3.f), House.Yaw - Turn, FLinearColor(0.60f, 0.28f, 0.19f));
			}
		}
		++P.Layer;
	}
	if (bSmall)
	{
		// Quiet and darker, so that the yellow line and the marks are what one sees.
		P.Box(FVector2f::ZeroVector, Size, FLinearColor(0.055f, 0.052f, 0.050f, 0.50f));
	}

	// What the page shows, in map metres
	const FVector2f Middle = ToMap(Size * 0.5f, Size);
	const float Reach = Size.Size() * 0.5f / Scale + 20.f;
	const auto IsSeen = [&Middle, Reach](const FVector2f& Min, const FVector2f& Max)
	{
		return Min.X < Middle.X + Reach && Max.X > Middle.X - Reach && Min.Y < Middle.Y + Reach && Max.Y > Middle.Y - Reach;
	};
	const auto ToScreen = [this, &Size](const TArray<FVector2f>& Points)
	{
		TArray<FVector2f> Out;
		Out.Reserve(Points.Num());
		for (const FVector2f& Point : Points)
		{
			Out.Add(ToLocal(Point, Size));
		}
		return Out;
	};

	const TSharedPtr<FBCMapData>& Map = UI->GetMap();
	const FLinearColor Water(0.16f, 0.27f, 0.32f);
	const FLinearColor Print(0.10f, 0.07f, 0.045f);
	if (Map.IsValid())
	{
		for (const FBCMapLake& Lake : Map->Lakes)
		{
			if (!bSheet && IsSeen(Lake.Min, Lake.Max))
			{
				for (int32 Index = 0; Index + 1 < Lake.Hatch.Num(); Index += 2)
				{
					P.Lines({ ToLocal(Lake.Hatch[Index], Size), ToLocal(Lake.Hatch[Index + 1], Size) }, Water * FLinearColor(1.f, 1.f, 1.f, 0.55f), 1.f);
				}
				TArray<FVector2f> Shore = ToScreen(Lake.Outline);
				Shore.Add(FVector2f(Shore[0]));
				P.Lines(MoveTemp(Shore), Water, 2.f);
			}
		}
		++P.Layer;

		// The edges of all roads first and their middles on top, so that crossings are open.
		const float Weight = bSmall ? 1.25f : 1.f;
		for (const FBCMapLine& Line : Map->Lines)
		{
			if (!IsSeen(Line.Min, Line.Max) || (bSheet && Line.Kind == EBCMapLine::River))
			{
				continue;
			}
			const float Width = LineWidth(Line, Scale) * Weight;
			switch (Line.Kind)
			{
			case EBCMapLine::River: P.Lines(ToScreen(Line.Points), Water * FLinearColor(1.f, 1.f, 1.f, 0.8f), Width); break;
			case EBCMapLine::Highway:
			case EBCMapLine::Road: P.Lines(ToScreen(Line.Points), Print, Width + 2.4f); break;
			case EBCMapLine::Street: P.Lines(ToScreen(Line.Points), Print * FLinearColor(1.f, 1.f, 1.f, 0.8f), Width > 3.f ? Width + 1.6f : Width); break;
			case EBCMapLine::Dirt: P.Lines(ToScreen(Line.Points), FLinearColor(0.24f, 0.15f, 0.07f, 0.9f), Width); break;
			case EBCMapLine::Alley:
			case EBCMapLine::Path:
				if (Scale > 0.6f)
				{
					P.Lines(ToScreen(Line.Points), FLinearColor(0.24f, 0.15f, 0.07f, 0.55f), Width);
				}
				break;
			case EBCMapLine::Rail:
				{
					const TArray<FVector2f> Points = ToScreen(Line.Points);
					P.Lines(Points, Print, 1.6f);
					// Sleepers, one every 11 pixels
					float Next = 5.f;
					for (int32 Index = 1; Index < Points.Num(); ++Index)
					{
						const FVector2f Along = Points[Index] - Points[Index - 1];
						const float Length = Along.Size();
						if (Length < 0.01f)
						{
							continue;
						}
						const FVector2f Dir = Along / Length;
						const FVector2f Side(-Dir.Y * 3.4f, Dir.X * 3.4f);
						for (; Next < Length; Next += 11.f)
						{
							const FVector2f At = Points[Index - 1] + Dir * Next;
							if (At.X > -5.f && At.Y > -5.f && At.X < Size.X + 5.f && At.Y < Size.Y + 5.f)
							{
								P.Lines({ At - Side, At + Side }, Print, 1.4f);
							}
						}
						Next -= Length;
					}
				}
				break;
			default: break;
			}
		}
		++P.Layer;
		for (const FBCMapLine& Line : Map->Lines)
		{
			const float Width = LineWidth(Line, Scale) * Weight;
			const bool bOpen = Line.Kind == EBCMapLine::Highway || Line.Kind == EBCMapLine::Road || (Line.Kind == EBCMapLine::Street && Width > 3.f);
			if (bOpen && IsSeen(Line.Min, Line.Max))
			{
				P.Lines(ToScreen(Line.Points), Line.Kind == EBCMapLine::Highway ? FLinearColor(0.48f, 0.09f, 0.04f) : FLinearColor(0.86f, 0.78f, 0.60f), Width);
			}
		}
		++P.Layer;
	}

	// The way to the goal
	if (Hud.Route.Num() > 1)
	{
		P.Lines(ToScreen(Hud.Route), FLinearColor(0.10f, 0.05f, 0.01f, 0.9f), 9.f);
		++P.Layer;
		P.Lines(ToScreen(Hud.Route), FLinearColor(1.f, 0.62f + 0.3f * Hud.WayPulse, 0.02f + 0.5f * Hud.WayPulse), 5.5f + 4.f * Hud.WayPulse);
		++P.Layer;
	}

	// Search areas
	for (const FBCUIMarker& Marker : Hud.Markers)
	{
		if (Marker.Radius > 0.f)
		{
			P.Arc(ToLocal(FBCMapData::FromWorld(Marker.Position), Size), Marker.Radius * 0.01f * Scale, 0.f, 360.f, FLinearColor(0.55f, 0.05f, 0.02f, 0.8f), 2.f);
		}
	}
	++P.Layer;

	// Names do not lie on one another. Missions choose first, then the towns, then the places.
	TArray<FSlateRect> Taken;
	const auto Claim = [&Taken](const FString& Words, const FVector2f& Top, const FSlateFontInfo& Letters, bool bAlways)
	{
		const FVector2f Extent = Measure(Words, Letters);
		const FSlateRect Rect(Top.X - Extent.X * 0.5f - 3.f, Top.Y, Top.X + Extent.X * 0.5f + 3.f, Top.Y + Extent.Y);
		const bool bFree = !Taken.ContainsByPredicate([&Rect](const FSlateRect& Other) { return FSlateRect::DoRectanglesIntersect(Rect, Other); });
		if (bFree || bAlways)
		{
			Taken.Add(Rect);
		}
		return bFree || bAlways;
	};
	TArray<bool> bMarkerNamed;
	bMarkerNamed.Init(false, Hud.Markers.Num());
	TArray<bool> bFriendNamed;
	bFriendNamed.Init(false, Hud.Crew.Num());
	FString PointedName;
	FVector2f PointedAt = FVector2f::ZeroVector;
	float PointedFar = 24.f;
	const FVector2f PointsAt = UI->IsGamepad() || Pointer.X < 0.f ? Size * 0.5f : Pointer;
	const auto PointAt = [this, &PointedName, &PointedAt, &PointedFar, &PointsAt](const FString& Name, const FVector2f& At)
	{
		const float Far = FVector2f::Distance(At, PointsAt);
		if (bOneTown && !Name.IsEmpty() && Far < PointedFar)
		{
			PointedFar = Far;
			PointedName = Name;
			PointedAt = At;
		}
	};
	if (!bSmall && !bOneTown)
	{
		const FSlateFontInfo Letters = Printed(EFace::Bold, 13.f);
		for (int32 Index = 0; Index < Hud.Markers.Num(); ++Index)
		{
			const FBCUIMarker& Marker = Hud.Markers[Index];
			bMarkerNamed[Index] = !Marker.Label.IsEmpty() && Claim(Marker.Label, ToLocal(FBCMapData::FromWorld(Marker.Position), Size) + FVector2f(0.f, 26.f * 0.55f), Letters, Marker.Kind == TEXT("objective"));
		}
		for (int32 Index = 0; Index < Hud.Crew.Num(); ++Index)
		{
			const FBCCrewView& Member = Hud.Crew[Index];
			bFriendNamed[Index] = Member.bHasPlace && !Member.bLocal && Claim(Member.Name, ToLocal(FBCMapData::FromWorld(Member.Place), Size) + FVector2f(0.f, 14.f), Letters, false);
		}
	}

	if (Map.IsValid())
	{
		if (!bSmall && !bOneTown && Scale > 1.1f)
		{
			// Street names along the street
			const FSlateFontInfo Small = Printed(EFace::Text, 13.f);
			TSet<FString> Done;
			for (const FBCMapLine& Line : Map->Lines)
			{
				if (Line.Name.IsEmpty() || Line.Kind == EBCMapLine::Path || Line.Points.Num() < 2 || !IsSeen(Line.Min, Line.Max) || Done.Contains(Line.Name))
				{
					continue;
				}
				const int32 Half = Line.Points.Num() / 2;
				const FVector2f A = ToLocal(Line.Points[Half - 1], Size);
				const FVector2f B = ToLocal(Line.Points[Half], Size);
				const FVector2f Words = Measure(Line.Name, Small);
				if (FVector2f::Distance(ToLocal(Line.Points[0], Size), ToLocal(Line.Points.Last(), Size)) < Words.X * 0.9f)
				{
					continue;
				}
				float Angle = FMath::Atan2(B.Y - A.Y, B.X - A.X);
				if (FMath::Abs(Angle) > HALF_PI)
				{
					Angle += Angle > 0.f ? -PI : PI;
				}
				const FSlateRenderTransform Rotate{ FQuat2f(Angle) };
				FSlateDrawElement::MakeText(OutDrawElements, P.Layer, AllottedGeometry.ToPaintGeometry(Words, FSlateLayoutTransform((A + B) * 0.5f - Words * 0.5f), Rotate, FVector2f(0.5f, 0.5f)), Line.Name, Small, ESlateDrawEffect::None, P.Tint(Print));
				Done.Add(Line.Name);
			}
			++P.Layer;
		}
		if (!bSmall && Scale < 1.4f)
		{
			for (const FBCMapPlace& Place : Map->Places)
			{
				if (Place.Radius > 0.f && BCTestMap::IsPlaceHere(UI->GetPlayWorld(), Place.Id))
				{
					// Above the houses of a town, so that both can be read; Dallas is large enough to carry its name.
					const float Letters = Place.Radius > 400.f ? 30.f : 20.f;
					const FVector2f Top = ToLocal(Place.Position, Size) - FVector2f(0.f, Place.Radius > 400.f ? Letters : Place.Radius * Scale + Letters * 1.6f);
					const FSlateFontInfo Head = Printed(EFace::Head, Letters);
					Claim(Place.Name.ToUpper(), Top, Head, true);
					P.Text(Place.Name.ToUpper(), Top, Head, FLinearColor(0.06f, 0.035f, 0.02f, 0.95f), 0.5f);
				}
			}
		}
		const FSlateFontInfo PlaceLetters = Printed(EFace::Text, 13.f);
		/** Small and white on dark, so that they are never taken for a goal. */
		const auto ShopSign = [&P](FName Icon, const FVector2f& At, float Mark)
		{
			P.Box(At - FVector2f(Mark, Mark) * 0.5f - FVector2f(2.f, 2.f), FVector2f(Mark + 4.f, Mark + 4.f), FLinearColor(0.03f, 0.025f, 0.02f, 0.88f));
			P.Image(Brush(Icon), At - FVector2f(Mark, Mark) * 0.5f, FVector2f(Mark, Mark), FLinearColor(0.95f, 0.93f, 0.88f));
		};
		for (const FBCMapPlace& Place : Map->Places)
		{
			const FVector2f At = ToLocal(Place.Position, Size);
			if (At.X < -80.f || At.Y < -30.f || At.X > Size.X + 80.f || At.Y > Size.Y + 30.f || !BCTestMap::IsPlaceHere(UI->GetPlayWorld(), Place.Id))
			{
				continue;
			}
			if (Place.Radius > 0.f || bSmall)
			{
				continue;
			}
			const FName Sign = SignFor(Place.Type);
			const float Mark = FMath::Clamp(9.f + Scale * 9.f, 12.f, 18.f);
			if (!Sign.IsNone())
			{
				ShopSign(Sign, At, Mark);
			}
			else
			{
				P.Box(At - FVector2f(3.f, 3.f), FVector2f(6.f, 6.f), Print);
			}
			PointAt(Place.Name, At);
			if (!bOneTown && Scale > 0.34f && Claim(Place.Name, At + FVector2f(0.f, Mark * 0.55f), PlaceLetters, false))
			{
				P.Text(Place.Name, At + FVector2f(0.f, Mark * 0.55f), PlaceLetters, Print, 0.5f);
			}
		}
		TArray<FVector2f> Signs;
		for (const FBCShopSign& Shop : Hud.Shops)
		{
			const FVector2f At = ToLocal(FBCMapData::FromWorld(Shop.Place), Size);
			if (bSmall || Scale < 0.3f || At.X < 0.f || At.Y < 0.f || At.X > Size.X || At.Y > Size.Y
				|| Hud.Tills.ContainsByPredicate([&Shop](const FBCShopSign& Till) { return Till.Place.Equals(Shop.Place, 10.0); }))
			{
				continue;
			}
			const float Mark = FMath::Clamp(8.f + Scale * 7.f, 11.f, 17.f);
			if (Signs.ContainsByPredicate([&At, Mark](const FVector2f& Other) { return FMath::Abs(Other.X - At.X) < Mark + 5.f && FMath::Abs(Other.Y - At.Y) < Mark + 5.f; }))
			{
				// No room for a second sign: a small white square says that there is a shop as well. Closer up it gets its sign.
				P.Box(At - FVector2f(3.f, 3.f), FVector2f(6.f, 6.f), FLinearColor(0.03f, 0.025f, 0.02f));
				P.Box(At - FVector2f(2.f, 2.f), FVector2f(4.f, 4.f), FLinearColor(0.95f, 0.93f, 0.88f));
				continue;
			}
			Signs.Add(At);
			ShopSign(Shop.Icon, At, Mark);
			PointAt(Shop.Name, At);
			if (!bOneTown && Scale > 2.4f && Claim(Shop.Name, At + FVector2f(0.f, Mark * 0.6f), PlaceLetters, false))
			{
				P.Text(Shop.Name, At + FVector2f(0.f, Mark * 0.6f), PlaceLetters, Print, 0.5f);
			}
		}
		// Stores that can be robbed. The nearest come first and keep their place. Not on the small map: HUD.md.
		TArray<FVector2f> Money;
		for (const FBCShopSign& Till : Hud.Tills)
		{
			const FVector2f At = ToLocal(FBCMapData::FromWorld(Till.Place), Size);
			const float Mark = FMath::Clamp(9.f + Scale * 8.f, 13.f, 19.f);
			if (bSmall || At.X < Mark || At.Y < Mark || At.X > Size.X - Mark || At.Y > Size.Y - Mark
				|| Money.ContainsByPredicate([&At, Mark](const FVector2f& Other) { return FMath::Abs(Other.X - At.X) < Mark + 3.f && FMath::Abs(Other.Y - At.Y) < Mark + 3.f; }))
			{
				continue;
			}
			Money.Add(At);
			ShopSign(Till.Icon, At, Mark);
			PointAt(Till.Name, At);
		}
		++P.Layer;
	}

	/** Keeps a sign inside the small map when it is further away. */
	const auto Hold = [this, &Size](FVector2f At, bool bEdge, bool& bOutside)
	{
		constexpr float Border = 13.f;
		bOutside = At.X < Border || At.Y < Border || At.X > Size.X - Border || At.Y > Size.Y - Border;
		if (bOutside && bEdge && bSmall)
		{
			const FVector2f D = At - Size * 0.5f;
			const float K = FMath::Min((Size.X * 0.5f - Border) / FMath::Max(1.f, FMath::Abs(D.X)), (Size.Y * 0.5f - Border) / FMath::Max(1.f, FMath::Abs(D.Y)));
			At = Size * 0.5f + D * FMath::Min(1.f, K);
			bOutside = false;
		}
		return At;
	};

	int32 CardOf = INDEX_NONE;
	FVector2f CardAt = FVector2f::ZeroVector;
	for (int32 MarkerIndex = 0; MarkerIndex < Hud.Markers.Num() && !bSmall; ++MarkerIndex)
	{
		const FBCUIMarker& Marker = Hud.Markers[MarkerIndex];
		bool bOutside = false;
		const FVector2f At = Hold(ToLocal(FBCMapData::FromWorld(Marker.Position), Size), Marker.bEdge || MarkerIndex == Hud.GoalOf, bOutside);
		if (bOutside)
		{
			continue;
		}
		if (Marker.Kind == TEXT("door"))
		{
			// A door that opens. Small, so that a street of them hides nothing.
			P.Box(At - FVector2f(2.5f, 2.5f), FVector2f(5.f, 5.f), Print);
			continue;
		}
		const bool bBad = Marker.Kind == TEXT("danger") || Marker.Kind == TEXT("police");
		const bool bStory = Marker.Kind == TEXT("mission_story");
		const bool bJob = bStory || Marker.Kind == TEXT("mission_side");
		// One way to go, the same as on the strip and in the world. The other marks of the step are ordinary signs.
		// Without a job going on, the next job is the way to go, and then it has the sign of the goal here as well.
		const bool bNext = Hud.GoalOf == INDEX_NONE && Hud.bWay && MarkerIndex == Hud.JobOf && Hud.Way3.Equals(Marker.Position, 1.0);
		const bool bGoal = MarkerIndex == Hud.GoalOf || bNext;
		if (bJob || bGoal)
		{
			// The three that matter: their own shape and colour, larger than all others, and with their name.
			const float Big = (bGoal || bStory ? 32.f : 28.f) * (bSmall ? 0.85f : 1.f);
			P.Image(Brush(bGoal ? FName(TEXT("i_goal")) : JobIcon(bStory)), At - FVector2f(Big, Big) * 0.5f, FVector2f(Big, Big), FLinearColor::White);
			if (!bSmall && (bMarkerNamed[MarkerIndex] || bGoal))
			{
				const FString Far = bGoal ? BCStyle::Distance(FVector::Dist2D(Marker.Position, Hud.Place)) : FString();
				P.Text(Marker.Label.IsEmpty() ? Far : bGoal ? Marker.Label + TEXT(", ") + Far : Marker.Label, At + FVector2f(0.f, Big * 0.55f), Printed(EFace::Bold, 14.f), Ink, 0.5f);
			}
			if (bGoal)
			{
				UI->NoteGoal(2, Marker.Position);
			}
			if (!bSmall && !Marker.Card.Title.IsEmpty() && FVector2f::Distance(At, UI->IsGamepad() || Pointer.X < 0.f ? Size * 0.5f : Pointer) < 22.f)
			{
				CardOf = MarkerIndex;
				CardAt = At + FVector2f(24.f, 12.f);
			}
			continue;
		}
		PointAt(Marker.Label, At);
		const FName Sign(*(TEXT("i_") + Marker.Kind.ToString()));
		const float Mark = bSmall ? 16.f : 20.f;
		P.Opacity = 0.75f * InWidgetStyle.GetColorAndOpacityTint().A;
		P.Image(Brush(HasPicture(Sign) ? Sign : FName(TEXT("i_objective"))), At - FVector2f(Mark, Mark) * 0.5f + FVector2f(1.f, 1.f), FVector2f(Mark, Mark), FLinearColor(0.f, 0.f, 0.f, 0.6f));
		P.Image(Brush(HasPicture(Sign) ? Sign : FName(TEXT("i_objective"))), At - FVector2f(Mark, Mark) * 0.5f, FVector2f(Mark, Mark), bBad ? EnemyRed : FLinearColor(0.20f, 0.12f, 0.07f));
		P.Opacity = InWidgetStyle.GetColorAndOpacityTint().A;
		if (bMarkerNamed[MarkerIndex])
		{
			P.Text(Marker.Label, At + FVector2f(0.f, Mark * 0.55f), Printed(EFace::Bold, 13.f), Red, 0.5f);
		}
	}

	if (bSmall && Hud.bWay)
	{
		bool bOutside = false;
		const FVector2f At = Hold(ToLocal(FBCMapData::FromWorld(Hud.Way3), Size), true, bOutside);
		const float Mark = 20.f * (1.f + 0.6f * Hud.WayPulse);
		P.Image(Brush(TEXT("i_goal")), At - FVector2f(Mark, Mark) * 0.5f, FVector2f(Mark, Mark), FLinearColor::White);
		UI->NoteGoal(1, Hud.Way3);
	}
	// Who is dangerous and who is not: a red dot, a blinking badge, a blue dot.
	const bool bRed = FMath::Fmod(FPlatformTime::Seconds(), 0.8) < 0.4;
	for (const FBCBlip& Blip : Hud.Blips)
	{
		const AActor* Who = Blip.Actor.Get();
		bool bOutside = false;
		const FVector2f At = Who ? Hold(ToLocal(FBCMapData::FromWorld(Who->GetActorLocation()), Size), false, bOutside) : FVector2f::ZeroVector;
		if (!Who || bOutside)
		{
			continue;
		}
		if (Blip.Kind == FBCBlip::EKind::Police && !bSmall)
		{
			P.Image(Brush(TEXT("i_police")), At - FVector2f(11.f, 11.f), FVector2f(22.f, 22.f), FLinearColor(1.f, 1.f, 1.f));
			P.Image(Brush(TEXT("i_police")), At - FVector2f(9.f, 9.f), FVector2f(18.f, 18.f), PoliceBlink(bRed));
			continue;
		}
		P.Arc(At, 4.f, 0.f, 360.f, FLinearColor(0.02f, 0.015f, 0.01f), 9.f);
		++P.Layer;
		P.Arc(At, 2.8f, 0.f, 360.f, Blip.Kind == FBCBlip::EKind::Friend ? FriendBlue : EnemyRed, 6.f);
		++P.Layer;
	}

	// Everybody in the crew, wherever they are; ourselves last, on top.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (int32 Index = 0; Index < Hud.Crew.Num(); ++Index)
		{
			const FBCCrewView& Member = Hud.Crew[Index];
			if (Member.bLocal != (Pass == 1))
			{
				continue;
			}
			const FLinearColor Colour = CrewColour(Member.Slot);
			if (Member.bWaypoint && !bSmall)
			{
				bool bOutside = false;
				const FVector2f Flag = Hold(ToLocal(FBCMapData::FromWorld(Member.Waypoint), Size), Member.bLocal, bOutside);
				if (!bOutside)
				{
					P.Image(Brush(TEXT("i_waypoint")), Flag - FVector2f(6.f, 23.f), FVector2f(25.f, 25.f), Print);
					P.Image(Brush(TEXT("i_waypoint")), Flag - FVector2f(7.f, 24.f), FVector2f(25.f, 25.f), Colour);
				}
			}
			if (!Member.bHasPlace)
			{
				continue;
			}
			bool bOutside = false;
			const FVector2f At = Hold(ToLocal(FBCMapData::FromWorld(Member.Place), Size), true, bOutside);
			if (bOutside)
			{
				continue;
			}
			const float Mark = Member.bLocal ? 25.f : 22.f;
			const FName Sign = Member.Condition == EBCCondition::Down ? TEXT("i_down") : TEXT("i_player");
			const float Heading = Member.Condition == EBCCondition::Down ? 0.f : (Member.bLocal ? Hud.ViewYaw : Member.Yaw) - Turn;
			P.Turned(Brush(Sign), At, FVector2f(Mark + 7.f, Mark + 7.f), Heading, Ink);
			P.Turned(Brush(Sign), At, FVector2f(Mark, Mark), Heading, Member.bAway ? FLinearColor(0.4f, 0.38f, 0.34f) : Member.bLocal ? FLinearColor::White : FriendBlue);
			if (!Member.bLocal && !bSmall)
			{
				// The number tells friends apart without colour.
				P.Text(!bFriendNamed[Index] ? FString::FromInt(Member.Slot + 1) : Member.Name, At + FVector2f(0.f, Mark * 0.6f), Font(EFace::Bold, bSmall ? 9.f : 12.f), Ink, 0.5f);
			}
		}
	}
	for (const FBCPingView& Ping : Hud.Pings)
	{
		const FVector2f At = ToLocal(FBCMapData::FromWorld(Ping.Position), Size);
		const float Wave = FMath::Frac(Ping.Age * 0.9f);
		P.Arc(At, 6.f + 20.f * Wave, 0.f, 360.f, FriendBlue * FLinearColor(1.f, 1.f, 1.f, 1.f - Wave), 3.f);
	}
	++P.Layer;

	if (bSmall)
	{
		// North
		const float Angle = FMath::DegreesToRadians(-Turn);
		const FVector2f Way(FMath::Sin(Angle), -FMath::Cos(Angle));
		// On the edge of the map, on whichever side is reached first.
		const float Most = FMath::Max(FMath::Abs(Way.X) / (Size.X * 0.5f - 13.f), FMath::Abs(Way.Y) / (Size.Y * 0.5f - 13.f));
		const FVector2f North = Size * 0.5f + Way / Most;
		P.Text(TEXT("N"), North - FVector2f(0.f, 10.f), Font(EFace::Bold, 14.f), Cream, 0.5f, true);
	}
	else
	{
		P.Image(Brush(TEXT("compass")), FVector2f(Size.X - 170.f, 22.f), FVector2f(148.f, 148.f), FLinearColor(0.10f, 0.07f, 0.045f, 0.75f));
		P.Text(TEXT("N"), FVector2f(Size.X - 96.f, 4.f), Font(EFace::Head, 15.f), Print, 0.5f);
		// Scale of miles
		const float Quarter = 402.3f * Scale;
		const FVector2f Foot(26.f, Size.Y - 34.f);
		P.Lines({ Foot + FVector2f(0.f, -6.f), Foot, Foot + FVector2f(Quarter, 0.f), Foot + FVector2f(Quarter, -6.f) }, Print, 2.f);
		P.Text(TEXT("a quarter of a mile"), Foot + FVector2f(0.f, 4.f), Font(EFace::Text, 13.f), Print);
		if (UI->IsGamepad())
		{
			const FVector2f C = Size * 0.5f;
			P.Lines({ C - FVector2f(13.f, 0.f), C - FVector2f(4.f, 0.f) }, Ink, 2.f);
			P.Lines({ C + FVector2f(4.f, 0.f), C + FVector2f(13.f, 0.f) }, Ink, 2.f);
			P.Lines({ C - FVector2f(0.f, 13.f), C - FVector2f(0.f, 4.f) }, Ink, 2.f);
			P.Lines({ C + FVector2f(0.f, 4.f), C + FVector2f(0.f, 13.f) }, Ink, 2.f);
		}
		P.Image(Brush(TEXT("vignette")), FVector2f::ZeroVector, Size, FLinearColor(0.12f, 0.07f, 0.03f, 0.45f));
		if (CardOf != INDEX_NONE)
		{
			const FBCUIMarker& Job = Hud.Markers[CardOf];
			PaintJobCard(P, Job.Card, BCStyle::Distance(FVector::Dist2D(Job.Position, Hud.Place)), CardAt, Size);
		}
		else if (!PointedName.IsEmpty())
		{
			const FSlateFontInfo Letters = Printed(EFace::Bold, 14.f);
			const FVector2f Extent = Measure(PointedName, Letters);
			const float Half = Extent.X * 0.5f + 12.f;
			const FVector2f Top(FMath::Clamp(PointedAt.X, Half, FMath::Max(Half, Size.X - Half)), FMath::Max(4.f, PointedAt.Y - 22.f - Extent.Y));
			P.Box(Top - FVector2f(Extent.X * 0.5f + 8.f, 3.f), Extent + FVector2f(16.f, 6.f), FLinearColor(0.93f, 0.87f, 0.74f, 0.95f));
			P.Text(PointedName, Top, Letters, Ink, 0.5f);
		}
	}
	return P.Layer;
}

void SBCMap::SetWaypointAt(const FVector2f& Local, const FVector2f& Size)
{
	UBCUISubsystem* UI = Owner.Get();
	if (!UI)
	{
		return;
	}
	const FVector2f Here = ToMap(Local, Size);
	FVector Old;
	// Again on the flag takes it away.
	if (UI->GetWaypoint(Old) && FVector2f::Distance(ToLocal(FBCMapData::FromWorld(Old), Size), Local) < 16.f)
	{
		UI->ClearWaypoint();
		UI->PlaySound(TEXT("ui_back"));
	}
	else if (FMath::Abs(Here.X) < WorldHalf && FMath::Abs(Here.Y) < WorldHalf)
	{
		UI->SetWaypoint(FBCMapData::ToWorld(Here));
		UI->PlaySound(TEXT("pencil"));
	}
}

FReply SBCMap::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bSmall)
	{
		return FReply::Unhandled();
	}
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (UBCUISubsystem* UI = Owner.Get())
		{
			UI->ClearWaypoint();
		}
		return FReply::Handled();
	}
	bPressed = true;
	bDragged = false;
	PressedAt = BCStyle::V2(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	return FReply::Handled().CaptureMouse(SharedThis(this)).SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

FReply SBCMap::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bPressed)
	{
		return FReply::Unhandled();
	}
	bPressed = false;
	if (!bDragged)
	{
		SetWaypointAt(BCStyle::V2(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())), BCStyle::V2(MyGeometry.GetLocalSize()));
	}
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SBCMap::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2f Now = BCStyle::V2(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	if (bPressed)
	{
		if (FVector2f::Distance(Now, PressedAt) > 5.f)
		{
			bDragged = true;
		}
		if (bDragged)
		{
			Centre -= (Now - Pointer) / Scale;
		}
	}
	Pointer = Now;
	return FReply::Unhandled();
}

FReply SBCMap::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bSmall)
	{
		return FReply::Unhandled();
	}
	// By how much, not only which way: a trackpad sends many small steps, and some of nothing at all.
	ZoomBy(FMath::Pow(1.2f, FMath::Clamp(MouseEvent.GetWheelDelta(), -1.f, 1.f)), BCStyle::V2(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())), BCStyle::V2(MyGeometry.GetLocalSize()));
	return FReply::Handled();
}

FReply SBCMap::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	static const TSet<FKey> Moves = { EKeys::Left, EKeys::Right, EKeys::Up, EKeys::Down, EKeys::A, EKeys::D, EKeys::W, EKeys::S, EKeys::Add, EKeys::Subtract, EKeys::Equals, EKeys::Hyphen };
	if (Moves.Contains(Key))
	{
		Held.Add(Key);
		return FReply::Handled();
	}
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom))
	{
		const FVector2f Size = BCStyle::V2(MyGeometry.GetLocalSize());
		SetWaypointAt(Size * 0.5f, Size);
		return FReply::Handled();
	}
	if (Key == EKeys::Gamepad_FaceButton_Left || Key == EKeys::X)
	{
		if (UBCUISubsystem* UI = Owner.Get())
		{
			UI->ClearWaypoint();
		}
		return FReply::Handled();
	}
	if (Key == EKeys::H || Key == EKeys::Gamepad_RightThumbstick)
	{
		if (UBCUISubsystem* UI = Owner.Get())
		{
			CentreOn(UI->GetHud().Place);
		}
		return FReply::Handled();
	}
	// The sticks move the map; without this they would also move the focus away from it.
	static const TSet<FKey> Sticks = { EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right,
		EKeys::Gamepad_RightStick_Up, EKeys::Gamepad_RightStick_Down, EKeys::Gamepad_RightStick_Left, EKeys::Gamepad_RightStick_Right };
	return Sticks.Contains(Key) ? FReply::Handled() : FReply::Unhandled();
}

FReply SBCMap::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return Held.Remove(InKeyEvent.GetKey()) > 0 ? FReply::Handled() : FReply::Unhandled();
}

FReply SBCMap::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	const FKey Key = InAnalogInputEvent.GetKey();
	const float Raw = InAnalogInputEvent.GetAnalogValue();
	const float Value = FMath::Abs(Raw) < 0.18f ? 0.f : Raw;
	if (Key == EKeys::Gamepad_LeftX) { Stick.X = Value; }
	else if (Key == EKeys::Gamepad_LeftY) { Stick.Y = -Value; }
	else if (Key == EKeys::Gamepad_RightY) { ZoomStick = Value; }
	else if (Key == EKeys::Gamepad_RightTriggerAxis) { ZoomStick = Value; }
	else if (Key == EKeys::Gamepad_LeftTriggerAxis) { ZoomStick = -Value; }
	else { return FReply::Unhandled(); }
	return FReply::Handled();
}

void SBCMap::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	Held.Reset();
	Stick = FVector2f::ZeroVector;
	ZoomStick = 0.f;
	SLeafWidget::OnFocusLost(InFocusEvent);
}
