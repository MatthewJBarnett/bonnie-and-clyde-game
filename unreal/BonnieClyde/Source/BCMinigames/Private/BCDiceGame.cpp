#include "BCDiceGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EDiceVerb : uint8 { VerbBet = 1, VerbThrow = 2 };
	constexpr float RollSeconds = 1.7f;

	/** The model has the one on top, the two in front (+X) and the three on its right (+Y). */
	FQuat FaceUp(int32 Face)
	{
		switch (Face)
		{
		case 2:
			return FRotator(90.f, 0.f, 0.f).Quaternion();
		case 3:
			return FRotator(0.f, 0.f, -90.f).Quaternion();
		case 4:
			return FRotator(0.f, 0.f, 90.f).Quaternion();
		case 5:
			return FRotator(-90.f, 0.f, 0.f).Quaternion();
		case 6:
			return FRotator(0.f, 0.f, 180.f).Quaternion();
		default:
			return FQuat::Identity;
		}
	}
}

void ABCDiceGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDiceGame, State, Params);
}

void ABCDiceGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDiceGame, State, this);
}

FString ABCDiceGame::GetHelp(bool bGamepad) const
{
	if (State.Stage == EBCDiceStage::Bets)
	{
		return bGamepad ? TEXT("Left stick: how much   A: cover it") : TEXT("A, D or wheel: how much   Click: cover it");
	}
	return bGamepad ? TEXT("Hold A: shake   Let go: throw") : TEXT("Hold the mouse button: shake   Let go: throw");
}

bool ABCDiceGame::Setup()
{
	State.Unit = Request.Stake > 0 ? Request.Stake : 100;
	State.Bets.Init(255, Shared.Seats.Num());
	for (FBCMinigameSeat& Seat : Shared.Seats)
	{
		Seat.Stack = State.Unit * 5;
	}
	StartBets(FirstPlayer());
	Say(Shared.Seats.Num() > 1 ? TEXT("Seven or eleven wins. Two, three or twelve is craps.") : TEXT("Shake the dice, and somebody will come and play."));
	return true;
}

void ABCDiceGame::OnJoined(int32 Seat)
{
	while (State.Bets.Num() < Shared.Seats.Num())
	{
		State.Bets.Add(255);
	}
	Shared.Seats[Seat].Stack = State.Unit * 5;
	// Watches this throw and plays from the next.
	State.Bets[Seat] = State.Stage == EBCDiceStage::Bets && State.Point == 0 ? 255 : 0;
}

int32 ABCDiceGame::CountPlaying(bool bPlayers) const
{
	int32 Count = 0;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		Count += CanPlay(Seat) && Shared.Seats[Seat].bComputer != bPlayers ? 1 : 0;
	}
	return Count;
}

int32 ABCDiceGame::NextShooter(int32 From) const
{
	const int32 Num = Shared.Seats.Num();
	for (int32 Step = 1; Step <= Num; ++Step)
	{
		if (CanPlay((From + Step) % Num))
		{
			return (From + Step) % Num;
		}
	}
	return INDEX_NONE;
}

void ABCDiceGame::Hand(EBCDiceStage Stage, double Seconds)
{
	State.Stage = Stage;
	State.StageStart = GetNow();
	State.StageEnds = State.StageStart + Seconds;
	ThinkUntil = State.StageStart + Random.FRandRange(0.8f, 2.2f);
}

void ABCDiceGame::StartBets(int32 Shooter)
{
	State.Shooter = static_cast<uint8>(FMath::Max(0, Shooter));
	State.Point = 0;
	for (int32 Seat = 0; Seat < State.Bets.Num(); ++Seat)
	{
		State.Bets[Seat] = Seat == State.Shooter || !CanPlay(Seat) ? 0 : 255;
	}
	Hand(EBCDiceStage::Bets, 12.0);
}

void ABCDiceGame::OnLeft(int32 Seat)
{
	if (State.Stage != EBCDiceStage::Settled && Seat == State.Shooter)
	{
		// Walking away with the dice in play is losing them; an unthrown first throw costs nothing.
		if (State.Point != 0 || State.Stage == EBCDiceStage::Rolling)
		{
			Settle(false);
		}
		else
		{
			Hand(EBCDiceStage::Settled, 1.0);
		}
	}
	// The numbers are known to every machine while the dice still roll, so leaving then is losing too.
	else if ((State.Point != 0 || State.Stage == EBCDiceStage::Rolling) && State.Bets.IsValidIndex(Seat) && State.Bets[Seat] > 0 && State.Bets[Seat] != 255 && State.Stage != EBCDiceStage::Settled)
	{
		const int64 Lost = FMath::Min(State.Unit * State.Bets[Seat], Shared.Seats[Seat].Stack);
		Shared.Seats[Seat].Stack -= Lost;
		Shared.Seats[State.Shooter].Stack += Lost;
	}
	if (State.Bets.IsValidIndex(Seat))
	{
		State.Bets[Seat] = 0;
	}
}

int64 ABCDiceGame::GetKeep(int32 Seat) const
{
	// The same rules as OnLeft, or a friend who pulls the plug would double what is on the ground.
	int64 Keep = Super::GetKeep(Seat);
	if (State.Stage == EBCDiceStage::Settled || (State.Point == 0 && State.Stage != EBCDiceStage::Rolling))
	{
		return Keep;
	}
	const auto Bet = [this](int32 Other)
	{
		return State.Bets.IsValidIndex(Other) && CanPlay(Other) && State.Bets[Other] != 255 ? FMath::Min(State.Unit * State.Bets[Other], Shared.Seats[Other].Stack) : 0;
	};
	if (Seat != State.Shooter)
	{
		return FMath::Max<int64>(0, Keep - Bet(Seat));
	}
	for (int32 Other = 0; Other < Shared.Seats.Num(); ++Other)
	{
		Keep -= Other != Seat ? Bet(Other) : 0;
	}
	return FMath::Max<int64>(0, Keep);
}

void ABCDiceGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (Act.Verb == VerbBet && State.Stage == EBCDiceStage::Bets && Seat != State.Shooter && CanPlay(Seat) && State.Bets.IsValidIndex(Seat))
	{
		State.Bets[Seat] = static_cast<uint8>(FMath::Clamp<int32>(Act.A, 0, 2));
	}
	else if (Act.Verb == VerbThrow && State.Stage == EBCDiceStage::Shoot && Seat == State.Shooter)
	{
		Throw(FMath::Clamp<int32>(Act.A, 0, 100));
	}
}

void ABCDiceGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	switch (State.Stage)
	{
	case EBCDiceStage::Bets:
	{
		bool bAll = true;
		int32 Against = 0;
		for (int32 Seat = 0; Seat < State.Bets.Num(); ++Seat)
		{
			if (Seat == State.Shooter || !CanPlay(Seat))
			{
				continue;
			}
			if (State.Bets[Seat] == 255 && (Now > State.StageEnds || (Shared.Seats[Seat].bComputer && Now > ThinkUntil)))
			{
				State.Bets[Seat] = Shared.Seats[Seat].bComputer && Random.FRand() < 0.35f ? 2 : 1;
			}
			bAll = bAll && State.Bets[Seat] != 255;
			++Against;
		}
		if (bAll && Against > 0)
		{
			Hand(EBCDiceStage::Shoot, 20.0);
		}
		break;
	}
	case EBCDiceStage::Shoot:
		if (Now > State.StageEnds || (Shared.Seats[State.Shooter].bComputer && Now > ThinkUntil))
		{
			Throw(Random.RandRange(30, 90));
		}
		break;
	case EBCDiceStage::Rolling:
		if (Now > State.StageEnds)
		{
			Land();
		}
		break;
	case EBCDiceStage::Settled:
		if (Now > State.StageEnds)
		{
			if (Shared.Rounds > 0 && State.Round > Shared.Rounds)
			{
				EndGame();
				return;
			}
			if (CountPlaying(true) == 0 || (CountPlaying(true) + CountPlaying(false) < 2 && !Shared.bOpen))
			{
				EndGame();
				return;
			}
			for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
			{
				if (!Shared.Seats[Seat].bEmpty && !Shared.Seats[Seat].bComputer && Shared.Seats[Seat].Stack <= 0)
				{
					Leave(Shared.Seats[Seat].Player);
				}
			}
			StartBets(CanPlay(State.Shooter) ? State.Shooter : NextShooter(State.Shooter));
		}
		break;
	}
}

void ABCDiceGame::Throw(int32 Power)
{
	State.First = static_cast<uint8>(Random.RandRange(1, 6));
	State.Second = static_cast<uint8>(Random.RandRange(1, 6));
	State.Power = static_cast<uint8>(Power);
	++State.Throws;
	Hand(EBCDiceStage::Rolling, RollSeconds + 0.35);
}

void ABCDiceGame::Land()
{
	const int32 Sum = State.First + State.Second;
	const FString Name = GetSeatName(State.Shooter);
	if (State.Point == 0)
	{
		if (Sum == 7 || Sum == 11)
		{
			Say(FString::Printf(TEXT("%d. A natural. %s wins."), Sum, *Name));
			Settle(true);
		}
		else if (Sum == 2 || Sum == 3 || Sum == 12)
		{
			Say(FString::Printf(TEXT("%d. Craps. %s pays."), Sum, *Name));
			Settle(false);
		}
		else
		{
			State.Point = static_cast<uint8>(Sum);
			Say(FString::Printf(TEXT("The point is %d. %s has to roll it again before a seven."), Sum, *Name));
			Hand(EBCDiceStage::Shoot, 20.0);
		}
		return;
	}
	if (Sum == State.Point)
	{
		Say(FString::Printf(TEXT("%d. %s makes the point."), Sum, *Name));
		Settle(true);
	}
	else if (Sum == 7)
	{
		Say(FString::Printf(TEXT("Seven out. %s loses and passes the dice."), *Name));
		Settle(false);
	}
	else
	{
		Say(FString::Printf(TEXT("%d. Still after the %d."), Sum, static_cast<int32>(State.Point)));
		Hand(EBCDiceStage::Shoot, 20.0);
	}
}

void ABCDiceGame::Settle(bool bShooterWins)
{
	const int32 Shooter = State.Shooter;
	const bool bSevenOut = !bShooterWins && State.Point != 0;
	for (int32 Seat = 0; Seat < State.Bets.Num(); ++Seat)
	{
		if (Seat == Shooter || !CanPlay(Seat) || State.Bets[Seat] == 0 || State.Bets[Seat] == 255)
		{
			continue;
		}
		const int32 From = bShooterWins ? Seat : Shooter;
		const int32 To = bShooterWins ? Shooter : Seat;
		const int64 Amount = FMath::Min3(State.Unit * State.Bets[Seat], Shared.Seats[Seat].Stack, Shared.Seats[From].Stack);
		Shared.Seats[From].Stack -= Amount;
		Shared.Seats[To].Stack += Amount;
		if (!bShooterWins)
		{
			++Shared.Seats[Seat].Count;
		}
	}
	if (bShooterWins)
	{
		++Shared.Seats[Shooter].Count;
	}
	++State.Round;
	State.Point = 0;
	if (bSevenOut)
	{
		const int32 Next = NextShooter(Shooter);
		State.Shooter = static_cast<uint8>(Next == INDEX_NONE ? Shooter : Next);
	}
	Hand(EBCDiceStage::Settled, 3.0);
}

void ABCDiceGame::EndGame()
{
	const int64 Start = State.Unit * 5;
	bool bAny = false;
	for (FBCMinigameSeat& Who : Shared.Seats)
	{
		if (!Who.bEmpty && !Who.bComputer)
		{
			Who.Score = FMath::Clamp(0.5f + 0.5f * static_cast<float>(static_cast<double>(Who.Stack - Start) / static_cast<double>(Start)), 0.f, 1.f);
			Who.bWon = Who.Stack > Start;
			bAny = bAny || Who.bWon;
		}
	}
	Finish(bAny);
}

// ---------------------------------------------------------------- player

void ABCDiceGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	float& Shake = Me.Local[0];
	float& Rattle = Me.Local[1];
	if (State.Stage == EBCDiceStage::Bets && Seat != State.Shooter && State.Bets.IsValidIndex(Seat) && State.Bets[Seat] == 255)
	{
		const int32 Turn = (Input.bRight || Input.bNext ? 1 : 0) - (Input.bLeft || Input.bPrevious ? 1 : 0);
		// Picked is an offset from one unit, so that doing nothing means one.
		Me.Picked = FMath::Clamp(Me.Picked + Turn, -1, 1);
		if (Input.bPrimaryPressed)
		{
			Me.Act(VerbBet, Me.Picked + 1);
			if (UBCMinigameSynth* Sound = GetSynth())
			{
				Sound->Chip();
			}
		}
		return;
	}
	if (State.Stage != EBCDiceStage::Shoot || Seat != State.Shooter)
	{
		Shake = 0.f;
		return;
	}
	if (Input.bPrimary)
	{
		Shake = FMath::Min(1.f, Shake + DeltaSeconds * 0.8f);
		Rattle -= DeltaSeconds;
		if (Rattle <= 0.f)
		{
			Rattle = 0.11f - 0.05f * Shake;
			if (UBCMinigameSynth* Sound = GetSynth())
			{
				Sound->Strike(1500.f, 0.03f, 0.7f, 0.25f + 0.3f * Shake);
			}
			Me.Rumble(0.15f + 0.3f * Shake, 0.05f);
		}
	}
	else if (Shake > 0.f)
	{
		Me.Act(VerbThrow, FMath::RoundToInt32(Shake * 100.f));
		Shake = 0.f;
	}
}

void ABCDiceGame::CosmeticTick(float DeltaSeconds)
{
	UStaticMeshComponent* Dice[2] = {
		Piece(TEXT("die1"), TEXT("dice"), TEXT("die"), FVector(1.6), BCInk::Paper),
		Piece(TEXT("die2"), TEXT("dice"), TEXT("die"), FVector(1.6), BCInk::Paper)
	};
	if (HeardThrows != State.Throws)
	{
		HeardThrows = State.Throws;
		Bounces = 0;
	}
	const bool bInHand = State.Stage == EBCDiceStage::Shoot || State.Stage == EBCDiceStage::Bets;
	const float Age = State.Stage == EBCDiceStage::Rolling ? static_cast<float>(GetNow() - State.StageStart) : RollSeconds;
	const float Part = FMath::Clamp(Age / RollSeconds, 0.f, 1.f);
	const APawn* Shooter = GetSeatPawn(State.Shooter);
	FVector From = Shooter ? GetActorTransform().InverseTransformPosition(Shooter->GetActorLocation()) : FVector(-90.0, 0.0, 0.0);
	From.Z = 45.0;
	const FVector Forward = (-From).GetSafeNormal2D();
	const FVector Side(-Forward.Y, Forward.X, 0.0);

	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (!Dice[Index])
		{
			continue;
		}
		Dice[Index]->SetVisibility(!(bInHand && State.Throws == 0));
		FRandomStream Path(State.Throws * 7919 + Index * 104729 + State.Power);
		const FVector End = Forward * (State.Power * 0.5 - 20.0 + Path.FRandRange(-14.f, 14.f)) + Side * (Index == 0 ? -7.0 : 7.0) * Path.FRandRange(0.6f, 2.2f) + FVector(0.0, 0.0, 0.8);
		// Two hops of falling height, and rolling out.
		const float Ground = FMath::Pow(Part, 0.62f);
		const float Hop = Part < 0.35f ? 1.f - FMath::Square(Part / 0.35f) : Part < 0.62f ? 0.22f * (1.f - FMath::Square((Part - 0.485f) / 0.135f)) : Part < 0.8f ? 0.06f * (1.f - FMath::Square((Part - 0.71f) / 0.09f)) : 0.f;
		FVector At = FMath::Lerp(From, End, static_cast<double>(Ground));
		At.Z = End.Z + From.Z * FMath::Max(0.f, Hop);
		const FQuat Rest = FQuat(FVector::UpVector, Path.FRandRange(0.f, 6.28f)) * FaceUp(Index == 0 ? State.First : State.Second);
		const FVector Axis = (Side + FVector(0.0, 0.0, Path.FRandRange(-0.6f, 0.6f))).GetSafeNormal();
		const float Spin = FMath::Square(1.f - Part) * Path.FRandRange(18.f, 28.f);
		Dice[Index]->SetRelativeLocationAndRotation(At, FQuat(Axis, Spin) * Rest);
	}

	const int32 Hits = State.Stage != EBCDiceStage::Rolling ? 0 : Part > 0.8f ? 3 : Part > 0.62f ? 2 : Part > 0.35f ? 1 : 0;
	if (Hits > Bounces)
	{
		Bounces = Hits;
		if (UBCMinigameSynth* Sound = GetSynth())
		{
			Sound->Strike(1100.f, 0.05f, 0.6f, 0.6f / Hits);
			Sound->Strike(1370.f, 0.05f, 0.6f, 0.5f / Hits);
		}
	}
}

void ABCDiceGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Mine = FindSeat(Me.GetPlayer());
	int32 Shown = 0;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		const FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (Who.bEmpty)
		{
			continue;
		}
		const FVector2D At(-Painter.HalfWidth() + 190.0, -330.0 + 62.0 * Shown++);
		Painter.Panel(At, FVector2D(320.0, 54.0));
		Painter.Text(At + FVector2D(-148.0, -10.0), Who.Name, 20.f, Seat == Mine ? BCInk::Paper : BCInk::Faint, 0.f, Seat == Mine);
		Painter.Text(At + FVector2D(148.0, -10.0), FString::Printf(TEXT("$%.2f"), Who.Stack / 100.0), 20.f, BCInk::Paper, 1.f);
		const uint8 Bet = State.Bets.IsValidIndex(Seat) ? State.Bets[Seat] : 0;
		Painter.Text(At + FVector2D(-148.0, 14.0), Seat == State.Shooter ? FString(TEXT("shooting")) : Bet == 255 ? FString(TEXT("...")) : Bet == 0 ? FString(TEXT("watching")) : FString::Printf(TEXT("against, $%.2f"), State.Unit * Bet / 100.0), 16.f, BCInk::Faint, 0.f);
	}
	const bool bRolling = State.Stage == EBCDiceStage::Rolling && GetNow() - State.StageStart < RollSeconds;
	if (State.Throws > 0)
	{
		const int32 Blur = static_cast<int32>(GetNow() * 14.0);
		Painter.Die(FVector2D(-50.0, 300.0), 78.f, bRolling ? 1 + Blur % 6 : State.First);
		Painter.Die(FVector2D(50.0, 300.0), 78.f, bRolling ? 1 + (Blur * 5 + 2) % 6 : State.Second);
	}
	if (State.Point > 0)
	{
		Painter.Text(FVector2D(0.0, 235.0), FString::Printf(TEXT("Point %d"), static_cast<int32>(State.Point)), 26.f, BCInk::Paper, 0.5f, true);
	}
	if (Shared.Rounds > 0)
	{
		Painter.Text(FVector2D(0.0, 205.0), FString::Printf(TEXT("Round %d of %d"), FMath::Min(State.Round, Shared.Rounds), Shared.Rounds), 18.f, BCInk::Faint);
	}
	if (State.Stage == EBCDiceStage::Bets && Mine != State.Shooter && State.Bets.IsValidIndex(Mine) && State.Bets[Mine] == 255)
	{
		for (int32 Units = 0; Units <= 2; ++Units)
		{
			const FVector2D At((Units - 1) * 180.0, 385.0);
			const bool bPicked = Me.Picked + 1 == Units;
			Painter.Box(At, FVector2D(170.0, 40.0), bPicked ? BCInk::Brass : BCInk::Shade, 6.f, bPicked ? BCInk::Paper : BCInk::Faint, bPicked ? 2.f : 1.f);
			Painter.Text(At, Units == 0 ? FString(TEXT("Sit out")) : FString::Printf(TEXT("Cover $%.2f"), State.Unit * Units / 100.0), 20.f, BCInk::Paper, 0.5f, bPicked);
		}
	}
	if (State.Stage == EBCDiceStage::Shoot && Mine == State.Shooter)
	{
		Painter.Bar(FVector2D(0.0, 385.0), FVector2D(300.0, 12.0), Me.Local[0], BCInk::Brass);
	}
}
