#include "BCCards.h"

namespace
{
	const TCHAR* const Names[13] = { TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"), TEXT("J"), TEXT("Q"), TEXT("K"), TEXT("A") };
	const TCHAR* const Plurals[13] = { TEXT("twos"), TEXT("threes"), TEXT("fours"), TEXT("fives"), TEXT("sixes"), TEXT("sevens"), TEXT("eights"), TEXT("nines"), TEXT("tens"), TEXT("jacks"), TEXT("queens"), TEXT("kings"), TEXT("aces") };
	const TCHAR* const Singles[13] = { TEXT("two"), TEXT("three"), TEXT("four"), TEXT("five"), TEXT("six"), TEXT("seven"), TEXT("eight"), TEXT("nine"), TEXT("ten"), TEXT("jack"), TEXT("queen"), TEXT("king"), TEXT("ace") };

	int32 CountBits(uint8 Mask)
	{
		int32 Count = 0;
		for (int32 Bit = 0; Bit < 5; ++Bit)
		{
			Count += (Mask >> Bit) & 1;
		}
		return Count;
	}
}

FString BCCards::RankName(int32 Rank)
{
	return Names[FMath::Clamp(Rank, 0, 12)];
}

int32 BCCards::Rate(const uint8* Hand)
{
	int32 Counts[13] = { 0 };
	bool bFlush = true;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		++Counts[RankOf(Hand[Index])];
		bFlush = bFlush && SuitOf(Hand[Index]) == SuitOf(Hand[0]);
	}

	// Ranks by how many there are, then by height: exactly the order in which hands are compared.
	int32 Order[5] = { 0 };
	int32 Groups[5] = { 0 };
	int32 NumOrder = 0;
	for (int32 Wanted = 4; Wanted > 0; --Wanted)
	{
		for (int32 Rank = 12; Rank >= 0; --Rank)
		{
			if (Counts[Rank] == Wanted)
			{
				Groups[NumOrder] = Wanted;
				Order[NumOrder++] = Rank;
			}
		}
	}

	bool bStraight = NumOrder == 5 && Order[0] - Order[4] == 4;
	if (NumOrder == 5 && Order[0] == 12 && Order[1] == 3)
	{
		// Ace, two, three, four, five: the ace is low.
		bStraight = true;
		Order[0] = 3;
		Order[1] = Order[2] = Order[3] = Order[4] = 0;
	}

	EHand Kind = EHand::High;
	if (bStraight && bFlush)
	{
		Kind = EHand::StraightFlush;
	}
	else if (Groups[0] == 4)
	{
		Kind = EHand::Fours;
	}
	else if (Groups[0] == 3 && Groups[1] == 2)
	{
		Kind = EHand::FullHouse;
	}
	else if (bFlush)
	{
		Kind = EHand::Flush;
	}
	else if (bStraight)
	{
		Kind = EHand::Straight;
	}
	else if (Groups[0] == 3)
	{
		Kind = EHand::Threes;
	}
	else if (Groups[0] == 2)
	{
		Kind = Groups[1] == 2 ? EHand::TwoPair : EHand::Pair;
	}

	int32 Rating = static_cast<int32>(Kind);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Rating = (Rating << 4) | (Index < NumOrder ? Order[Index] : 0);
	}
	return Rating;
}

FString BCCards::Describe(int32 Rating)
{
	const int32 First = (Rating >> 16) & 15;
	const int32 Second = (Rating >> 12) & 15;
	switch (KindOf(Rating))
	{
	case EHand::StraightFlush:
		return First == 12 ? FString(TEXT("a royal flush")) : FString::Printf(TEXT("a straight flush to the %s"), Singles[First]);
	case EHand::Fours:
		return FString::Printf(TEXT("four %s"), Plurals[First]);
	case EHand::FullHouse:
		return FString::Printf(TEXT("a full house, %s over %s"), Plurals[First], Plurals[Second]);
	case EHand::Flush:
		return FString::Printf(TEXT("a flush, %s high"), Singles[First]);
	case EHand::Straight:
		return FString::Printf(TEXT("a straight to the %s"), Singles[First]);
	case EHand::Threes:
		return FString::Printf(TEXT("three %s"), Plurals[First]);
	case EHand::TwoPair:
		return FString::Printf(TEXT("%s and %s"), Plurals[First], Plurals[Second]);
	case EHand::Pair:
		return FString::Printf(TEXT("a pair of %s"), Plurals[First]);
	default:
		return FString::Printf(TEXT("%s high"), Singles[First]);
	}
}

uint8 BCCards::ChooseDiscards(const uint8* Hand)
{
	const EHand Kind = KindOf(Rate(Hand));
	if (Kind >= EHand::Straight)
	{
		if (Kind != EHand::Fours)
		{
			return 0;
		}
	}
	int32 Counts[13] = { 0 };
	int32 Suits[4] = { 0 };
	for (int32 Index = 0; Index < 5; ++Index)
	{
		++Counts[RankOf(Hand[Index])];
		++Suits[SuitOf(Hand[Index])];
	}
	uint8 Discards = 0;
	if (Kind >= EHand::Pair)
	{
		for (int32 Index = 0; Index < 5; ++Index)
		{
			if (Counts[RankOf(Hand[Index])] == 1)
			{
				Discards |= 1 << Index;
			}
		}
		return Discards;
	}
	for (int32 Index = 0; Index < 5; ++Index)
	{
		// Four to a flush.
		if (Suits[SuitOf(Hand[Index])] == 1)
		{
			for (int32 Suit = 0; Suit < 4; ++Suit)
			{
				if (Suits[Suit] == 4)
				{
					return static_cast<uint8>(1 << Index);
				}
			}
		}
	}
	for (int32 Low = 0; Low + 3 < 12; ++Low)
	{
		// Four in a row, open at both ends.
		if (Counts[Low] && Counts[Low + 1] && Counts[Low + 2] && Counts[Low + 3])
		{
			for (int32 Index = 0; Index < 5; ++Index)
			{
				const int32 Rank = RankOf(Hand[Index]);
				if (Rank < Low || Rank > Low + 3)
				{
					return static_cast<uint8>(1 << Index);
				}
			}
		}
	}
	// Nothing: keep the two highest.
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		int32 Lowest = INDEX_NONE;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			if (!(Discards & (1 << Index)) && (Lowest == INDEX_NONE || RankOf(Hand[Index]) < RankOf(Hand[Lowest])))
			{
				Lowest = Index;
			}
		}
		Discards |= 1 << Lowest;
	}
	return Discards;
}

void BCCards::Shuffle(TArray<uint8>& Deck, FRandomStream& Random)
{
	Deck.SetNum(52);
	for (int32 Card = 0; Card < 52; ++Card)
	{
		Deck[Card] = static_cast<uint8>(Card);
	}
	for (int32 Card = 51; Card > 0; --Card)
	{
		Deck.Swap(Card, Random.RandRange(0, Card));
	}
}

float BCCards::Equity(const FView& View, FRandomStream& Random)
{
	TArray<uint8> Rest;
	Rest.Reserve(52);
	for (int32 Card = 0; Card < 52; ++Card)
	{
		bool bMine = false;
		for (const uint8 Own : View.Hand)
		{
			bMine = bMine || Own == Card;
		}
		if (!bMine)
		{
			Rest.Add(static_cast<uint8>(Card));
		}
	}
	const uint8 MyDiscards = View.bLast ? 0 : ChooseDiscards(View.Hand);

	double Won = 0.0;
	const int32 Samples = FMath::Clamp(View.Samples, 20, 1000);
	for (int32 Sample = 0; Sample < Samples; ++Sample)
	{
		// Cards are taken from the front, each time by swapping a random one there.
		int32 Used = 0;
		const auto Deal = [&Rest, &Used, &Random]()
		{
			const int32 Pick = Random.RandRange(Used, Rest.Num() - 1);
			Rest.Swap(Used, Pick);
			return Rest[Used++];
		};

		uint8 Mine[5];
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Mine[Index] = (MyDiscards >> Index) & 1 ? Deal() : View.Hand[Index];
		}
		const int32 MyRating = Rate(Mine);

		int32 Ties = 0;
		bool bBeaten = false;
		for (int32 Opponent = 0; Opponent < View.Drew.Num() && !bBeaten; ++Opponent)
		{
			if (Used > Rest.Num() - 9)
			{
				Used = 0;
			}
			uint8 Theirs[5];
			uint8 Discards = 0;
			const int32 Start = Used;
			// Deal until the hand fits what this opponent did: how many cards they took, and that they raised on something.
			for (int32 Try = 0; Try < 14; ++Try)
			{
				Used = Start;
				for (uint8& Card : Theirs)
				{
					Card = Deal();
				}
				Discards = ChooseDiscards(Theirs);
				const bool bDrawFits = View.Drew[Opponent] < 0 || CountBits(Discards) == View.Drew[Opponent];
				const bool bRaiseFits = View.Raises[Opponent] == 0 || Rate(Theirs) >= (static_cast<int32>(EHand::Pair) << 20 | (6 + 2 * FMath::Min(3, View.Raises[Opponent])) << 16) || Try > 9;
				if (bDrawFits && bRaiseFits)
				{
					break;
				}
			}
			for (int32 Index = 0; Index < 5; ++Index)
			{
				if ((Discards >> Index) & 1)
				{
					Theirs[Index] = Deal();
				}
			}
			const int32 Rating = Rate(Theirs);
			bBeaten = Rating > MyRating;
			Ties += Rating == MyRating ? 1 : 0;
		}
		if (!bBeaten)
		{
			Won += 1.0 / (1 + Ties);
		}
	}
	return static_cast<float>(Won / Samples);
}

BCCards::FChoice BCCards::Decide(const FView& View, FRandomStream& Random)
{
	FChoice Choice;
	const float Fair = 1.f / (View.Drew.Num() + 1);
	// A poor player misjudges a hand; nobody sees anything that is not theirs to see.
	const float Doubt = (Random.FRand() + Random.FRand() - 1.f) * 0.3f * (1.f - View.Skill);
	Choice.Equity = FMath::Clamp(Equity(View, Random) + Doubt, 0.f, 1.f);

	const double Price = View.ToCall > 0 ? static_cast<double>(View.ToCall) / static_cast<double>(View.Pot + View.ToCall) : 0.0;
	const float Strong = Fair + (1.f - Fair) * FMath::Lerp(0.4f, 0.22f, View.Daring);
	int32 Pressure = 0;
	for (const int32 Raises : View.Raises)
	{
		Pressure += Raises;
	}

	if (View.bCanRaise && Choice.Equity > Strong && Random.FRand() < 0.55f + 0.4f * View.Daring)
	{
		Choice.Move = EMove::Raise;
		return Choice;
	}
	const float BluffChance = View.Daring * (View.bLast ? 0.2f : 0.1f) * (View.Drew.Num() <= 2 ? 1.f : 0.4f) * (Pressure == 0 ? 1.f : 0.3f);
	if (View.bCanRaise && Choice.Equity < Fair * 0.8f && Random.FRand() < BluffChance)
	{
		Choice.Move = EMove::Raise;
		Choice.bBluff = true;
		return Choice;
	}
	if (View.ToCall == 0)
	{
		Choice.Move = EMove::Check;
		return Choice;
	}
	// Before the draw a call also buys the chance to bet later, so it may cost a little more than the odds say.
	const double Loose = (View.bLast ? 0.0 : 0.05) + 0.1 * (1.0 - View.Skill);
	Choice.Move = Choice.Equity + Loose >= Price ? EMove::Call : EMove::Fold;
	return Choice;
}

TArray<int64> BCCards::Share(const TArray<int64>& PaidIn, const TArray<int32>& Ratings)
{
	TArray<int64> Left = PaidIn;
	TArray<int64> Won;
	Won.SetNumZeroed(PaidIn.Num());
	while (true)
	{
		// The smallest amount somebody still in the hand has paid makes the next pot.
		int64 Level = 0;
		int32 Best = -1;
		for (int32 Seat = 0; Seat < Left.Num(); ++Seat)
		{
			if (Left[Seat] > 0 && Ratings[Seat] >= 0)
			{
				Level = Level == 0 ? Left[Seat] : FMath::Min(Level, Left[Seat]);
				Best = FMath::Max(Best, Ratings[Seat]);
			}
		}
		if (Level == 0)
		{
			break;
		}
		int64 Pot = 0;
		TArray<int32> Winners;
		for (int32 Seat = 0; Seat < Left.Num(); ++Seat)
		{
			if (Left[Seat] > 0 && Ratings[Seat] == Best)
			{
				Winners.Add(Seat);
			}
			const int64 Part = FMath::Min(Left[Seat], Level);
			Pot += Part;
			Left[Seat] -= Part;
		}
		for (int32 Index = 0; Index < Winners.Num(); ++Index)
		{
			Won[Winners[Index]] += Pot / Winners.Num() + (Index < Pot % Winners.Num() ? 1 : 0);
		}
	}
	// Folded money above every remaining player's stake goes to the best of them.
	int64 Over = 0;
	for (const int64 Rest : Left)
	{
		Over += Rest;
	}
	if (Over > 0)
	{
		int32 Winner = INDEX_NONE;
		for (int32 Seat = 0; Seat < Ratings.Num(); ++Seat)
		{
			if (Ratings[Seat] >= 0 && (Winner == INDEX_NONE || Ratings[Seat] > Ratings[Winner]))
			{
				Winner = Seat;
			}
		}
		if (Winner != INDEX_NONE)
		{
			Won[Winner] += Over;
		}
	}
	return Won;
}
