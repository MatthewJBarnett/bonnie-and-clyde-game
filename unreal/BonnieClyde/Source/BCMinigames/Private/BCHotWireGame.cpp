#include "BCHotWireGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EHotWireVerb : uint8 { VerbTouch = 1, VerbCrank = 2 };

	/** Cloth covered wire, faded by thirty thousand miles of dust. Each has its own weave as well as its own colour. */
	const FLinearColor WireColours[8] = {
		FLinearColor(0.42f, 0.05f, 0.03f), FLinearColor(0.04f, 0.04f, 0.04f), FLinearColor(0.5f, 0.35f, 0.05f), FLinearColor(0.05f, 0.18f, 0.08f),
		FLinearColor(0.05f, 0.1f, 0.25f), FLinearColor(0.4f, 0.36f, 0.27f), FLinearColor(0.2f, 0.09f, 0.03f), FLinearColor(0.25f, 0.24f, 0.24f)
	};
	const TCHAR* const WireNames[8] = { TEXT("red"), TEXT("black"), TEXT("yellow"), TEXT("green"), TEXT("blue"), TEXT("white"), TEXT("brown"), TEXT("grey") };
}

void ABCHotWireGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCHotWireGame, State, Params);
}

void ABCHotWireGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCHotWireGame, State, this);
}

FString ABCHotWireGame::GetHelp(bool bGamepad) const
{
	if (State.bIgnition)
	{
		return bGamepad ? TEXT("Left stick: choke   A: starter") : TEXT("Mouse or W, S: choke   Click: starter");
	}
	return bGamepad ? TEXT("Left stick: choose a wire   A: hold it, then touch another") : TEXT("A, D or wheel: choose a wire   Click: hold it, then touch another");
}

bool ABCHotWireGame::Setup()
{
	bCar = Cast<IBCVehicleInterface>(Request.Target.Get()) != nullptr;
	const int32 Count = FMath::Clamp(3 + Shared.Difficulty, 4, 8);
	TArray<uint8> Colours = { 0, 1, 2, 3, 4, 5, 6, 7 };
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 Pick = Random.RandRange(0, Colours.Num() - 1);
		State.Wires.Add(Colours[Pick]);
		Colours.RemoveAt(Pick);
		Roles.Add(static_cast<ERole>(FMath::Min(Index, 4)));
	}
	for (int32 Index = Count - 1; Index > 0; --Index)
	{
		Roles.Swap(Index, Random.RandRange(0, Index));
	}
	// A hands' breadth of practice: quick hands start with one wire known.
	if (GetMod(FirstPlayer(), TEXT("hotwireSpeed")) > 1.5f)
	{
		State.First = static_cast<int8>(Roles.IndexOfByKey(ERole::Battery));
		Say(FString::Printf(TEXT("You found it. The %s wire is live."), WireNames[State.Wires[State.First]]));
	}
	else
	{
		Say(TEXT("One of these wires comes from the battery. Connect it to the ignition."));
	}
	Choke = Random.FRandRange(0.2f, 0.85f);
	return true;
}

void ABCHotWireGame::ServerTick(float DeltaSeconds)
{
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Request.Target.Get());
	const int32 Seat = FirstPlayer();
	if (!bCar || Seat == INDEX_NONE)
	{
		return;
	}
	APawn* Pawn = GetSeatPawn(Seat);
	if (!Car || Car->GetOccupant(0) != Pawn)
	{
		Finish(false);
	}
	else if (Car->GetSeatPhase(0) == EBCSeatPhase::Seated)
	{
		// The car's own clock was faster: running all the same.
		Shared.Seats[Seat].Score = 0.3f;
		Shared.Seats[Seat].bWon = true;
		Finish(true);
	}
}

void ABCHotWireGame::Answer(EBCWireResult Result, const TCHAR* Text)
{
	State.Result = Result;
	++State.ResultSerial;
	Say(Text);
}

void ABCHotWireGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (GetNow() < State.WaitUntil)
	{
		return;
	}
	if (Act.Verb == VerbTouch && !State.bIgnition && State.Wires.IsValidIndex(Act.A) && State.Wires.IsValidIndex(Act.B) && Act.A != Act.B)
	{
		Touch(Seat, Act.A, Act.B);
	}
	else if (Act.Verb == VerbCrank && State.bIgnition)
	{
		Crank(Seat, FMath::Clamp(Act.Value, 0.f, 1.f));
	}
}

void ABCHotWireGame::Touch(int32 Seat, int32 First, int32 Second)
{
	State.First = static_cast<int8>(First);
	State.Second = static_cast<int8>(Second);
	State.WaitUntil = GetNow() + 0.45 / GetMod(Seat, TEXT("hotwireSpeed"));
	const ERole A = Roles[First];
	const ERole B = Roles[Second];
	if (A != ERole::Battery && B != ERole::Battery)
	{
		State.Mistakes = static_cast<uint8>(FMath::Min(250, State.Mistakes + 1));
		Answer(EBCWireResult::Nothing, TEXT("Nothing happened. Neither wire is live."));
		return;
	}
	switch (A == ERole::Battery ? B : A)
	{
	case ERole::Coil:
		State.bIgnition = true;
		Answer(EBCWireResult::Ignition, TEXT("The ignition is on. Now use the starter."));
		break;
	case ERole::Lamps:
		Answer(EBCWireResult::Lamps, TEXT("The headlights came on. One of those two wires is live."));
		break;
	case ERole::Horn:
		State.Mistakes = static_cast<uint8>(FMath::Min(250, State.Mistakes + 1));
		MakeNoise(Seat, 45.f);
		Answer(EBCWireResult::Horn, TEXT("That was the horn! People heard it."));
		break;
	default:
		State.Mistakes = static_cast<uint8>(FMath::Min(250, State.Mistakes + 1));
		Answer(EBCWireResult::Spark, TEXT("It sparked. One of those wires is live."));
		break;
	}
}

void ABCHotWireGame::Crank(int32 Seat, float Pulled)
{
	const float Width = (0.17f - 0.02f * Shared.Difficulty) * FMath::Sqrt(GetMod(Seat, TEXT("hotwireSpeed")));
	const float Off = Pulled - Choke;
	if (FMath::Abs(Off) <= Width)
	{
		Answer(EBCWireResult::Running, TEXT("The engine starts."));
		Complete(Seat);
		return;
	}
	State.Mistakes = static_cast<uint8>(FMath::Min(250, State.Mistakes + 1));
	const bool bNear = FMath::Abs(Off) < Width * 2.2f;
	State.WaitUntil = GetNow() + (Off > 0.f ? 1.3 : 0.8) / GetMod(Seat, TEXT("hotwireSpeed"));
	MakeNoise(Seat, 12.f);
	if (Off > 0.f)
	{
		Answer(EBCWireResult::Flooded, bNear ? TEXT("Black smoke. Use a little less choke.") : TEXT("The engine is flooded. Use a lot less choke."));
	}
	else
	{
		Answer(EBCWireResult::TooLean, bNear ? TEXT("It almost started. Use a little more choke.") : TEXT("It isn't getting enough gas. Use a lot more choke."));
	}
}

void ABCHotWireGame::Complete(int32 Seat)
{
	const float Seconds = static_cast<float>(GetNow() - Shared.StartTime);
	Shared.Seats[Seat].Score = FMath::Clamp(1.1f - 0.1f * State.Mistakes - 0.015f * Seconds, 0.2f, 1.f);
	Shared.Seats[Seat].bWon = true;
	APawn* Pawn = GetSeatPawn(Seat);
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Request.Target.Get()))
	{
		if (Car->GetOccupant(0) == Pawn && Car->GetSeatPhase(0) == EBCSeatPhase::HotWiring)
		{
			Car->FinishHotWire(Pawn, true);
		}
	}
	Finish(true);
}

void ABCHotWireGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Count = State.Wires.Num();
	if (Count == 0)
	{
		return;
	}
	if (State.bIgnition)
	{
		float& Pull = Me.Local[0];
		Pull = FMath::Clamp(Pull + static_cast<float>(Input.Stick.Y) * 0.8f * DeltaSeconds + static_cast<float>(Input.Drag.Y) * 0.012f, 0.f, 1.f);
		if (Input.bPrimaryPressed)
		{
			Me.Act(VerbCrank, 0, 0, Pull);
		}
		return;
	}
	const int32 Turn = (Input.bRight || Input.bNext ? 1 : 0) - (Input.bLeft || Input.bPrevious ? 1 : 0);
	if (Turn != 0)
	{
		Me.Picked = (Me.Picked + Turn + Count) % Count;
	}
	// Mask holds the wire in the other hand, plus one.
	if (Input.bPrimaryPressed)
	{
		if (Me.Mask == 0)
		{
			Me.Mask = Me.Picked + 1;
		}
		else if (Me.Mask == Me.Picked + 1)
		{
			Me.Mask = 0;
		}
		else
		{
			Me.Act(VerbTouch, Me.Mask - 1, Me.Picked);
		}
	}
	if (Input.bSecondaryPressed)
	{
		Me.Mask = 0;
	}
}

void ABCHotWireGame::CosmeticTick(float DeltaSeconds)
{
	UBCMinigameSynth* Sound = GetSynth();
	if (!Sound)
	{
		return;
	}
	if (HeardSerial != State.ResultSerial)
	{
		HeardSerial = State.ResultSerial;
		UBCMinigamePlayerComponent* Me = GetLocalPlayer();
		switch (State.Result)
		{
		case EBCWireResult::Spark:
		case EBCWireResult::Lamps:
		case EBCWireResult::Ignition:
			Sound->Strike(3800.f, 0.09f, 0.95f, 0.8f);
			break;
		case EBCWireResult::Horn:
			Sound->Strike(310.f, 0.7f, 0.05f, 1.f);
			Sound->Strike(392.f, 0.7f, 0.05f, 0.9f);
			break;
		case EBCWireResult::TooLean:
		case EBCWireResult::Flooded:
			GrindFor = 0.7f;
			break;
		case EBCWireResult::Running:
			GrindFor = 0.35f;
			Sound->Thunk();
			break;
		default:
			Sound->Tock(0.1f);
			break;
		}
		if (Me)
		{
			Me->Rumble(State.Result == EBCWireResult::Nothing ? 0.1f : 0.6f, 0.15f);
		}
	}
	if (GrindFor > 0.f)
	{
		GrindFor -= DeltaSeconds;
		const float Beat = 0.5f + 0.5f * FMath::Sin(GrindFor * 60.f);
		Sound->SetRush(420.f + 260.f * Beat, GrindFor > 0.f ? 0.35f + 0.5f * Beat : 0.f);
	}
}

void ABCHotWireGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const FVector2D Middle(0.0, 120.0);
	Painter.Panel(Middle, FVector2D(900.0, 430.0));
	const int32 Count = State.Wires.Num();
	const bool bBusy = GetNow() < State.WaitUntil;
	for (int32 Wire = 0; Wire < Count; ++Wire)
	{
		const bool bHere = !State.bIgnition && Wire == Me.Picked;
		const bool bHeld = !State.bIgnition && Wire == Me.Mask - 1;
		const bool bJoined = State.bIgnition && (Wire == State.First || Wire == State.Second);
		const double X = (Wire - (Count - 1) * 0.5) * 96.0;
		const double End = bHeld || bJoined ? 120.0 : bHere ? 90.0 : 60.0;
		TArray<FVector2D> Bend;
		for (int32 Step = 0; Step <= 14; ++Step)
		{
			const double T = Step / 14.0;
			Bend.Add(Middle + FVector2D(X * (0.75 + 0.25 * T) + FMath::Sin(T * 7.0 + Wire * 1.7) * 14.0 * (1.0 - T), FMath::Lerp(-215.0, End, T)));
		}
		const FLinearColor Colour = WireColours[State.Wires[Wire] % 8];
		Painter.Curve(Bend, BCInk::Ink, 17.f);
		Painter.Curve(Bend, Colour, 12.f);
		// The tracer thread: its spacing tells the wires apart without colour.
		const int32 Weave = 2 + State.Wires[Wire] % 4;
		for (int32 Step = Weave; Step < 14; Step += Weave)
		{
			Painter.Disc(Bend[Step], 3.f, BCInk::Paper);
		}
		const FVector2D Tip = Bend.Last();
		Painter.Line(Tip, Tip + FVector2D(0.0, 26.0), FLinearColor(0.55f, 0.24f, 0.09f), 6.f);
		Painter.Text(Middle + FVector2D(X, 175.0), WireNames[State.Wires[Wire] % 8], 20.f, bHere || bHeld ? BCInk::Paper : BCInk::Faint, 0.5f, bHeld);
		if (bHere)
		{
			Painter.Triangle(Middle + FVector2D(X, 140.0), Middle + FVector2D(X - 10.0, 157.0), Middle + FVector2D(X + 10.0, 157.0), BCInk::Paper);
		}
		if (bBusy && (Wire == State.First || Wire == State.Second) && State.Result != EBCWireResult::Nothing && !State.bIgnition)
		{
			for (int32 Ray = 0; Ray < 7; ++Ray)
			{
				const float Angle = Ray * 0.9f + static_cast<float>(GetNow()) * 40.f;
				Painter.Line(Tip, Tip + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (14.0 + 7.0 * (Ray % 3)), FLinearColor(0.9f, 0.85f, 1.f), 2.f);
			}
		}
	}
	if (State.bIgnition)
	{
		const FVector2D Knob = Middle + FVector2D(400.0, 0.0);
		Painter.Box(Knob, FVector2D(14.0, 260.0), BCInk::Ink, 7.f, BCInk::Faint, 1.f);
		for (int32 Mark = 0; Mark <= 4; ++Mark)
		{
			Painter.Line(Knob + FVector2D(-20.0, 130.0 - Mark * 65.0), Knob + FVector2D(-10.0, 130.0 - Mark * 65.0), BCInk::Faint, 2.f);
		}
		Painter.Disc(Knob + FVector2D(0.0, 130.0 - 260.0 * Me.Local[0]), 21.f, BCInk::Brass, BCInk::Ink, 2.f);
		Painter.Text(Knob + FVector2D(0.0, 165.0), TEXT("Choke"), 20.f, BCInk::Paper);
	}
}
