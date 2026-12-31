#include "BCPokerGame.h"

#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSettings.h"
#include "BCMinigameSynth.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

using BCCards::EMove;

namespace
{
	enum EPokerVerb : uint8 { VerbMove = 1, VerbDraw = 2 };
	constexpr uint8 SecretHand = 2;

	/** Chairs are taken so that few people still sit around the whole table. */
	constexpr int32 ChairOrder[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };

	FString Money(int64 Cents)
	{
		return Cents % 100 == 0 ? FString::Printf(TEXT("$%lld"), Cents / 100) : FString::Printf(TEXT("$%lld.%02lld"), Cents / 100, Cents % 100);
	}
}

void ABCPokerGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCPokerGame, State, Params);
}

void ABCPokerGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCPokerGame, State, this);
}

int32 ABCPokerGame::GetChair(int32 Seat) const
{
	// Every second chair first, when there are fewer.
	return Shared.Chairs >= 8 ? ChairOrder[Seat % 8] : Shared.Chairs % 2 == 1 ? Seat * 2 % Shared.Chairs : Seat % Shared.Chairs;
}

FString ABCPokerGame::GetHelp(bool bGamepad) const
{
	if (State.Stage == EBCPokerStage::Draw)
	{
		return bGamepad ? TEXT("Left stick: choose a card   A: discard or keep   X: done") : TEXT("A, D or wheel: choose a card   Click: discard or keep   Right click or Shift: done");
	}
	return bGamepad ? TEXT("Left stick: choose   A: do it") : TEXT("A, D or wheel: choose   Click: do it");
}

// ---------------------------------------------------------------- server

bool ABCPokerGame::Setup()
{
	if (Shared.Seats.Num() < 2)
	{
		return false;
	}
	const int64 Stake = GetBuyIn() > 0 ? GetBuyIn() : 1000;
	for (FBCMinigameSeat& Seat : Shared.Seats)
	{
		Seat.Stack = Stake;
	}
	State.Unit = FMath::Max<int64>(2, Stake / 10);
	State.bFurniture = Request.bNeedsFurniture;
	State.Seats.SetNum(Shared.Seats.Num());
	Hands.SetNum(Shared.Seats.Num());
	State.Dealer = static_cast<uint8>(Random.RandRange(0, Shared.Seats.Num() - 1));
	StageEnds = GetNow() + 2.0;
	Say(FString::Printf(TEXT("Five-card draw. It costs %s to play. Every raise is %s."), *Money(Stake), *Money(State.Unit)));
	return true;
}

void ABCPokerGame::OnJoined(int32 Seat)
{
	State.Seats.SetNum(Shared.Seats.Num());
	Hands.SetNum(Shared.Seats.Num());
	State.Seats[Seat] = FBCPokerSeat();
	// Whoever sat here before may have left chips in the pot of this hand: somebody still wins them.
	const int64 InPot = Hands[Seat].Paid;
	Hands[Seat] = FHand();
	Hands[Seat].Paid = InPot;
	if (GetBuyIn() == 0)
	{
		Shared.Seats[Seat].Stack = 1000;
	}
}

void ABCPokerGame::OnLeft(int32 Seat)
{
	if (!IsLive(Seat) || State.Stage == EBCPokerStage::Between || State.Stage == EBCPokerStage::Showdown)
	{
		return;
	}
	State.Seats[Seat].bFolded = true;
	State.Seats[Seat].Move = static_cast<uint8>(EMove::Fold);
	if (CountLive() <= 1)
	{
		Showdown();
	}
	else if (State.Turn == Seat)
	{
		Advance(Seat);
	}
}

int32 ABCPokerGame::CountLive() const
{
	int32 Count = 0;
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		Count += IsLive(Seat) ? 1 : 0;
	}
	return Count;
}

int32 ABCPokerGame::CountInGame(bool bPlayers) const
{
	int32 Count = 0;
	for (const FBCMinigameSeat& Seat : Shared.Seats)
	{
		Count += !Seat.bEmpty && Seat.bComputer != bPlayers && Seat.Stack > 0 ? 1 : 0;
	}
	return Count;
}

int32 ABCPokerGame::NextSeat(int32 From) const
{
	const int32 Num = State.Seats.Num();
	for (int32 Step = 1; Step <= Num; ++Step)
	{
		const int32 Seat = (From + Step) % Num;
		if (IsLive(Seat))
		{
			return Seat;
		}
	}
	return INDEX_NONE;
}

void ABCPokerGame::Pay(int32 Seat, int64 Cents)
{
	const int64 Paid = FMath::Clamp<int64>(Cents, 0, Shared.Seats[Seat].Stack);
	Shared.Seats[Seat].Stack -= Paid;
	State.Seats[Seat].Bet += Paid;
	Hands[Seat].Paid += Paid;
	State.Pot += Paid;
}

void ABCPokerGame::StartHand()
{
	const int32 Players = CountInGame(true);
	const int32 Computers = CountInGame(false);
	const bool bRoundsDone = Request.Rounds > 0 && !Request.bToTheEnd && State.Hand >= Request.Rounds;
	if (Players == 0 || Players + Computers < 2 || bRoundsDone || (Request.bToTheEnd && Computers == 0))
	{
		EndGame();
		return;
	}
	// Whoever has nothing left gets up. Somebody else still plays, so this cannot end the game.
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (!Who.bEmpty && !Who.bComputer && Who.Stack <= 0)
		{
			Leave(Who.Player);
		}
	}

	++State.Hand;
	State.Pot = 0;
	BCCards::Shuffle(Deck, Random);
	NextCard = 0;
	const int64 Ante = FMath::Max<int64>(1, State.Unit / 2);
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		State.Seats[Seat] = FBCPokerSeat();
		Hands[Seat] = FHand();
		if (Shared.Seats[Seat].bEmpty || Shared.Seats[Seat].Stack <= 0)
		{
			continue;
		}
		State.Seats[Seat].bIn = true;
		Pay(Seat, Ante);
		TArray<uint8> Data;
		for (uint8& Card : Hands[Seat].Cards)
		{
			Card = Deck[NextCard++];
			Data.Add(Card);
		}
		if (!Shared.Seats[Seat].bComputer)
		{
			Tell(Seat, SecretHand, Data);
		}
	}
	State.Dealer = static_cast<uint8>(NextSeat(State.Dealer));
	Say(FString::Printf(TEXT("%s deals."), *GetSeatName(State.Dealer)));
	StartRound(EBCPokerStage::FirstBets);
}

void ABCPokerGame::StartRound(EBCPokerStage Stage)
{
	State.Stage = Stage;
	State.Price = 0;
	State.Raises = 0;
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		State.Seats[Seat].Bet = 0;
		State.Seats[Seat].Move = 0;
		Hands[Seat].bActed = false;
	}
	Advance(State.Dealer);
}

void ABCPokerGame::GiveTurn(int32 Seat)
{
	State.Turn = static_cast<uint8>(Seat);
	State.TurnEnds = GetNow() + UBCMinigameSettings::Get().TurnSeconds;
	ThinkUntil = GetNow() + Random.FRandRange(0.9f, 2.6f);
}

void ABCPokerGame::Advance(int32 From)
{
	// With everybody else all in there is nobody to bet against.
	int32 CanBet = 0;
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		CanBet += IsLive(Seat) && Shared.Seats[Seat].Stack > 0 ? 1 : 0;
	}
	int32 Seat = From;
	for (int32 Step = 0; Step < State.Seats.Num(); ++Step)
	{
		Seat = NextSeat(Seat);
		if (Seat == INDEX_NONE)
		{
			break;
		}
		if (State.Stage == EBCPokerStage::Draw)
		{
			if (!Hands[Seat].bActed)
			{
				GiveTurn(Seat);
				return;
			}
			continue;
		}
		const bool bOwes = State.Seats[Seat].Bet < State.Price;
		if (Shared.Seats[Seat].Stack > 0 && (bOwes || (!Hands[Seat].bActed && CanBet > 1)))
		{
			GiveTurn(Seat);
			return;
		}
	}
	EndRound();
}

void ABCPokerGame::EndRound()
{
	State.Turn = 255;
	switch (State.Stage)
	{
	case EBCPokerStage::FirstBets:
		StartRound(EBCPokerStage::Draw);
		break;
	case EBCPokerStage::Draw:
		StartRound(EBCPokerStage::LastBets);
		break;
	default:
		Showdown();
		break;
	}
}

void ABCPokerGame::Bet(int32 Seat, EMove Move)
{
	FBCPokerSeat& Who = State.Seats[Seat];
	const int64 Owed = State.Price - Who.Bet;
	const FString& Name = GetSeatName(Seat);
	if (Move == EMove::Raise && (State.Raises >= MaxRaises || Shared.Seats[Seat].Stack <= Owed))
	{
		Move = EMove::Call;
	}
	if ((Move == EMove::Call || Move == EMove::Check) && Owed <= 0)
	{
		Move = EMove::Check;
	}
	else if (Move == EMove::Check)
	{
		// Cannot check a bet.
		return;
	}

	Hands[Seat].bActed = true;
	switch (Move)
	{
	case EMove::Fold:
		Who.bFolded = true;
		Say(FString::Printf(TEXT("%s folds."), *Name));
		break;
	case EMove::Check:
		Say(FString::Printf(TEXT("%s checks."), *Name));
		break;
	case EMove::Call:
		Pay(Seat, Owed);
		Say(Shared.Seats[Seat].Stack == 0 ? FString::Printf(TEXT("%s is all in."), *Name) : FString::Printf(TEXT("%s calls."), *Name));
		break;
	case EMove::Raise:
		Pay(Seat, Owed + GetRaise());
		State.Price = FMath::Max(State.Price, Who.Bet);
		++State.Raises;
		++Hands[Seat].Raises;
		Say(FString::Printf(TEXT("%s raises to %s."), *Name, *Money(State.Price)));
		break;
	default:
		return;
	}
	Who.Move = static_cast<uint8>(Shared.Seats[Seat].Stack == 0 && Move != EMove::Fold ? EMove::AllIn : Move);
	if (CountLive() <= 1)
	{
		Showdown();
		return;
	}
	Advance(Seat);
}

void ABCPokerGame::Exchange(int32 Seat, uint8 Discards)
{
	int32 Count = 0;
	FHand& Hand = Hands[Seat];
	for (int32 Index = 0; Index < 5; ++Index)
	{
		if (((Discards >> Index) & 1) && Count < 3)
		{
			++Count;
			Hand.Cards[Index] = Deck[NextCard++];
		}
	}
	Hand.bActed = true;
	State.Seats[Seat].Drew = static_cast<uint8>(Count);
	if (!Shared.Seats[Seat].bComputer)
	{
		TArray<uint8> Data;
		Data.Append(Hand.Cards, 5);
		Tell(Seat, SecretHand, Data);
	}
	Say(Count == 0 ? FString::Printf(TEXT("%s keeps all five cards."), *GetSeatName(Seat)) : FString::Printf(TEXT("%s swaps %d."), *GetSeatName(Seat), Count));
	Advance(Seat);
}

void ABCPokerGame::Showdown()
{
	State.Turn = 255;
	State.Stage = EBCPokerStage::Showdown;
	const bool bShow = CountLive() > 1;
	TArray<int64> Paid;
	TArray<int32> Ratings;
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		const bool bLive = IsLive(Seat);
		Paid.Add(Hands[Seat].Paid);
		Ratings.Add(bLive ? BCCards::Rate(Hands[Seat].Cards) : -1);
		if (bLive && bShow)
		{
			State.Seats[Seat].Shown.Append(Hands[Seat].Cards, 5);
		}
	}
	const TArray<int64> Won = BCCards::Share(Paid, Ratings);
	int32 Winner = INDEX_NONE;
	for (int32 Seat = 0; Seat < Won.Num(); ++Seat)
	{
		State.Seats[Seat].Won = Won[Seat];
		if (!Shared.Seats[Seat].bEmpty)
		{
			Shared.Seats[Seat].Stack += Won[Seat];
		}
		if (Won[Seat] > 0 && (Winner == INDEX_NONE || Won[Seat] > Won[Winner]))
		{
			Winner = Seat;
		}
	}
	if (Winner != INDEX_NONE)
	{
		++Shared.Seats[Winner].Count;
		Say(bShow ? FString::Printf(TEXT("%s wins %s with %s."), *GetSeatName(Winner), *Money(Won[Winner]), *BCCards::Describe(Ratings[Winner]))
			: FString::Printf(TEXT("%s wins %s."), *GetSeatName(Winner), *Money(Won[Winner])));
	}
	StageEnds = GetNow() + (bShow ? 6.0 : 2.5);
}

void ABCPokerGame::EndGame()
{
	const int64 Stake = GetBuyIn() > 0 ? GetBuyIn() : 1000;
	if (State.Stage != EBCPokerStage::Between && State.Stage != EBCPokerStage::Showdown)
	{
		// Time ran out in the middle of a hand: everybody takes back what they put in.
		for (int32 Seat = 0; Seat < Hands.Num(); ++Seat)
		{
			if (!Shared.Seats[Seat].bEmpty)
			{
				Shared.Seats[Seat].Stack += Hands[Seat].Paid;
			}
			Hands[Seat].Paid = 0;
		}
		State.Pot = 0;
	}
	bool bAny = false;
	int32 Best = INDEX_NONE;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (Who.bEmpty || Who.bComputer)
		{
			continue;
		}
		const float Net = static_cast<float>(static_cast<double>(Who.Stack - Stake) / static_cast<double>(Stake));
		Who.Score = FMath::Clamp(0.5f + 0.5f * Net, 0.f, 1.f);
		Who.bWon = Request.bToTheEnd ? CountInGame(false) == 0 && Who.Stack > 0 : Who.Stack > Stake;
		bAny = bAny || Who.bWon;
		Best = Best == INDEX_NONE || Who.Stack > Shared.Seats[Best].Stack ? Seat : Best;
	}
	if (Best != INDEX_NONE)
	{
		const int64 Net = Shared.Seats[Best].Stack - Stake;
		Say(Net > 0 ? FString::Printf(TEXT("%s leaves with %s more."), *GetSeatName(Best), *Money(Net))
			: Net < 0 ? FString::Printf(TEXT("%s leaves with %s less."), *GetSeatName(Best), *Money(-Net)) : FString::Printf(TEXT("%s leaves with the same money as before."), *GetSeatName(Best)));
	}
	Finish(bAny);
}

void ABCPokerGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	if (State.Stage == EBCPokerStage::Showdown && Now > StageEnds)
	{
		State.Stage = EBCPokerStage::Between;
		StageEnds = Now + 1.2;
		return;
	}
	if (State.Stage == EBCPokerStage::Between)
	{
		if (Now > StageEnds)
		{
			StartHand();
		}
		return;
	}
	const int32 Seat = State.Turn;
	if (!IsLive(Seat) || State.Stage == EBCPokerStage::Showdown)
	{
		return;
	}
	if (Shared.Seats[Seat].bComputer)
	{
		if (Now > ThinkUntil)
		{
			Think(Seat);
		}
	}
	else if (Now > State.TurnEnds)
	{
		// Asleep at the table.
		if (State.Stage == EBCPokerStage::Draw)
		{
			Exchange(Seat, 0);
		}
		else
		{
			Bet(Seat, State.Seats[Seat].Bet < State.Price ? EMove::Fold : EMove::Check);
		}
	}
}

void ABCPokerGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	if (Seat != State.Turn || !IsLive(Seat))
	{
		return;
	}
	if (Act.Verb == VerbMove && IsBetting() && Act.A >= static_cast<int32>(EMove::Fold) && Act.A <= static_cast<int32>(EMove::Raise))
	{
		Bet(Seat, static_cast<EMove>(Act.A));
	}
	else if (Act.Verb == VerbDraw && State.Stage == EBCPokerStage::Draw)
	{
		Exchange(Seat, static_cast<uint8>(Act.A & 31));
	}
}

float ABCPokerGame::OnHelped(const FString& Name)
{
	// The strongest of the computer players who are still in. The sign says only whether to be careful, and never the cards.
	int32 Best = INDEX_NONE;
	const int32 Mine = FirstPlayer();
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		if (IsLive(Seat) && Shared.Seats[Seat].bComputer && Hands.IsValidIndex(Seat) && (Best == INDEX_NONE || BCCards::Rate(Hands[Seat].Cards) > BCCards::Rate(Hands[Best].Cards)))
		{
			Best = Seat;
		}
	}
	if (Best == INDEX_NONE || !IsLive(Mine) || !Hands.IsValidIndex(Mine))
	{
		return 0.f;
	}
	// One time in four the face lies.
	const bool bStrong = (BCCards::Rate(Hands[Best].Cards) > BCCards::Rate(Hands[Mine].Cards)) != (Random.FRand() < 0.25f);
	Say(bStrong ? FString::Printf(TEXT("%s scratches an ear. That means: be careful with %s."), *Name, *GetSeatName(Best)) : FString::Printf(TEXT("%s yawns. That means: %s has nothing."), *Name, *GetSeatName(Best)));
	return 25.f;
}

void ABCPokerGame::Think(int32 Seat)
{
	FHand& Hand = Hands[Seat];
	if (State.Stage == EBCPokerStage::Draw)
	{
		const uint8 Discards = BCCards::ChooseDiscards(Hand.Cards);
		if (Discards != 0 && Request.Edge > 0.f && Random.FRand() < Request.Edge && NextCard + 9 < 52)
		{
			// A mechanic looks at the bottom of the deck: the best of three draws.
			int32 BestRating = -1;
			int32 BestShift = 0;
			for (int32 Shift = 0; Shift < 3; ++Shift)
			{
				uint8 Try[5];
				int32 Taken = 0;
				for (int32 Index = 0; Index < 5; ++Index)
				{
					Try[Index] = (Discards >> Index) & 1 ? Deck[NextCard + Shift * 3 + Taken++] : Hand.Cards[Index];
				}
				const int32 Rating = BCCards::Rate(Try);
				if (Rating > BestRating)
				{
					BestRating = Rating;
					BestShift = Shift;
				}
			}
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Deck.Swap(NextCard + Index, NextCard + BestShift * 3 + Index);
			}
		}
		Exchange(Seat, Discards);
		return;
	}

	BCCards::FView View;
	FMemory::Memcpy(View.Hand, Hand.Cards, sizeof(View.Hand));
	View.bLast = State.Stage == EBCPokerStage::LastBets;
	View.ToCall = FMath::Min(State.Price - State.Seats[Seat].Bet, Shared.Seats[Seat].Stack);
	View.Pot = State.Pot;
	View.bCanRaise = State.Raises < MaxRaises && Shared.Seats[Seat].Stack > State.Price - State.Seats[Seat].Bet;
	for (int32 Other = 0; Other < State.Seats.Num(); ++Other)
	{
		if (Other != Seat && IsLive(Other))
		{
			View.Drew.Add(State.Seats[Other].Drew == 255 ? -1 : State.Seats[Other].Drew);
			View.Raises.Add(Hands[Other].Raises);
		}
	}
	View.Skill = GetOpponentSkill(Seat);
	// Everybody has a temper of their own, the same every evening.
	View.Daring = 0.2f + 0.6f * static_cast<float>(GetTypeHash(GetSeatName(Seat)) % 1000u) * 0.001f;
	View.Samples = UBCMinigameSettings::Get().PokerSamples;
	const BCCards::FChoice Choice = BCCards::Decide(View, Random);
	const int32 HandBefore = State.Hand;
	Bet(Seat, Choice.Move);
	if (State.Hand == HandBefore && IsBetting())
	{
		ShowTell(Seat, Choice);
	}
}

void ABCPokerGame::ShowTell(int32 Seat, const BCCards::FChoice& Choice)
{
	if (!Choice.bBluff && Choice.Equity < 0.75f)
	{
		return;
	}
	// People who read faces for a living see more.
	float Sharp = 0.f;
	for (int32 Other = 0; Other < Shared.Seats.Num(); ++Other)
	{
		if (IsLive(Other) && !Shared.Seats[Other].bComputer)
		{
			Sharp = FMath::Max(Sharp, 0.06f * (GetSkill(Other, TEXT("charm")) - 1) + (GetMod(Other, TEXT("appraise")) > 1.f ? 0.2f : 0.f));
		}
	}
	if (Random.FRand() > 0.45f * (1.f - GetOpponentSkill(Seat)) + Sharp)
	{
		return;
	}
	static const TCHAR* const Bluffing[] = { TEXT("%s looks at the cards again."), TEXT("%s laughs a little too long."), TEXT("%s keeps playing with a cigar.") };
	static const TCHAR* const Holding[] = { TEXT("%s has stopped blinking."), TEXT("%s sits up straight."), TEXT("%s puts the cigar down.") };
	const int32 Which = Random.RandRange(0, 2);
	FString Text = Choice.bBluff ? Bluffing[Which] : Holding[Which];
	Say(Shared.Notice + TEXT(" ") + Text.Replace(TEXT("%s"), *GetSeatName(Seat)));
}

// ---------------------------------------------------------------- player

void ABCPokerGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (Seat != State.Turn || !IsLive(Seat))
	{
		// Ready with "call", the harmless middle one, when the turn comes.
		Me.Picked = State.Stage == EBCPokerStage::Draw ? 0 : 1;
		Me.Mask = 0;
		Me.Local[0] = 0.f;
		return;
	}
	if (static_cast<int32>(Me.Local[1]) != static_cast<int32>(State.Stage))
	{
		Me.Local[1] = static_cast<float>(State.Stage);
		Me.Local[0] = 0.f;
	}
	if (Me.Local[0] > 0.f)
	{
		// Asked already; the answer is on its way. After a while the player may ask again.
		Me.Local[0] -= DeltaSeconds;
		return;
	}
	const int32 Turn = (Input.bRight || Input.bNext ? 1 : 0) - (Input.bLeft || Input.bPrevious ? 1 : 0);
	if (State.Stage == EBCPokerStage::Draw)
	{
		Me.Picked = FMath::Clamp(Me.Picked + Turn, 0, 4);
		if (Input.bPrimaryPressed)
		{
			const int32 Bit = 1 << Me.Picked;
			if ((Me.Mask & Bit) != 0 || FMath::CountBits64(static_cast<uint64>(Me.Mask)) < 3)
			{
				Me.Mask ^= Bit;
				if (UBCMinigameSynth* Sound = GetSynth())
				{
					Sound->Card();
				}
			}
		}
		if (Input.bSecondaryPressed)
		{
			Me.Act(VerbDraw, Me.Mask);
			Me.Mask = 0;
			Me.Local[0] = 1.f;
		}
		return;
	}
	Me.Picked = FMath::Clamp(Me.Picked + Turn, 0, 2);
	if (Input.bPrimaryPressed)
	{
		const bool bOwes = State.Seats[Seat].Bet < State.Price;
		const EMove Move = Me.Picked == 0 ? EMove::Fold : Me.Picked == 2 ? EMove::Raise : bOwes ? EMove::Call : EMove::Check;
		Me.Act(VerbMove, static_cast<int32>(Move));
		Me.Local[0] = 1.f;
	}
}

void ABCPokerGame::CosmeticTick(float DeltaSeconds)
{
	uint32 Signature = HashCombine(GetTypeHash(State.Hand), GetTypeHash(static_cast<int32>(State.Stage)));
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		const FBCPokerSeat& Who = State.Seats[Seat];
		Signature = HashCombine(Signature, HashCombine(GetTypeHash(Who.bIn && !Who.bFolded), HashCombine(GetTypeHash(Who.Drew), GetTypeHash(Who.Bet))));
		Signature = HashCombine(Signature, GetTypeHash(Shared.Seats.IsValidIndex(Seat) ? Shared.Seats[Seat].Stack : 0));
	}
	if (Signature == ShownSignature)
	{
		return;
	}
	ShownSignature = Signature;
	if (UBCMinigameSynth* Sound = GetSynth())
	{
		State.Stage == EBCPokerStage::Draw || HeardHand != State.Hand ? Sound->Card() : Sound->Chip();
		HeardHand = State.Hand;
	}

	HidePieces(TEXT("c"));
	if (State.bFurniture)
	{
		if (UStaticMeshComponent* Table = Piece(TEXT("table"), TEXT("furniture/table_saloon"), TEXT(""), FVector(110.0, 110.0, 75.0), BCInk::Baize))
		{
			Table->SetRelativeLocation(FVector(0.0, 0.0, Table->GetRelativeScale3D().Equals(FVector::OneVector) ? 0.0 : 37.5));
		}
	}
	// The saloon table of the game, or the felt of the poker table in a casino.
	const double Surface = State.bFurniture ? 74.2 : 76.7;
	for (int32 Seat = 0; Seat < State.Seats.Num() && Shared.Seats.IsValidIndex(Seat); ++Seat)
	{
		const float Yaw = GetChairYaw(GetChair(Seat));
		const FVector Out = FRotator(0.f, Yaw, 0.f).Vector();
		const FVector Side(-Out.Y, Out.X, 0.0);
		if (State.bFurniture && !Shared.Seats[Seat].bEmpty)
		{
			if (UStaticMeshComponent* Chair = Piece(FName(TEXT("chair"), Seat + 1), TEXT("furniture/chair_bentwood"), TEXT(""), FVector(40.0, 40.0, 44.0), BCInk::Dim(BCInk::Brass, 0.3f)))
			{
				Chair->SetRelativeLocationAndRotation(Out * 90.0 + FVector(0.0, 0.0, Chair->GetRelativeScale3D().Equals(FVector::OneVector) ? 0.0 : 22.0), FRotator(0.f, Yaw + 180.f, 0.f));
			}
		}
		const FBCPokerSeat& Who = State.Seats[Seat];
		for (int32 Index = 0; Index < 5 && Who.bIn && !Who.bFolded; ++Index)
		{
			const bool bUp = Who.Shown.IsValidIndex(Index);
			const int32 Card = bUp ? Who.Shown[Index] : 0;
			const FString Part = FString::Printf(TEXT("card_%d"), Card);
			if (UStaticMeshComponent* Mesh = Piece(FName(*FString::Printf(TEXT("c%d_%d_%d"), Seat, Index, bUp ? Card : 99)), TEXT("cards"), *Part, FVector(8.9, 6.3, 0.04), bUp ? BCInk::Paper : BCInk::Red))
			{
				// Models lie face up on the table; a hidden card is turned over.
				Mesh->SetRelativeLocationAndRotation(Out * 37.0 + Side * ((Index - 2) * (bUp ? 6.8 : 2.2)) + FVector(0.0, 0.0, Surface + 0.05 * Index), FRotator(0.f, Yaw + (Index - 2) * 4.f, bUp ? 0.f : 180.f));
			}
		}
		const int32 Chips = Shared.Seats[Seat].bEmpty ? 0 : FMath::Clamp(static_cast<int32>(Shared.Seats[Seat].Stack * 2 / FMath::Max<int64>(1, State.Unit)), 0, 24);
		for (int32 Pile = 0; Pile * 8 < Chips; ++Pile)
		{
			if (UStaticMeshComponent* Mesh = Piece(FName(*FString::Printf(TEXT("chips%d_%d"), Seat, Pile)), TEXT("chips"), TEXT("stack"), FVector(3.9, 3.9, 2.6), BCInk::Paper))
			{
				Mesh->SetRelativeLocation(Out * 42.0 + Side * (18.0 + Pile * 4.5) + FVector(0.0, 0.0, Surface));
			}
		}
	}
	const int32 Pot = FMath::Clamp(static_cast<int32>(State.Pot / FMath::Max<int64>(1, State.Unit)), 0, 9);
	for (int32 Pile = 0; Pile < Pot && State.Stage != EBCPokerStage::Between; ++Pile)
	{
		if (UStaticMeshComponent* Mesh = Piece(FName(*FString::Printf(TEXT("cpot%d"), Pile)), TEXT("chips"), TEXT("loose"), FVector(6.0, 6.0, 1.2), BCInk::Red))
		{
			Mesh->SetRelativeLocation(FRotator(0.f, Pile * 137.5f, 0.f).Vector() * (2.6 * FMath::Sqrt(static_cast<double>(Pile))) + FVector(0.0, 0.0, Surface));
		}
	}
}

void ABCPokerGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Mine = FindSeat(Me.GetPlayer());
	const int32 Num = FMath::Min(State.Seats.Num(), Shared.Seats.Num());
	if (Num == 0)
	{
		return;
	}
	// Everybody else along the top, starting on the player's left.
	int32 Shown = 0;
	int32 Others = 0;
	for (int32 Seat = 0; Seat < Num; ++Seat)
	{
		Others += Seat != Mine && !Shared.Seats[Seat].bEmpty ? 1 : 0;
	}
	static const TCHAR* const Moves[] = { TEXT(""), TEXT("folded"), TEXT("checks"), TEXT("calls"), TEXT("raises"), TEXT("all in") };
	for (int32 Step = 1; Step <= Num; ++Step)
	{
		const int32 Seat = (FMath::Max(0, Mine) + Step) % Num;
		const FBCMinigameSeat& Who = Shared.Seats[Seat];
		const FBCPokerSeat& Cards = State.Seats[Seat];
		if (Seat == Mine || Who.bEmpty)
		{
			continue;
		}
		const FVector2D At((Shown++ - (Others - 1) * 0.5) * 250.0, -335.0);
		Painter.Panel(At, FVector2D(238.0, 170.0));
		if (State.Turn == Seat)
		{
			Painter.Box(At + FVector2D(0.0, 82.0), FVector2D(200.0, 5.0), BCInk::Brass, 2.f);
		}
		const bool bOut = !Cards.bIn || Cards.bFolded;
		Painter.Text(At + FVector2D(0.0, -66.0), Who.Name, 21.f, bOut ? BCInk::Faint : BCInk::Paper, 0.5f, true);
		for (int32 Index = 0; Index < 5 && !bOut; ++Index)
		{
			Painter.Card(At + FVector2D((Index - 2) * (Cards.Shown.IsEmpty() ? 22.0 : 42.0), -8.0), 66.f, Cards.Shown.IsValidIndex(Index) ? Cards.Shown[Index] : -1, false, false);
		}
		FString Line = Money(Who.Stack);
		if (Cards.Drew != 255 && !bOut)
		{
			Line += Cards.Drew == 0 ? TEXT("   pat") : FString::Printf(TEXT("   took %d"), static_cast<int32>(Cards.Drew));
		}
		Painter.Text(At + FVector2D(0.0, 42.0), Line, 19.f, BCInk::Paper);
		Painter.Text(At + FVector2D(0.0, 64.0), Cards.Won > 0 && State.Stage == EBCPokerStage::Showdown ? TEXT("wins ") + Money(Cards.Won) : FString(Moves[FMath::Min<int32>(Cards.Move, 5)]), 18.f, BCInk::Faint);
	}

	if (State.Stage != EBCPokerStage::Between)
	{
		Painter.Text(FVector2D(0.0, 130.0), FString::Printf(TEXT("Pot %s"), *Money(State.Pot)), 30.f, BCInk::Paper, 0.5f, true);
	}
	if (Shared.Rounds > 0)
	{
		Painter.Text(FVector2D(0.0, 98.0), FString::Printf(TEXT("Hand %d of %d"), State.Hand, Shared.Rounds), 19.f, BCInk::Faint);
	}
	if (Mine == INDEX_NONE)
	{
		return;
	}
	const FBCPokerSeat& Own = State.Seats[Mine];
	const FBCMinigameSecret* Secret = Me.GetSecret(SecretHand);
	const bool bMyTurn = State.Turn == Mine;
	const bool bDrawing = bMyTurn && State.Stage == EBCPokerStage::Draw;
	if (Own.bIn && Secret && Secret->Data.Num() == 5 && State.Stage != EBCPokerStage::Between)
	{
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FVector2D At((Index - 2) * 118.0, 250.0);
			const bool bThrow = bDrawing && ((Me.Mask >> Index) & 1);
			Painter.Card(At, 160.f, Secret->Data[Index], bThrow, Own.bFolded || bThrow);
			if (bDrawing && Me.Picked == Index)
			{
				Painter.Box(At + FVector2D(0.0, 92.0), FVector2D(96.0, 5.0), BCInk::Paper, 2.f);
			}
		}
		if (!Own.bFolded)
		{
			Painter.Text(FVector2D(0.0, 353.0), BCCards::Describe(BCCards::Rate(Secret->Data.GetData())), 20.f, BCInk::Faint);
		}
	}
	Painter.Text(FVector2D(-430.0, 250.0), Money(Shared.Seats[Mine].Stack), 30.f, BCInk::Paper, 0.5f, true);
	if (bMyTurn && IsBetting())
	{
		const int64 Owed = FMath::Min(State.Price - Own.Bet, Shared.Seats[Mine].Stack);
		const bool bCanRaise = State.Raises < MaxRaises && Shared.Seats[Mine].Stack > Owed;
		const FString Choices[3] = { TEXT("Fold"), Owed > 0 ? TEXT("Call ") + Money(Owed) : FString(TEXT("Check")), TEXT("Raise ") + Money(GetRaise()) };
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector2D At((Index - 1) * 190.0, 392.0);
			const bool bPicked = Me.Picked == Index;
			Painter.Box(At, FVector2D(180.0, 40.0), bPicked ? BCInk::Brass : BCInk::Shade, 6.f, bPicked ? BCInk::Paper : BCInk::Faint, bPicked ? 2.f : 1.f);
			Painter.Text(At, Choices[Index], 21.f, Index == 2 && !bCanRaise ? BCInk::Faint : BCInk::Paper, 0.5f, bPicked);
		}
	}
	if (bMyTurn)
	{
		Painter.Bar(FVector2D(430.0, 250.0), FVector2D(120.0, 6.0), static_cast<float>((State.TurnEnds - GetNow()) / FMath::Max(1.f, UBCMinigameSettings::Get().TurnSeconds)), BCInk::Paper);
	}
}
