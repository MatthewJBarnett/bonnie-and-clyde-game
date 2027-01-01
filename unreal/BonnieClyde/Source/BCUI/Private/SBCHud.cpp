#include "SBCHud.h"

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
	/** docs/unreal/HUD.md. What is not in that table is not on the screen. */
	const FVector2f MapSize(288.f, 188.f);
	const float MapLeft = 34.f;
	/** Room between the small map and the lower edge of the screen: health, one thin bar. */
	const float UnderMap = 52.f;
	/** The goal and the talk, from above. */
	constexpr float GoalAt = 0.875f;
	constexpr float GoalLetters = 28.f;
	constexpr float ButtonLetters = 20.f;
	constexpr float NumberLetters = 22.f;
	constexpr float SmallLetters = 16.f;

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
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(MapLeft, 0.f, 0.f, UnderMap))
		[
			SNew(SBox).WidthOverride(MapSize.X).HeightOverride(MapSize.Y).Visibility(this, &SBCHud::GetMapVisibility)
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
	const bool bUp = Hud.Condition != EBCCondition::Down && Hud.Condition != EBCCondition::Dead && Hud.Custody != EBCCustody::Held;
	return Hud.bPlaying && bUp && !Hud.bHidden && Hud.Letterbox <= 0.f && UI->GetSetting(TEXT("hud.map"), 1.f) > 0.5f ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

void SBCInstruments::Construct(const FArguments& Args, UBCUISubsystem& InOwner)
{
	Owner = &InOwner;
	ForceVolatile(true);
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
		if (Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead || Hud.Custody == EBCCustody::Held)
		{
			// One thing: that one is arrested, how long a friend still has, or that it is over. No goal, no mark, no compass and no money beside it.
			PaintBody(P, Size);
		}
		else
		{
			PaintStrip(P, Size);
			if (!Hud.bWheel)
			{
				PaintReticle(P, Size);
			}
			PaintBody(P, Size);
			PaintCorner(P, Size);
			PaintGoal(P, Size);
			PaintButton(P, Size);
			// Over the instruments: the way to go is never hidden.
			PaintSigns(P, Size);
			PaintHelp(P, Size);
		}
	}
	if (Hud.Letterbox > 0.f)
	{
		const float Bar = Size.Y * 0.105f * Hud.Letterbox;
		P.Box(FVector2f::ZeroVector, FVector2f(Size.X, Bar), FLinearColor::Black);
		P.Box(FVector2f(0.f, Size.Y - Bar), FVector2f(Size.X, Bar), FLinearColor::Black);
		const FBCUIPrompt* Skip = Hud.Letterbox > 0.99f && Hud.Prompts.Num() > 0 ? &Hud.Prompts[0] : nullptr;
		if (Skip && (Hud.SkipShown > 0.f || Skip->Progress >= 0.f || !Skip->bEnabled || !Skip->Detail.IsEmpty()))
		{
			// Small, and only for somebody who presses a key: the picture belongs to the scene. With friends also how many want to.
			FString Words = Skip->bEnabled ? (Skip->bHold ? TEXT("Hold ") : TEXT("Press ")) + Owner->GetKeyLabel(Skip->InputAction) + TEXT(" to skip") : Skip->Text;
			Words += Skip->Detail.IsEmpty() ? FString() : TEXT("  ") + Skip->Detail;
			const FSlateFontInfo Letters = Font(EFace::Text, 15.f);
			P.Text(Words, FVector2f(Size.X - 40.f, Size.Y - (Bar + Measure(Words, Letters).Y) * 0.5f), Letters, Cream, 1.f);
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
	if (Hud.Condition == EBCCondition::Dead)
	{
		return;
	}
	float Dark = 0.f;
	FLinearColor Colour(0.24f, 0.01f, 0.005f);
	if (Hud.Condition == EBCCondition::Down)
	{
		// The street stays visible: one looks for the friend who comes.
		Dark = 0.16f;
	}
	else if (Hud.Health < 0.35f)
	{
		// Breathes slowly instead of flashing.
		Dark = (0.35f - Hud.Health) / 0.35f * (0.33f + 0.07f * FMath::Sin(Hud.Time * 3.4f));
	}
	if (Hud.Breath < 0.6f)
	{
		Dark = FMath::Max(Dark, (0.6f - Hud.Breath) * 1.4f);
		Colour = FLinearColor(0.f, 0.02f, 0.04f);
	}
	Dark = FMath::Max(Dark, Hud.Suppression * 0.25f);
	if (Dark > 0.01f)
	{
		Colour.A = FMath::Min(Dark, 0.95f);
		P.Image(Brush(TEXT("vignette")), FVector2f::ZeroVector, Size, Colour);
	}
	for (const FBCHurtMark& Hurt : Hud.Hurts)
	{
		const FVector D = Hurt.From - Hud.Place;
		if (D.SizeSquared2D() < FMath::Square(40.0))
		{
			// Fire on the own body comes from no side.
			continue;
		}
		const float Angle = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))) - Hud.ViewYaw;
		// Near the edge of the picture, on the side from which it came. Clear for a second, then half a second to fade.
		const FVector2f Round(Size.Y * 0.84f, Size.Y * 0.84f);
		const float Shown = Hurt.Strength * FMath::Clamp((1.5f - Hurt.Age) * 2.f, 0.f, 1.f);
		P.Turned(Brush(TEXT("hurt")), Size * 0.5f, Round * 1.02f, Angle, FLinearColor(0.f, 0.f, 0.f, Shown * 0.6f));
		P.Turned(Brush(TEXT("hurt")), Size * 0.5f, Round, Angle, FLinearColor(0.85f, 0.02f, 0.01f, Shown));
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
		const FLinearColor Mark = (Hud.bHitCar ? FLinearColor(1.f, 0.95f, 0.85f) : FLinearColor(0.90f, 0.04f, 0.02f)) * FLinearColor(1.f, 1.f, 1.f, A);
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
	const float Half = Size.X * 0.15f;
	const float Middle = Size.X * 0.5f;
	const float Line = 48.f;
	// A quarter turn to the left and a quarter to the right.
	constexpr float Reach = 90.f;
	const float Step = Half / Reach;
	Owner->NoteStrip();
	P.Box(FVector2f(Middle - Half, Line - 1.f), FVector2f(Half * 2.f, 4.f), FLinearColor(0.f, 0.f, 0.f, 0.35f));
	P.Box(FVector2f(Middle - Half, Line), FVector2f(Half * 2.f, 2.f), FLinearColor(0.95f, 0.92f, 0.84f, 0.75f));
	static const TCHAR* const Winds[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	for (int32 Wind = 0; Wind < 8; ++Wind)
	{
		const float Side = FMath::FindDeltaAngleDegrees(Hud.ViewYaw, Wind * 45.f);
		if (FMath::Abs(Side) < Reach - 5.f)
		{
			// Paler towards the ends, as if the line went around.
			P.Opacity = FMath::Clamp((Reach - FMath::Abs(Side)) / 25.f, 0.2f, 1.f);
			const FSlateFontInfo Letters = Font(EFace::Bold, Wind % 2 == 0 ? 18.f : 13.f);
			P.Text(Winds[Wind], FVector2f(Middle + Side * Step, Line - 15.f - Measure(TEXT("N"), Letters).Y), Letters, Cream, 0.5f, true);
		}
	}
	P.Opacity = 1.f;
	++P.Layer;
	for (const FBCStripMark& Mark : Hud.Strip)
	{
		// What is behind waits at the end on the side one has to turn to.
		const float X = Middle + FMath::Clamp(Mark.Side, -Reach, Reach) * Step;
		const float Wide = Mark.Size * (1.f + (Mark.bGoal ? 0.5f * Hud.WayPulse : 0.f));
		P.Image(Brush(Mark.Icon), FVector2f(X - Wide * 0.5f, Line + 1.f - Wide * 0.5f), FVector2f(Wide, Wide), Mark.Colour);
		if (Mark.bGoal)
		{
			Owner->NoteGoal(0, Hud.Way3);
		}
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
	const FSlateFontInfo Letters = Font(EFace::Bold, SmallLetters);
	const float LineHigh = Measure(TEXT("Ag"), Letters).Y;
	for (const FBCWorldSign& Sign : Hud.Signs)
	{
		P.Opacity = Sign.Alpha;
		const bool bWay = Sign.Goal != INDEX_NONE;
		const float Mark = (bWay ? 30.f : 24.f) * (1.f + (bWay ? 0.6f * Hud.WayPulse : 0.f));
		if (bWay)
		{
			Owner->NoteGoal(3, Hud.Way3);
		}
		if (Sign.bEdge)
		{
			// Outside of the picture: an arrow that points there.
			P.Turned(Brush(TEXT("i_way")), Sign.Screen, FVector2f(Mark, Mark), Sign.Angle + 180.f, bWay ? FLinearColor::White : Sign.Colour);
		}
		else if (!Sign.Icon.IsNone())
		{
			P.Image(Brush(Sign.Icon), Sign.Screen - FVector2f(Mark, Mark) * 0.5f, FVector2f(Mark, Mark), Sign.Colour);
		}
		// "120 yd" above the goal, the name of a friend over the head.
		const FString& Words = bWay ? Sign.Sub : Sign.Text;
		if (!Words.IsEmpty())
		{
			// Whole, also at the edge.
			const float Half = Measure(Words, Letters).X * 0.5f + 10.f;
			P.Text(Words, FVector2f(FMath::Clamp(Sign.Screen.X, Half, FMath::Max(Half, Size.X - Half)), Sign.Screen.Y - (Sign.bEdge || !Sign.Icon.IsNone() ? Mark * 0.6f : 0.f) - LineHigh), Letters, Cream, 0.5f, true);
		}
	}
	P.Opacity = 1.f;
}

// ---------------------------------------------------------------- the person

void SBCInstruments::PaintBody(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	// One thin bar under the map. Under water it is the air that is left.
	const bool bAir = Hud.Breath < 0.99f;
	const float Full = FMath::Clamp(bAir ? Hud.Breath : Hud.Health, 0.f, 1.f);
	const FVector2f Foot(MapLeft, Size.Y - UnderMap + 8.f);
	if (Hud.Condition != EBCCondition::Down && Hud.Condition != EBCCondition::Dead && Hud.Custody != EBCCustody::Held)
	{
		P.Box(Foot, FVector2f(MapSize.X, 10.f), FLinearColor(0.f, 0.f, 0.f, 0.55f));
		P.Box(Foot, FVector2f(MapSize.X * Full, 10.f), bAir ? FLinearColor(0.10f, 0.42f, 0.80f) : Full < 0.35f ? EnemyRed : FLinearColor(0.16f, 0.51f, 0.12f));
	}

	const auto Word = [&](const FString& Text, const FLinearColor& Colour)
	{
		P.Text(Text, FVector2f(Size.X * 0.5f, Size.Y * 0.40f), Font(EFace::Head, 64.f), Colour, 0.5f, true);
	};
	if (Hud.Condition == EBCCondition::Dead)
	{
		// The colours go, and one word stays.
		P.Box(FVector2f::ZeroVector, Size, FLinearColor(0.16f, 0.16f, 0.16f, 0.55f));
		Word(TEXT("YOU DIED"), EnemyRed);
	}
	else if (Owner->GetPage() == EBCUIPage::Choice)
	{
		// The question on the screen says it.
	}
	else if (Hud.Custody == EBCCustody::Held)
	{
		Word(TEXT("ARRESTED"), Cream);
	}
	else if (Hud.Custody == EBCCustody::Jailed)
	{
		PaintMarked(P, TEXT("Free in *") + Clock(Hud.JailLeft) + TEXT("*"), FVector2f(Size.X * 0.5f, Size.Y * GoalAt), Size.X * 0.6f, Font(EFace::Bold, GoalLetters), 0.5f);
	}
	else if (Hud.Condition == EBCCondition::Down)
	{
		const FVector2f C(Size.X * 0.5f, Size.Y * 0.60f);
		P.Arc(C, 30.f, 0.f, 360.f, Shade, 8.f);
		++P.Layer;
		P.Arc(C, 30.f, 0.f, 360.f * (Hud.Revive > 0.f ? Hud.Revive : Hud.BleedOut), Hud.Revive > 0.f ? Cream : EnemyRed, 6.f);
		++P.Layer;
		if (Hud.Revive <= 0.f)
		{
			PaintKeyWords(P, BCInput::Interact, true, TEXT("Give up"), C + FVector2f(0.f, 50.f), 0.5f, Cream, -1.f);
		}
	}
	else if (Hud.bBeingHeld)
	{
		PaintKeyWords(P, BCInput::Melee, false, TEXT("Break free"), FVector2f(Size.X * 0.5f, Size.Y * 0.62f), 0.5f, Cream, -1.f);
	}
	else if (Hud.Condition == EBCCondition::Surrendered)
	{
		PaintKeyWords(P, BCInput::Jump, false, TEXT("Hands down"), FVector2f(Size.X * 0.5f, Size.Y * 0.62f), 0.5f, Cream, -1.f);
	}
	if (Hud.Saving > 0.f)
	{
		// The game saves by itself: a small ring that turns.
		const float From = FMath::Fmod(Hud.Time * 300.f, 360.f);
		P.Arc(FVector2f(Size.X - 52.f, Size.Y - 52.f), 11.f, From, From + 260.f, Cream, 3.f);
	}
}

void SBCInstruments::PaintCorner(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const float Right = Size.X - 38.f;
	const FSlateFontInfo Numbers = Font(EFace::Bold, NumberLetters);
	const float High = Measure(TEXT("0"), Numbers).Y;
	float Y = 30.f;
	if (!Hud.bHolstered && !Hud.Weapon.IsNone() && Hud.Weapon != TEXT("fists") && Hud.Condition == EBCCondition::Able)
	{
		const FName Picture(*(TEXT("w_") + Hud.Weapon.ToString()));
		if (HasPicture(Picture))
		{
			const FVector2f Gun(144.f, 54.f);
			P.Image(Brush(Picture), FVector2f(Right - Gun.X + 2.f, Y + 2.f), Gun, FLinearColor(0.f, 0.f, 0.f, 0.7f));
			P.Image(Brush(Picture), FVector2f(Right - Gun.X, Y), Gun, Cream);
			Y += Gun.Y + 4.f;
		}
		if (BCWeapons::HasRounds(Hud.Weapon))
		{
			const float Loose = P.Text(FString::Printf(TEXT(" / %d"), Hud.Reserve), FVector2f(Right, Y), Numbers, FLinearColor(0.60f, 0.56f, 0.48f), 1.f, true);
			P.Text(FString::FromInt(Hud.Clip), FVector2f(Right - Loose, Y), Numbers, Hud.Clip == 0 ? EnemyRed : Cream, 1.f, true);
			Y += High + 10.f;
		}
		else if (BCWeapons::IsThrown(Hud.Weapon))
		{
			P.Text(FString::FromInt(Hud.Clip), FVector2f(Right, Y), Numbers, Cream, 1.f, true);
			Y += High + 10.f;
		}
	}
	const auto Round = [](int64 Cents)
	{
		return Money(Cents).Replace(TEXT(".00"), TEXT(""));
	};
	if (Hud.MoneyShown > 0.f)
	{
		P.Opacity = FMath::Min(1.f, Hud.MoneyShown * 2.f);
		P.Text(Round(Hud.Money), FVector2f(Right, Y), Numbers, Cream, 1.f, true);
		Y += High;
		if (Hud.MoneyChange != 0)
		{
			P.Text((Hud.MoneyChange > 0 ? TEXT("+ ") : TEXT("- ")) + Round(FMath::Abs(Hud.MoneyChange)), FVector2f(Right, Y), Numbers, Hud.MoneyChange > 0 ? FLinearColor(0.22f, 0.62f, 0.16f) : EnemyRed, 1.f, true);
			Y += High;
		}
		Y += 10.f;
		P.Opacity = 1.f;
	}
	// Always at the same height, with or without a gun.
	Y = FMath::Max(Y, 146.f);
	if (Hud.Heat >= 1.f)
	{
		// Whole ones only: each is something that the police do. Out of their sight they blink.
		const bool bDark = Hud.Hunt > 1 && FMath::Fmod(Hud.Time, 0.8f) > 0.45f;
		for (int32 Star = 0; Star < 5; ++Star)
		{
			const FVector2f At(Right - 28.f - (4 - Star) * 31.f, Y);
			const bool bLit = Hud.Heat >= static_cast<float>(Star + 1) && !bDark;
			P.Image(Brush(TEXT("i_star")), At - FVector2f(2.f, 2.f), FVector2f(32.f, 32.f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
			P.Image(Brush(TEXT("i_star")), At, FVector2f(28.f, 28.f), bLit ? Cream : FLinearColor(0.10f, 0.09f, 0.08f, 0.9f));
		}
	}
}

// ---------------------------------------------------------------- law, money, friends

// ---------------------------------------------------------------- task and prompts

void SBCInstruments::PaintGoal(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.bLineShown)
	{
		constexpr float Large = 5.f;
		P.Opacity = Hud.LineAge > Large ? 1.f : FMath::Clamp(FMath::Min(Hud.LineAge * 5.f, (Large - Hud.LineAge) * 3.f), 0.f, 1.f);
		PaintMarked(P, Hud.Line, FVector2f(Size.X * 0.5f, Size.Y * GoalAt), Size.X * 0.56f, Font(EFace::Bold, GoalLetters), 0.5f);
		P.Opacity = 1.f;
	}
}

float SBCInstruments::PaintKeyWords(FBCPainter& P, FName Key, bool bHold, const FString& Words, FVector2f At, float Align, const FLinearColor& Colour, float Progress) const
{
	const FSlateFontInfo Letters = Font(EFace::Bold, ButtonLetters);
	const FString Label = Owner->GetKeyLabel(Key);
	const float High = 36.f;
	const FVector2f Cap = Measure(Label, Letters);
	const float CapWide = FMath::Max(High, Cap.X + 18.f);
	const FString Before = bHold ? FString(TEXT("Hold ")) : FString();
	const float First = Before.IsEmpty() ? 0.f : Measure(Before, Letters).X;
	const float Whole = First + CapWide + 11.f + Measure(Words, Letters).X;
	const float Line = At.Y + (High - Cap.Y) * 0.5f;
	At.X -= Whole * Align;
	P.Text(Before, FVector2f(At.X, Line), Letters, Colour, 0.f, true);
	const FVector2f Corner(At.X + First, At.Y);
	P.Image(Brush(TEXT("i_key")), Corner - FVector2f(2.f, 2.f), FVector2f(CapWide + 4.f, High + 4.f), FLinearColor(0.f, 0.f, 0.f, 0.75f));
	P.Image(Brush(TEXT("i_key")), Corner, FVector2f(CapWide, High), Cream);
	if (Progress >= 0.f)
	{
		// The key fills up while it is held.
		P.Box(Corner + FVector2f(0.f, High - 7.f), FVector2f(CapWide * FMath::Clamp(Progress, 0.f, 1.f), 7.f), GoalYellow);
	}
	P.Text(Label, FVector2f(Corner.X + CapWide * 0.5f, Line), Letters, Ink, 0.5f);
	P.Text(Words, FVector2f(Corner.X + CapWide + 11.f, Line), Letters, Colour, 0.f, true);
	return Whole;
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
			X += P.Text(Words[Index].Words, FVector2f(X, Y), Letters, Words[Index].bLit ? GoalYellow : Cream, 0.f, true);
		}
		Y += High;
		First = End;
	}
}

void SBCInstruments::PaintButton(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const bool bWhy = Hud.RefusalLife > 0.f;
	if ((Hud.Prompts.IsEmpty() && !bWhy) || Hud.Condition != EBCCondition::Able || Hud.bWheel)
	{
		return;
	}
	// One at a time, at the thing itself. For two seconds after a press that did nothing: why.
	FBCUIPrompt Reason;
	Reason.Text = Hud.Refusal;
	Reason.Detail = Hud.Refusal;
	Reason.bEnabled = false;
	const FBCUIPrompt& Prompt = bWhy ? Reason : Hud.Prompts[0];
	const FString Words = Prompt.bEnabled || Prompt.Detail.IsEmpty() ? Prompt.Text : Prompt.Detail;
	const FSlateFontInfo Letters = Font(EFace::Bold, ButtonLetters);
	float Wide = Measure(Words, Letters).X + (Prompt.bEnabled ? 50.f + (Prompt.bHold ? Measure(TEXT("Hold "), Letters).X : 0.f) : 0.f);
	float High = 36.f;
	if (!bWhy)
	{
		for (const FBCUIPrompt& Line : Hud.Below)
		{
			Wide = FMath::Max(Wide, Measure(Line.Text, Letters).X + 50.f + (Line.bHold ? Measure(TEXT("Hold "), Letters).X : 0.f));
			High += 44.f;
		}
	}
	FVector2f At = (bWhy ? Hud.bRefusalAt : Hud.bPromptAt) ? (bWhy ? Hud.RefusalScreen : Hud.PromptScreen) - FVector2f(18.f, 18.f) : FVector2f(Size.X * 0.5f + 60.f, Size.Y * 0.52f);
	if (Hud.bPromptBody && (bWhy ? Hud.bRefusalAt : Hud.bPromptAt) && At.X < Hud.BodyRight + 14.f && At.X + Wide > Hud.BodyLeft - 14.f && At.Y + High > Hud.BodyTop && At.Y < Hud.BodyFoot)
	{
		// Not on their own back: beside it, on the side of the thing, unless there is no room for the words.
		const float ToRight = Hud.BodyRight + 14.f;
		const float ToLeft = Hud.BodyLeft - 14.f - Wide;
		const bool bRight = Hud.PromptSide > 0.f ? ToRight + Wide + 60.f <= Size.X || ToLeft < 40.f : ToLeft < 40.f;
		At.X = bRight ? ToRight : ToLeft;
	}
	At.X = FMath::Clamp(At.X, 40.f, FMath::Max(40.f, Size.X - Wide - 60.f));
	At.Y = FMath::Clamp(At.Y, 100.f, FMath::Max(100.f, Size.Y * GoalAt - 24.f - High));
	if (At.X < MapLeft + MapSize.X + 20.f)
	{
		At.Y = FMath::Min(At.Y, Size.Y - UnderMap - MapSize.Y - 24.f - High);
	}
	float Under = At.Y + 44.f;
	if (!bWhy)
	{
		for (const FBCUIPrompt& Line : Hud.Below)
		{
			PaintKeyWords(P, Line.InputAction, Line.bHold, Line.Text, FVector2f(At.X, Under), 0.f, Line.bCrime ? FLinearColor(1.f, 0.40f, 0.26f) : Cream, -1.f);
			Under += 44.f;
		}
	}
	if (Prompt.bEnabled)
	{
		PaintKeyWords(P, Prompt.InputAction, Prompt.bHold, Words, At, 0.f, Prompt.bCrime ? FLinearColor(1.f, 0.40f, 0.26f) : Cream, Prompt.Progress);
	}
	else
	{
		// What cannot be done has no key, only why.
		P.Text(Words, At, Letters, FLinearColor(0.55f, 0.53f, 0.50f), 0.f, true);
	}
}

// ---------------------------------------------------------------- news at the side, cards in the middle

void SBCInstruments::PaintHelp(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	const TArray<FBCToast>& Toasts = Owner->GetToasts();
	const bool bNews = Hud.bNewsShown && Toasts.Num() > 0;
	if (!Hud.bHintShown && !bNews)
	{
		return;
	}
	// One box, top left: help, or why something did not work. Keys in the text stand in square brackets by now.
	const FString& Words = Hud.bHintShown ? Hud.Hint : Toasts[0].Text;
	P.Opacity = Hud.bHintShown ? Show(Hud.HintAge, Hud.HintLife) : Show(Toasts[0].Age, Toasts[0].Life);
	const FSlateFontInfo Letters = Font(EFace::Bold, SmallLetters + 2.f);
	const float Most = FMath::Clamp(Size.X * 0.27f, 260.f, 400.f);
	const float Wide = FMath::Min(Most, Measure(Words, Letters).X);
	const float High = Wrap(Words, Most, Letters).Num() * Measure(TEXT("Ag"), Letters).Y;
	const FVector2f At(MapLeft + 14.f, 38.f);
	P.Box(At - FVector2f(14.f, 10.f), FVector2f(Wide + 28.f, High + 20.f), FLinearColor(0.f, 0.f, 0.f, 0.66f));
	P.Paragraph(Words, At, Most, Letters, Cream, 0.f, true);
	P.Opacity = 1.f;
}

void SBCInstruments::PaintCards(FBCPainter& P, const FVector2f& Size) const
{
	const FBCHudData& Hud = Owner->GetHud();
	if (Hud.TitleLife <= 0.f || Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead)
	{
		return;
	}
	P.Opacity = Show(Hud.TitleAge, Hud.TitleLife);
	const FSlateFontInfo Big = Font(EFace::Head, 58.f);
	const FVector2f Words = Measure(Hud.TitleText, Big);
	// In a scene higher up, over the roofs.
	const FVector2f C(Size.X * 0.5f, Size.Y * (Hud.Letterbox > 0.5f ? 0.22f : 0.34f));
	P.Text(Hud.TitleText, C - FVector2f(0.f, Words.Y * 0.5f), Big, Cream, 0.5f, true);
	const float Half = FMath::Min(Words.X * 0.5f, 260.f);
	P.Box(C + FVector2f(-Half, Words.Y * 0.5f + 2.f), FVector2f(Half * 2.f, 3.f), Cream);
	P.Box(C + FVector2f(-Half, Words.Y * 0.5f + 8.f), FVector2f(Half * 2.f, 1.f), Cream);
	const bool bPaid = Hud.TitleSub.StartsWith(TEXT("+"));
	if (bPaid || Hud.TitleSub.IsNumeric())
	{
		// The money of a job that is done, or the year. No other second line.
		P.Text(Hud.TitleSub, C + FVector2f(0.f, Words.Y * 0.5f + 16.f), Font(EFace::Head, bPaid ? 50.f : 38.f), bPaid ? FLinearColor(0.22f, 0.62f, 0.16f) : Cream, 0.5f, true);
	}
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
	if (Hud.Condition == EBCCondition::Down || Hud.Condition == EBCCondition::Dead)
	{
		// What the street says is still heard. Whoever lies there has one thing to look at.
		return;
	}
	const float Scale = Owner->GetSetting(TEXT("subtitles.letters"), 1.f) < 0.5f ? 0.9f : Owner->GetSetting(TEXT("subtitles.letters"), 1.f) < 1.5f ? 1.1f : 1.5f;
	const float Back = Owner->GetSetting(TEXT("subtitles.back"), 60.f) / 100.f;
	const bool bNames = Owner->GetSetting(TEXT("subtitles.speaker"), 1.f) > 0.5f;
	// Beside the small map
	const float Width = FMath::Clamp(Size.X - 2.f * (MapLeft + MapSize.X + 40.f), 440.f, 1050.f);
	float Bottom = Size.Y - (Hud.Letterbox > 0.f ? Size.Y * 0.105f + 22.f : 46.f);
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
		const bool bScene = Hud.Letterbox > 0.f;
		if (bScene && Line.bAmbient)
		{
			continue;
		}
		// In a scene only the words: the picture shows who speaks.
		const float Side = bScene ? 0.f : Line.Side;
		const float Opacity = FMath::Clamp(Line.Left / 0.25f, 0.f, 1.f);
		FSlateFontInfo Letters = Font(EFace::Bold, (Line.bAmbient ? 15.f : 20.f) * Scale);
		Letters.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.f, 0.f, 0.f, Opacity));
		FString Words = Line.Text;
		// The name only where one cannot see who speaks.
		const FString Speaker = bNames && !bScene && !Line.Speaker.IsEmpty() && (Side != 0.f || !Line.Actor.IsValid()) ? Line.Speaker + TEXT(":") : FString();
		if (!Speaker.IsEmpty())
		{
			Words = Speaker + TEXT(" ") + Words;
		}
		const FString Before = Side < 0.f ? TEXT("\u2190 ") : TEXT("");
		if (Side < 0.f) { Words = Before + Words; }
		if (Side > 0.f) { Words += TEXT(" \u2192"); }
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
	if (const float Share = Owner->GetCurtainShare(); Share >= 0.f)
	{
		P.Box(FVector2f(At.X, At.Y + 32.f), FVector2f(Width, 4.f), FLinearColor(0.12f, 0.08f, 0.05f, 0.25f));
		P.Box(FVector2f(At.X, At.Y + 32.f), FVector2f(Width * FMath::Clamp(Share, 0.f, 1.f), 4.f), Red);
	}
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
