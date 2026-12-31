#include "BCDevelopGame.h"

#include "BCFilmComponent.h"
#include "BCGameFramework.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	enum EDevelopVerb : uint8 { VerbNextTray = 1, VerbRock = 2, VerbLamp = 3 };
	constexpr double StopSeconds = 2.0;
	constexpr double FixSeconds = 9.0;
	const TCHAR* const TrayNames[] = { TEXT("Developer"), TEXT("Vinegar"), TEXT("Hypo") };
}

void ABCDevelopGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDevelopGame, State, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDevelopGame, Need, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDevelopGame, Reached, Params);
}

void ABCDevelopGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDevelopGame, State, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDevelopGame, Need, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDevelopGame, Reached, this);
}

FString ABCDevelopGame::GetHelp(bool bGamepad) const
{
	switch (State.Step)
	{
	case EBCDevelopStep::Lamp:
		return bGamepad ? TEXT("X: change the lamp   A: unroll the film") : TEXT("Right click or Shift: change the lamp   Click: unroll the film");
	case EBCDevelopStep::Developer:
		return bGamepad ? TEXT("Left stick left, right: rock the tray   A: into the next tray") : TEXT("A, D: rock the tray   Click: into the next tray");
	default:
		return bGamepad ? TEXT("A: into the next tray") : TEXT("Click: into the next tray");
	}
}

bool ABCDevelopGame::Setup()
{
	const ABCPlayerState* Player = Cast<ABCPlayerState>(Shared.Seats[0].Player);
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (!Player || !Economy || BCFilm::BaseOf(Request.Item) != UBCFilmComponent::FilmItem || Economy->CountItem(Player, Request.Item) <= 0
		|| Economy->CountItem(Player, TEXT("darkroom_outfit")) <= 0 || Economy->CountItem(Player, TEXT("darkroom_chemicals")) <= 0)
	{
		return false;
	}
	Need = Random.FRandRange(13.f, 21.f);
	State.Since = GetNow();
	Say(TEXT("Three trays on the floor, and a white lamp burning. Change the lamp first."));
	return true;
}

float ABCDevelopGame::Density(double Time) const
{
	if (State.Step != EBCDevelopStep::Developer)
	{
		return Reached;
	}
	// Still water works slowly: whoever rocks the tray gets there in time, and evenly.
	const float Moved = FMath::Clamp(State.Rocked / 6.f, 0.f, 1.f);
	return static_cast<float>((Time - State.Since) / Need) * (0.72f + 0.28f * Moved);
}

void ABCDevelopGame::Enter(EBCDevelopStep Step)
{
	State.Step = Step;
	State.Since = GetNow();
	MarkState();
}

void ABCDevelopGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	const double Time = FairTime(Act);
	const double In = Time - State.Since;
	if (Act.Verb == VerbLamp)
	{
		State.bRed = !State.bRed;
		if (!State.bRed && State.Step != EBCDevelopStep::Lamp && !(State.Step == EBCDevelopStep::Fixer && In > FixSeconds))
		{
			State.Fog = 100;
			Say(TEXT("White light. It went black like a slap."));
		}
		MarkState();
		return;
	}
	if (Act.Verb == VerbRock)
	{
		if (State.Step == EBCDevelopStep::Developer && Time - LastRock > 0.35 && State.Rocked < 40)
		{
			LastRock = Time;
			++State.Rocked;
			MarkState();
		}
		return;
	}
	if (Act.Verb != VerbNextTray)
	{
		return;
	}
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	APlayerState* Player = Shared.Seats[Seat].Player;
	switch (State.Step)
	{
	case EBCDevelopStep::Lamp:
		// From here on the roll and the chemicals are used up, whatever happens.
		if (!Economy || !Economy->TakeItem(Player, Request.Item, 1))
		{
			Finish(false);
			return;
		}
		Economy->TakeItem(Player, TEXT("darkroom_chemicals"), 1);
		bTaken = true;
		State.Fog = State.bRed ? 0 : 100;
		Say(State.bRed ? TEXT("In it goes. Nothing yet. Watch it.") : TEXT("You unrolled it under a white lamp. Eight little black windows."));
		Enter(EBCDevelopStep::Developer);
		break;
	case EBCDevelopStep::Developer:
		Reached = Density(Time);
		Say(Reached < 0.7f ? TEXT("Thin. One can hardly see them.") : Reached > 1.35f ? TEXT("Too long. The skies have gone to soot.") : TEXT("There they are, the wrong way round."));
		Enter(EBCDevelopStep::Stop);
		break;
	case EBCDevelopStep::Stop:
		if (In < StopSeconds)
		{
			// It goes on developing in the hypo, in spots.
			State.Fog = static_cast<uint8>(FMath::Min(100, State.Fog + 14));
		}
		Say(TEXT("Hypo. Now it only wants patience."));
		Enter(EBCDevelopStep::Fixer);
		break;
	case EBCDevelopStep::Fixer:
		if (In < FixSeconds)
		{
			State.Fog = static_cast<uint8>(FMath::Min(100, State.Fog + FMath::RoundToInt32(60.0 * (1.0 - In / FixSeconds))));
		}
		Finished(Seat);
		break;
	default:
		break;
	}
}

void ABCDevelopGame::Finished(int32 Seat)
{
	UBCFilmComponent* Film = UBCFilmComponent::Find(this);
	ABCPlayerState* Player = Cast<ABCPlayerState>(Shared.Seats[Seat].Player);
	// Too thin and too dark cost the same. A tray that was never rocked leaves streaks.
	const float Wrong = Reached < 1.f ? (1.f - Reached) * 1.5f : (Reached - 1.f) * 1.1f;
	const float Streaks = State.Rocked < 3 ? 12.f : 0.f;
	const int32 Fog = FMath::Clamp(State.Fog + FMath::RoundToInt32(FMath::Max(0.f, Wrong - 0.12f) * 100.f + Streaks), 0, 100);
	bTaken = false;
	if (Film)
	{
		Film->Develop(BCFilm::NumberOf(Request.Item), Fog, Player);
	}
	Shared.Seats[Seat].Score = 1.f - Fog / 100.f;
	Shared.Seats[Seat].bWon = Fog < 70;
	Say(Fog < 15 ? TEXT("Hung on a string with two pins. They are good. They are really good.") : Fog < 45 ? TEXT("Hung on a string. A little grey, like the day after.") : Fog < 70 ? TEXT("Fog, and people in it.") : TEXT("A strip of soot. Whoever was on it is safe."));
	Request.Title = Shared.Notice;
	Enter(EBCDevelopStep::Done);
	Finish(Fog < 70);
}

void ABCDevelopGame::OnLeft(int32 Seat)
{
	if (!bTaken)
	{
		return;
	}
	// Whoever runs out of a dark room leaves the door open. It is developed, and it is fog.
	bTaken = false;
	if (UBCFilmComponent* Film = UBCFilmComponent::Find(this))
	{
		Film->Develop(BCFilm::NumberOf(Request.Item), State.Step == EBCDevelopStep::Fixer ? 65 : 100, Cast<ABCPlayerState>(Shared.Seats[Seat].Player));
	}
}

void ABCDevelopGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	if (Input.bPrimaryPressed)
	{
		Me.Act(VerbNextTray);
	}
	if (Input.bSecondaryPressed)
	{
		Me.Act(VerbLamp);
	}
	if (Input.bLeft || Input.bRight)
	{
		Me.Act(VerbRock);
	}
}

void ABCDevelopGame::CosmeticTick(float DeltaSeconds)
{
	UBCMinigameSynth* Sound = GetSynth();
	if (!Sound)
	{
		return;
	}
	if (Heard != State.Step)
	{
		Heard = State.Step;
		Sound->Strike(620.f, 0.3f, 0.95f, 0.22f);
	}
	if (HeardRock != State.Rocked)
	{
		HeardRock = State.Rocked;
		Sound->Strike(340.f, 0.4f, 1.f, 0.12f);
	}
}

void ABCDevelopGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const double Time = GetNow();
	const double In = Time - State.Since;
	// Everything is red and black, or for a moment white.
	const FLinearColor Glow = State.bRed ? FLinearColor(0.09f, 0.004f, 0.003f, 0.94f) : FLinearColor(0.5f, 0.44f, 0.32f, 0.72f);
	const FLinearColor Edge = State.bRed ? FLinearColor(0.6f, 0.06f, 0.04f, 1.f) : BCInk::Ink;
	Painter.Box(FVector2D::ZeroVector, FVector2D(Painter.HalfWidth() * 2.0, 1080.0), Glow);
	Painter.Disc(FVector2D(0.0, -380.0), State.bRed ? 26.f : 34.f, State.bRed ? FLinearColor(0.85f, 0.05f, 0.03f, 1.f) : FLinearColor(1.f, 0.94f, 0.78f, 1.f), Edge, 2.f);

	const int32 Tray = State.Step == EBCDevelopStep::Developer ? 0 : State.Step == EBCDevelopStep::Stop ? 1 : State.Step == EBCDevelopStep::Fixer || State.Step == EBCDevelopStep::Done ? 2 : INDEX_NONE;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const double Sway = Index == Tray && Tray == 0 ? 6.0 * FMath::Sin(State.Rocked * 1.6 + In * 0.6) : 0.0;
		const FVector2D Centre((Index - 1) * 430.0 + Sway, 150.0);
		Painter.Box(Centre, FVector2D(380.0, 250.0), BCInk::Dim(Edge, 0.16f), 14.f, Edge, Index == Tray ? 4.f : 1.5f);
		Painter.Text(Centre + FVector2D(0.0, 155.0), TrayNames[Index], 22.f, Edge);
	}

	// The strip. Eight windows that darken from nothing to people to soot.
	const float Dark = State.Step == EBCDevelopStep::Lamp ? 0.f : State.Fog >= 100 ? 2.2f : Density(Time);
	const FVector2D Film(Tray == INDEX_NONE ? -430.0 : (Tray - 1) * 430.0, Tray == INDEX_NONE ? -120.0 : 150.0);
	const FLinearColor Clear(0.78f, 0.3f, 0.24f, 1.f);
	for (int32 Window = 0; Window < 4; ++Window)
	{
		const FVector2D At = Film + FVector2D((Window - 1.5) * 84.0, 0.0);
		if (Tray == INDEX_NONE)
		{
			// Still in its paper.
			Painter.Disc(Film, 34.f, BCInk::Dim(Edge, 0.5f), Edge, 2.f);
			break;
		}
		Painter.Box(At, FVector2D(76.0, 118.0), BCInk::Dim(Clear, FMath::Clamp(1.f - 0.42f * FMath::Max(0.f, Dark - 0.75f) * 1.6f, 0.06f, 1.f)), 2.f, Edge, 1.f);
		const float Show = FMath::Clamp(Dark, 0.f, 1.f) * FMath::Clamp(2.1f - Dark, 0.f, 1.f);
		const FLinearColor Shape(0.05f, 0.f, 0.f, Show * 0.9f);
		// Somebody and somebody, each window a little different.
		Painter.Disc(At + FVector2D(-14.0 + Window * 3.0, -18.0), 10.f, Shape);
		Painter.Box(At + FVector2D(-14.0 + Window * 3.0, 20.0), FVector2D(24.0, 56.0), Shape, 6.f);
		Painter.Disc(At + FVector2D(18.0 - Window * 2.0, -10.0), 9.f, Shape);
		Painter.Box(At + FVector2D(18.0 - Window * 2.0, 24.0), FVector2D(21.0, 48.0), Shape, 6.f);
	}
	if (State.Step == EBCDevelopStep::Stop || State.Step == EBCDevelopStep::Fixer)
	{
		// The bubbles stop when it has had enough: no clock hangs in the dark.
		const double Whole = State.Step == EBCDevelopStep::Stop ? StopSeconds : FixSeconds;
		const int32 Bubbles = FMath::Clamp(FMath::CeilToInt32(9.0 * (1.0 - In / Whole)), 0, 9);
		for (int32 Index = 0; Index < Bubbles; ++Index)
		{
			const double Rise = FMath::Frac(In * 0.7 + Index * 0.37);
			Painter.Disc(Film + FVector2D(-150.0 + Index * 37.0, 95.0 - 60.0 * Rise), 3.5f, FLinearColor::Transparent, Edge, 1.2f);
		}
	}
}
