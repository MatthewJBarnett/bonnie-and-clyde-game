#include "SBCHud.h"

#include "BCTestMap.h"
#include "BCInputSubsystem.h"
#include "BCUIStyle.h"
#include "BCUISubsystem.h"
#include "HAL/PlatformTime.h"
#include "SBCMap.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"

using namespace BCStyle;

namespace BCWeapons
{
	struct FEntry
	{
		const TCHAR* Name;
		int32 Place;
		/** 0 none, 1 gun, 2 thrown */
		int32 Kind;
	};

	const FEntry* Find(FName Weapon)
	{
		static const TMap<FName, FEntry> Table = {
			{ TEXT("fists"), { TEXT("Fists"), 0, 0 } }, { TEXT("knife"), { TEXT("Bowie knife"), 0, 0 } }, { TEXT("bat"), { TEXT("Ash bat"), 0, 0 } },
			{ TEXT("revolver"), { TEXT(".38 revolver"), 1, 1 } }, { TEXT("colt45"), { TEXT("Colt .45 automatic"), 1, 1 } },
			{ TEXT("sawed_off"), { TEXT("Sawed-off shotgun"), 2, 1 } }, { TEXT("shotgun"), { TEXT("Pump shotgun"), 2, 1 } },
			{ TEXT("rifle"), { TEXT("Springfield rifle"), 3, 1 } }, { TEXT("lever_rifle"), { TEXT("Lever-action carbine"), 3, 1 } }, { TEXT("bar"), { TEXT("Browning automatic rifle"), 4, 1 } },
			{ TEXT("thompson"), { TEXT("Thompson gun"), 5, 1 } }, { TEXT("dynamite"), { TEXT("Stick of dynamite"), 6, 2 } },
			{ TEXT("molotov"), { TEXT("Bottle of gasoline"), 7, 2 } }, { TEXT("tear_gas"), { TEXT("Tear-gas bomb"), 7, 2 } } };
		return Table.Find(Weapon);
	}

	FString Name(FName Weapon)
	{
		const FEntry* Entry = Find(Weapon);
		return Entry ? FString(Entry->Name) : FName::NameToDisplayString(Weapon.ToString(), false);
	}

	int32 WheelPlace(FName Weapon)
	{
		const FEntry* Entry = Find(Weapon);
		return Entry ? Entry->Place : 7;
	}

	bool HasRounds(FName Weapon)
	{
		const FEntry* Entry = Find(Weapon);
		return Entry ? Entry->Kind == 1 : true;
	}

	bool IsThrown(FName Weapon)
	{
		const FEntry* Entry = Find(Weapon);
		return Entry && Entry->Kind == 2;
	}
}

namespace
{
	const FLinearColor Shade(0.f, 0.f, 0.f, 0.55f);
	/** Room between the small map and the lower edge of the screen: health, the street, the day and the hour. */
	const float UnderMap = 108.f;

	FLinearColor ToneColour(EBCUITone Tone)
	{
		switch (Tone)
		{
		case EBCUITone::Good: return Green;
		case EBCUITone::Bad: return Red;
		case EBCUITone::Law: return Blue;
		case EBCUITone::Money: return Gold;
		default: return Ink;
		}
	}

	/** In at once, out in the last half second. */
	float Show(float Age, float Life)
	{
		return FMath::Clamp(FMath::Min(Age / 0.18f, (Life - Age) / 0.5f), 0.f, 1.f);
	}
}

// ---------------------------------------------------------------- frame

void SBCHud::Construct(const FArguments& Args, UBCUISubsystem& InOwner)
{
	Owner = &InOwner;
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBCInstruments, InOwner)
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(38.f, 0.f, 0.f, UnderMap))
		[
			SNew(SBox).WidthOverride(268.f).HeightOverride(200.f).Visibility(this, &SBCHud::GetMapVisibility)
			[
				SNew(SBCMap, InOwner).Small(true)
			]
		]
	];
}

EVisibility SBCHud::GetMapVisibility() const
{
	const UBCUISubsystem* UI = Owner.Get();
	if (!UI)
	{
		return EVisibility::Collapsed;
	}
	const FBCHudData& Hud = UI->GetHud();
	return Hud.bPlaying && !Hud.bHidden && Hud.Letterbox <= 0.f && UI->GetSetting(TEXT("hud.map"), 1.f) > 0.5f ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

void SBCInstruments::Construct(const FArguments& Args, UBCUISubsystem& InOwner)
{
	Owner = &InOwner;
	ForceVolatile(true);
}

void SBCInstruments::Plate(FBCPainter& P, const FVector2f& Position, const FVector2f& Size) const
{
	const bool bStrong = Owner->GetSetting(TEXT("access.contrast"), 0.f) > 0.5f;
	// Two layers, so that the edge is soft. Always there: cream letters on a cream street cannot be read.
	P.Box(Position - FVector2f(14.f, 10.f), Size + FVector2f(28.f, 20.f), FLinearColor(0.f, 0.f, 0.f, bStrong ? 0.5f : 0.16f));
	P.Box(Position - FVector2f(10.f, 6.f), Size + FVector2f(20.f, 12.f), FLinearColor(0.f, 0.f, 0.f, bStrong ? 0.82f : 0.34f));
}

int32 SBCInstruments::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const UBCUISubsystem* UI = Owner.Get();
	if (!UI)
	{
		return LayerId;
	}
	const FBCHudData& Hud = UI->GetHud();
	const FVector2f Size = V2(AllottedGeometry.GetLocalSize());
	FBCPainter P(AllottedGeometry, OutDrawElements, LayerId);
	UI->NotePainted();
	FBCPainter::Heard = UI->GetWordSink();
	if (FBCPainter::Heard)
	{
		FBCPainter::Heard->Reset();
	}

	if (Hud.bPlaying && !Hud.bHidden && Hud.Letterbox < 0.5f)
	{
		PaintHurt(P, Size);
		PaintStrip(P, Size);
		if (!Hud.bWheel)
		{
			PaintReticle(P, Size);
		}
		PaintBody(P, Size);
		PaintWeapon(P, Size);
		PaintCar(P, Size);
		PaintLaw(P, Size);
		PaintCrew(P, Size);
		const float Below = PaintTask(P, Size);
		PaintKeys(P, Size);
		PaintPrompts(P, Size);
		// Over the instruments: the way to go is never hidden.
		PaintSigns(P, Size);
		PaintNews(P, Size, Below);
	}
	if (Hud.Letterbox > 0.f)
	{
		const float Bar = Size.Y * 0.105f * Hud.Letterbox;
		P.Box(FVector2f::ZeroVector, FVector2f(Size.X, Bar), FLinearColor::Black);
		P.Box(FVector2f(0.f, Size.Y - Bar), FVector2f(Size.X, Bar), FLinearColor::Black);
		if (Hud.Letterbox > 0.99f && Hud.Prompts.Num() > 0)
		{
			// During a scene only: skip it, and how many want to.
			const FBCUIPrompt& Skip = Hud.Prompts[0];
			const FString Words = Skip.Detail.IsEmpty() ? Skip.Text : Skip.Text + TEXT("  ") + Skip.Detail;
			const float Width = P.Text(Words, FVector2f(Size.X - 40.f, Size.Y - Bar * 0.5f - 11.f), Font(EFace::Text, 14.f), Cream, 1.f);
			P.Text((Skip.bHold ? TEXT("Hold [") : TEXT("[")) + Owner->GetKeyLabel(Skip.InputAction) + TEXT("]"), FVector2f(Size.X - 52.f - Width, Size.Y - Bar * 0.5f - 11.f), Font(EFace::Bold, 14.f), Cream, 1.f);
		}
	}
	PaintCards(P, Size);
	if (Hud.bWheel)
	{
		PaintWheel(P, Size);
	}
	if (Hud.Fade > 0.001f)
	{
		P.Box(FVector2f::ZeroVector, Size, FLinearColor(0.f, 0.f, 0.f, Hud.Fade));
		if (const FBCStill* Still = UI->GetStill())
		{
			PaintStill(P, Size, *Still);
		}
	}
	PaintSubtitles(P, Size);
	PaintConnection(P, Size);
	FBCPainter::Heard = nullptr;
	return P.Layer;
}

// ---------------------------------------------------------------- pain and aim

void SBCInstruments::PaintHurt(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	float Dark = 0.f;
	FLinearColor Colour(0.24f, 0.01f, 0.005f);
	if (Hud.Condition == EBCCondition::Down)
	{
		Dark = 0.92f;
	}
	else if (Hud.Health < 0.35f)
	{
		// Breathes slowly instead of flashing.
		Dark = (0.35f - Hud.Health) / 0.35f * (0.72f + 0.12f * FMath::Sin(Hud.Time * 3.4f));
	}
	if (Hud.Breath < 0.6f)
	{
		Dark = FMath::Max(Dark, (0.6f - Hud.Breath) * 1.4f);
		Colour = FLinearColor(0.f, 0.02f, 0.04f);
	}
	Dark = FMath::Max(Dark, Hud.Suppression * 0.45f);
	if (Dark > 0.01f)
	{
		Colour.A = FMath::Min(Dark, 0.95f);
		P.Image(Brush(TEXT("vignette")), FVector2f::ZeroVector, Size, Colour);
	}
	for (const FBCHurtMark& Hurt : Hud.Hurts)
	{
		const FVector D = Hurt.From - Hud.Place;
		const float Angle = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))) - Hud.ViewYaw;
		P.Turned(Brush(TEXT("hurt")), Size * 0.5f, FVector2f(430.f, 430.f), Angle, FLinearColor(0.75f, 0.03f, 0.015f, Hurt.Strength * FMath::Clamp(1.f - Hurt.Age / 1.6f, 0.f, 1.f)));
	}
	for (const FBCSoundSign& Sound : Hud.Sounds)
	{
		const FVector D = Sound.From - Hud.Place;
		const float Angle = FMath::DegreesToRadians(static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))) - Hud.ViewYaw);
		const FVector2f At = Size * 0.5f + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * 300.f;
		P.Image(Brush(Sound.Icon), At - FVector2f(15.f, 15.f), FVector2f(30.f, 30.f), FLinearColor(1.f, 0.88f, 0.6f, 0.9f * FMath::Clamp(1.f - Sound.Age / 1.2f, 0.f, 1.f)));
	}
}

void SBCInstruments::PaintReticle(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const FVector2f C = Size * 0.5f;
	const float Kind = Owner->GetSetting(TEXT("hud.reticle"), 1.f);
	const bool bGun = !Hud.bHolstered && !Hud.Weapon.IsNone() && BCWeapons::HasRounds(Hud.Weapon) && Hud.Condition == EBCCondition::Able;
	if (bGun && Kind > 0.5f)
	{
		const FLinearColor Line = Hud.Sight == EBCSight::Person ? FLinearColor(0.95f, 0.22f, 0.08f, 0.95f) : FLinearColor(0.95f, 0.90f, 0.78f, 0.92f);
		if (Hud.Sight == EBCSight::Blocked || Hud.Sight == EBCSight::Spared || Hud.Sight == EBCSight::Far)
		{
			// Told apart by shape: a cross lying down, the shot would hit the wall; a ring with a bar, not this one; an empty ring, too far.
			if (Hud.Sight == EBCSight::Blocked)
			{
				P.Lines({ C - FVector2f(7.f, 7.f), C + FVector2f(7.f, 7.f) }, Shade, 5.f);
				P.Lines({ C + FVector2f(-7.f, 7.f), C + FVector2f(7.f, -7.f) }, Shade, 5.f);
				++P.Layer;
				P.Lines({ C - FVector2f(6.f, 6.f), C + FVector2f(6.f, 6.f) }, Line, 2.f);
				P.Lines({ C + FVector2f(-6.f, 6.f), C + FVector2f(6.f, -6.f) }, Line, 2.f);
			}
			else
			{
				P.Arc(C, 8.f, 0.f, 360.f, Shade, 5.f);
				++P.Layer;
				P.Arc(C, 8.f, 0.f, 360.f, Line, 2.f);
				if (Hud.Sight == EBCSight::Spared)
				{
					P.Lines({ C + FVector2f(-5.5f, 5.5f), C + FVector2f(5.5f, -5.5f) }, Line, 2.f);
				}
			}
			++P.Layer;
		}
		else if (Kind > 1.5f || !Hud.bAiming)
		{
			// A dot as soon as a gun is in the hand: from the hip the shot goes there too.
			P.Box(C - FVector2f(3.f, 3.f), FVector2f(6.f, 6.f), Shade);
			P.Box(C - FVector2f(2.f, 2.f), FVector2f(4.f, 4.f), Line);
		}
		else
		{
			// Where the shots really go: the cone at this lens, in pixels.
			const float Half = FMath::Tan(FMath::DegreesToRadians(FMath::Max(10.f, Hud.VerticalFov) * 0.5f));
			const float Gap = FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(Hud.Spread)) / Half * Size.Y * 0.5f, 4.f, 220.f);
			for (const FVector2f& D : { FVector2f(1.f, 0.f), FVector2f(-1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(0.f, -1.f) })
			{
				P.Lines({ C + D * (Gap - 1.f), C + D * (Gap + 11.f) }, Shade, 4.f);
			}
			++P.Layer;
			for (const FVector2f& D : { FVector2f(1.f, 0.f), FVector2f(-1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(0.f, -1.f) })
			{
				P.Lines({ C + D * Gap, C + D * (Gap + 10.f) }, Line, 2.f);
			}
			P.Box(C - FVector2f(1.f, 1.f), FVector2f(2.f, 2.f), Line);
		}
	}
	if (Hud.HitAge < 0.3f)
	{
		const float A = 1.f - Hud.HitAge / 0.3f;
		const float R = 7.f + 8.f * (1.f - A);
		const FLinearColor Mark = (Hud.bHitKill ? FLinearColor(0.80f, 0.05f, 0.02f) : FLinearColor(1.f, 0.95f, 0.85f)) * FLinearColor(1.f, 1.f, 1.f, A);
		for (const FVector2f& D : { FVector2f(1.f, 1.f), FVector2f(-1.f, 1.f), FVector2f(1.f, -1.f), FVector2f(-1.f, -1.f) })
		{
			P.Lines({ C + D * R, C + D * (R + (Hud.bHitHead ? 12.f : 7.f)) }, Mark, Hud.bHitKill ? 3.f : 2.f);
		}
		if (Hud.bHitKill)
		{
			// A ring says it without the colour.
			P.Arc(C, R + 16.f, 0.f, 360.f, Mark, 3.f);
		}
		++P.Layer;
	}
}

// ---------------------------------------------------------------- signs in the world

void SBCInstruments::PaintStrip(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const float Half = Size.X / 6.f;
	const float Middle = Size.X * 0.5f;
	const float Top = 24.f;
	const float High = 34.f;
	// Half a turn is on the strip: a quarter to the left and a quarter to the right.
	constexpr float Reach = 90.f;
	const float Step = Half / Reach;
	Owner->NoteStrip();
	P.Box(FVector2f(Middle - Half, Top), FVector2f(Half * 2.f, High), FLinearColor(0.f, 0.f, 0.f, 0.42f));
	P.Box(FVector2f(Middle - Half, Top), FVector2f(Half * 2.f, 1.5f), FLinearColor(0.91f, 0.83f, 0.66f, 0.55f));
	P.Box(FVector2f(Middle - Half, Top + High), FVector2f(Half * 2.f, 1.5f), FLinearColor(0.91f, 0.83f, 0.66f, 0.55f));
	static const TCHAR* const Winds[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	for (int32 Tick = 0; Tick < 24; ++Tick)
	{
		const float Side = FMath::FindDeltaAngleDegrees(Hud.ViewYaw, Tick * 15.f);
		if (FMath::Abs(Side) > Reach - 4.f)
		{
			continue;
		}
		const float X = Middle + Side * Step;
		// Paler towards the ends, as if the strip went around.
		P.Opacity = FMath::Clamp((Reach - FMath::Abs(Side)) / 25.f, 0.2f, 1.f);
		if (Tick % 3 == 0)
		{
			const FSlateFontInfo Letters = Font(EFace::Bold, Tick % 6 == 0 ? 18.f : 14.f);
			P.Text(Winds[Tick / 3], FVector2f(X, Top + (High - Measure(TEXT("N"), Letters).Y) * 0.5f), Letters, Tick == 0 ? FLinearColor(0.98f, 0.42f, 0.26f) : Cream, 0.5f, true);
		}
		else
		{
			P.Box(FVector2f(X - 1.f, Top + High - 9.f), FVector2f(2.f, 8.f), Cream);
		}
	}
	P.Opacity = 1.f;
	++P.Layer;
	for (const FBCStripMark& Mark : Hud.Strip)
	{
		// What is behind waits at the end on the side one has to turn to.
		const float X = Middle + FMath::Clamp(Mark.Side, -Reach, Reach) * Step;
		const FVector2f Square(Mark.Size, Mark.Size);
		const FVector2f Corner(X - Mark.Size * 0.5f, Top + (High - Mark.Size) * 0.5f);
		P.Image(Brush(TEXT("glow")), Corner - Square * 0.35f, Square * 1.7f, FLinearColor(0.f, 0.f, 0.f, 0.6f));
		P.Image(Brush(Mark.Icon), Corner, Square, Mark.Colour);
		if (Mark.bGoal && Hud.Markers.IsValidIndex(Hud.GoalOf))
		{
			Owner->NoteGoal(0, Hud.Markers[Hud.GoalOf].Position);
		}
	}
	if (!Hud.StripWords.IsEmpty())
	{
		P.Text(Hud.StripWords, FVector2f(Middle, Top + High + 6.f), Font(EFace::Bold, 16.f), Cream, 0.5f, true);
	}
}

void SBCInstruments::PaintSigns(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.Ring.Num() > 2 && Hud.Ring.Num() == Hud.RingTop.Num())
	{
		// A ring of light on the ground, with a glow that rises from it.
		const float Pulse = 0.75f + 0.25f * FMath::Sin(Hud.Time * 3.f);
		for (int32 Index = 0; Index + 1 < Hud.Ring.Num(); ++Index)
		{
			P.Lines({ Hud.Ring[Index], FMath::Lerp(Hud.Ring[Index], Hud.RingTop[Index], Pulse) }, FLinearColor(1.f, 0.72f, 0.05f, 0.22f), 9.f);
		}
		P.Lines(Hud.Ring, FLinearColor(1.f, 0.72f, 0.05f, 0.30f), 11.f);
		P.Lines(Hud.Ring, FLinearColor(1.f, 0.85f, 0.30f, 0.95f * Pulse), 4.f);
		++P.Layer;
	}
	for (const FBCWorldSign& Sign : Hud.Signs)
	{
		P.Opacity = Sign.Alpha;
		const bool bWay = Hud.Markers.IsValidIndex(Sign.Goal);
		const float Mark = bWay ? 36.f : Sign.bEdge ? 26.f : 24.f;
		if (bWay)
		{
			Owner->NoteGoal(3, Hud.Markers[Sign.Goal].Position);
		}
		if (!Sign.Icon.IsNone())
		{
			P.Image(Brush(TEXT("glow")), Sign.Screen - FVector2f(Mark, Mark), FVector2f(Mark, Mark) * 2.f, FLinearColor(0.f, 0.f, 0.f, 0.5f));
			P.Image(Brush(Sign.Icon), Sign.Screen - FVector2f(Mark, Mark) * 0.5f, FVector2f(Mark, Mark), Sign.Colour);
		}
		if (Sign.bEdge)
		{
			const float Angle = FMath::DegreesToRadians(Sign.Angle);
			P.Turned(Brush(TEXT("i_player")), Sign.Screen + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * 24.f, FVector2f(13.f, 13.f), Sign.Angle, Sign.Colour);
		}
		// Long names at the edge stay whole.
		const auto Inside = [&](const FString& Words)
		{
			const float Half = Measure(Words, Font(EFace::Bold, 13.f)).X * 0.5f + 10.f;
			return FMath::Clamp(Sign.Screen.X, Half, FMath::Max(Half, Size.X - Half));
		};
		float Y = Sign.Screen.Y + (Sign.Icon.IsNone() ? 0.f : Mark * 0.62f);
		if (!Sign.Text.IsEmpty())
		{
			P.Text(Sign.Text, FVector2f(Inside(Sign.Text), Y), Font(EFace::Bold, 13.f), Cream, 0.5f, true);
			Y += 19.f * GetTextScale();
		}
		if (Sign.Bar >= 0.f)
		{
			P.Bar(FVector2f(Sign.Screen.X - 32.f, Y + 2.f), FVector2f(64.f, 4.f), Sign.Bar, Sign.Colour);
			Y += 10.f;
		}
		if (!Sign.Sub.IsEmpty())
		{
			P.Text(Sign.Sub, FVector2f(Inside(Sign.Sub), Y), Font(EFace::Bold, 13.f), Cream, 0.5f, true);
		}
	}
	P.Opacity = 1.f;
}

// ---------------------------------------------------------------- the person

void SBCInstruments::PaintBody(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const FVector2f Foot(38.f, Size.Y - UnderMap + 12.f);
	if (Hud.HealthShown > 0.01f)
	{
		P.Opacity = Hud.HealthShown;
		Plate(P, Foot, FVector2f(268.f, 20.f));
		P.Bar(Foot, FVector2f(268.f, 8.f), Hud.Health, Hud.Health < 0.35f ? FLinearColor(0.72f, 0.05f, 0.02f) : FLinearColor(0.82f, 0.74f, 0.56f));
		if (Hud.Breath < 0.999f)
		{
			P.Bar(Foot + FVector2f(0.f, 14.f), FVector2f(268.f, 4.f), Hud.Breath, FLinearColor(0.25f, 0.50f, 0.62f));
		}
		else if (Hud.Stamina < 0.999f)
		{
			P.Bar(Foot + FVector2f(0.f, 14.f), FVector2f(268.f, 4.f), Hud.Stamina, FLinearColor(0.78f, 0.45f, 0.08f));
		}
		P.Opacity = 1.f;
	}
	if (Hud.Condition == EBCCondition::Able && (Hud.Health < 0.35f || Hud.Breath < 0.4f))
	{
		// In words as well: the colour of a bar is not for every eye.
		P.Text(Hud.Breath < 0.4f ? TEXT("Almost out of air") : TEXT("Badly hurt"), Foot + FVector2f(280.f, -36.f), Font(EFace::Bold, 15.f), FLinearColor(1.f, 0.62f, 0.42f), 0.f, true);
	}
	if (Hud.Bags > 0)
	{
		P.Image(Brush(TEXT("i_loot")), FVector2f(318.f, Foot.Y - 10.f), FVector2f(24.f, 24.f), Cream);
		P.Text(FString::Printf(TEXT("%d"), Hud.Bags), FVector2f(346.f, Foot.Y - 9.f), Font(EFace::Bold, 13.f), Cream, 0.f, true);
	}

	const FVector2f C(Size.X * 0.5f, Size.Y * 0.64f);
	if (Hud.Condition == EBCCondition::Down)
	{
		P.Arc(C, 34.f, 0.f, 360.f, Shade, 8.f);
		++P.Layer;
		P.Arc(C, 34.f, 0.f, 360.f * (Hud.Revive > 0.f ? Hud.Revive : Hud.BleedOut), Hud.Revive > 0.f ? FLinearColor(0.85f, 0.78f, 0.55f) : FLinearColor(0.72f, 0.05f, 0.02f), 6.f);
		++P.Layer;
		P.Image(Brush(TEXT("i_down")), C - FVector2f(13.f, 13.f), FVector2f(26.f, 26.f), Cream);
		P.Text(Hud.Revive > 0.f ? FString(TEXT("Hold on!")) : FString::Printf(TEXT("Hold [%s] to give up"), *Owner->GetKeyLabel(BCInput::Interact)), C + FVector2f(0.f, 46.f), Font(EFace::Bold, 20.f), Cream, 0.5f, true);
	}
	else if (Hud.Condition == EBCCondition::Dead)
	{
		// The colours go, and one word stays.
		P.Box(FVector2f::ZeroVector, Size, FLinearColor(0.16f, 0.16f, 0.16f, 0.55f));
		P.Text(TEXT("YOU PASSED OUT"), FVector2f(Size.X * 0.5f, Size.Y * 0.40f), Font(EFace::Head, 64.f), FLinearColor(0.85f, 0.10f, 0.06f), 0.5f, true);
	}
	else if (Hud.Arriving > 0.5f && Hud.Custody != EBCCustody::Jailed && Owner->GetPage() == EBCUIPage::None)
	{
		P.Text(TEXT("Loading"), C, Font(EFace::Bold, 17.f), Cream, 0.5f, true);
	}
	else if (Owner->GetPage() == EBCUIPage::Choice)
	{
		// The question on the screen says where they are and what they can do.
	}
	else if (Hud.Custody == EBCCustody::Held)
	{
		P.Text(TEXT("ARRESTED"), FVector2f(Size.X * 0.5f, Size.Y * 0.40f), Font(EFace::Head, 64.f), Cream, 0.5f, true);
	}
	else if (Hud.Custody == EBCCustody::Jailed)
	{
		P.Text(TEXT("Jail: ") + Clock(Hud.JailLeft), C, Font(EFace::Bold, 17.f), Cream, 0.5f, true);
		if (Owner->HasChoice())
		{
			P.Text(FString::Printf(TEXT("[%s] Ways out"), *Owner->GetKeyLabel(BCInput::Menu)), C + FVector2f(0.f, 28.f), Font(EFace::Text, 15.f), Cream, 0.5f, true);
		}
	}
	else if (Hud.bBeingHeld)
	{
		P.Text(FString::Printf(TEXT("[%s] Break free"), *Owner->GetKeyLabel(BCInput::Melee)), C, Font(EFace::Bold, 16.f), Cream, 0.5f, true);
	}
	else if (Hud.Condition == EBCCondition::Surrendered)
	{
		P.Text(FString::Printf(TEXT("[%s] Hands down"), *Owner->GetKeyLabel(BCInput::Jump)), C, Font(EFace::Bold, 16.f), Cream, 0.5f, true);
	}
}

void SBCInstruments::PaintWeapon(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.WeaponShown <= 0.01f || Hud.Weapon.IsNone() || Hud.Condition != EBCCondition::Able)
	{
		return;
	}
	P.Opacity = Hud.WeaponShown;
	const float Lift = Hud.bInCar ? 158.f : 0.f;
	const FVector2f Right(Size.X - 40.f, Size.Y - 82.f - Lift);
	Plate(P, Right - FVector2f(230.f, 70.f), FVector2f(230.f, 118.f));
	const FName Picture(*(TEXT("w_") + Hud.Weapon.ToString()));
	if (HasPicture(Picture))
	{
		P.Image(Brush(Picture), Right + FVector2f(-181.f, -69.f), FVector2f(184.f, 69.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
		P.Image(Brush(Picture), Right + FVector2f(-184.f, -72.f), FVector2f(184.f, 69.f), Cream);
	}
	else
	{
		P.Text(BCWeapons::Name(Hud.Weapon), Right + FVector2f(0.f, -28.f), Font(EFace::Bold, 14.f), Cream, 1.f, true);
	}
	if (Hud.WeaponNamed > 0.f && HasPicture(Picture))
	{
		P.Text(BCWeapons::Name(Hud.Weapon), Right + FVector2f(0.f, -104.f), Font(EFace::Bold, 18.f), Cream, 1.f, true);
	}
	if (BCWeapons::HasRounds(Hud.Weapon))
	{
		const float Loose = P.Text(FString::Printf(TEXT("/ %d"), Hud.Reserve), Right + FVector2f(0.f, 7.f), Font(EFace::Bold, 19.f), Cream, 1.f, true);
		P.Text(FString::FromInt(Hud.Clip), Right + FVector2f(-Loose - 8.f, -10.f), Font(EFace::Head, 34.f), Hud.Clip == 0 ? FLinearColor(0.90f, 0.18f, 0.08f) : Cream, 1.f, true);
		if (Hud.Clip == 0 && Hud.Reserve > 0 && !Hud.bReloading)
		{
			P.Text(FString::Printf(TEXT("Press [%s] to reload"), *Owner->GetKeyLabel(BCInput::Reload)), Right + FVector2f(0.f, 36.f), Font(EFace::Bold, 16.f), Cream, 1.f, true);
		}
		else if (Hud.Clip == 0 && Hud.Reserve == 0)
		{
			P.Text(TEXT("Out of ammunition"), Right + FVector2f(0.f, 36.f), Font(EFace::Bold, 16.f), Cream, 1.f, true);
		}
	}
	else if (BCWeapons::IsThrown(Hud.Weapon))
	{
		P.Text(FString::Printf(TEXT("\u00d7 %d"), Hud.Clip), Right + FVector2f(0.f, -4.f), Font(EFace::Head, 34.f), Cream, 1.f, true);
	}
	P.Opacity = 1.f;
}

void SBCInstruments::PaintCar(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (!Hud.bInCar)
	{
		return;
	}
	// A round dial as on a dashboard of 1932, 0 to 90 miles an hour
	const float R = 66.f;
	const FVector2f C(Size.X - 40.f - R, Size.Y - 44.f - R);
	const float Mph = FMath::Abs(Hud.Car.Speed) * 0.0223694f;
	P.Image(Brush(TEXT("key_round")), C - FVector2f(R + 6.f, R + 6.f), FVector2f(R + 6.f, R + 6.f) * 2.f, FLinearColor(1.f, 1.f, 1.f, 0.95f));
	for (int32 Mark = 0; Mark <= 9; ++Mark)
	{
		const float Angle = FMath::DegreesToRadians(-135.f + 30.f * Mark);
		const FVector2f D(FMath::Sin(Angle), -FMath::Cos(Angle));
		P.Lines({ C + D * (R - 15.f), C + D * (R - 8.f) }, Ink, Mark % 3 == 0 ? 3.f : 1.5f);
		if (Mark % 3 == 0)
		{
			P.Text(FString::FromInt(Mark * 10), C + D * (R - 25.f) - FVector2f(0.f, 8.f), Font(EFace::Bold, 13.f), Ink, 0.5f);
		}
	}
	const float Needle = FMath::DegreesToRadians(-135.f + 3.f * FMath::Min(Mph, 95.f));
	const FVector2f D(FMath::Sin(Needle), -FMath::Cos(Needle));
	++P.Layer;
	P.Lines({ C - D * 10.f, C + D * (R - 12.f) }, Red, 3.f);
	++P.Layer;
	P.Box(C - FVector2f(4.f, 4.f), FVector2f(8.f, 8.f), Ink);
	P.Text(Hud.Car.Gear < 0 ? TEXT("R") : Hud.Car.Gear == 0 ? TEXT("N") : *FString::FromInt(Hud.Car.Gear), C + FVector2f(0.f, 26.f), Font(EFace::Bold, 13.f), Ink, 0.5f);

	const FVector2f Left(C.X - R - 146.f, Size.Y - 62.f);
	P.Text(Hud.Car.Name, Left + FVector2f(120.f, -48.f), Font(EFace::Bold, 13.f), Cream, 1.f, true);
	P.Text(Hud.Station, Left + FVector2f(120.f, -68.f), Font(EFace::Bold, 13.f), Cream, 1.f, true);
	const bool bFuel = !BCTestMap::IsLeftOut(Owner->GetPlayWorld(), TEXT("fuel"));
	if (bFuel)
	{
		P.Image(Brush(TEXT("i_fuel")), Left + FVector2f(-24.f, -21.f), FVector2f(17.f, 17.f), Hud.Car.Fuel < 0.12f ? FLinearColor(0.92f, 0.25f, 0.08f) : Cream);
		P.Bar(Left + FVector2f(0.f, -15.f), FVector2f(120.f, 6.f), Hud.Car.Fuel, Hud.Car.Fuel < 0.12f ? FLinearColor(0.85f, 0.15f, 0.04f) : FLinearColor(0.82f, 0.74f, 0.56f));
	}
	const float Whole = FMath::Min(Hud.Car.Health, Hud.Car.EngineHealth);
	P.Image(Brush(TEXT("i_garage")), Left + FVector2f(-24.f, -1.f), FVector2f(17.f, 17.f), Whole < 0.3f ? FLinearColor(0.92f, 0.25f, 0.08f) : Cream);
	P.Bar(Left + FVector2f(0.f, 5.f), FVector2f(120.f, 6.f), Whole, Whole < 0.3f ? FLinearColor(0.85f, 0.15f, 0.04f) : FLinearColor(0.82f, 0.74f, 0.56f));
	const TCHAR* Warning = Hud.Car.bBurning ? TEXT("Your car is on fire. Get out!") : Whole < 0.3f ? TEXT("The car is nearly wrecked") : Hud.Car.Heat > 0.85f ? TEXT("The engine is too hot") : Hud.Car.Fuel <= 0.f ? TEXT("Out of gasoline") : bFuel && Hud.Car.Fuel < 0.12f ? TEXT("Almost out of gasoline") : TEXT("");
	P.Text(Warning, Left + FVector2f(120.f, -94.f), Font(EFace::Bold, 16.f), FLinearColor(0.95f, 0.35f, 0.12f), 1.f, true);
}

// ---------------------------------------------------------------- law, money, friends

void SBCInstruments::PaintLaw(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	float X = Size.X - 40.f;
	if (Hud.Heat >= 1.f)
	{
		Plate(P, FVector2f(X - 5.f * 34.f, 34.f), FVector2f(170.f, 32.f));
		for (int32 Star = 0; Star < 5; ++Star)
		{
			// Whole ones only: each star is something that the police do. Out of their sight all of them blink.
			const float Full = Hud.Heat >= static_cast<float>(5 - Star) ? 1.f : 0.f;
			const FVector2f At(X - 30.f - Star * 34.f, 34.f);
			P.Image(Brush(TEXT("badge")), At, FVector2f(30.f, 30.f), FLinearColor(0.f, 0.f, 0.f, 0.45f));
			if (Full > 0.f)
			{
				const float Pulse = Hud.Hunt > 1 ? (FMath::Fmod(Hud.Time, 0.8f) < 0.45f ? 1.f : 0.15f) : 1.f;
				P.Image(Brush(TEXT("badge")), At, FVector2f(30.f, 30.f), FLinearColor(0.88f, 0.70f, 0.32f, (0.35f + 0.65f * Full) * Pulse));
			}
		}
	}
	float Y = Hud.Heat >= 1.f ? 74.f : 34.f;
	if (Hud.Hunt > 0)
	{
		// What to do about it is the goal: "Lose the police."
		Y += 4.f;
		if (Hud.Hunt > 1)
		{
			P.Bar(FVector2f(X - 170.f, Y), FVector2f(170.f, 5.f), Hud.HuntOver, FLinearColor(0.82f, 0.74f, 0.56f));
			Y += 14.f;
		}
	}
	if (Hud.MoneyShown > 0.f)
	{
		P.Opacity = FMath::Min(1.f, Hud.MoneyShown);
		P.Text(Money(Hud.Money), FVector2f(X, Y), Font(EFace::Head, 24.f), Cream, 1.f, true);
		if (Hud.MoneyChange != 0)
		{
			P.Text((Hud.MoneyChange > 0 ? TEXT("+") : TEXT("")) + Money(Hud.MoneyChange), FVector2f(X, Y + 36.f), Font(EFace::Bold, 14.f), Hud.MoneyChange > 0 ? FLinearColor(0.50f, 0.72f, 0.30f) : FLinearColor(0.92f, 0.32f, 0.16f), 1.f, true);
		}
		P.Opacity = 1.f;
	}
}

void SBCInstruments::PaintCrew(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.Crew.Num() < 2)
	{
		return;
	}
	float Y = Size.Y - UnderMap - 200.f - 26.f;
	for (int32 Index = Hud.Crew.Num() - 1; Index >= 0; --Index)
	{
		const FBCCrewView& Member = Hud.Crew[Index];
		if (Member.bLocal)
		{
			continue;
		}
		const FLinearColor Colour = CrewColour(Member.Slot);
		const FVector2f At(38.f, Y);
		Plate(P, At, FVector2f(200.f, 18.f));
		P.Image(Brush(TEXT("i_partner")), At + FVector2f(-1.f, -1.f), FVector2f(22.f, 22.f), Ink);
		P.Image(Brush(Member.Condition == EBCCondition::Down ? TEXT("i_down") : TEXT("i_partner")), At + FVector2f(1.f, 1.f), FVector2f(18.f, 18.f), Colour);
		P.Text(FString::FromInt(Member.Slot + 1), At + FVector2f(10.f, 1.f), Font(EFace::Bold, 13.f), Cream, 0.5f, true);
		const FString State = Member.bAway ? FString::Printf(TEXT("  lost the connection, %s"), *Clock(Member.AwayLeft)) : Member.Condition == EBCCondition::Down ? FString::Printf(TEXT("  needs help, %d%%"), FMath::RoundToInt32(Member.BleedOut * 100.f))
			: Member.Custody == EBCCustody::Held ? FString(TEXT("  is being arrested")) : Member.Custody == EBCCustody::Jailed ? FString(TEXT("  is in jail")) : Member.bWeakLine ? FString(TEXT("  bad connection")) : FString();
		const float Width = P.Text(Member.Name + State, At + FVector2f(28.f, 0.f), Font(EFace::Bold, 13.f), Member.bAway ? FLinearColor(0.6f, 0.58f, 0.52f) : Cream, 0.f, true);
		if (Member.bTalking)
		{
			P.Image(Brush(TEXT("i_phone")), At + FVector2f(34.f + Width, 0.f), FVector2f(18.f, 18.f), Cream);
		}
		P.Bar(At + FVector2f(28.f, 20.f), FVector2f(110.f, 3.f), Member.Health, Colour);
		Y -= 34.f;
	}
}

// ---------------------------------------------------------------- task and prompts

float SBCInstruments::PaintTask(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (!Hud.Line.IsEmpty() && Hud.TitleLife <= 0.f)
	{
		constexpr float Large = 5.f;
		if (Hud.LineAge < Large)
		{
			// Large in the lower middle, above the talk.
			P.Opacity = FMath::Clamp(FMath::Min(Hud.LineAge * 4.f, (Large - Hud.LineAge) * 3.f), 0.f, 1.f);
			PaintMarked(P, Hud.Line, FVector2f(Size.X * 0.5f, Size.Y * 0.70f), FMath::Min(760.f, Size.X * 0.6f), Font(EFace::Bold, 28.f), 0.5f);
			P.Opacity = 1.f;
		}
		else
		{
			PaintMarked(P, Hud.Line, FVector2f(38.f, Size.Y - UnderMap + 32.f), 330.f, Font(EFace::Bold, 17.f), 0.f);
		}
	}
	// Numbers at the top left: the time that is left, and how full something is.
	const FVector2f At(40.f, 32.f);
	const FBCUIObjective& Task = Hud.Objective;
	float Y = At.Y;
	if (Hud.bObjective && Task.TimeLeft >= 0.f)
	{
		P.Text(Clock(Task.TimeLeft), FVector2f(At.X, Y), Font(EFace::Head, 30.f), Task.TimeLeft < 10.f ? FLinearColor(0.95f, 0.22f, 0.08f) : Cream, 0.f, true);
		Y += 46.f;
	}
	if (Hud.bObjective && Task.Meter >= 0.f)
	{
		P.Text(Task.MeterLabel, FVector2f(At.X, Y), Font(EFace::Bold, 15.f), Cream, 0.f, true);
		P.Bar(FVector2f(At.X, Y + 25.f), FVector2f(220.f, 7.f), Task.Meter, Task.bMeterIsDanger ? FLinearColor(0.80f, 0.12f, 0.04f) : FLinearColor(0.82f, 0.74f, 0.56f));
		Y += 44.f;
	}
	return Y;
}

void SBCInstruments::PaintMarked(FBCPainter& P, const FString& Text, const FVector2f& At, float Width, const FSlateFontInfo& Letters, float Align) const
{
	// Words, and which of them stand between stars.
	struct FWord
	{
		FString Words;
		bool bLit = false;
		/** Glued to the one before: the full stop after a star. */
		bool bGlued = false;
	};
	TArray<FWord> Words;
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT(" "), true);
	bool bLit = false;
	for (const FString& Part : Parts)
	{
		TArray<FString> Bits;
		Part.ParseIntoArray(Bits, TEXT("*"), false);
		bool bGlued = false;
		for (int32 Index = 0; Index < Bits.Num(); ++Index)
		{
			bLit = Index > 0 ? !bLit : bLit;
			if (!Bits[Index].IsEmpty())
			{
				FWord& Word = Words.AddDefaulted_GetRef();
				Word.Words = Bits[Index];
				Word.bLit = bLit;
				Word.bGlued = bGlued;
				bGlued = true;
			}
		}
	}
	const float Space = Measure(TEXT("a a"), Letters).X - Measure(TEXT("aa"), Letters).X;
	const float High = Measure(TEXT("Ag"), Letters).Y;
	float Y = At.Y;
	int32 First = 0;
	while (First < Words.Num())
	{
		float Wide = 0.f;
		int32 End = First;
		while (End < Words.Num())
		{
			const float More = Measure(Words[End].Words, Letters).X + (End > First && !Words[End].bGlued ? Space : 0.f);
			if (End > First && !Words[End].bGlued && Wide + More > Width)
			{
				break;
			}
			Wide += More;
			++End;
		}
		float X = At.X - Wide * Align;
		for (int32 Index = First; Index < End; ++Index)
		{
			X += Index > First && !Words[Index].bGlued ? Space : 0.f;
			X += P.Text(Words[Index].Words, FVector2f(X, Y), Letters, Words[Index].bLit ? FLinearColor(1.f, 0.72f, 0.05f) : Cream, 0.f, true);
		}
		Y += High;
		First = End;
	}
}

void SBCInstruments::PaintKeys(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.KeyLines.IsEmpty() || !Hud.bKeysShown || Hud.bWheel || Hud.Condition != EBCCondition::Able)
	{
		return;
	}
	const float Row = 32.f;
	const FSlateFontInfo Letters = Font(EFace::Bold, 15.f);
	const auto KeysWide = [](const FBCKeyLine& Line)
	{
		float Wide = 0.f;
		for (const FString& Label : Line.Keys)
		{
			// See FBCPainter::Key.
			const float Word = Measure(Label, Font(EFace::Bold, 26.f * 0.36f / GetTextScale())).X;
			Wide += (Word < 26.f * 0.55f ? 26.f : Word + 26.f * 1.2f) + 3.f;
		}
		return Wide;
	};
	if (!Hud.bAllKeys)
	{
		// Two or three, for what one is doing now: at the right, above the gun or the dials.
		float Y = Size.Y - (Hud.bInCar ? 400.f : 235.f) - Row * Hud.KeyLines.Num();
		for (const FBCKeyLine& Line : Hud.KeyLines)
		{
			float X = Size.X - 40.f - Measure(Line.What, Letters).X;
			P.Text(Line.What, FVector2f(X, Y + 3.f), Letters, Cream, 0.f, true);
			X -= KeysWide(Line) + 7.f;
			for (const FString& Label : Line.Keys)
			{
				X += P.Key(Label, FVector2f(X, Y), 26.f) + 3.f;
			}
			Y += Row;
		}
		return;
	}
	const FVector2f At(40.f, 32.f);
	float Left = 0.f;
	float Right = 0.f;
	for (const FBCKeyLine& Line : Hud.KeyLines)
	{
		Left = FMath::Max(Left, KeysWide(Line) + 10.f);
		Right = FMath::Max(Right, Measure(Line.What, Letters).X);
	}
	Plate(P, At, FVector2f(Left + Right, Row * Hud.KeyLines.Num()));
	float Y = At.Y;
	for (const FBCKeyLine& Line : Hud.KeyLines)
	{
		float X = At.X;
		for (const FString& Label : Line.Keys)
		{
			X += P.Key(Label, FVector2f(X, Y), 26.f) + 3.f;
		}
		P.Text(Line.What, FVector2f(At.X + Left, Y + 3.f), Letters, Cream, 0.f, true);
		Y += Row;
	}
}

void SBCInstruments::PaintPrompts(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.Condition != EBCCondition::Able || Hud.bWheel)
	{
		return;
	}
	for (const FBCThingDot& Dot : Hud.Dots)
	{
		// A light middle in a dark ring: to be seen on snow and at night.
		P.Opacity = Dot.Alpha;
		P.Arc(Dot.Screen, 4.f, 0.f, 360.f, FLinearColor(0.02f, 0.015f, 0.01f, 0.85f), 9.f);
		++P.Layer;
		P.Arc(Dot.Screen, 2.f, 0.f, 360.f, Dot.bEnabled ? Cream : FLinearColor(0.45f, 0.43f, 0.40f), 4.f);
		++P.Layer;
	}
	P.Opacity = 1.f;
	if (Hud.Prompts.IsEmpty())
	{
		return;
	}
	const float KeyHeight = 40.f;
	const float Row = 58.f;
	const FSlateFontInfo Big = Font(EFace::Bold, 20.f);
	const FSlateFontInfo Small = Font(EFace::Bold, 16.f);
	// The letters on a key, see FBCPainter::Key.
	const FSlateFontInfo Caps = Font(EFace::Bold, KeyHeight * 0.36f / GetTextScale());
	const int32 Shown = FMath::Min(Hud.Prompts.Num(), 2);
	const auto WordsOf = [](const FBCUIPrompt& Prompt) { return Prompt.Text + (Prompt.bCrime ? TEXT(" (crime)") : TEXT("")); };
	float Wide = 0.f;
	for (int32 Index = 0; Index < Shown; ++Index)
	{
		const FBCUIPrompt& Prompt = Hud.Prompts[Index];
		Wide = FMath::Max(Wide, FMath::Max(Measure(WordsOf(Prompt), Big).X, Measure(Prompt.Detail, Small).X) + (Prompt.bEnabled ? Measure(Owner->GetKeyLabel(Prompt.InputAction), Caps).X + KeyHeight * 1.2f + 12.f : 0.f) + (Prompt.bHold ? Measure(TEXT("Hold "), Big).X : 0.f));
	}
	FVector2f At(Size.X * 0.5f + 90.f, Size.Y * 0.56f);
	if (Hud.bPromptAt)
	{
		// The key stands on the thing itself, and never outside the screen.
		At = Hud.PromptScreen - FVector2f(KeyHeight * 0.5f, KeyHeight * 0.5f);
	}
	At.X = FMath::Clamp(At.X, 60.f, FMath::Max(60.f, Size.X - Wide - 60.f));
	At.Y = FMath::Clamp(At.Y, 150.f, FMath::Max(150.f, Size.Y - 90.f - Row * Shown));
	if (!Hud.PromptName.IsEmpty() && Hud.PromptName != Hud.Prompts[0].Text)
	{
		P.Text(Hud.PromptName, At + FVector2f(2.f, -30.f), Small, Cream, 0.f, true);
	}
	for (int32 Index = 0; Index < Shown; ++Index)
	{
		const FBCUIPrompt& Prompt = Hud.Prompts[Index];
		const FVector2f Place = At + FVector2f(0.f, Row * Index);
		const FLinearColor Colour = !Prompt.bEnabled ? FLinearColor(0.62f, 0.60f, 0.56f) : Prompt.bCrime ? FLinearColor(0.98f, 0.42f, 0.26f) : Cream;
		Plate(P, Place, FVector2f(Wide, KeyHeight + 4.f));
		float X = 0.f;
		if (Prompt.bEnabled)
		{
			// What cannot be done has no key: only the words, and why.
			if (Prompt.bHold)
			{
				X = P.Text(TEXT("Hold "), Place + FVector2f(0.f, 5.f), Big, Colour, 0.f, true);
			}
			const float KeyWidth = P.Key(Owner->GetKeyLabel(Prompt.InputAction), Place + FVector2f(X, 0.f), KeyHeight);
			if (Prompt.Progress >= 0.f)
			{
				P.Arc(Place + FVector2f(X + KeyWidth * 0.5f, KeyHeight * 0.5f), FMath::Max(KeyWidth, KeyHeight) * 0.5f + 5.f, 0.f, 360.f * FMath::Clamp(Prompt.Progress, 0.f, 1.f), FLinearColor(0.95f, 0.60f, 0.16f), 5.f);
				++P.Layer;
			}
			X += KeyWidth + 12.f;
		}
		P.Text(WordsOf(Prompt), Place + FVector2f(X, Prompt.Detail.IsEmpty() ? 5.f : -4.f), Big, Colour, 0.f, true);
		P.Text(Prompt.Detail, Place + FVector2f(X, 25.f), Small, Prompt.bEnabled ? Cream : Colour, 0.f, true);
	}
}

// ---------------------------------------------------------------- news at the side, cards in the middle

void SBCInstruments::PaintNews(FBCPainter& P, const FVector2f& Size, float Below) const
{
	const FBCHudData& Hud = Owner->GetHud();
	float Y = Hud.Hunt > 0 ? 212.f : 170.f;
	const float Width = 330.f;
	const FSlateFontInfo Letters = Font(EFace::Bold, 15.f);
	const float LineHeight = Measure(TEXT("Ag"), Letters).Y;
	const TArray<FBCToast>& Toasts = Owner->GetToasts();
	for (int32 Index = 0; Hud.bNewsShown && Index < FMath::Min(Toasts.Num(), UBCUISubsystem::MostToasts); ++Index)
	{
		const FBCToast& Toast = Toasts[Index];
		const float In = Show(Toast.Age, Toast.Life);
		const bool bIcon = !Toast.Icon.IsNone();
		const float Room = Width - 34.f - (bIcon ? 34.f : 0.f);
		const TArray<FString> Lines = Wrap(Toast.Text, Room, Letters);
		const float Height = Lines.Num() * LineHeight + 24.f;
		const float X = Size.X - 40.f - Width + (1.f - In) * 40.f;
		P.Opacity = In;
		P.Image(Brush(TEXT("newsprint")), FVector2f(X, Y), FVector2f(Width, Height), FLinearColor(1.f, 0.97f, 0.90f, 0.96f));
		P.Box(FVector2f(X, Y), FVector2f(5.f, Height), ToneColour(Toast.Tone));
		if (bIcon)
		{
			const FName Icon(*(TEXT("i_") + Toast.Icon.ToString()));
			P.Image(Brush(HasPicture(Icon) ? Icon : FName(TEXT("i_star"))), FVector2f(X + 16.f, Y + Height * 0.5f - 12.f), FVector2f(24.f, 24.f), ToneColour(Toast.Tone));
		}
		for (int32 Row = 0; Row < Lines.Num(); ++Row)
		{
			P.Text(Lines[Row], FVector2f(X + (bIcon ? 52.f : 20.f), Y + 12.f + Row * LineHeight), Letters, Ink);
		}
		Y += (Height + 9.f) * In;
	}
	P.Opacity = 1.f;

	if (Hud.HintLife > 0.f && Hud.bHintShown && !Hud.bAllKeys)
	{
		// Top left, below the numbers. Keys in the text are drawn as words in square brackets by now.
		P.Opacity = Show(Hud.HintAge, Hud.HintLife);
		const FSlateFontInfo Help = Font(EFace::Bold, 18.f);
		const float Most = FMath::Clamp(Size.X / 3.f - 80.f, 260.f, 400.f);
		const float Wide = FMath::Min(Most, Measure(Hud.Hint, Help).X);
		const float High = Wrap(Hud.Hint, Most, Help).Num() * Measure(TEXT("Ag"), Help).Y;
		const FVector2f At(54.f, FMath::Max(Below, 32.f) + 12.f);
		P.Box(At - FVector2f(14.f, 10.f), FVector2f(Wide + 28.f, High + 20.f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
		P.Box(At - FVector2f(14.f, 10.f), FVector2f(4.f, High + 20.f), FLinearColor(1.f, 0.72f, 0.05f));
		P.Paragraph(Hud.Hint, At, Most, Help, Cream, 0.f, true);
		P.Opacity = 1.f;
	}
	if (Hud.bPlaceShown)
	{
		P.Opacity = Show(Hud.PlaceAge, 5.f);
		// Above the subtitles, beside the small map
		const FVector2f At(326.f, Size.Y - UnderMap - 210.f);
		P.Text(Hud.PlaceName, At, Font(EFace::Head, 28.f), Cream, 0.f, true);
		P.Text(Hud.PlaceSub, At + FVector2f(1.f, 42.f), Font(EFace::Bold, 13.f), Cream, 0.f, true);
		P.Opacity = 1.f;
	}
}

void SBCInstruments::PaintCards(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.TitleLife <= 0.f)
	{
		return;
	}
	P.Opacity = Show(Hud.TitleAge, Hud.TitleLife);
	const FSlateFontInfo Big = Font(EFace::Head, 58.f);
	const FVector2f Words = Measure(Hud.TitleText, Big);
	const FVector2f C(Size.X * 0.5f, Size.Y * 0.34f);
	P.Image(Brush(TEXT("glow")), C - FVector2f(Words.X, 190.f), FVector2f(Words.X * 2.f, 380.f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
	P.Text(Hud.TitleText, C - FVector2f(0.f, Words.Y * 0.5f), Big, Cream, 0.5f, true);
	const float Half = FMath::Min(Words.X * 0.5f, 260.f);
	P.Box(C + FVector2f(-Half, Words.Y * 0.5f + 2.f), FVector2f(Half * 2.f, 3.f), Cream);
	P.Box(C + FVector2f(-Half, Words.Y * 0.5f + 8.f), FVector2f(Half * 2.f, 1.f), Cream);
	P.Paragraph(Hud.TitleSub, C + FVector2f(-380.f, Words.Y * 0.5f + 20.f), 760.f, Font(EFace::Text, 19.f), Cream, 0.5f, true);
	P.Opacity = 1.f;
}

// ---------------------------------------------------------------- weapon wheel

void SBCInstruments::PaintWheel(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const FVector2f C = Size * 0.5f;
	const float R = 290.f;
	P.Box(FVector2f::ZeroVector, Size, FLinearColor(0.f, 0.f, 0.f, 0.38f));
	P.Image(Brush(TEXT("wheel")), C - FVector2f(R, R), FVector2f(R, R) * 2.f, FLinearColor(0.045f, 0.035f, 0.026f, 0.90f));
	const bool bByPress = Owner->GetSetting(TEXT("input.wheel_toggle"), 0.f) > 0.5f;
	if (Hud.bCalls)
	{
		if (Hud.CallPlace != INDEX_NONE)
		{
			P.Turned(Brush(TEXT("wedge")), C, FVector2f(R, R) * 2.f, Hud.CallPlace * 45.f, FLinearColor(0.42f, 0.19f, 0.04f, 0.92f));
		}
		for (int32 Place = 0; Place < 8; ++Place)
		{
			const float Angle = FMath::DegreesToRadians(Place * 45.f);
			const FVector2f At = C + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * R * 0.70f;
			const TArray<FString>& All = UBCCrewComponent::Lines();
			if (All.IsValidIndex(Hud.Calls[Place]))
			{
				P.Paragraph(All[Hud.Calls[Place]], At + FVector2f(-62.f, -20.f), 124.f, Font(EFace::Bold, 15.f), Place == Hud.CallPlace ? Cream : FLinearColor(0.80f, 0.73f, 0.58f), 0.5f, true);
			}
		}
		P.Paragraph(TEXT("Say to your friends"), C + FVector2f(-80.f, -20.f), 160.f, Font(EFace::Head, 17.f), FLinearColor(0.88f, 0.70f, 0.32f), 0.5f, true);
		const FString Way = FString::Printf(TEXT("%s to choose, then %s the key."), Owner->IsGamepad() ? TEXT("Move the right stick") : TEXT("Move the mouse"), bByPress ? TEXT("press") : TEXT("let go of"));
		P.Text(Way, C + FVector2f(0.f, R + 18.f), Font(EFace::Bold, 15.f), Cream, 0.5f, true);
		return;
	}
	P.Turned(Brush(TEXT("wedge")), C, FVector2f(R, R) * 2.f, Hud.WheelPlace * 45.f, FLinearColor(0.42f, 0.19f, 0.04f, 0.92f));
	for (int32 Place = 0; Place < 8; ++Place)
	{
		const float Angle = FMath::DegreesToRadians(Place * 45.f);
		const FVector2f At = C + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * R * 0.70f;
		const TArray<FBCWheelItem>& Items = Hud.Wheel[Place];
		if (Items.IsEmpty())
		{
			P.Text(TEXT("\u2013"), At - FVector2f(0.f, 14.f), Font(EFace::Text, 18.f), FLinearColor(0.45f, 0.40f, 0.32f, 0.6f), 0.5f);
			continue;
		}
		const FBCWheelItem& Item = Items[FMath::Clamp(Hud.WheelItem[Place], 0, Items.Num() - 1)];
		P.Image(Brush(FName(*(TEXT("w_") + Item.Weapon.ToString()))), At - FVector2f(62.f, 34.f), FVector2f(124.f, 46.f), Place == Hud.WheelPlace ? Cream : FLinearColor(0.62f, 0.56f, 0.44f));
		const FString Count = BCWeapons::HasRounds(Item.Weapon) ? FString::Printf(TEXT("%d / %d"), Item.Clip, Item.Reserve) : BCWeapons::IsThrown(Item.Weapon) ? FString::Printf(TEXT("\u00d7 %d"), Item.Clip) : FString();
		P.Text(Count, At + FVector2f(0.f, 13.f), Font(EFace::Bold, 13.f), Cream, 0.5f);
		for (int32 Dot = 0; Items.Num() > 1 && Dot < Items.Num(); ++Dot)
		{
			P.Box(At + FVector2f(-6.f * Items.Num() + 12.f * Dot + 3.f, 35.f), FVector2f(6.f, 6.f), Dot == Hud.WheelItem[Place] ? Cream : FLinearColor(0.4f, 0.35f, 0.26f));
		}
	}
	const TArray<FBCWheelItem>& Chosen = Hud.Wheel[Hud.WheelPlace];
	if (!Chosen.IsEmpty())
	{
		P.Paragraph(BCWeapons::Name(Chosen[FMath::Clamp(Hud.WheelItem[Hud.WheelPlace], 0, Chosen.Num() - 1)].Weapon), C + FVector2f(-90.f, -26.f), 180.f, Font(EFace::Bold, 17.f), Cream, 0.5f, true);
	}
	P.Text(Money(Hud.Money), C + FVector2f(0.f, 40.f), Font(EFace::Head, 17.f), FLinearColor(0.88f, 0.70f, 0.32f), 0.5f, true);
	const FString How = FString::Printf(TEXT("%s to choose, then %s [%s]."), Owner->IsGamepad() ? TEXT("Move the right stick") : TEXT("Move the mouse"), bByPress ? TEXT("press") : TEXT("let go of"), *Owner->GetKeyLabel(BCInput::WeaponWheel));
	P.Text(How, C + FVector2f(0.f, R + 18.f), Font(EFace::Bold, 15.f), Cream, 0.5f, true);
	if (Hud.Crew.Num() > 1 && Owner->HasKey(BCInput::SwitchCharacter))
	{
		P.Text(FString::Printf(TEXT("Press [%s] to say something to your friends."), *Owner->GetKeyLabel(BCInput::SwitchCharacter)), C + FVector2f(0.f, R + 66.f), Font(EFace::Text, 14.f), Cream, 0.5f, true);
	}
	if (Chosen.Num() > 1)
	{
		P.Text(FString::Printf(TEXT("%d weapons share this slot. Press [%s] for the next one."), Chosen.Num(), *Owner->GetKeyLabel(BCInput::Reload)), C + FVector2f(0.f, R + 42.f), Font(EFace::Text, 14.f), Cream, 0.5f, true);
	}
}

// ---------------------------------------------------------------- words

void SBCInstruments::PaintSubtitles(FBCPainter& P, const FVector2f& Size) const
{
	if (Owner->GetSetting(TEXT("subtitles.on"), 1.f) < 0.5f)
	{
		return;
	}
	const FBCHudData& Hud = Owner->GetHud();
	const float Scale = Owner->GetSetting(TEXT("subtitles.letters"), 1.f) < 0.5f ? 0.9f : Owner->GetSetting(TEXT("subtitles.letters"), 1.f) < 1.5f ? 1.1f : 1.5f;
	const float Back = Owner->GetSetting(TEXT("subtitles.back"), 60.f) / 100.f;
	const bool bNames = Owner->GetSetting(TEXT("subtitles.speaker"), 1.f) > 0.5f;
	// Between the small map and the dials of the car
	const float Width = FMath::Clamp(Size.X - 790.f, 480.f, 1050.f);
	float Bottom = Size.Y - (Hud.Letterbox > 0.f ? Size.Y * 0.105f + 22.f : 74.f);
	if (Owner->GetPage() == EBCUIPage::Choice)
	{
		// The question stands where they are otherwise.
		Bottom = Size.Y * 0.44f;
	}
	const TArray<FBCSubtitleLine>& Lines = Owner->GetSubtitles();
	for (int32 Index = Lines.Num() - 1; Index >= 0; --Index)
	{
		const FBCSubtitleLine& Line = Lines[Index];
		if (Owner->GetPage() == EBCUIPage::Choice && (Line.Text == Owner->GetChoice().Question || (Owner->GetLastWords() && Line.Text == Owner->GetLastWords()->Text)))
		{
			// The page has it above the question.
			continue;
		}
		const float Opacity = FMath::Clamp(Line.Left / 0.25f, 0.f, 1.f);
		FSlateFontInfo Letters = Font(EFace::Bold, (Line.bAmbient ? 15.f : 20.f) * Scale);
		Letters.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.f, 0.f, 0.f, Opacity));
		FString Words = Line.Text;
		const FString Speaker = bNames && !Line.Speaker.IsEmpty() ? Line.Speaker + TEXT(":") : FString();
		if (!Speaker.IsEmpty())
		{
			Words = Speaker + TEXT(" ") + Words;
		}
		const FString Before = Line.Side < 0.f ? TEXT("\u2190 ") : TEXT("");
		if (Line.Side < 0.f) { Words = Before + Words; }
		if (Line.Side > 0.f) { Words += TEXT(" \u2192"); }
		const TArray<FString> Broken = Wrap(Words, Width, Letters);
		const float LineHeight = Measure(TEXT("Ag"), Letters).Y;
		float Widest = 0.f;
		for (const FString& Row : Broken)
		{
			Widest = FMath::Max(Widest, Measure(Row, Letters).X);
		}
		const float Height = LineHeight * Broken.Num();
		const FVector2f At(Size.X * 0.5f, Bottom - Height);
		P.Opacity = Opacity;
		if (Back > 0.f)
		{
			P.Box(At - FVector2f(Widest * 0.5f + 16.f, 6.f), FVector2f(Widest + 32.f, Height + 12.f), FLinearColor(0.f, 0.f, 0.f, Back));
		}
		for (int32 Row = 0; Row < Broken.Num(); ++Row)
		{
			P.Text(Broken[Row], At + FVector2f(0.f, Row * LineHeight), Letters, Line.bAmbient ? FLinearColor(0.80f, 0.77f, 0.68f) : FLinearColor(0.97f, 0.94f, 0.86f), 0.5f);
		}
		if (!Speaker.IsEmpty() && Broken.Num() > 0 && Broken[0].StartsWith(Before + Speaker))
		{
			// The name once more in its own colour, exactly over itself
			P.Text(Speaker, At + FVector2f(Measure(Before, Letters).X - Measure(Broken[0], Letters).X * 0.5f, 0.f), Letters, FLinearColor(0.95f, 0.70f, 0.30f), 0.f);
		}
		Bottom -= Height + 16.f;
	}
	P.Opacity = 1.f;
}

void SBCInstruments::PaintStill(FBCPainter& P, const FVector2f& Size, const FBCStill& Still) const
{
	P.Opacity = Owner->GetHud().Fade;
	if (!Still.Picture.IsNone())
	{
		// Three to two, as large as the screen is wide: what does not fit is cut off above and below, or at the sides.
		const float Wide = FMath::Max(Size.X, Size.Y * 1.5f);
		const FVector2f Print(Wide, Wide / 1.5f);
		P.Image(Brush(Still.Picture), (Size - Print) * 0.5f, Print, FLinearColor::White);
	}
	const float Width = 560.f;
	const FSlateFontInfo Letters = Font(EFace::Bold, 17.f);
	const float High = (Wrap(Still.Caption, Width, Letters).Num() + Wrap(Owner->FillKeys(Still.Help), Width, Letters).Num()) * Measure(TEXT("Ag"), Letters).Y + 78.f;
	const FVector2f At(Still.bRight ? Size.X - Width - 80.f : 80.f, Still.bTop ? 70.f : Size.Y - High - 60.f);
	P.Image(Brush(TEXT("newsprint")), At - FVector2f(24.f, 18.f), FVector2f(Width + 48.f, High + 18.f), FLinearColor(1.f, 0.97f, 0.90f, 0.96f));
	P.Text(Owner->GetCurtainText(), At, Font(EFace::Head, 22.f), Red);
	float Y = At.Y + 40.f;
	Y += P.Paragraph(Still.Caption, FVector2f(At.X, Y), Width, Letters, Ink) + 12.f;
	P.Paragraph(Owner->FillKeys(Still.Help), FVector2f(At.X, Y), Width, Font(EFace::Text, 17.f), Ink);
	P.Opacity = 1.f;
}

void SBCInstruments::PaintConnection(FBCPainter& P, const FVector2f& Size) const
{
	const UBCOnlineServiceBase* Online = Owner->GetOnline();
	const EBCOnlineState State = Online ? Online->GetState() : EBCOnlineState::Offline;
	if (State != EBCOnlineState::Reconnecting && State != EBCOnlineState::Migrating && State != EBCOnlineState::Connecting && State != EBCOnlineState::Opening)
	{
		return;
	}
	const FString Text = Online->GetStatusText();
	const FVector2f C(Size.X * 0.5f, Size.Y * 0.16f);
	const FSlateFontInfo Letters = Font(EFace::Bold, 17.f);
	const float Width = FMath::Max(260.f, Measure(Text, Letters).X);
	P.Image(Brush(TEXT("newsprint")), C - FVector2f(Width * 0.5f + 30.f, 24.f), FVector2f(Width + 60.f, 78.f), FLinearColor(1.f, 0.97f, 0.90f, 0.97f));
	P.Text(Text, C - FVector2f(0.f, 14.f), Letters, Ink, 0.5f);
	// A telegraph tape that moves while something is happening
	const float Now = static_cast<float>(FMath::Fmod(FPlatformTime::Seconds(), 1000.0));
	for (int32 Dot = 0; Dot < 12; ++Dot)
	{
		const float On = FMath::Frac(Now * 0.8f - Dot / 12.f);
		P.Box(C + FVector2f(-88.f + Dot * 16.f - 4.f, 26.f), FVector2f(Dot % 3 == 0 ? 12.f : 6.f, 5.f), FLinearColor(0.012f, 0.010f, 0.008f, 0.15f + 0.75f * On));
	}
}
