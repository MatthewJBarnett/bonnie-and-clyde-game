#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/** Five card draw without anything of the engine's world in it, so that it can be tested on its own. A card is rank * 4 + suit, rank 0 is the two. */
namespace BCCards
{
	inline int32 RankOf(int32 Card) { return Card / 4; }
	/** 0 clubs, 1 diamonds, 2 hearts, 3 spades. */
	inline int32 SuitOf(int32 Card) { return Card % 4; }
	FString RankName(int32 Rank);

	enum class EHand : uint8 { High, Pair, TwoPair, Threes, Straight, Flush, FullHouse, Fours, StraightFlush };

	/** Higher is better; equal hands give equal numbers. Takes exactly five cards. */
	int32 Rate(const uint8* Hand);
	inline EHand KindOf(int32 Rating) { return static_cast<EHand>(Rating >> 20); }
	/** "a pair of nines" */
	FString Describe(int32 Rating);

	/** Bit mask of the cards a sensible player throws away, at most three. */
	uint8 ChooseDiscards(const uint8* Hand);

	void Shuffle(TArray<uint8>& Deck, FRandomStream& Random);

	enum class EMove : uint8 { None, Fold, Check, Call, Raise, AllIn };

	/** What a computer player may know: the own cards and what everybody at the table has seen. */
	struct FView
	{
		uint8 Hand[5] = { 0, 0, 0, 0, 0 };
		/** After the draw. */
		bool bLast = false;
		int64 ToCall = 0;
		int64 Pot = 0;
		bool bCanRaise = false;
		/** Per opponent still in: cards drawn (-1 before the draw) and how often they raised this hand. */
		TArray<int32> Drew;
		TArray<int32> Raises;
		/** All 0 to 1. */
		float Skill = 0.5f;
		float Daring = 0.5f;
		int32 Samples = 160;
	};

	struct FChoice
	{
		EMove Move = EMove::Check;
		/** Chance of winning as the player sees it. */
		float Equity = 0.f;
		bool bBluff = false;
	};

	/** Chance to win against the others, by dealing the unknown cards again and again. */
	float Equity(const FView& View, FRandomStream& Random);
	FChoice Decide(const FView& View, FRandomStream& Random);

	/** Side pots: what each seat gets. Rating is negative for those who folded. */
	TArray<int64> Share(const TArray<int64>& PaidIn, const TArray<int32>& Ratings);
}
