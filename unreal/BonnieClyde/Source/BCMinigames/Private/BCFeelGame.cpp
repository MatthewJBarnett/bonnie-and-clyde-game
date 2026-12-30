#include "BCFeelGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSettings.h"
#include "BCMinigameSynth.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EFeelVerb : uint8 { VerbSet = 1, VerbTrack = 2 };
	constexpr uint8 SecretFeel = 1;
	constexpr int32 FeelReach = 10;
	/** Steps per second the hand can move. */
	constexpr float MaxSpeed = 60.f;
}

void ABCFeelGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCFeelGame, State, Params);
}

void ABCFeelGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCFeelGame, State, this);
}

FName ABCFeelGame::GetClip(int32 Seat) const
{
	return IsSafe() ? FName(TEXT("safecrack")) : FName(TEXT("lockpick"));
}

FString ABCFeelGame::GetHelp(bool bGamepad) const
{
	if (IsSafe())
	{
		return bGamepad ? TEXT("Left stick: turn slowly and listen   A: set the number") : TEXT("Mouse or A, D: turn slowly and listen   Click: set the number");
	}
	return bGamepad ? TEXT("Left stick: choose and lift a pin   A: set it when it gives") : TEXT("A, D: choose a pin   Mouse or W, S: lift it   Click: set it when it gives");
}

// ---------------------------------------------------------------- server

bool ABCFeelGame::Setup()
{
	const int32 Difficulty = Shared.Difficulty;
	State.NumTracks = static_cast<uint8>(IsSafe() ? (Difficulty >= 4 ? 4 : 3) : 2 + Difficulty);
	State.MaxStrain = static_cast<uint8>(IsSafe() ? 0 : 9 - Difficulty);
	State.bShowDial = IsSafe() && !Request.Target;
	Grain = Random.RandRange(1, 100000);
	for (int32 Track = 0; Track < State.NumTracks; ++Track)
	{
		if (IsSafe())
		{
			// Far enough from the last number that the wheel has to be turned.
			int32 Gate = Random.RandRange(0, 99);
			while (Distance(Gate, Track > 0 ? Gates[Track - 1] : 0) < 12)
			{
				Gate = Random.RandRange(0, 99);
			}
			Gates.Add(Gate);
			for (int32 Decoy = 1; Decoy < Difficulty; ++Decoy)
			{
				const int32 At = Random.RandRange(0, 99);
				if (Distance(At, Gate) > 9)
				{
					Decoys.Add(FIntPoint(Track, At));
				}
			}
		}
		else
		{
			Gates.Add(Random.RandRange(22, 56));
			Order.Insert(Track, Random.RandRange(0, Order.Num()));
		}
	}
	LastMove = GetNow();
	const int32 Seat = FirstPlayer();
	if (Request.TimeLimit > 0.f)
	{
		Request.TimeLimit *= GetMod(Seat, TEXT("vaultSpeed"));
	}
	Say(IsSafe() ? TEXT("Ear to the door. The wheels talk to those who are patient.") : TEXT("Light on the wrench. One pin always binds before the others."));
	SendFeel(Seat, true);
	return true;
}

int32 ABCFeelGame::Distance(int32 A, int32 B) const
{
	const int32 Straight = FMath::Abs(A - B);
	return IsSafe() ? FMath::Min(Straight, 100 - Straight) : Straight;
}

int32 ABCFeelGame::GetNext() const
{
	for (int32 Index = 0; Index < State.NumTracks; ++Index)
	{
		const int32 Track = IsSafe() ? Index : Order[Index];
		if (!(State.Set & (1 << Track)))
		{
			return Track;
		}
	}
	return INDEX_NONE;
}

uint8 ABCFeelGame::Feel(int32 Track, int32 Position) const
{
	const float Touch = UBCMinigameSettings::Get().FeelWidth * FMath::Sqrt(GetMod(FirstPlayer(), TEXT("vaultSpeed")));
	const float Roughness = static_cast<float>(GetTypeHash(FIntVector(Grain, Track, Position)) % 1000u) * 0.001f;
	const float Off = static_cast<float>(Distance(Position, Gates[Track]));
	if (IsSafe())
	{
		const float Width = FMath::Max(1.1f, (3.6f - 0.4f * Shared.Difficulty) * Touch);
		float Value = 0.16f * Roughness + 0.04f * Shared.Difficulty * Roughness + 0.8f * FMath::Exp(-FMath::Square(Off / Width));
		for (const FIntPoint& Decoy : Decoys)
		{
			if (Decoy.X == Track)
			{
				// Nearly right: it catches, but it does not drop.
				Value += 0.42f * FMath::Exp(-FMath::Square(static_cast<float>(Distance(Position, Decoy.Y)) / (Width * 0.7f)));
			}
		}
		return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Value * 255.f), 0, 255));
	}
	if ((State.Set & (1 << Track)) != 0)
	{
		return 6;
	}
	if (Track != GetNext())
	{
		// Only the spring.
		return static_cast<uint8>(24.f + 26.f * Roughness);
	}
	// Resistance grows up to the shear line, gives there, and is dead hard above it.
	const float Lift = static_cast<float>(Position) / Gates[Track];
	const float Give = FMath::Exp(-FMath::Square(Off / (1.6f * Touch)));
	const float Value = Position > Gates[Track] + 2 ? 0.62f : 0.22f + 0.3f * FMath::Clamp(Lift, 0.f, 1.f) + 0.12f * Roughness;
	return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(FMath::Lerp(Value, 1.f, Give) * 255.f), 0, 255));
}

void ABCFeelGame::SendFeel(int32 Seat, bool bForce)
{
	if (!bForce && SentTrack == State.Track && Distance(SentCentre, State.Position) < 3)
	{
		return;
	}
	SentTrack = State.Track;
	SentCentre = State.Position;
	TArray<uint8> Data;
	Data.Add(State.Track);
	Data.Add(State.Position);
	for (int32 Step = -FeelReach; Step <= FeelReach; ++Step)
	{
		int32 At = State.Position + Step;
		At = IsSafe() ? (At + 100) % 100 : FMath::Clamp(At, 0, GetSize() - 1);
		Data.Add(Feel(State.Track, At));
	}
	Tell(Seat, SecretFeel, Data);
}

void ABCFeelGame::MoveTo(int32 Position)
{
	const int32 Size = GetSize();
	const int32 Wanted = FMath::Clamp(Position, 0, Size - 1);
	const double Now = GetNow();
	const int32 Allowed = FMath::Max(2, FMath::CeilToInt32(MaxSpeed * FMath::Min(Now - LastMove, 0.4)) + 2);
	LastMove = Now;
	int32 Step = Wanted - State.Position;
	if (IsSafe())
	{
		// The short way round.
		Step = Step > 50 ? Step - 100 : Step < -50 ? Step + 100 : Step;
	}
	Step = FMath::Clamp(Step, -Allowed, Allowed);
	State.Position = static_cast<uint8>((State.Position + Step + Size) % Size);
}

void ABCFeelGame::HandleStick(int32 Seat, const FBCMinigameStick& Stick)
{
	if (Stick.Y == State.Track)
	{
		MoveTo(Stick.X);
		SendFeel(Seat, false);
	}
}

void ABCFeelGame::Wrong(int32 Seat, bool bBad)
{
	State.Strain = static_cast<uint8>(FMath::Min(255, State.Strain + (bBad ? 2 : 1)));
	MakeNoise(Seat, bBad ? 9.f : 5.f);
}

void ABCFeelGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (Act.Verb == VerbTrack && !IsSafe())
	{
		if (Act.A >= 0 && Act.A < State.NumTracks && Act.A != State.Track)
		{
			State.Track = static_cast<uint8>(Act.A);
			State.Position = 0;
			SendFeel(Seat, true);
		}
		return;
	}
	if (Act.Verb != VerbSet || Act.B != State.Track)
	{
		return;
	}
	MoveTo(Act.A);
	const int32 Track = State.Track;
	const int32 Slack = Shared.Difficulty <= 2 || GetMod(Seat, TEXT("vaultSpeed")) > 1.2f ? 2 : 1;
	const bool bRight = Track == GetNext() && Distance(State.Position, Gates[Track]) <= Slack;
	if (bRight)
	{
		State.Set |= 1 << Track;
		if (GetNext() == INDEX_NONE)
		{
			const float Seconds = static_cast<float>(GetNow() - Shared.StartTime);
			Shared.Seats[Seat].Score = FMath::Clamp(1.05f - 0.07f * State.Strain - 0.3f * Seconds / (25.f * State.NumTracks), 0.1f, 1.f);
			Shared.Seats[Seat].bWon = true;
			Say(IsSafe() ? TEXT("The bolt draws. It is open.") : TEXT("The plug turns. It is open."));
			Finish(true);
			return;
		}
		Say(IsSafe() ? TEXT("That wheel is home. Next.") : TEXT("Set. Another one binds now."));
		if (IsSafe())
		{
			State.Track = static_cast<uint8>(GetNext());
		}
		else
		{
			State.Position = 0;
		}
		SendFeel(Seat, true);
		return;
	}

	if (IsSafe())
	{
		Wrong(Seat, false);
		if (Shared.Difficulty >= 3 && Track > 0)
		{
			State.Set &= ~(1 << (Track - 1));
			State.Track = static_cast<uint8>(Track - 1);
			Say(TEXT("No. The wheel before it has slipped too."));
		}
		else
		{
			Say(TEXT("No. That was only a burr."));
		}
	}
	else
	{
		const bool bOver = Track == GetNext() && State.Position > Gates[Track];
		Wrong(Seat, bOver);
		if (bOver && Shared.Difficulty >= 2)
		{
			// Pushed past the line: the last pin set comes down again.
			for (int32 Index = State.NumTracks - 1; Index >= 0; --Index)
			{
				if (State.Set & (1 << Order[Index]))
				{
					State.Set &= ~(1 << Order[Index]);
					break;
				}
			}
		}
		State.Position = 0;
		Say(bOver ? TEXT("Too far. It jams, and the pick bends.") : TEXT("It springs back."));
		if (State.Strain >= State.MaxStrain)
		{
			Say(TEXT("The pick snaps off in the lock."));
			Finish(false);
			return;
		}
	}
	SendFeel(Seat, true);
}

// ---------------------------------------------------------------- player

int32 ABCFeelGame::ReadFeel(const UBCMinigamePlayerComponent& Me, int32 Track, int32 Position, int32 Size, bool bWrap)
{
	const FBCMinigameSecret* Secret = Me.GetSecret(SecretFeel);
	if (!Secret || Secret->Data.Num() != 3 + 2 * FeelReach || Secret->Data[0] != Track)
	{
		return -1;
	}
	int32 Step = Position - Secret->Data[1];
	if (bWrap)
	{
		Step = Step > Size / 2 ? Step - Size : Step < -Size / 2 ? Step + Size : Step;
	}
	return FMath::Abs(Step) <= FeelReach ? Secret->Data[2 + FeelReach + Step] : -1;
}

void ABCFeelGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const float Size = static_cast<float>(GetSize());
	float& Position = Me.Local[0];
	float& Speed = Me.Local[1];
	// Local[2] remembers the wheel or the strain that the position belongs to.
	const float Belongs = IsSafe() ? 0.f : static_cast<float>(State.Strain) + 100.f * State.Set;
	if (!FMath::IsNearlyEqual(Me.Local[2], Belongs))
	{
		// A pin was set or sprang back.
		Me.Local[2] = Belongs;
		Position = 0.f;
	}

	int32 Track = State.Track;
	float Move = 0.f;
	if (IsSafe())
	{
		Move = static_cast<float>(Input.Stick.X * FMath::Abs(Input.Stick.X)) * 34.f * DeltaSeconds + static_cast<float>(Input.Drag.X) * 0.16f;
	}
	else
	{
		Track = Me.Picked;
		const int32 Turn = (Input.bRight || Input.bNext ? 1 : 0) - (Input.bLeft || Input.bPrevious ? 1 : 0);
		if (Turn != 0)
		{
			Track = (Track + Turn + State.NumTracks) % State.NumTracks;
			Me.Picked = Track;
			Position = 0.f;
			Me.Act(VerbTrack, Track);
			if (UBCMinigameSynth* Sound = GetSynth())
			{
				Sound->Tock(0.15f);
			}
		}
		Move = static_cast<float>(Input.Stick.Y) * 30.f * DeltaSeconds + static_cast<float>(Input.Drag.Y) * 0.3f;
	}
	Move = FMath::Clamp(Move, -MaxSpeed * DeltaSeconds, MaxSpeed * DeltaSeconds);
	const int32 Before = FMath::FloorToInt32(Position);
	Position += Move;
	Position = IsSafe() ? Position - Size * FMath::FloorToFloat(Position / Size) : FMath::Clamp(Position, 0.f, Size - 1.f);
	const int32 At = FMath::Min(FMath::FloorToInt32(Position), GetSize() - 1);
	Speed = FMath::FInterpTo(Speed, DeltaSeconds > 0.f ? FMath::Abs(Move) / DeltaSeconds : 0.f, DeltaSeconds, 8.f);

	if (At != Before)
	{
		// Turned too fast, everything sounds the same.
		const float Clear = FMath::GetMappedRangeValueClamped(FVector2f(14.f, 42.f), FVector2f(1.f, 0.15f), Speed);
		const int32 Felt = ReadFeel(Me, Track, At, GetSize(), IsSafe());
		const float Weight = Felt < 0 ? 0.08f : Clear * Felt / 255.f;
		if (UBCMinigameSynth* Sound = GetSynth())
		{
			Sound->Tock(Weight);
		}
		if (Weight > 0.3f)
		{
			Me.Rumble(Weight * 0.7f, 0.06f);
		}
	}
	Me.SendStick(At, Track, 0);
	if (Input.bPrimaryPressed)
	{
		Me.Act(VerbSet, At, Track);
	}
}

void ABCFeelGame::CosmeticTick(float DeltaSeconds)
{
	UBCMinigameSynth* Sound = GetSynth();
	if (!Sound)
	{
		return;
	}
	if (HeardSet != State.Set)
	{
		(State.Set & ~HeardSet) != 0 ? Sound->Thunk() : Sound->Strike(420.f, 0.1f, 0.6f, 0.4f);
		HeardSet = State.Set;
	}
	if (HeardStrain != State.Strain)
	{
		HeardStrain = State.Strain;
		Sound->Strike(1250.f, 0.12f, 0.5f, 0.5f);
	}
	if (HeardPosition != State.Position)
	{
		// Friends hear the dial, not what it means.
		HeardPosition = State.Position;
		if (!GetLocalPlayer())
		{
			Sound->Tock(0.1f);
		}
	}
	if (State.bShowDial)
	{
		if (UStaticMeshComponent* Dial = Piece(TEXT("dial"), TEXT("safe_dial"), TEXT("dial"), FVector(4.0, 17.0, 17.0), BCInk::Steel))
		{
			const FRotator Wanted(0.f, 0.f, State.Position * 3.6f);
			Dial->SetRelativeLocation(FVector(2.0, 0.0, 95.0));
			Dial->SetRelativeRotation(FMath::RInterpTo(Dial->GetRelativeRotation(), Wanted, DeltaSeconds, 14.f));
		}
	}
}

void ABCFeelGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Track = IsSafe() ? State.Track : Me.Picked;
	const float Position = Me.Local[0];
	const int32 Felt = FMath::Max(0, ReadFeel(Me, Track, FMath::Min(FMath::FloorToInt32(Position), GetSize() - 1), GetSize(), IsSafe()));
	if (IsSafe())
	{
		PaintSafe(Painter, Position, Felt);
	}
	else
	{
		PaintLock(Painter, Position, Felt, Track);
	}
}

void ABCFeelGame::PaintSafe(FBCMinigamePainter& Painter, float Position, int32 Felt) const
{
	const FVector2D Middle(0.0, 30.0);
	Painter.Disc(Middle, 262.f, BCInk::Shade, BCInk::Brass, 3.f);
	Painter.Disc(Middle, 238.f, BCInk::Dim(BCInk::Steel, 0.35f), BCInk::Ink, 2.f);
	for (int32 Mark = 0; Mark < 100; ++Mark)
	{
		const float Angle = FMath::DegreesToRadians((Mark - Position) * 3.6f);
		const FVector2D Out(FMath::Sin(Angle), -FMath::Cos(Angle));
		const bool bTen = Mark % 10 == 0;
		const float Length = bTen ? 32.f : Mark % 5 == 0 ? 22.f : 13.f;
		Painter.Line(Middle + Out * 232.0, Middle + Out * (232.0 - Length), BCInk::Paper, bTen ? 3.f : 1.5f);
		if (bTen)
		{
			Painter.Text(Middle + Out * 182.0, FString::FromInt(Mark), 25.f, BCInk::Paper, 0.5f, true);
		}
	}
	Painter.Disc(Middle, 128.f, BCInk::Dim(BCInk::Steel, 0.7f), BCInk::Ink, 3.f);
	for (int32 Ridge = 0; Ridge < 24; ++Ridge)
	{
		const float Angle = FMath::DegreesToRadians(Ridge * 15.f - Position * 3.6f);
		const FVector2D Out(FMath::Sin(Angle), -FMath::Cos(Angle));
		Painter.Line(Middle + Out * 126.0, Middle + Out * 112.0, BCInk::Ink, 4.f);
	}
	Painter.Triangle(Middle + FVector2D(0.0, -236.0), Middle + FVector2D(-12.0, -262.0), Middle + FVector2D(12.0, -262.0), BCInk::Red);
	// The same as the sound and the shaking of the gamepad, for those who play without either.
	const float Swell = Felt / 255.f;
	Painter.Arc(Middle, 78.f, 0.f, FMath::Max(4.f, 360.f * Swell), BCInk::Brass, 4.f + 12.f * Swell);
	Painter.Text(Middle, FString::FromInt(FMath::FloorToInt32(Position)), 44.f, BCInk::Paper, 0.5f, true);
	for (int32 Wheel = 0; Wheel < State.NumTracks; ++Wheel)
	{
		const FVector2D At((Wheel - (State.NumTracks - 1) * 0.5) * 62.0, 335.0);
		const bool bSet = (State.Set & (1 << Wheel)) != 0;
		Painter.Disc(At, 17.f, bSet ? BCInk::Brass : BCInk::Shade, Wheel == State.Track ? BCInk::Paper : BCInk::Faint, 2.f);
		if (bSet)
		{
			Painter.Line(At + FVector2D(-7.0, 0.0), At + FVector2D(-1.0, 7.0), BCInk::Ink, 3.f);
			Painter.Line(At + FVector2D(-1.0, 7.0), At + FVector2D(9.0, -7.0), BCInk::Ink, 3.f);
		}
	}
}

void ABCFeelGame::PaintLock(FBCMinigamePainter& Painter, float Position, int32 Felt, int32 Track) const
{
	const FVector2D Middle(0.0, 40.0);
	const float Width = 90.f * State.NumTracks + 80.f;
	Painter.Panel(Middle, FVector2D(Width + 60.0, 420.0));
	Painter.Box(Middle + FVector2D(0.0, -95.0), FVector2D(Width, 170.0), BCInk::Dim(BCInk::Brass, 0.45f), 8.f, BCInk::Ink, 2.f);
	Painter.Box(Middle + FVector2D(0.0, 65.0), FVector2D(Width, 140.0), BCInk::Dim(BCInk::Brass, 0.75f), 8.f, BCInk::Ink, 2.f);
	Painter.Line(Middle + FVector2D(-Width * 0.5, -8.0), Middle + FVector2D(Width * 0.5, -8.0), BCInk::Paper, 2.f);
	const float Swell = Felt / 255.f;
	for (int32 Pin = 0; Pin < State.NumTracks; ++Pin)
	{
		const double X = (Pin - (State.NumTracks - 1) * 0.5) * 90.0;
		const bool bSet = (State.Set & (1 << Pin)) != 0;
		const bool bHere = Pin == Track;
		const double Lift = bSet ? 62.0 : bHere ? Position / 64.0 * 78.0 : 0.0;
		Painter.Box(Middle + FVector2D(X, -90.0), FVector2D(40.0, 165.0), BCInk::Ink, 4.f);
		Painter.Box(Middle + FVector2D(X, 50.0), FVector2D(40.0, 110.0), BCInk::Ink, 4.f);
		Painter.Box(Middle + FVector2D(X, 54.0 - Lift), FVector2D(32.0, 84.0), bSet ? BCInk::Brass : BCInk::Steel, 12.f, bHere ? BCInk::Paper : BCInk::Ink, 2.f);
		// The spring.
		const double Top = -168.0;
		const double Bottom = 10.0 - Lift;
		TArray<FVector2D> Coil;
		for (int32 Turn = 0; Turn <= 10; ++Turn)
		{
			Coil.Add(Middle + FVector2D(X + (Turn % 2 == 0 ? -11.0 : 11.0), FMath::Lerp(Top, Bottom, Turn / 10.0)));
		}
		Painter.Curve(Coil, BCInk::Faint, 2.f);
		if (bHere)
		{
			// The pick, and how hard the pin pushes back.
			Painter.Line(Middle + FVector2D(Width * 0.5 + 60.0, 150.0), Middle + FVector2D(X, 112.0 - Lift), BCInk::Paper, 5.f);
			Painter.Arc(Middle + FVector2D(X, 175.0), 20.f, 0.f, FMath::Max(4.f, 360.f * Swell), BCInk::Paper, 3.f + 7.f * Swell);
		}
	}
	for (int32 Bend = 0; Bend < State.MaxStrain; ++Bend)
	{
		Painter.Box(Middle + FVector2D((Bend - (State.MaxStrain - 1) * 0.5) * 24.0, 232.0), FVector2D(16.0, 8.0), Bend < State.MaxStrain - State.Strain ? BCInk::Paper : BCInk::Red, 2.f);
	}
}
