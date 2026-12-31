#include "BCTalk.h"

#include "BCVoiceLines.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	/** What people near each other are doing with their hands now. */
	struct FGestureNow
	{
		TWeakObjectPtr<const AActor> Who;
		FName Clip;
		double Until = 0.0;
	};

	TArray<FGestureNow> GesturesNow;

	/** A wall, a door, a counter or somebody within the reach of an arm. */
	bool IsCrampedForHands(const AActor& Me)
	{
		const FVector Chest = Me.GetActorLocation() + FVector(0.0, 0.0, 25.0);
		FCollisionObjectQueryParams Things;
		Things.AddObjectTypesToQuery(ECC_WorldStatic);
		Things.AddObjectTypesToQuery(ECC_WorldDynamic);
		Things.AddObjectTypesToQuery(ECC_Pawn);
		return Me.GetWorld()->LineTraceTestByObjectType(Chest, Chest + Me.GetActorForwardVector() * 72.0, Things, FCollisionQueryParams(SCENE_QUERY_STAT(BCTalk), false, &Me));
	}
}

void FBCTalk::Say(const FString& Line, const FBCSaid& InSaid, float Seconds, uint32 Seed)
{
	const uint32 Hash = BCVoiceLines::Hash(Line);
	if (Seconds <= 0.f)
	{
		Stop();
		return;
	}
	if (!bListens && Hash == Words && Clock < 1.f && IsActive())
	{
		End = Seconds;
		return;
	}
	Stop();
	Words = Hash;
	Said = InSaid;
	End = Seconds;
	Chance.Initialize(static_cast<int32>(HashCombine(Seed, Hash)));
	Beats.Add(Chance.FRandRange(0.08f, 0.35f));
	if (Line.IsEmpty())
	{
		for (float At = Beats[0] + Chance.FRandRange(1.8f, 3.f); At < Seconds; At += Chance.FRandRange(1.8f, 3.f))
		{
			Beats.Add(At);
		}
		return;
	}
	// The hand comes up a little before the sentence it belongs to.
	int32 From = 0;
	for (int32 Index = 1; Index + 1 < Line.Len(); ++Index)
	{
		const TCHAR Sign = Line[Index];
		const bool bSentence = Sign == TEXT('.') || Sign == TEXT('!') || Sign == TEXT('?');
		if ((bSentence || (Sign == TEXT(',') && Index - From > 24)) && Line[Index + 1] == TEXT(' '))
		{
			From = Index;
			Beats.Add(FMath::Max(Beats[0], Seconds * static_cast<float>(Index) / static_cast<float>(Line.Len()) - 0.2f));
		}
	}
}

void FBCTalk::Listen(float Seconds, uint32 Seed)
{
	if (IsActive() || Seconds < 2.f)
	{
		return;
	}
	Stop();
	bListens = true;
	Said = FBCSaid();
	Chance.Initialize(static_cast<int32>(HashCombine(Seed, static_cast<uint32>(FMath::RoundToInt32(Seconds * 100.f)))));
	End = Seconds + 1.5f;
	if (Chance.FRand() < 0.4f)
	{
		// After a sentence or at the end, not while the first words are still to come.
		Said.Cue = Chance.FRand() < 0.75f ? TEXT('y') : BCMood::Heard() == EBCMood::Calm ? TEXT('s') : TEXT('n');
		Beats.Add(Seconds * Chance.FRandRange(0.55f, 1.02f));
	}
}

void FBCTalk::Stop()
{
	Beats.Reset();
	Next = 0;
	Clock = 0.f;
	End = 0.f;
	BusyUntil = 0.f;
	bListens = false;
}

const FBCGesture* FBCTalk::Tick(const AActor& Me, float DeltaSeconds, bool bFree, float& OutSeconds)
{
	if (!IsActive())
	{
		return nullptr;
	}
	Clock += DeltaSeconds;
	if (!Beats.IsValidIndex(Next) || Clock < Beats[Next])
	{
		return nullptr;
	}
	const bool bFirst = Next == 0;
	const bool bLate = Clock > Beats[Next] + 0.6f;
	++Next;
	// Nobody underlines every sentence, and one hand is down before the next comes up. Whoever is excited does it more often.
	const bool bAsked = bFirst && Said.Cue != TEXT('.');
	if (!bFree || bLate || Clock < BusyUntil || (!bListens && End - Clock < 0.7f) || (!bAsked && Chance.FRand() > 0.38f + 0.07f * static_cast<float>(Said.Stress)))
	{
		return nullptr;
	}
	const FBCGesture* Move = Choose(Me, !IsCrampedForHands(Me), bFirst);
	if (!Move)
	{
		return nullptr;
	}
	OutSeconds = Move->bHold ? End - Clock + 0.4f : Move->Seconds;
	BusyUntil = Clock + OutSeconds + 0.45f;
	Last = Move->Clip;
	FGestureNow& Now = GesturesNow.AddDefaulted_GetRef();
	Now.Who = &Me;
	Now.Clip = Move->Clip;
	Now.Until = Me.GetWorld()->GetTimeSeconds() + OutSeconds;
	return Move;
}

const FBCGesture* FBCTalk::Choose(const AActor& Me, bool bHands, bool bFirst)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	// A new world begins at zero: what was noted in the old one has nobody any more.
	GesturesNow.RemoveAllSwap([Now](const FGestureNow& Item) { return !Item.Who.IsValid() || Item.Until < Now; });
	const auto IsTaken = [&Me](FName Clip)
	{
		return GesturesNow.ContainsByPredicate([&Me, Clip](const FGestureNow& Item)
		{
			return Item.Clip == Clip && Item.Who.Get() != &Me && FVector::DistSquared(Item.Who->GetActorLocation(), Me.GetActorLocation()) < FMath::Square(900.0);
		});
	};
	const TArray<FBCGesture>& Moves = BCMood::GetGestures();
	if (bFirst && Said.Cue != TEXT('.'))
	{
		const FBCGesture* Asked = Moves.FindByPredicate([this](const FBCGesture& Move) { return Move.Cue == Said.Cue; });
		if (Asked && (bHands || Asked->bHead) && !IsTaken(Asked->Clip))
		{
			return Asked;
		}
	}
	if (bListens)
	{
		return nullptr;
	}
	const auto Share = [&](const FBCGesture& Move)
	{
		// A way to stand only from the beginning of a line that is worth it.
		const bool bFits = (bHands || Move.bHead) && Said.Stress >= Move.StressFrom && Said.Stress <= Move.StressTo && (!Move.bHold || (bFirst && End > 3.f)) && Move.Clip != Last;
		return bFits && !IsTaken(Move.Clip) ? Move.Often[static_cast<int32>(Said.Mood)] : 0.f;
	};
	float All = 0.f;
	for (const FBCGesture& Move : Moves)
	{
		All += Share(Move);
	}
	float Draw = Chance.FRand() * All;
	for (const FBCGesture& Move : Moves)
	{
		const float Part = Share(Move);
		Draw -= Part;
		if (Part > 0.f && Draw <= 0.f)
		{
			return &Move;
		}
	}
	return nullptr;
}
