#include "BCMindCore.h"
#include "BCMindUtil.h"

// Second half of FBCMindCore: what the things people do come to, what they hear, days, players, telling and saving. See the note at the top of BCMindCore.cpp.

namespace BCMind
{
	namespace
	{
		inline FName PlaceIdOf(const FPlace* P) { return P ? P->Id : NAME_None; }
	}

	int32 FCore::Act(FMind& M, FStep& S, const FMethod& D, FPlace* P)
	{
		const double Skill = D.Skill >= 0 ? M.S[D.Skill] : .5;
		const auto Yield = [this, &M, &D]() { return D.Lo + Fl(Roll(M) * (D.Hi - D.Lo + 1)); };
		if (D.Who == EWho::Crook && D.Wrong >= .5 && M.Side == ESide::Citizen)
		{
			Cross(M, P);
		}
		if (D.Skill >= 0)
		{
			M.S[D.Skill] = Clamp(Skill + .006, 0.0, .98);
		}
		if (D.Cost && D.Do != EDo::Buy)
		{
			if (M.Cash < D.Cost)
			{
				return 1;
			}
			M.Cash -= D.Cost;
		}
		if (D.Risk > 0.0 && D.Do != EDo::Rob && D.Do != EDo::Hijack && Roll(M) < D.Risk * (1.3 - .7 * Skill) * (1.0 + .12 * M.Heat) * (1.0 + GetWatch(P ? P->Town : M.Town) * .12)
			&& D.Do != EDo::Beat && D.Do != EDo::Shoot && D.Do != EDo::Ambush && D.Do != EDo::Dice && D.Do != EDo::Clue)
		{
			Drift(M, Nerve, -.02);
			if (D.Do == EDo::Scout)
			{
				M.Heat += .3;
				return 1;
			}
			Caught(M, P, D);
			return 2;
		}
		switch (D.Do)
		{
		case EDo::Gain:
		case EDo::Straight:
		case EDo::Shift:
			if (D.Gives.T == EWant::Cash)
			{
				M.Cash += Yield();
			}
			else
			{
				Count(M, D.Gives.K, 1);
			}
			if (D.Do == EDo::Shift)
			{
				M.Cash += 260;
			}
			if (D.Do == EDo::Straight)
			{
				static const FName Days(TEXT("straight"));
				M.Cash += 160;
				if (Get(M, Days) == 1)
				{
					Tell(M, TEXT("first_day"));
				}
				if (Roll(M) < .02 && M.T[Conscience] < .4)
				{
					Tell(M, TEXT("relapsed"), FString(), NAME_None, Get(M, Days));
					Count(M, Days, -Get(M, Days));
					Drift(M, Conscience, -.03);
				}
				else
				{
					Drift(M, Conscience, .004);
				}
			}
			if (!D.Tale.IsNone())
			{
				Tell(M, D.Tale, FString(), PlaceIdOf(P), D.Cost);
			}
			return 0;
		case EDo::Contest:
		{
			const int32 Practice = Get(M, D.Needs.Num() ? D.Needs[0].K : FName());
			if (Roll(M) < .12 + .45 * Skill + .03 * Practice)
			{
				const int32 C = Yield();
				M.Cash += C;
				Count(M, D.Gives.K, 1);
				Tell(M, D.Tale, FString(), PlaceIdOf(P), C);
				Drift(M, Pride, .03);
				return 0;
			}
			Tell(M, FName(*(D.Tale.ToString() + TEXT("_lost"))), FString(), PlaceIdOf(P));
			return 1;
		}
		case EDo::Lift:
		case EDo::Con:
		{
			const int32 C = Fl(Yield() * (.6 + .8 * Skill));
			M.Cash += C;
			M.Gain += C;
			M.Heat += D.Do == EDo::Con ? .22 : .07;
			if (D.Gives.T == EWant::Tally)
			{
				Count(M, D.Gives.K, 1);
			}
			if (!D.Tale.IsNone())
			{
				Tell(M, D.Tale, FString(), PlaceIdOf(P));
			}
			if (D.Do == EDo::Con || M.Gain > 1500)
			{
				Tell(M, D.Do == EDo::Con ? TEXT("con") : TEXT("lift"), FString(), PlaceIdOf(P), M.Gain);
				M.Gain = 0;
			}
			Drift(M, Conscience, -.004);
			return 0;
		}
		case EDo::Strip:
		{
			const int32 C = Fl(Yield() * (.6 + .8 * Skill));
			M.Cash += C;
			M.Heat += .2;
			Count(M, TEXT("cars"), 1);
			Tell(M, TEXT("strip"), FString(), PlaceIdOf(P), C);
			return 0;
		}
		case EDo::Dice:
		{
			const bool bWon = Roll(M) < .42;
			const int32 C = bWon ? Yield() : -FMath::Min(M.Cash, Yield());
			M.Cash += C;
			if (C < -900)
			{
				Drift(M, Patience, .01);
			}
			return 0;
		}
		case EDo::Borrow:
		{
			FMind* O = Lender(M);
			if (!O)
			{
				return 1;
			}
			const int32 C = FMath::Min(Yield(), Fl(O->Cash / 3.0));
			O->Cash -= C;
			M.Cash += C;
			FDebt& Debt = M.Owes.AddDefaulted_GetRef();
			Debt.Who = O->Id;
			Debt.Cents = C;
			Debt.Due = Now + 240.0;
			Tell(M, TEXT("borrowed"), O->Id.ToString(), NAME_None, C);
			return 0;
		}
		case EDo::Route:
		{
			const int32 C = Yield() * Get(M, TEXT("route"));
			M.Cash += C;
			M.Heat += .04;
			M.Gain += C;
			return 0;
		}
		case EDo::Book:
		{
			const int32 Runners = FMath::Max(1, Get(M, TEXT("runners")));
			if (D.Gives.T == EWant::Cash)
			{
				M.Cash += Yield() * Runners;
			}
			else
			{
				Count(M, TEXT("book"), 1);
				M.Cash += Yield() * Runners * 60;
			}
			M.Heat += .03;
			return 0;
		}
		case EDo::Envelope:
		{
			const int32 C = 400 + Fl(Roll(M) * 700);
			if (!P || P->Cash < C)
			{
				return 1;
			}
			P->Cash -= C;
			M.Cash += C;
			Count(M, TEXT("envelopes"), 1);
			Tell(M, TEXT("envelope"), FString(), P->Id, C);
			M.Heat += .12;
			return 0;
		}
		case EDo::Trade:
		{
			const int32 C = Yield() + Fl(Tills * .04);
			Tills = Fl(Tills * .8);
			M.Cash += C;
			return 0;
		}
		case EDo::Buy:
		{
			if (M.Cash < D.Cost)
			{
				return 1;
			}
			M.Cash -= D.Cost;
			M.Has |= ThingBit(D.Gives.K);
			Tell(M, FName(*(TEXT("bought_") + D.Gives.K.ToString())), FString(), PlaceIdOf(P), D.Cost);
			if (D.Gives.K == TEXT("store"))
			{
				Count(M, TEXT("shop"), 1);
			}
			return 0;
		}
		case EDo::Steal:
			M.Has |= Car;
			M.Heat += .35;
			Tell(M, TEXT("stole_car"), FString(), PlaceIdOf(P));
			return 0;
		case EDo::Scout:
		{
			if (!P)
			{
				return 1;
			}
			if (Now - P->Last < 336.0)
			{
				Know(M, EKnow::Job, P->Id, P->LastBy, 0, 1.0, NAME_None, P->Last);
				Tell(M, P->LastBy.IsNone() ? TEXT("beaten_unknown") : TEXT("beaten"), P->LastBy.IsNone() ? FString() : P->LastBy.ToString(), P->Id);
				Like(M, P->LastBy, -12.0 * M.T[Pride]);
				return 1;
			}
			const double Guess = Roll(M);
			Know(M, EKnow::Till, P->Id, NAME_None, Fl(P->Cash * (1.0 + (Guess - .5) * (.7 - .5 * M.T[Patience]))), .7 + .3 * M.T[Patience], NAME_None);
			Tell(M, TEXT("cased"), FString(), P->Id);
			return 0;
		}
		case EDo::Recruit: return P ? Recruit(M, P) : 1;
		case EDo::Hide:
			M.Heat = FMath::Max(0.0, M.Heat - (D.At == EAt::Away ? 1.1 : .7));
			M.QuietUntil = Now + 20.0;
			Tell(M, D.At == EAt::Away ? TEXT("moved") : TEXT("hid"));
			return 0;
		case EDo::Court: return Court(M);
		case EDo::Person:
		{
			FMind* O = Someone(M);
			if (D.Gives.K == TEXT("route"))
			{
				if (!P)
				{
					return 1;
				}
				const FName Key(*(TEXT("at:") + P->Id.ToString()));
				if (Get(M, Key) || Roll(M) > .35 + .5 * Skill)
				{
					return 1;
				}
				Count(M, Key, 1);
				Count(M, TEXT("route"), 1);
				Tell(M, TEXT("customer"), FString(), P->Id);
				return 0;
			}
			if (!O || Roll(M) > .3 + .6 * Skill)
			{
				return 1;
			}
			Count(M, D.Gives.K, 1);
			Like(*O, M.Id, 6.0);
			Like(M, O->Id, 6.0);
			Tell(M, !D.Tale.IsNone() ? D.Tale : D.Gives.K == TEXT("singers") ? FName(TEXT("singer")) : D.Gives.K == TEXT("runners") ? FName(TEXT("hired")) : FName(TEXT("watchman")), O->Id.ToString(), PlaceIdOf(P));
			return 0;
		}
		case EDo::Votes:
		{
			const int32 N = Fl(Yield() * (.5 + Skill));
			Count(M, TEXT("votes"), N);
			Tell(M, D.Cost ? TEXT("supper") : TEXT("votes"), FString(), PlaceIdOf(P));
			return 0;
		}
		case EDo::Ink:
		{
			Count(M, TEXT("ink"), 1);
			M.Heat += .5;
			M.bNamed = true;
			const bool bPrinted = Roll(M) < .5;
			Tell(M, bPrinted ? TEXT("ink_print") : TEXT("ink"));
			Print(TEXT("letter"), M.Id, PlaceIdOf(P), 0);
			return 0;
		}
		case EDo::Clue: return Clue(M);
		case EDo::Patrol:
		{
			Count(M, TEXT("patrol"), 1);
			Watch.Add(M.Town, FMath::Min(4.0, GetWatch(M.Town) + .5));
			Tell(M, TEXT("patrol"));
			return 0;
		}
		case EDo::Column:
		{
			static const FName Read(TEXT("read"));
			const FNews* Story = nullptr;
			for (const FNews& Item : News)
			{
				if (Now - Item.At < 240.0 && Item.Id > Get(M, Read) && Item.Kind != TEXT("letter"))
				{
					Story = &Item;
				}
			}
			if (!Story)
			{
				const bool bPrinted = Roll(M) < .4;
				Count(M, TEXT("column"), bPrinted ? 1 : 0);
				return 0;
			}
			const FNews Item = *Story;
			Count(M, Read, Item.Id - Get(M, Read));
			Count(M, TEXT("column"), 1);
			M.Cash += 200;
			FMind* O = Find(Item.Who);
			if (O && Belief(M, EKnow::Crook, O->Id))
			{
				O->bNamed = true;
				O->Heat += .5;
				Tell(M, TEXT("column_named"), O->Id.ToString(), Item.Place);
			}
			else
			{
				Tell(M, TEXT("column"), FString(), Item.Place);
			}
			return 0;
		}
		case EDo::Feed:
		{
			Count(M, TEXT("fed"), 1);
			Tell(M, TEXT("fed"));
			if (FMind* O = Poorest(M))
			{
				O->Cash += 150;
				Like(*O, M.Id, 12.0);
				Like(M, O->Id, 4.0);
				if (O->Side == ESide::Citizen)
				{
					Drift(*O, Conscience, .01);
				}
			}
			return 0;
		}
		case EDo::Peace:
		{
			FMind* O = Find(S.Who);
			Done(M, S.W.T, S.Who);
			if (!IsFree(O))
			{
				return 0;
			}
			if (Roll(M) < .35 + .5 * M.T[Warmth])
			{
				Like(M, O->Id, 35.0);
				Like(*O, M.Id, 30.0);
				Tell(M, TEXT("peace"), O->Id.ToString());
				Tell(*O, TEXT("peace"), M.Id.ToString());
			}
			else
			{
				Like(*O, M.Id, -10.0);
			}
			return 0;
		}
		case EDo::Beat:
		{
			FMind* O = Find(S.Who);
			if (!O)
			{
				if (AskPlayer(M, TEXT("beat"), S.Who) < 0)
				{
					return 1;
				}
				Done(M, S.W.T, S.Who);
				return 0;
			}
			if (Live(M, S.Who))
			{
				// Not with people looking on.
				return 1;
			}
			Done(M, S.W.T, S.Who);
			if (!IsFree(O))
			{
				return 0;
			}
			const FPlace* Q = PlaceOf(*O) ? PlaceOf(*O) : P;
			if (Roll(M) < .5 + .4 * (M.S[Guns] - O->S[Guns]))
			{
				Tell(M, TEXT("beat"), O->Id.ToString(), PlaceIdOf(Q));
				Tell(*O, TEXT("beaten_up"), M.Id.ToString());
				Drift(*O, Nerve, -.03);
				Like(*O, M.Id, -30.0);
				Like(M, O->Id, 25.0);
			}
			else
			{
				Tell(*O, TEXT("beat"), M.Id.ToString(), PlaceIdOf(Q));
				Tell(M, TEXT("beaten_up"), O->Id.ToString());
				Drift(M, Nerve, -.04);
			}
			return 0;
		}
		case EDo::Shoot: return Live(M, S.Who) ? 1 : Shoot(M, S);
		case EDo::Inform: return Inform(M, S);
		case EDo::Warn:
		{
			FMind* O = Find(S.Who);
			if (!O)
			{
				if (AskPlayer(M, TEXT("warn"), S.Who) < 0)
				{
					return 1;
				}
				Done(M, EWant::Warned, S.Who);
				return 0;
			}
			Done(M, EWant::Warned, S.Who);
			if (IsFree(O))
			{
				O->QuietUntil = Now + 48.0;
				O->Heat *= .7;
				Like(*O, M.Id, 25.0);
				Tell(M, TEXT("warned"), O->Id.ToString());
				Tell(*O, TEXT("warned_by"), M.Id.ToString());
			}
			return 0;
		}
		case EDo::Repay:
		{
			const FName Who = S.Who;
			const int32 Index = M.Owes.IndexOfByPredicate([Who](const FDebt& Debt) { return Debt.Who == Who; });
			Done(M, EWant::Paid, Who);
			if (Index == INDEX_NONE)
			{
				return 0;
			}
			const int32 C = M.Owes[Index].Cents;
			if (M.Cash < C)
			{
				return 1;
			}
			M.Cash -= C;
			M.Owes.RemoveAt(Index);
			if (FMind* O = Find(Who))
			{
				O->Cash += C;
				Like(*O, M.Id, 12.0);
			}
			Like(M, Who, 8.0);
			Tell(M, TEXT("repaid"), Who.ToString(), NAME_None, C);
			return 0;
		}
		case EDo::Ambush:
		{
			FMind* O = Find(S.Who);
			if (!O)
			{
				if (AskPlayer(M, TEXT("ambush"), S.Who) < 0)
				{
					return 1;
				}
				Done(M, EWant::Took, S.Who);
				return 0;
			}
			if (Live(M, S.Who))
			{
				return 1;
			}
			Done(M, EWant::Took, S.Who);
			if (!IsFree(O) || O->Cash < 800)
			{
				return 1;
			}
			if (Roll(M) < .55 + .3 * (M.S[Guns] - O->T[Nerve]))
			{
				const int32 C = Fl(O->Cash * .7);
				O->Cash -= C;
				M.Cash += C;
				M.Heat += .2;
				Tell(M, TEXT("held_up"), O->Id.ToString(), NAME_None, C);
				Tell(*O, TEXT("robbed_self"), M.Id.ToString(), NAME_None, C);
				Like(*O, M.Id, -55.0);
				Know(*O, EKnow::Crook, M.Id, NAME_None, 2, 1.0, NAME_None);
				Urge(*O, EWant::Even, M.Id, .75 + .5 * O->T[Pride], 20.0);
			}
			else
			{
				Tell(M, TEXT("held_up_bad"), O->Id.ToString());
				Drift(M, Nerve, -.05);
				Like(*O, M.Id, -40.0);
			}
			return 0;
		}
		case EDo::Leave:
		{
			if (Now - LastLeft < 600.0 || M.bNeeded || (M.bResident && Away() >= 4))
			{
				return 1;
			}
			LastLeft = Now;
			M.State = EState::Gone;
			M.Plan.Reset();
			FMind* O = Find(M.Spouse);
			if (M.bResident || (O && O->bResident))
			{
				// People of these towns come home again.
				M.BackAt = M.Until = Now + 24.0 * (45.0 + 75.0 * Hash01(M.Seed, 4000u + M.Did.Num()));
			}
			if (IsFree(O) && !O->bBound && !O->bNeeded)
			{
				O->State = EState::Gone;
				O->Plan.Reset();
				O->Go = 0;
				O->BackAt = O->Until = M.BackAt;
				Tell(*O, TEXT("west"), FString(), NAME_None, O->Cash);
			}
			Tell(M, TEXT("west"), FString(), NAME_None, M.Cash);
			Inherit(M);
			return 0;
		}
		case EDo::Rob: return P ? Rob(M, D, *P) : 1;
		case EDo::Hijack: return P ? Hijack(M, D, *P) : 1;
		}
		return 0;
	}

	void FCore::Done(FMind& M, EWant K, FName Who)
	{
		M.Urges.RemoveAll([K, Who](const FUrge& U) { return U.K == K && U.Who == Who; });
		if (K == EWant::Even && M.Foe == Who)
		{
			M.Foe = TEXT("done");
		}
	}

	void FCore::Cross(FMind& M, const FPlace* P)
	{
		M.Side = ESide::Crook;
		Strays += M.bResident ? 1 : 0;
		LastTurn = Now;
		Tell(M, TEXT("first_crime"), FString(), PlaceIdOf(P), 0, NAME_None, FMath::Max(0, M.Cash));
	}

	FMind* FCore::Someone(FMind& M)
	{
		FMind* Best = nullptr;
		double Score = -1.0e9;
		for (int32 J = 0; J < 8; ++J)
		{
			FMind* O = Minds[Fl(Roll(M) * Minds.Num())].Get();
			if (O == &M || O->State != EState::Free || O->Town != M.Town)
			{
				continue;
			}
			const double V = Feels(M, O->Id) + (O->At == M.At ? 40.0 : 0.0) + Roll(M) * 30.0;
			if (V > Score)
			{
				Score = V;
				Best = O;
			}
		}
		return Best;
	}

	FMind* FCore::Poorest(const FMind& M) const
	{
		FMind* Best = nullptr;
		for (const TUniquePtr<FMind>& O : Minds)
		{
			if (O.Get() != &M && O->State == EState::Free && O->Town == M.Town && O->Cash < 300 && (!Best || O->Cash < Best->Cash))
			{
				Best = O.Get();
			}
		}
		return Best;
	}

	void FCore::Mates(const FMind& M, TArray<FMind*>& Out) const
	{
		Out.Reset();
		for (const FName Id : M.Crew)
		{
			FMind* O = Find(Id);
			if (IsFree(O))
			{
				Out.Add(O);
			}
		}
	}

	void FCore::Quit(FMind& M)
	{
		const TArray<FName> Old = M.Crew;
		for (const FName Id : Old)
		{
			if (FMind* O = Find(Id))
			{
				Part(M, *O);
			}
		}
	}

	int32 FCore::Recruit(FMind& M, FPlace* P)
	{
		if (MeetPlayer)
		{
			const FBelief* Seen = M.Known.FindByPredicate([this](const FBelief& B) { return B.K == EKnow::Seen && Now - B.At < 6.0; });
			if (Seen && Feels(M, Seen->About) >= 0.0 && Roll(M) < .5)
			{
				const FName Who = Seen->About;
				const int32 Answer = AskPlayer(M, TEXT("propose"), Who);
				if (Answer >= 0)
				{
					Tell(M, TEXT("proposal"), Who.ToString());
					if (Answer > 0)
					{
						PlayerJoins(Who, M.Id);
						return 0;
					}
				}
			}
		}
		FMind* Best = nullptr;
		double Score = -1.0e9;
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			FMind* O = Entry.Get();
			if (O == &M || O->State != EState::Free || O->bBound || O->bNeeded || M.Crew.Contains(O->Id) || O->Crew.Num() > 1 || (O->Town != M.Town && Feels(M, O->Id) < 30.0) || O->Side == ESide::Law)
			{
				continue;
			}
			if ((O->Side == ESide::Citizen && ((O->bResident && Strays >= 4) || Desperate(*O) < .2)) || Is(*O, TEXT("straight")) || Is(*O, TEXT("content")) || Is(*O, TEXT("west")))
			{
				continue;
			}
			const double V = Feels(M, O->Id) + O->S[Guns] * 20.0 + O->S[Wheels] * 20.0 + (O->Town == M.Town ? 25.0 : 0.0) + Roll(M) * 30.0;
			if (V > Score)
			{
				Score = V;
				Best = O;
			}
		}
		if (!Best)
		{
			return 1;
		}
		const double Yes = .25 + .3 * Best->T[Greed] + .4 * Desperate(*Best) + Feels(*Best, M.Id) * .005 - (Best->Heat > 1.0 ? .2 : 0.0) - (Best->T[Conscience] > .6 ? .35 : 0.0);
		if (Roll(M) < Yes && (Best->Side != ESide::Citizen || MayTurn()))
		{
			if (Best->Side == ESide::Citizen)
			{
				Cross(*Best, P);
			}
			M.Crew.Add(Best->Id);
			Best->Crew.Add(M.Id);
			Like(M, Best->Id, 20.0);
			Like(*Best, M.Id, 20.0);
			Tell(M, TEXT("partner"), Best->Id.ToString(), P->Id);
			Tell(*Best, TEXT("partner"), M.Id.ToString(), P->Id);
			return 0;
		}
		Tell(M, TEXT("refused"), Best->Id.ToString());
		if (Best->Side == ESide::Citizen)
		{
			Tell(*Best, TEXT("stayed"), M.Id.ToString());
		}
		Know(*Best, EKnow::Crook, M.Id, NAME_None, 1, 1.0, NAME_None);
		Like(M, Best->Id, -6.0);
		return 1;
	}

	int32 FCore::MayRob(const FPlace& P) const
	{
		// Nobody can go too far: these limits are what a town on its guard looks like.
		if ((IsHeld && IsHeld(P.Id)) || P.ShutUntil > Now || Now - P.Last < (P.Type == Word::Bank ? 960.0 : 336.0 * (1.0 + .6 * FMath::Min(3, P.Times))) || (P.Type == Word::Bank && Now - LastBank < 360.0))
		{
			return 0;
		}
		int32 Lately = 0;
		if (const TArray<double>* Hours = TownRob.Find(P.Town))
		{
			for (const double H : *Hours)
			{
				Lately += Now - H < 96.0 ? 1 : 0;
			}
		}
		if (Lately >= (P.Town == TEXT("dallas") ? 2 : 1))
		{
			return 0;
		}
		return P.Cash >= P.Cap * .3 ? 1 : 2;
	}

	int32 FCore::Rob(FMind& M, const FMethod& D, FPlace& P)
	{
		TArray<FMind*> With;
		Mates(M, With);
		if (!D.bCrew)
		{
			With.RemoveAll([&M](const FMind* O) { return O->Town != M.Town; });
		}
		if (With.Num() > (D.bCrew ? 3 : 1))
		{
			With.SetNum(D.bCrew ? 3 : 1);
		}
		if (D.bCrew && !With.Num())
		{
			if (!M.Ally.IsNone() && Now >= M.AllyUntil - 24.0)
			{
				Tell(M, TEXT("stood_up"), M.Ally.ToString(), P.Id);
				Like(M, M.Ally, -15.0);
				M.Ally = NAME_None;
			}
			return 1;
		}
		const int32 May = MayRob(P);
		if (Now - P.Last < 336.0 && P.Last > -1.0e8)
		{
			Know(M, EKnow::Job, P.Id, P.LastBy, 0, 1.0, NAME_None, P.Last);
			Tell(M, P.LastBy.IsNone() ? TEXT("beaten_unknown") : TEXT("beaten"), P.LastBy.IsNone() ? FString() : P.LastBy.ToString(), P.Id);
			Like(M, P.LastBy, -15.0 * M.T[Pride]);
			return 1;
		}
		if (May != 1)
		{
			Tell(M, May ? TEXT("empty") : TEXT("called_off"), FString(), P.Id);
			Know(M, EKnow::Shut, P.Id, NAME_None, 0, 1.0, NAME_None);
			return 1;
		}
		const bool bGuns = D.Skill == Guns;
		const bool bBank = P.Type == Word::Bank;
		const double Skill = M.S[D.Skill];
		const int32 N = 1 + With.Num();
		for (FMind* O : With)
		{
			if (O->Side == ESide::Citizen)
			{
				Cross(*O, &P);
			}
		}
		const double R = D.Risk * (1.3 - .7 * Skill) * (1.0 + .35 * P.Guard + (P.GuardUntil > Now ? .9 : 0.0) + GetWatch(P.Town) * .15) * (1.0 + .12 * M.Heat) * (bGuns && N > 1 ? .85 : 1.0);
		TArray<double>& Hours = TownRob.FindOrAdd(P.Town);
		Hours.Add(Now);
		if (Hours.Num() > 6)
		{
			Hours.RemoveAt(0);
		}
		if (bBank)
		{
			LastBank = Now;
		}
		TArray<FName> Names;
		for (const FMind* O : With)
		{
			Names.Add(O->Id);
		}
		if (Roll(M) < R)
		{
			FMind* Lantern = nullptr;
			if (GetWatch(P.Town) > 1.0 && !bGuns)
			{
				for (const TUniquePtr<FMind>& O : Minds)
				{
					if (O->State == EState::Free && O->Town == P.Town && Is(*O, TEXT("watch")))
					{
						Lantern = O.Get();
						break;
					}
				}
			}
			if (Lantern)
			{
				Tell(*Lantern, TEXT("caught_him"), M.Id.ToString(), P.Id);
				Arrest(M, &P, 20 + Fl(Roll(M) * 15));
				return 2;
			}
			// With a body near players it is the street that decides who is hurt or caught, not a number.
			const double Q = M.bLive ? .9 : Roll(M);
			P.Last = Now;
			P.LastBy = M.Id;
			P.GuardUntil = Now + 120.0;
			Print(bGuns ? TEXT("robbery_failed") : TEXT("burglary_failed"), M.Id, P.Id, 0);
			if (OnRobbery)
			{
				OnRobbery(M, Names, P, D, 0, true, M.Id);
			}
			if (bGuns && Q < .28)
			{
				Kill(M, &P, NAME_None);
				for (FMind* O : With)
				{
					O->Heat += 1.5;
					Urge(*O, EWant::Cool, NAME_None, 1.0, 6.0);
				}
				return 2;
			}
			if (Q < .55)
			{
				const double Long = bBank ? 0.0 : Roll(M);
				Arrest(M, &P, bBank ? 400 : bGuns ? 30 + Fl(Long * 35) : 12 + Fl(Long * 18));
				for (FMind* O : With)
				{
					if (Roll(*O) < .35)
					{
						const double Theirs = bBank ? 0.0 : Roll(*O);
						Arrest(*O, &P, bBank ? 400 : 25 + Fl(Theirs * 30));
					}
					else
					{
						O->Heat += 1.0;
					}
				}
				return 2;
			}
			if (bGuns && Q < .75)
			{
				M.Heat += 1.2;
				Tell(M, TEXT("hurt"), FString(), P.Id);
				Drift(M, Nerve, -.08);
				Chapter(M, EMood::Fright);
				M.Until += 60.0;
				M.QuietUntil = Now + 72.0;
				return 2;
			}
			M.Heat += .8;
			Tell(M, TEXT("slipped"), FString(), P.Id);
			Drift(M, Nerve, -.04);
			return 2;
		}
		int32 Share = 0;
		{
			const double Y = Roll(M);
			Share = D.Lo == D.Hi ? (bGuns ? 45 + Fl(Y * 26) : 30 + Fl(Y * 21)) : D.Lo + Fl(Y * (D.Hi - D.Lo + 1));
		}
		if (bBank)
		{
			Share = 14 + Fl(Roll(M) * 17);
		}
		const int32 Take = Fl(static_cast<double>(P.Cash) * Share / 100.0);
		P.Cash -= Take;
		P.Last = Now;
		P.LastBy = NAME_None;
		++P.Times;
		P.GuardUntil = Now + (bGuns ? 120.0 : 60.0);
		if (bGuns)
		{
			P.ShutUntil = Now + (bBank ? 24.0 : 6.0);
		}
		Tills += Take;
		// Shares. Somebody greedy counts them alone.
		int32 Mine = Fl(static_cast<double>(Take) / N);
		const bool bCheat = With.Num() && M.T[Greed] > .68 && Roll(M) < M.T[Greed] * .5;
		if (bCheat)
		{
			Mine = Fl(static_cast<double>(Take) / N * 1.5);
		}
		const int32 Theirs = With.Num() ? Fl(static_cast<double>(Take - Mine) / With.Num()) : 0;
		M.Cash += Mine + (Take - Mine - Theirs * With.Num());
		const FName Id = bBank ? (With.Num() ? TEXT("bank") : TEXT("bank_player")) : !bGuns ? (P.Cap > 15000 ? TEXT("safe") : TEXT("burgled")) : With.Num() ? TEXT("rob_store_with") : TEXT("rob_store");
		Tell(M, Id, With.Num() ? With[0]->Id.ToString() : FString(), P.Id, Take);
		for (FMind* O : With)
		{
			O->Cash += Theirs;
			Tell(*O, Id, M.Id.ToString(), P.Id, Take);
			After(*O, P, true);
			if (bCheat)
			{
				Tell(*O, TEXT("cheated"), M.Id.ToString(), NAME_None, Fl(Take / 2.0));
				Like(*O, M.Id, -45.0);
				if (O->T[Pride] > .45 || O->T[Greed] > .6)
				{
					Urge(*O, EWant::Even, M.Id, .7 + .5 * O->T[Pride], 15.0);
				}
				if (Feels(*O, M.Id) < 0.0)
				{
					Part(*O, M);
				}
			}
			else
			{
				Like(*O, M.Id, 8.0);
				Like(M, O->Id, 8.0);
			}
		}
		After(M, P, false);
		if (D.Gives.T == EWant::Tally)
		{
			Count(M, D.Gives.K, 1);
		}
		for (FMind* O : With)
		{
			const FAmbition& A = AmbitionOf(*O);
			if (A.Steps.IsValidIndex(O->Step) && A.Steps[O->Step].T == EWant::Tally && ((A.Steps[O->Step].K == TEXT("banks") && bBank) || (A.Steps[O->Step].K == TEXT("stickups") && bGuns)))
			{
				Count(*O, A.Steps[O->Step].K, 1);
			}
		}
		if (bGuns && Roll(M) < .05 * (1.4 - M.T[Conscience]) && Now - LastBlood > 288.0)
		{
			LastBlood = Now;
			const FString Who = Invent(M.Seed, M.Rolls);
			Tell(M, TEXT("bystander"), TEXT("~") + Who, P.Id);
			M.Heat += 2.0;
			M.bNamed = true;
			Drift(M, Conscience, M.T[Conscience] > .4 ? .08 : -.05);
			Print(TEXT("killing"), M.Id, P.Id, 0, Who);
			for (FMind* O : With)
			{
				O->Heat += 1.0;
				if (O->T[Conscience] > .45)
				{
					Part(*O, M);
				}
			}
		}
		const bool bSeen = Roll(M) < .22 + .35 * (1.0 - M.T[Patience]) + (bGuns ? .12 : -.1);
		if (bSeen)
		{
			P.LastBy = M.Id;
			M.Heat += bGuns ? 1.0 : .5;
			M.bNamed = true;
			Tell(M, TEXT("seen"), FString(), P.Id);
		}
		else
		{
			M.Heat += .35;
		}
		FName Blamed = bSeen ? M.Id : FName();
		if (!bSeen)
		{
			const FName Goat = Scape(M, P);
			if (!Goat.IsNone())
			{
				Blamed = Goat;
				if (FMind* O = Find(Goat))
				{
					O->Heat += .9;
					O->bNamed = true;
					Tell(*O, TEXT("blamed"), FString(), P.Id);
					if (O->T[Pride] > .5)
					{
						Like(*O, M.Id, 0.0);
					}
				}
				else
				{
					Tell(M, TEXT("blamed_you"), Goat.ToString(), P.Id);
				}
			}
		}
		Print(bBank ? TEXT("bank") : bGuns ? TEXT("robbery") : TEXT("burglary"), Blamed, P.Id, Take);
		const int32 Here = PlaceIndex(P.Id);
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			FMind& O = *Entry;
			if (O.State != EState::Free || O.Job != Here || &O == &M)
			{
				continue;
			}
			if (!O.bBound || bSeen)
			{
				Tell(O, TEXT("robbed_by"), bSeen ? M.Id.ToString() : FString(), P.Id);
			}
			if (bSeen)
			{
				Know(O, EKnow::Crook, M.Id, NAME_None, 2, 1.0, NAME_None);
				Like(O, M.Id, -35.0);
			}
			Know(O, EKnow::Job, P.Id, bSeen ? M.Id : FName(), 0, 1.0, NAME_None);
		}
		if (OnRobbery)
		{
			OnRobbery(M, Names, P, D, Take, bSeen, Blamed);
		}
		return 0;
	}

	FName FCore::Scape(FMind& M, const FPlace& P)
	{
		const double H = Roll(M);
		FName Best;
		double Most = .45;
		for (const FFeeling& Item : Fame)
		{
			if (Item.V * .8 > Most && H < .4)
			{
				Most = Item.V * .8;
				Best = Item.Id;
			}
		}
		if (Best.IsNone() && H > .8)
		{
			for (const TUniquePtr<FMind>& O : Minds)
			{
				if (O.Get() != &M && !M.Crew.Contains(O->Id) && O->State == EState::Free && O->bNamed && O->Town == P.Town)
				{
					return O->Id;
				}
			}
		}
		return Best;
	}

	void FCore::After(FMind& M, const FPlace& P, bool bSecond)
	{
		Know(M, EKnow::Job, P.Id, Word::Me, 0, 1.0, NAME_None);
		Drift(M, Nerve, .02);
		Drift(M, Conscience, -.012);
		M.Heat += bSecond ? .3 : 0.0;
		M.Gain = 0;
		if (M.T[Pride] * (1.15 - M.T[Patience]) > .34)
		{
			M.bFlush = true;
		}
	}

	void FCore::Part(FMind& A, FMind& B)
	{
		A.Crew.Remove(B.Id);
		B.Crew.Remove(A.Id);
		if (A.Lead == B.Id)
		{
			A.Lead = NAME_None;
		}
		Tell(A, TEXT("left_crew"), B.Id.ToString());
	}

	int32 FCore::Hijack(FMind& M, const FMethod& D, const FPlace& P)
	{
		if (Now - LastTruck < 288.0)
		{
			return 1;
		}
		FMind* O = nullptr;
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			if (Entry.Get() != &M && Entry->State == EState::Free && (Entry->Has & Truck) && !M.Crew.Contains(Entry->Id) && Get(*Entry, TEXT("route")) > 0 && !Is(*Entry, TEXT("straight")))
			{
				O = Entry.Get();
				break;
			}
		}
		if (!O)
		{
			return 1;
		}
		if (Roll(M) < D.Risk * (1.3 - .7 * M.S[Guns]))
		{
			Tell(M, TEXT("hurt"), FString(), P.Id);
			M.Heat += .4;
			Drift(M, Nerve, -.06);
			Chapter(M, EMood::Fright);
			Like(*O, M.Id, -40.0);
			return 2;
		}
		const int32 C = D.Lo + Fl(Roll(M) * (D.Hi - D.Lo));
		TArray<FMind*> With;
		Mates(M, With);
		M.Cash += Fl(static_cast<double>(C) / (With.Num() ? 2 : 1));
		if (With.Num())
		{
			With[0]->Cash += Fl(C / 2.0);
			Tell(*With[0], TEXT("hijack"), O->Id.ToString(), P.Id, C);
		}
		O->Cash -= Fl(C / 2.0);
		LastTruck = Now;
		Tell(M, TEXT("hijack"), O->Id.ToString(), P.Id, C);
		const bool bKnown = Roll(M) < .5;
		Tell(*O, TEXT("hijacked"), FString(), P.Id, C);
		if (bKnown)
		{
			Like(*O, M.Id, -60.0);
			Know(*O, EKnow::Crook, M.Id, NAME_None, 2, 1.0, NAME_None);
			Urge(*O, EWant::Even, M.Id, .75 + .5 * O->T[Pride], 20.0);
		}
		M.Heat += .2;
		return 0;
	}

	void FCore::SetNeeded(FName Id, bool bNeeded)
	{
		FMind* M = Find(Id);
		if (!M || M->bNeeded == bNeeded)
		{
			return;
		}
		M->bNeeded = bNeeded;
		if (!bNeeded && M->bBound)
		{
			M->bBound = false;
			M->RestUntil = 0.0;
			M->Since = Now;
			M->Plan.Reset();
		}
	}

	int32 FCore::Away() const
	{
		int32 Number = 0;
		for (const TUniquePtr<FMind>& M : Minds)
		{
			Number += M->bResident && (M->State == EState::Jail || M->State == EState::Gone) ? 1 : 0;
		}
		return Number;
	}

	void FCore::CountStrays()
	{
		Strays = 0;
		for (const TUniquePtr<FMind>& M : Minds)
		{
			Strays += M->bResident && M->Side == ESide::Crook && M->State != EState::Dead ? 1 : 0;
		}
	}

	void FCore::ComeBack(FMind& M)
	{
		M.State = EState::Free;
		M.BackAt = 0.0;
		M.At = -1;
		M.Lead = NAME_None;
		M.Go = 0;
		M.PX = M.FromX = M.X;
		M.PZ = M.FromZ = M.Z;
		M.Start = M.Arrive = Now;
		M.Day = Fl(Now / 24.0);
		M.Cash = Fl(FMath::Max(0, M.Cash) * .4) + 200;
		M.Heat = 0.0;
		M.bNamed = false;
		M.Urges.Reset();
		Turn(M, TEXT("content"));
		M.RestUntil = Now + 24.0 * 14.0;
		M.Until = Now + 1.0;
		Tell(M, TEXT("came_back"));
	}

	FName FCore::Reason(const FMind& M, FString& OutWho) const
	{
		OutWho = FString();
		if (M.State == EState::Gone)
		{
			for (int32 Index = M.Log.Num() - 1; Index >= 0; --Index)
			{
				const FEntry& E = M.Log[Index];
				const bool bGrief = E.Id == TEXT("widowed") || E.Id == TEXT("friend_dead");
				if (bGrief || E.Id == TEXT("jilted") || E.Id == TEXT("robbed_self") || E.Id == TEXT("beaten_up") || E.Id == TEXT("hurt"))
				{
					OutWho = E.Other;
					return bGrief ? TEXT("grief") : E.Id == TEXT("jilted") ? TEXT("love") : TEXT("fright");
				}
			}
			return TEXT("dream");
		}
		for (int32 Index = M.Log.Num() - 1; Index >= 0; --Index)
		{
			const FEntry& Crime = M.Log[Index];
			if (Crime.Id != TEXT("first_crime"))
			{
				continue;
			}
			const double Hours = Crime.Hours;
			const FEntry* With = M.Log.FindByPredicate([Hours](const FEntry& E) { return E.Id == TEXT("partner") && FMath::Abs(E.Hours - Hours) < 2.0; });
			if (With)
			{
				OutWho = With->Other;
				return TEXT("crew");
			}
			return Crime.Extra < 200 ? TEXT("poor") : TEXT("greed");
		}
		return M.Side == ESide::Crook ? TEXT("greed") : TEXT("mistake");
	}

	void FCore::Kill(FMind& M, const FPlace* P, FName By, bool bHand)
	{
		if (M.bResident && !bHand)
		{
			// Residents die only by a player's hand: BCLife buries them. Here they are hit, and taken.
			Tell(M, TEXT("hurt"), FString(), PlaceIdOf(P));
			Drift(M, Nerve, -.08);
			Chapter(M, EMood::Fright);
			if (M.Side == ESide::Crook)
			{
				Arrest(M, P, 60);
			}
			return;
		}
		M.State = EState::Dead;
		M.Plan.Reset();
		M.Go = 0;
		LastBlood = Now;
		Tell(M, TEXT("killed"), By.IsNone() ? FString() : By.ToString(), PlaceIdOf(P), 0, AmbitionOf(M).Id);
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			FMind& O = *Entry;
			if (O.State != EState::Free)
			{
				continue;
			}
			O.Crew.Remove(M.Id);
			const double Feel = Feels(O, M.Id);
			if (O.Spouse == M.Id)
			{
				O.Spouse = NAME_None;
				O.Love = NAME_None;
				Tell(O, TEXT("widowed"), M.Id.ToString());
				Chapter(O, EMood::Grief);
				continue;
			}
			if (Feel > 35.0)
			{
				Tell(O, TEXT("friend_dead"), M.Id.ToString());
				if (Feel > 55.0)
				{
					Chapter(O, O.Side == ESide::Crook ? EMood::Fright : EMood::Grief);
				}
				if (!By.IsNone() && By != O.Id && O.T[Nerve] > .6 && Feel > 60.0)
				{
					Urge(O, EWant::Even, By, 1.2, 30.0);
				}
				else if (O.Side == ESide::Crook)
				{
					Drift(O, Conscience, .06);
				}
			}
		}
		Print(TEXT("shot"), M.Id, PlaceIdOf(P), 0, M.Name);
		Inherit(M);
	}

	void FCore::Caught(FMind& M, const FPlace* P, const FMethod& D)
	{
		if (D.Wrong <= 0.0)
		{
			// Nothing to be arrested for: somebody hit them.
			Tell(M, TEXT("beaten_up"));
			Drift(M, Nerve, -.03);
			return;
		}
		if (D.Bad >= 90.0 || Roll(M) < .4)
		{
			const double Long = Roll(M);
			Arrest(M, P, D.Bad >= 90.0 ? 10 + Fl(Long * 20) : 3 + Fl(Long * 6));
		}
		else
		{
			M.Heat += .6;
			Tell(M, TEXT("slipped"), FString(), PlaceIdOf(P));
		}
	}

	void FCore::Arrest(FMind& M, const FPlace* P, int32 Days)
	{
		if (M.bBound || M.bNeeded || M.State != EState::Free)
		{
			return;
		}
		if (M.bResident)
		{
			// Never more than a handful of a town's people away at once: the jail is full.
			if (Away() >= 4)
			{
				const int32 Fine = FMath::Min(FMath::Max(0, M.Cash), 1500);
				M.Cash -= Fine;
				M.Heat = 0.0;
				M.bNamed = false;
				Tell(M, TEXT("fined"), FString(), NAME_None, Fine);
				return;
			}
			Days = FMath::Min(Days, 90);
		}
		M.State = EState::Jail;
		M.Plan.Reset();
		M.Go = 0;
		M.JailUntil = Now + Days * 24.0;
		M.Until = M.JailUntil;
		M.Lead = NAME_None;
		Tell(M, Days > 150 ? TEXT("arrested_long") : TEXT("arrested"), FString(), PlaceIdOf(P), Days);
		Print(TEXT("arrest"), M.Id, PlaceIdOf(P), Days);
		for (const FName Id : M.Crew)
		{
			FMind* O = Find(Id);
			if (!IsFree(O))
			{
				continue;
			}
			if (M.T[Talk] * .6 + (Feels(M, Id) < 10.0 ? .35 : 0.0) - Feels(M, Id) * .004 > Roll(M))
			{
				O->Heat += 1.4;
				O->bNamed = true;
				Tell(M, TEXT("talked_self"), Id.ToString());
				Tell(*O, TEXT("talked"), M.Id.ToString());
				Like(*O, M.Id, -45.0);
				M.JailUntil -= Days * 24 * .3;
				M.Until = M.JailUntil;
			}
		}
		for (const TUniquePtr<FMind>& O : Minds)
		{
			if (O->State == EState::Free && O->Love == M.Id && Is(*O, TEXT("sweetheart")))
			{
				Tell(*O, TEXT("love_jailed"), M.Id.ToString());
				Like(*O, M.Id, -40.0);
			}
		}
		if (Days > 150)
		{
			Inherit(M);
		}
	}

	void FCore::Inherit(FMind& M)
	{
		static const FName Routes(TEXT("route"));
		static const FName Runners(TEXT("runners"));
		const int32 R = Get(M, Routes);
		const int32 N = Get(M, Runners);
		if (R || N)
		{
			FMind* Best = nullptr;
			double Score = .9;
			for (const TUniquePtr<FMind>& Entry : Minds)
			{
				FMind& O = *Entry;
				const bool bMate = M.Crew.Contains(O.Id);
				if (&O == &M || O.State != EState::Free || O.Side != ESide::Crook || Is(O, TEXT("straight")) || Is(O, TEXT("content")) || Is(O, TEXT("west")) || (O.Town != M.Town && !bMate))
				{
					continue;
				}
				const double V = O.T[Greed] + O.T[Nerve] + (bMate ? 1.0 : 0.0) + Feels(O, M.Id) * .003;
				if (V > Score)
				{
					Score = V;
					Best = &O;
				}
			}
			if (Best)
			{
				if (R)
				{
					Count(*Best, Routes, FMath::Max(1, Fl(R * .6)));
				}
				if (N)
				{
					Count(*Best, Runners, FMath::Max(1, Fl(N * .6)));
				}
				Best->Has |= M.Has & (Truck | Still);
				Best->Ambition = AmbitionIndex(R ? TEXT("county") : TEXT("numbers"));
				Best->Step = 0;
				Best->Stall = 0;
				Best->Since = Now;
				if (!Best->Go)
				{
					Best->Plan.Reset();
				}
				Tell(*Best, TEXT("took_over"), M.Id.ToString());
				for (const FName Id : M.Crew)
				{
					FMind* O = Find(Id);
					if (O != Best && IsFree(O) && !Best->Crew.Contains(Id) && Best->Crew.Num() < 3 && Feels(*O, Best->Id) >= 0.0)
					{
						Best->Crew.Add(Id);
						O->Crew.Add(Best->Id);
					}
				}
				ClearTally(M, Routes);
				ClearTally(M, Runners);
			}
		}
		if (M.Has & Store)
		{
			FMind* Best = nullptr;
			for (const TUniquePtr<FMind>& O : Minds)
			{
				if (O.Get() != &M && O->State == EState::Free && !O->bBound && O->Town == M.Town && Is(*O, TEXT("shopkeeper")) && O->Cash >= 9000 && (!Best || O->Cash > Best->Cash))
				{
					Best = O.Get();
				}
			}
			if (Best)
			{
				Best->Cash -= 9000;
				Best->Has |= Store;
				M.Has &= ~Store;
				Count(*Best, TEXT("shop"), 1);
				Tell(*Best, TEXT("took_shop"), M.Id.ToString());
			}
		}
	}

	void FCore::StandIn(FName Dead, FName NewId, const FString& Name, bool bFemale, int32 Age)
	{
		FMind* Old = Find(Dead);
		if (!Old || Find(NewId))
		{
			return;
		}
		if (Old->State != EState::Dead && Old->State != EState::Gone)
		{
			PlayerKills(NAME_None, Dead, false);
		}
		static const TCHAR* const Wishes[] = {TEXT("keep_house"), TEXT("settle_up"), TEXT("shopkeeper"), TEXT("feed_street")};
		const uint32 H = HashOf(Seed, HashWord(NewId.ToString()));
		const FPlace& P = Places[FMath::Max(0, Old->Job >= 0 ? Old->Job : Old->Haunt)];
		FSeed From;
		From.Id = NewId;
		From.Name = Name;
		From.Look = bFemale ? TEXT("woman_town") : TEXT("man_town");
		From.bFemale = bFemale;
		From.Age = Age;
		for (int32 K = 0; K < TraitCount; ++K)
		{
			From.Traits[K] = .25 + .5 * Hash01(H, K + 3);
		}
		From.Traits[Conscience] = .4 + .5 * From.Traits[Conscience];
		for (int32 K = 0; K < SkillCount; ++K)
		{
			From.Skills[K] = .15 + .5 * Hash01(H, K + 13);
		}
		From.HomePlace = P.Id;
		From.HomeX = P.X;
		From.HomeZ = P.Z;
		From.Haunt = P.Id;
		From.Job = Old->Job >= 0 ? P.Id : FName();
		From.Cash = 800 + static_cast<int32>(HashOf(H, 6) % 2000u);
		From.Ambition = Wishes[HashOf(H, 7) % 4u];
		From.bBound = Old->bBound;
		From.bNeeded = Old->bNeeded;
		From.bResident = true;
		From.Made = 3;
		Add(From).Of = Dead;
	}

	void FCore::GoStraight(FMind& M)
	{
		Quit(M);
		M.Ambition = AmbitionIndex(TEXT("straight"));
		M.Step = 0;
		ClearTally(M, TEXT("straight"));
	}

	void FCore::Release(FMind& M)
	{
		M.State = EState::Free;
		M.Heat = 0.0;
		M.bNamed = false;
		M.At = -1;
		M.Cash = Fl(FMath::Max(0, M.Cash) * .5) + 300;
		M.Urges.Reset();
		Tell(M, TEXT("released"), FString(), NAME_None, M.Cash);
		Chapter(M, EMood::Jail);
		const double R = .2 + .4 * M.T[Conscience] + .3 * M.T[Warmth] - .25 * M.T[Greed];
		if (!Is(M, TEXT("straight")) && M.Side == ESide::Crook && Roll(M) < R)
		{
			Tell(M, TEXT("reformed"));
			Drift(M, Conscience, .25);
			M.Mood = EMood::None;
			GoStraight(M);
		}
		else
		{
			Drift(M, Nerve, .04);
			Drift(M, Conscience, -.05);
		}
		M.Plan.Reset();
		M.Stall = 0;
		M.Since = Now;
		M.Until = Now + 1.0;
	}

	int32 FCore::Court(FMind& M)
	{
		FMind* O = Find(M.Love);
		if (!IsFree(O))
		{
			M.Love = NAME_None;
			GiveUp(M);
			return 1;
		}
		if (!O->Spouse.IsNone() || Feels(*O, M.Id) < -15.0)
		{
			Tell(M, TEXT("jilted"), O->Id.ToString());
			M.Love = NAME_None;
			GiveUp(M);
			return 1;
		}
		static const FName Visits(TEXT("court"));
		const double C = .35 + .35 * M.S[Charm] + .2 * M.T[Warmth] + Feels(*O, M.Id) * .003 - (Belief(*O, EKnow::Crook, M.Id) ? .35 : 0.0);
		if (Roll(M) > C)
		{
			Like(*O, M.Id, -4.0);
			return 1;
		}
		Like(*O, M.Id, 9.0);
		Like(M, O->Id, 5.0);
		Count(M, Visits, 1);
		if (Get(M, Visits) == 2)
		{
			Tell(M, TEXT("met_love"), O->Id.ToString());
		}
		if ((M.Has & Ring) && Get(M, Visits) >= 7)
		{
			if (O->bBound)
			{
				return 1;
			}
			M.Has &= ~Ring;
			M.Spouse = O->Id;
			O->Spouse = M.Id;
			Like(*O, M.Id, 40.0);
			Like(M, O->Id, 30.0);
			const FName Loved = O->Id;
			const FPlace* Church = Places.FindByPredicate([O](const FPlace& P) { return P.Type == TEXT("church") && P.Town == O->Town; });
			Tell(M, TEXT("engaged"), Loved.ToString());
			Tell(*O, TEXT("married"), M.Id.ToString(), Church ? Church->Id : FName(TEXT("dallas_court")));
			Chapter(M, EMood::Wed);
			Chapter(*O, EMood::Wed);
			for (const TUniquePtr<FMind>& Entry : Minds)
			{
				FMind& Rival = *Entry;
				if (&Rival != &M && Rival.Love == Loved && Rival.State == EState::Free)
				{
					Rival.Love = NAME_None;
					Tell(Rival, TEXT("jilted"), Loved.ToString());
					Like(Rival, M.Id, -30.0);
					if (Is(Rival, TEXT("sweetheart")))
					{
						GiveUp(Rival);
					}
				}
			}
		}
		return 0;
	}

	int32 FCore::Clue(FMind& M)
	{
		static const FName Clues(TEXT("clue"));
		if (M.Lost.IsEmpty())
		{
			Count(M, Clues, 1);
			return 0;
		}
		const FName Lost(*M.Lost);
		const auto About = [Lost](const FBelief& B) { return B.K == EKnow::Killer && B.About == Lost; };
		TArray<FMind*> Knowing;
		for (const TUniquePtr<FMind>& O : Minds)
		{
			if (O.Get() != &M && O->State == EState::Free && O->Known.ContainsByPredicate(About))
			{
				Knowing.Add(O.Get());
			}
		}
		if (!Knowing.Num() || Roll(M) > .5)
		{
			return 1;
		}
		FMind& W = *Knowing[Fl(Roll(M) * Knowing.Num())];
		if (Feels(W, M.Id) < -10.0 || W.T[Talk] + .4 * W.T[Conscience] < Roll(M) * .9)
		{
			return 1;
		}
		const FBelief* B = W.Known.FindByPredicate(About);
		Know(M, EKnow::Killer, Lost, B->Who, 0, B->Sure, W.Id);
		Count(M, Clues, 1);
		Tell(M, TEXT("clue"), W.Id.ToString());
		if (Get(M, Clues) >= 4)
		{
			const FBelief* Surest = nullptr;
			for (const FBelief& Mine : M.Known)
			{
				if (Mine.K == EKnow::Killer && (!Surest || Mine.Sure > Surest->Sure))
				{
					Surest = &Mine;
				}
			}
			if (Surest)
			{
				M.Foe = Surest->Who;
				M.bBlood = true;
			}
		}
		return 0;
	}

	int32 FCore::Shoot(FMind& M, const FStep& S)
	{
		const FName Who = S.Who;
		FMind* O = Find(Who);
		if (!IsFree(O))
		{
			Done(M, EWant::Even, Who);
			return 0;
		}
		const FPlace* Q = PlaceOf(*O) ? PlaceOf(*O) : &Places[M.Haunt];
		if (Roll(M) < .45 + .4 * (M.S[Guns] - O->S[Guns]) + .1)
		{
			Tell(M, O->bResident ? TEXT("beat") : TEXT("shot_man"), Who.ToString(), Q->Id);
			Kill(*O, Q, M.Id);
			if (!M.Killer.IsNone() && Who != M.Killer)
			{
				Tell(M, TEXT("wrong_man"), Who.ToString());
			}
			Arrest(M, Q, 400);
		}
		else
		{
			Tell(M, TEXT("hurt"), FString(), Q->Id);
			M.QuietUntil = Now + 96.0;
			M.Until += 48.0;
			Drift(M, Nerve, -.1);
			Urge(*O, EWant::Cool, NAME_None, 1.0, 4.0);
		}
		Done(M, EWant::Even, Who);
		return 0;
	}

	int32 FCore::Inform(FMind& M, const FStep& S)
	{
		const FName Who = S.Who;
		const EWant Want = S.W.T;
		FMind* O = Find(Who);
		if (!O)
		{
			const int32 Answer = AskPlayer(M, TEXT("inform"), Who);
			Done(M, Want, Who);
			if (Answer > 0)
			{
				Tell(M, TEXT("sold"), Who.ToString());
			}
			return 0;
		}
		if (M.bBlood && M.Foe == Who)
		{
			const bool bRight = M.Killer.IsNone() || M.Killer == Who;
			Done(M, EWant::Even, Who);
			Tell(M, bRight ? TEXT("right_man") : TEXT("wrong_man"), Who.ToString());
			if (IsFree(O))
			{
				if (bRight)
				{
					Arrest(*O, PlaceOf(*O), 400);
				}
				else
				{
					Arrest(*O, PlaceOf(*O), 6);
					Like(*O, M.Id, -70.0);
					Drift(M, Pride, -.15);
				}
			}
			return 0;
		}
		Done(M, Want, Who);
		if (!IsFree(O))
		{
			return 0;
		}
		Tell(M, TEXT("sold"), Who.ToString());
		M.Cash += Want == EWant::Sold ? 1000 : 0;
		O->bNamed = true;
		O->Heat += 1.6;
		if (Roll(M) < .45)
		{
			Tell(*O, TEXT("sold_by"), M.Id.ToString());
			Like(*O, M.Id, -60.0);
			if (O->T[Pride] > .4)
			{
				Urge(*O, EWant::Even, M.Id, .7 + .5 * O->T[Pride], 20.0);
			}
		}
		if (Roll(M) < .45 && O->QuietUntil < Now)
		{
			Arrest(*O, PlaceOf(*O), 14 + Fl(Roll(M) * 25));
		}
		return 0;
	}

	FString FCore::Invent(uint32 A, uint32 B) const
	{
		static const TCHAR* const Men[] = {TEXT("Clell"), TEXT("Virgil"), TEXT("Harlan"), TEXT("Dewey"), TEXT("Lester"), TEXT("Orrie"), TEXT("Milo"), TEXT("Emmett"), TEXT("Rufus"), TEXT("Alvin"), TEXT("Perry"), TEXT("Thurman")};
		static const TCHAR* const Women[] = {TEXT("Velma"), TEXT("Lula"), TEXT("Inez"), TEXT("Myrtle"), TEXT("Edna"), TEXT("Thelma"), TEXT("Beulah"), TEXT("Leona"), TEXT("Estelle"), TEXT("Jewel"), TEXT("Ora"), TEXT("Nettie")};
		static const TCHAR* const Last[] = {TEXT("Suggs"), TEXT("Crowder"), TEXT("Mayfield"), TEXT("Odom"), TEXT("Ledbetter"), TEXT("Stroud"), TEXT("Renfro"), TEXT("Pickett"), TEXT("Gentry"), TEXT("Vickers"), TEXT("Tillman"), TEXT("Easley"), TEXT("Purcell"), TEXT("Yates"), TEXT("Akers"), TEXT("Fenner")};
		const uint32 H = HashOf(A, B + 5000u);
		return FString(H & 1u ? Women[HashOf(H, 1) % 12u] : Men[HashOf(H, 1) % 12u]) + TEXT(" ") + Last[HashOf(H, 2) % 16u];
	}

	// ---- hearing things

	void FCore::Print(FName Kind, FName Who, FName Place, int32 InMoney, const FString& Dead)
	{
		FNews& Item = News.AddDefaulted_GetRef();
		Item.Id = NextNews++;
		Item.At = Now;
		Item.Kind = Kind;
		Item.Who = Who;
		Item.Place = Place;
		Item.M = InMoney;
		Item.Dead = Dead;
		if (News.Num() > 40)
		{
			News.RemoveAt(0);
		}
		if (OnNews)
		{
			const FNews Copy = News.Last();
			OnNews(Copy);
		}
	}

	/** One thing passed on. It does not get better on the way. */
	void FCore::Hear(FMind& M, const FBelief& B, FName From)
	{
		int32 Val = B.Val;
		FName Who = B.Who;
		if (B.K == EKnow::Till)
		{
			Val = Fl(Val * (1.0 + (Roll(M) - .5) * .5));
		}
		if (B.K == EKnow::Job && B.Sure < .5 && Roll(M) < .2)
		{
			Who = NAME_None;
		}
		if (const FBelief* New = Know(M, B.K, B.About, Who, Val, FMath::Min(B.Sure * .7, .55), From, B.At))
		{
			const FBelief Copy = *New;
			React(M, Copy);
		}
	}

	void FCore::React(FMind& M, const FBelief& B)
	{
		if (B.K == EKnow::Job && M.Plan.Num() && !M.Go)
		{
			const bool bMine = M.Plan.ContainsByPredicate([this, &B](const FStep& S) { return S.Place >= 0 && Places[S.Place].Id == B.About && Methods[S.Method].Aim; });
			if (bMine)
			{
				M.Plan.Reset();
				Tell(M, !B.Who.IsNone() && B.Who != Word::Me ? TEXT("beaten") : TEXT("beaten_unknown"), B.Who.IsNone() ? FString() : B.Who.ToString(), B.About);
				Like(M, B.Who, -10.0 * M.T[Pride]);
			}
		}
		if (B.K == EKnow::Rich && M.Side == ESide::Crook && M.T[Greed] > .55 && M.T[Nerve] > .55 && Feels(M, B.About) < 15.0 && !M.Crew.Contains(B.About) && B.Val > 2500 && Now - B.At < 72.0)
		{
			Urge(M, EWant::Took, B.About, .75 + .35 * M.T[Greed], 4.0);
		}
		if (B.K == EKnow::Sought && Now - B.At < 120.0)
		{
			const double F = Feels(M, B.About);
			if (F > 40.0 && M.T[Warmth] > .4 && Roll(M) < .35)
			{
				Urge(M, EWant::Warned, B.About, 1.1, 4.0);
			}
			else if (F < 5.0 && B.About != M.Id && !M.Crew.Contains(B.About) && (M.Side != ESide::Crook ? M.T[Conscience] > .7 && M.T[Nerve] > .4 : M.T[Conscience] < .35 && M.T[Greed] > .7) && Roll(M) < .2)
			{
				Urge(M, EWant::Sold, B.About, 1.0, 5.0);
			}
		}
	}

	void FCore::Crowd(FMind& M, FPlace& P)
	{
		P.Here.RemoveAll([this, &M](const FPlace::FHere& X) { return Now - X.Hours >= 4.0 || X.Mind == M.Index; });
		int32 N = 0;
		for (int32 J = P.Here.Num() - 1; J >= 0 && N < 2; --J)
		{
			FMind& O = *Minds[P.Here[J].Mind];
			if (O.State == EState::Free)
			{
				++N;
				Gossip(M, O, P);
			}
		}
		FPlace::FHere& New = P.Here.AddDefaulted_GetRef();
		New.Mind = M.Index;
		New.Hours = Now;
		if (P.Here.Num() > 8)
		{
			P.Here.RemoveAt(0);
		}
	}

	void FCore::Gossip(FMind& A, FMind& B, const FPlace& P)
	{
		const double F = (Feels(A, B.Id) + Feels(B, A.Id)) * .5;
		Like(A, B.Id, F < -30.0 ? -1.0 : Feels(A, B.Id) < 45.0 ? 2.0 : 0.0);
		Like(B, A.Id, F < -30.0 ? -1.0 : Feels(B, A.Id) < 45.0 ? 2.0 : 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			FMind& X = Side ? B : A;
			FMind& Y = Side ? A : B;
			if (Feels(X, Y.Id) < -25.0 || Roll(X) > .25 + .6 * X.T[Talk] || !X.Known.Num())
			{
				continue;
			}
			int32 Best = -1;
			double Score = -1.0;
			for (int32 Index = 0; Index < X.Known.Num(); ++Index)
			{
				// Friends keep names to themselves, crooks keep their next place to themselves, and nobody likes to speak of the dead man.
				const FBelief& C = X.Known[Index];
				if (C.About == Y.Id || C.K == EKnow::Seen || ((C.K == EKnow::Crook || C.K == EKnow::Sought) && Feels(X, C.About) > 25.0) || C.Who == Word::Me || X.Crew.Contains(C.Who)
					|| (C.K == EKnow::Till && X.Side == ESide::Crook && !X.Crew.Contains(Y.Id)) || (C.K == EKnow::Killer && Roll(X) < .7))
				{
					continue;
				}
				const double V = (C.K == EKnow::Till ? 20.0 : 60.0) * C.Sure - (Now - C.At) * .2 + Roll(X) * 40.0;
				if (V > Score)
				{
					Score = V;
					Best = Index;
				}
			}
			if (Best >= 0)
			{
				const FBelief Copy = X.Known[Best];
				Hear(Y, Copy, X.Id);
			}
		}
		if (OnTalk)
		{
			OnTalk(A, B, P);
		}
	}

	void FCore::Evening(FMind& M, FPlace& P)
	{
		// Somebody with money in their pocket and no patience is seen by all.
		if (M.bFlush)
		{
			M.bFlush = false;
			const int32 C = Fl(M.Cash * (.15 + .35 * M.T[Pride] * (1.1 - M.T[Patience])));
			if (C > 600)
			{
				M.Cash -= C;
				M.Heat += .2;
				Tell(M, C > 6000 ? TEXT("spree") : TEXT("suit"), FString(), P.Id, C);
				for (const FPlace::FHere& H : P.Here)
				{
					FMind& O = *Minds[H.Mind];
					if (&O != &M && O.State == EState::Free)
					{
						if (const FBelief* B = Know(O, EKnow::Rich, M.Id, NAME_None, M.Cash, .8, NAME_None))
						{
							const FBelief Copy = *B;
							React(O, Copy);
						}
					}
				}
			}
		}
		for (const FName Id : M.Crew)
		{
			if (IsFree(Find(Id)) && Feels(M, Id) < 70.0)
			{
				Like(M, Id, 1.0);
			}
		}
	}

	// ---- days

	void FCore::Morning(FMind& M)
	{
		const int32 D = Fl(Now / 24.0);
		const int32 N = FMath::Min(5, D - M.Day);
		M.Day = D;
		M.Cash -= N * (85 + 45 * M.Mouths + (M.T[Pride] > .6 ? 25 : 0)) - (M.Job >= 0 || M.bBound ? N * 70 : 0);
		if (M.bBound && M.Cash < 200)
		{
			M.Cash += 400;
		}
		if (Get(M, TEXT("shop")) > 0 || (M.Has & Store))
		{
			M.Cash += N * 150;
		}
		else if (M.Has & Stall)
		{
			M.Cash += N * (M.Job < 0 ? 190 : 70);
		}
		M.Cash = FMath::Max(M.Cash, -800);
		for (int32 Index = 1; Index <= N; ++Index)
		{
			if ((D - N + Index) % 365 == M.Born)
			{
				++M.Age;
				if (M.Age >= 46)
				{
					Chapter(M, EMood::Age);
				}
			}
		}
		M.Poor = M.Cash < 100 ? M.Poor + N : FMath::Max(0, M.Poor - N);
		if (M.Poor > 30)
		{
			M.Poor = 0;
			Chapter(M, EMood::Poor);
		}
		M.Urges.RemoveAll([this](const FUrge& U) { return U.Until <= Now; });
		for (int32 Index = 0; Index < N; ++Index)
		{
			M.Heat *= .87;
		}
		if (M.Heat < .25)
		{
			M.Heat = 0.0;
			M.bNamed = false;
		}
		for (int32 Index = 0; Index < M.Owes.Num(); ++Index)
		{
			const FDebt Debt = M.Owes[Index];
			if (M.Cash > Debt.Cents + 400 && Now > Debt.Due - 120.0)
			{
				Urge(M, EWant::Paid, Debt.Who, .9, 6.0);
			}
			else if (Now > Debt.Due + 72.0)
			{
				Tell(M, TEXT("unpaid"), Debt.Who.ToString());
				if (FMind* O = Find(Debt.Who))
				{
					Like(*O, M.Id, -35.0);
					if (O->T[Pride] > .6)
					{
						Urge(*O, EWant::Even, M.Id, .5 + .3 * O->T[Pride], 10.0);
					}
				}
				M.Owes.RemoveAt(Index);
				break;
			}
		}
		// The law looks for whoever it knows by name, and for whoever has been too busy.
		if (!M.bBound && M.Heat > .5)
		{
			const double C = .028 * M.Heat * (M.bNamed ? 1.7 : .6) * (M.QuietUntil > Now ? .2 : 1.0) * (1.0 + .15 * GetWatch(M.Town)) * (M.Side == ESide::Law ? .4 : 1.0);
			if (!M.bLive && Roll(M) < C * N)
			{
				const FPlace* At = PlaceOf(M) ? PlaceOf(M) : &Places[FMath::Max(0, M.Haunt)];
				if ((M.Has & Gun) && M.T[Nerve] > .6 && M.Heat > 1.2 && Roll(M) < .45)
				{
					Kill(M, At, NAME_None);
					return;
				}
				const double Long = Roll(M);
				Arrest(M, At, M.bNamed ? 14 + Fl(Long * 30) : 5 + Fl(Long * 10));
				return;
			}
			if (M.bNamed && M.Heat > 1.6)
			{
				Tell(M, TEXT("heat"));
			}
		}
		if (M.Crew.Num() && Feels(M, M.Crew[0]) < -20.0)
		{
			if (FMind* O = Find(M.Crew[0]))
			{
				Part(M, *O);
			}
		}
		// Being broke for long, with a family, wears a conscience down. Having enough lets it grow back.
		if (!M.bBound && M.Side == ESide::Citizen)
		{
			Drift(M, Conscience, M.Cash < 0 ? -.012 * (1 + M.Mouths) : M.Cash > 1500 ? .003 : 0.0);
		}
		if (!MayTurn() && M.Side == ESide::Citizen && M.T[Conscience] < .3)
		{
			M.T[Conscience] = .3;
		}
		if (M.Side == ESide::Crook && Is(M, TEXT("straight")) && Get(M, TEXT("straight")) >= 40)
		{
			M.Side = ESide::Citizen;
		}
		if (M.Plans % 3 == 0 && !M.Go)
		{
			M.Plan.Reset();
		}
		// Weeks without getting anywhere: that was that.
		if (!M.bBound && !M.Go && Now - M.Since > 24.0 * (26.0 + 54.0 * M.T[Patience]) && !Is(M, TEXT("content")) && AmbitionOf(M).Steps.IsValidIndex(M.Step))
		{
			GiveUp(M);
		}
	}

	/** Once a day, before anybody is up. */
	void FCore::World(int32 ToDay)
	{
		// It was the Depression: every ten days it finds somebody.
		if (ToDay % 10 == 4)
		{
			TArray<FMind*> Those;
			for (const TUniquePtr<FMind>& M : Minds)
			{
				if (M->bResident && M->State == EState::Free && !M->bBound && !M->bNeeded && !M->Log.ContainsByPredicate([](const FEntry& E) { return E.Id == TEXT("trouble"); }))
				{
					Those.Add(M.Get());
				}
			}
			if (Those.Num())
			{
				FMind& M = *Those[Fl(Hash01(Seed, 7000u + ToDay) * Those.Num())];
				M.Cash = FMath::Min(M.Cash, -600 - 200 * M.Mouths);
				Drift(M, Conscience, -.12);
				Tell(M, TEXT("trouble"));
				Chapter(M, EMood::Poor);
				if (!M.Go)
				{
					M.Plan.Reset();
				}
			}
		}
		CountStrays();
		for (FPlace& P : Places)
		{
			if (P.Cap)
			{
				P.Cash = FMath::Min(P.Cap, P.Cash + P.Fill);
				if (Now - P.Last > 1440.0)
				{
					P.Times = 0;
				}
			}
		}
		for (const TCHAR* Town : Word::Towns)
		{
			const double W = GetWatch(Town);
			if (W > 0.0)
			{
				Watch.Add(Town, FMath::Max(0.0, W - .12));
			}
		}
		for (int32 Index = 0; Index < News.Num(); ++Index)
		{
			if (News[Index].bOut || Now - News[Index].At <= 3.0)
			{
				continue;
			}
			News[Index].bOut = true;
			const FNews N = News[Index];
			const FPlace* P = FindPlace(N.Place);
			const FMind* O = Find(N.Who);
			const bool bDeed = N.Kind != TEXT("letter") && N.Kind != TEXT("arrest");
			for (const TUniquePtr<FMind>& Entry : Minds)
			{
				FMind& M = *Entry;
				if (M.State != EState::Free || Roll(M) > (P && P->Town == M.Town ? .75 : .4))
				{
					continue;
				}
				if (P && (N.Kind == TEXT("bank") || N.Kind == TEXT("robbery") || N.Kind == TEXT("burglary")))
				{
					if (const FBelief* B = Know(M, EKnow::Job, N.Place, N.Who, N.M, .8, Word::Paper, N.At))
					{
						const FBelief Copy = *B;
						React(M, Copy);
					}
				}
				if (!N.Who.IsNone() && N.Who != M.Id && bDeed && N.Kind != TEXT("shot"))
				{
					Know(M, EKnow::Crook, N.Who, NAME_None, 1, .6, Word::Paper);
					if (O && O->Heat > 1.0)
					{
						if (const FBelief* B = Know(M, EKnow::Sought, N.Who, NAME_None, 1, .6, Word::Paper))
						{
							const FBelief Copy = *B;
							React(M, Copy);
						}
					}
				}
				if (N.Who == M.Id && bDeed && M.T[Pride] > .7)
				{
					Count(M, TEXT("ink"), 1);
				}
			}
		}
		if (ToDay - DateLag >= Election)
		{
			static const FName Votes(TEXT("votes"));
			TArray<FMind*> Running;
			for (const TUniquePtr<FMind>& M : Minds)
			{
				if (M->State == EState::Free && Is(*M, TEXT("office")) && Get(*M, Votes) > 12 && !M->bBound)
				{
					Running.Add(M.Get());
				}
			}
			if (Running.Num())
			{
				FMind* Winner = Running[0];
				for (FMind* M : Running)
				{
					Winner = Get(*M, Votes) > Get(*Winner, Votes) ? M : Winner;
				}
				const int32 Best = Get(*Winner, Votes);
				int32 Second = 0;
				for (const FMind* M : Running)
				{
					Second = M != Winner ? FMath::Max(Second, Get(*M, Votes)) : Second;
				}
				Tell(*Winner, TEXT("elected"), FString(), NAME_None, (Best - Second) * 7 + 3);
				Winner->Plan.Reset();
				for (FMind* M : Running)
				{
					if (M != Winner)
					{
						Tell(*M, TEXT("defeated"), Winner->Id.ToString(), NAME_None, (Best - Get(*M, Votes)) * 7 + 3);
						Next(*M, M->Ambition);
					}
				}
				Next(*Winner, Winner->Ambition);
			}
			Election += 150;
		}
		// Rooms that fall empty are let again, slowly.
		if (Now - LastNew >= 192.0)
		{
			int32 Busy = 0;
			int32 Fine = 0;
			int32 Crooks = 0;
			FMind* Waiting = nullptr;
			for (const TUniquePtr<FMind>& M : Minds)
			{
				const bool bCrook = M->Side == ESide::Crook || M->Side == ESide::Fence || (M->Side == ESide::Law && !M->bResident);
				Crooks += M->Side == ESide::Crook && M->State == EState::Free ? 1 : 0;
				if (bCrook && (M->State == EState::Free || (M->State == EState::Jail && M->JailUntil - Now < 2400.0)) && !Is(*M, TEXT("content")) && !Is(*M, TEXT("straight")))
				{
					++Busy;
				}
				if (M->Side == ESide::Citizen && !M->bBound && M->State == EState::Free && !Is(*M, TEXT("content")))
				{
					++Fine;
				}
				if (!Waiting && M->State == EState::Waiting && M->FromDay <= ToDay - DateLag)
				{
					Waiting = M.Get();
				}
			}
			if (Busy < 15 && Crooks < 24)
			{
				ArriveNew(Waiting ? *Waiting : Stranger(ToDay, true));
			}
			else if (Fine < 16)
			{
				ArriveNew(Stranger(ToDay, false));
			}
		}
	}

	void FCore::ArriveNew(FMind& W)
	{
		LastNew = Now;
		W.State = EState::Free;
		W.Since = Now;
		W.Until = Now + 9.0;
		W.Day = Fl(Now / 24.0);
		Tell(W, TEXT("arrived"));
		Tell(W, TEXT("start"), FString(), NAME_None, 0, AmbitionOf(W).Id);
	}

	FMind& FCore::Stranger(int32 ToDay, bool bCrook)
	{
		static const TCHAR* const Homes[] = {TEXT("dallas_hotel"), TEXT("joplin_station"), TEXT("kilgore_field"), TEXT("hoover_camp"), TEXT("boise_hotel"), TEXT("relief_camp")};
		static const TCHAR* const Haunts[] = {TEXT("dallas_station"), TEXT("joplin_saloon"), TEXT("kilgore_saloon"), TEXT("dallas_market"), TEXT("boise_store"), TEXT("relief_camp")};
		static const TCHAR* const Bad[] = {TEXT("wheels"), TEXT("big_job"), TEXT("county"), TEXT("garage_king"), TEXT("flash"), TEXT("straight")};
		static const TCHAR* const Good[] = {TEXT("shopkeeper"), TEXT("keep_house"), TEXT("west"), TEXT("settle_up"), TEXT("typist"), TEXT("choir")};
		const int32 N = ++MadeUp;
		const uint32 H = HashOf(Seed, 9000u + N);
		FSeed From;
		From.Id = FName(*FString::Printf(TEXT("new_%d"), N));
		From.bFemale = (H & 1u) != 0;
		for (int32 K = 0; K < TraitCount; ++K)
		{
			From.Traits[K] = .2 + .6 * Hash01(H, K + 3);
		}
		if (bCrook)
		{
			From.Traits[Conscience] *= .6;
			From.Traits[Nerve] = .4 + .55 * From.Traits[Nerve];
		}
		else
		{
			From.Traits[Conscience] = .45 + .5 * From.Traits[Conscience];
		}
		for (int32 K = 0; K < SkillCount; ++K)
		{
			From.Skills[K] = .15 + .7 * Hash01(H, K + 13);
		}
		// The names of Invent, drawn the same way.
		From.Name = Invent(Seed, 4000u + N);
		const uint32 J = HashOf(H, 21) % 6u;
		From.Age = 20 + static_cast<int32>(HashOf(H, 5) % 35u);
		From.Look = From.bFemale ? TEXT("woman_town") : bCrook ? TEXT("drifter") : TEXT("worker");
		From.HomePlace = Homes[J];
		if (const FPlace* Home = FindPlace(From.HomePlace))
		{
			From.HomeX = Home->X;
			From.HomeZ = Home->Z;
		}
		From.Haunt = Haunts[J];
		From.Side = bCrook ? ESide::Crook : ESide::Citizen;
		From.Cash = 500 + static_cast<int32>(HashOf(H, 6) % 2500u);
		From.Ambition = bCrook ? Bad[HashOf(H, 7) % 6u] : Good[HashOf(H, 7) % 6u];
		From.Day = ToDay ? ToDay : 1;
		From.Made = 1;
		return Add(From);
	}

	// ---- time

	FMind* FCore::Due() const
	{
		FMind* Best = nullptr;
		for (const TUniquePtr<FMind>& M : Minds)
		{
			if ((M->State == EState::Free || M->State == EState::Jail || (M->State == EState::Gone && M->BackAt > 0.0)) && (!Best || M->Until < Best->Until))
			{
				Best = M.Get();
			}
		}
		return Best;
	}

	void FCore::Turn(FMind& M)
	{
		if (M.State == EState::Jail)
		{
			Release(M);
			return;
		}
		if (M.State == EState::Gone)
		{
			ComeBack(M);
			return;
		}
		if (Fl(Now / 24.0) > M.Day)
		{
			Morning(M);
		}
		if (M.State != EState::Free)
		{
			return;
		}
		if (!M.Lead.IsNone())
		{
			const FMind* Leader = Find(M.Lead);
			if (IsFree(Leader) && Leader->Go)
			{
				M.Go = 0;
				M.At = Leader->At;
				M.Until = Leader->Until + .01;
				M.Start = Now;
				M.Arrive = FMath::Min(Leader->Arrive, Leader->Until);
				M.FromX = M.PX;
				M.FromZ = M.PZ;
				M.PX = Leader->PX;
				M.PZ = Leader->PZ;
				M.Lead = NAME_None;
				return;
			}
			M.Lead = NAME_None;
		}
		if (M.Go == 1)
		{
			Finish(M);
		}
		else if (M.Go == 2)
		{
			M.Go = 0;
			FPlace& P = Places[M.At];
			Crowd(M, P);
			Evening(M, P);
		}
		if (M.State == EState::Free && M.Until <= Now)
		{
			Begin(M);
		}
		if (M.Until <= Now)
		{
			M.Until = Now + 1.0;
		}
	}

	bool FCore::Run(double To, int32 MaxTurns)
	{
		for (;;)
		{
			FMind* M = Due();
			const double T = M ? M->Until : 1.0e18;
			const double D = (DayDone + 1) * 24.0 + 5.0;
			if (FMath::Min(T, D) > To)
			{
				break;
			}
			if (MaxTurns-- <= 0)
			{
				return false;
			}
			if (D <= T)
			{
				Now = FMath::Max(Now, D);
				++DayDone;
				World(DayDone);
				continue;
			}
			Now = FMath::Max(Now, T);
			Turn(*M);
		}
		Now = FMath::Max(Now, To);
		return true;
	}

	// ---- what players do

	void FCore::PlayerDeed(FName Kind, FName Who, FName PlaceId, int32 Cents, bool bSeen, const FString& Dead)
	{
		const int32 Index = PlaceIndex(PlaceId);
		if (Index < 0)
		{
			return;
		}
		FPlace& P = Places[Index];
		const bool bKilling = Kind == TEXT("killing");
		const double More = Kind == Word::Bank ? .18 : bKilling ? .12 : .05;
		FFeeling* Known = Fame.FindByPredicate([Who](const FFeeling& F) { return F.Id == Who; });
		if (!Known)
		{
			Known = &Fame.AddDefaulted_GetRef();
			Known->Id = Who;
		}
		Known->V = Clamp(Known->V + More, 0.0, 1.0);
		if (!bKilling)
		{
			P.Cash = FMath::Max(0, P.Cash - Cents);
			P.Last = Now;
			P.LastBy = bSeen ? Who : FName();
			P.By = Who;
			++P.Times;
			P.GuardUntil = Now + 120.0;
			if (Kind == Word::Bank)
			{
				LastBank = FMath::Max(LastBank, Now - 240.0);
			}
		}
		FName Blamed = bSeen ? Who : FName();
		if (!bSeen && !bKilling)
		{
			for (const TUniquePtr<FMind>& O : Minds)
			{
				if (O->State == EState::Free && O->bNamed && O->Town == P.Town && !O->bBound && Roll(*O) < .25)
				{
					Blamed = O->Id;
					O->Heat += .9;
					Tell(*O, TEXT("credit"), Who.ToString(), P.Id);
					break;
				}
			}
		}
		Print(Kind, Blamed, PlaceId, Cents, Dead);
		for (const TUniquePtr<FMind>& O : Minds)
		{
			if (O->State == EState::Free && O->At == Index && Now >= O->Arrive && bSeen)
			{
				Know(*O, EKnow::Crook, Who, NAME_None, 2, 1.0, NAME_None);
				Like(*O, Who, O->Side == ESide::Crook ? 6.0 : -20.0 - 20.0 * O->T[Conscience]);
			}
		}
		for (const TUniquePtr<FMind>& O : Minds)
		{
			if (O->State == EState::Free && O->Job == Index && !bKilling)
			{
				Know(*O, EKnow::Job, P.Id, Blamed, 0, 1.0, NAME_None);
				if (!O->bBound)
				{
					Tell(*O, TEXT("robbed_by"), Blamed.IsNone() ? FString() : Blamed.ToString(), P.Id);
				}
				if (bSeen)
				{
					Like(*O, Who, -25.0);
				}
			}
		}
	}

	void FCore::PlayerSeen(FName Who, FName PlaceId, int32 Cents)
	{
		const int32 Index = PlaceIndex(PlaceId);
		if (Index < 0)
		{
			return;
		}
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			FMind& M = *Entry;
			if (M.State == EState::Free && M.At == Index && Now >= M.Arrive)
			{
				Know(M, EKnow::Seen, Who, PlaceId, 0, 1.0, NAME_None);
				if (Cents > 4000 && Belief(M, EKnow::Crook, Who))
				{
					if (const FBelief* B = Know(M, EKnow::Rich, Who, NAME_None, Cents, .7, NAME_None))
					{
						const FBelief Copy = *B;
						React(M, Copy);
					}
				}
			}
		}
	}

	void FCore::PlayerGives(FName Who, FName Id, int32 Cents)
	{
		FMind* M = Find(Id);
		if (!IsFree(M))
		{
			return;
		}
		M->Cash += Cents;
		Like(*M, Who, 20.0 + FMath::Min(40.0, Cents / 60.0));
		Tell(*M, TEXT("kindness"), Who.ToString(), NAME_None, Cents);
		if (M->Side == ESide::Crook && (M->T[Conscience] > .38 || !M->bBornCrook) && Cents >= 1500 && Roll(*M) < .25 + .5 * M->T[Conscience])
		{
			Drift(*M, Conscience, .2);
			GoStraight(*M);
			M->Has &= ~Gun;
			Tell(*M, TEXT("turned"));
		}
		else
		{
			Drift(*M, Conscience, .05);
		}
		M->Plan.Reset();
	}

	void FCore::PlayerTips(FName Who, FName Id, FName PlaceId)
	{
		FMind* M = Find(Id);
		const FPlace* P = FindPlace(PlaceId);
		if (!IsFree(M) || !P || !P->Cap)
		{
			return;
		}
		Know(*M, EKnow::Till, PlaceId, NAME_None, P->Cash, .75, Who);
		Like(*M, Who, 10.0);
		Tell(*M, TEXT("player_tip"), Who.ToString(), PlaceId);
		if (!M->Go)
		{
			M->Plan.Reset();
		}
	}

	void FCore::PlayerJoins(FName Who, FName Id)
	{
		if (FMind* M = Find(Id))
		{
			M->Ally = Who;
			M->AllyUntil = Now + 96.0;
			Like(*M, Who, 8.0);
			if (!M->Go)
			{
				M->Plan.Reset();
			}
		}
	}

	void FCore::PlayerJob(FName Who, FName Id, FName PlaceId, int32 Cents)
	{
		FMind* M = Find(Id);
		const FPlace* P = FindPlace(PlaceId);
		if (!IsFree(M) || !P)
		{
			return;
		}
		M->Cash += Cents;
		M->Heat += .8;
		M->Ally = NAME_None;
		Tell(*M, TEXT("bank_player"), Who.ToString(), PlaceId, Cents);
		Like(*M, Who, 20.0);
		const FWant& W = AmbitionOf(*M).Steps[M->Step];
		if (W.T == EWant::Tally && ((W.K == TEXT("banks") && P->Type == Word::Bank) || W.K == TEXT("stickups")))
		{
			Count(*M, W.K, 1);
		}
		Know(*M, EKnow::Job, PlaceId, Word::Me, 0, 1.0, NAME_None);
		M->Plan.Reset();
	}

	void FCore::PlayerKnown(FName Who, FName Town)
	{
		for (FPlace& P : Places)
		{
			if (P.By == Who && P.Town == Town && P.LastBy.IsNone())
			{
				P.LastBy = Who;
			}
		}
		for (const TUniquePtr<FMind>& M : Minds)
		{
			if (M->State == EState::Free && M->Town == Town && !Belief(*M, EKnow::Crook, Who) && Roll(*M) < .5)
			{
				Know(*M, EKnow::Crook, Who, NAME_None, 1, .6, Word::Paper);
			}
		}
	}

	void FCore::PlayerHarms(FName Who, FName Id, int32 Cents, double Weight, bool bKnown)
	{
		FMind* M = Find(Id);
		if (!IsFree(M))
		{
			return;
		}
		const int32 C = FMath::Min(FMath::Max(0, M->Cash), Cents);
		M->Cash -= C;
		Drift(*M, Nerve, -.04 * Weight);
		Tell(*M, Cents > 0 ? TEXT("robbed_self") : TEXT("beaten_up"), bKnown ? Who.ToString() : FString(), NAME_None, Cents > 0 ? C : 0);
		if (!bKnown)
		{
			return;
		}
		Like(*M, Who, -60.0 * Weight);
		Know(*M, EKnow::Crook, Who, NAME_None, 2, 1.0, NAME_None);
		if (M->T[Nerve] > .5 && M->T[Pride] > .45)
		{
			Urge(*M, EWant::Even, Who, .7 + .5 * M->T[Pride], 10.0);
		}
	}

	void FCore::PlayerPays(FName Who, FName Id)
	{
		if (FMind* M = Find(Id))
		{
			Like(*M, Who, 12.0);
		}
	}

	void FCore::Take(FName Id, FName Place, int32 Cents)
	{
		FMind* M = Find(Id);
		const int32 Index = PlaceIndex(Place);
		if (IsFree(M) && Index >= 0)
		{
			M->Cash -= Cents;
			M->Has |= Store;
			M->Job = Index;
			M->Since = Now;
			Count(*M, TEXT("shop"), 1);
			Tell(*M, TEXT("bought_store"), FString(), Place, Cents);
			Advance(*M);
		}
	}

	void FCore::PlayerKills(FName Who, FName Id, bool bKnown)
	{
		FMind* M = Find(Id);
		if (M && (M->State == EState::Free || M->State == EState::Jail))
		{
			Kill(*M, PlaceOf(*M), bKnown ? Who : FName(), true);
		}
	}

	void FCore::PlayerSells(FName Who, FName Id)
	{
		FMind* M = Find(Id);
		if (!IsFree(M) || M->bBound)
		{
			return;
		}
		M->bNamed = true;
		M->Heat += 1.6;
		if (Roll(*M) < .35)
		{
			Tell(*M, TEXT("sold_by"), Who.ToString());
			Like(*M, Who, -60.0);
			if (M->T[Pride] > .4)
			{
				Urge(*M, EWant::Even, Who, .7 + .5 * M->T[Pride], 20.0);
			}
		}
		if (Roll(*M) < .45 && M->QuietUntil < Now)
		{
			Arrest(*M, PlaceOf(*M), 14 + Fl(Roll(*M) * 25));
		}
	}

	FMind* FCore::MeetStranger(FName Id, const FString& Name, bool bFemale, int32 Age, FName Look, FName PlaceId)
	{
		if (FMind* Old = Find(Id))
		{
			return Old;
		}
		const FPlace* P = FindPlace(PlaceId);
		if (!P)
		{
			return nullptr;
		}
		const auto Strongest = [](const FMind& M)
		{
			double Most = 0.0;
			for (const FFeeling& F : M.Feel)
			{
				Most = FMath::Max(Most, FMath::Abs(F.V));
			}
			return Most;
		};
		int32 Strangers = 0;
		FMind* Weakest = nullptr;
		for (const TUniquePtr<FMind>& M : Minds)
		{
			if (M->Made == 2 && M->State == EState::Free)
			{
				++Strangers;
				if (!Weakest || Strongest(*M) < Strongest(*Weakest))
				{
					Weakest = M.Get();
				}
			}
		}
		if (Strangers >= 40 && !bReading)
		{
			// The one to whom it meant least goes back into the crowd.
			Weakest->State = EState::Gone;
			Weakest->Plan.Reset();
		}
		static const TCHAR* const Wishes[] = {TEXT("shopkeeper"), TEXT("keep_house"), TEXT("west"), TEXT("settle_up"), TEXT("typist"), TEXT("send_home"), TEXT("racer"), TEXT("feed_street")};
		const uint32 H = HashOf(Seed, HashWord(Id.ToString()));
		FSeed From;
		From.Id = Id;
		From.Name = Name;
		From.Look = Look;
		From.bFemale = bFemale;
		From.Age = Age;
		for (int32 K = 0; K < TraitCount; ++K)
		{
			From.Traits[K] = .25 + .5 * Hash01(H, K + 3);
		}
		From.Traits[Conscience] = .4 + .5 * From.Traits[Conscience];
		for (int32 K = 0; K < SkillCount; ++K)
		{
			From.Skills[K] = .15 + .5 * Hash01(H, K + 13);
		}
		From.HomePlace = PlaceId;
		From.HomeX = P->X;
		From.HomeZ = P->Z;
		From.Haunt = PlaceId;
		From.Cash = 200 + static_cast<int32>(HashOf(H, 6) % 2000u);
		From.Ambition = Wishes[HashOf(H, 7) % 8u];
		From.Made = 2;
		const int32 Here = PlaceIndex(PlaceId);
		FMind& M = Add(From);
		M.At = Here;
		M.Until = Now + 2.0;
		return &M;
	}

	// ---- bodies

	void FCore::SetLive(FName Id, bool bLive)
	{
		if (FMind* M = Find(Id))
		{
			M->bLive = bLive;
		}
	}

	void FCore::Hold(FName Id, double Until)
	{
		FMind* M = Find(Id);
		if (M && M->State == EState::Free)
		{
			M->Until = Until;
		}
	}

	void FCore::Hurry(FName Id)
	{
		Hold(Id, Now);
	}

	void FCore::Jail(FName Id, FName Place, int32 Days)
	{
		if (FMind* M = Find(Id))
		{
			Arrest(*M, FindPlace(Place), Days);
		}
	}

	// ---- telling

	FString FCore::NameOf(const FString& Id) const
	{
		if (Id.IsEmpty())
		{
			return TEXT("Somebody");
		}
		if (Id[0] == TEXT('~'))
		{
			return Id.Mid(1);
		}
		if (const FMind* M = Find(FName(*Id)))
		{
			return M->Name;
		}
		TArray<FString> Words;
		Id.ParseIntoArray(Words, TEXT("_"));
		FString Out;
		for (const FString& Word : Words)
		{
			Out += (Out.IsEmpty() ? TEXT("") : TEXT(" ")) + Word.Left(1).ToUpper() + Word.Mid(1);
		}
		return Out;
	}

	FString FCore::Text(const FMind& M, const FEntry& E) const
	{
		const FTale* Tale = Content->Tales.Find(E.Id);
		FString Out = Tale && Tale->Texts.Num() ? Tale->Texts[HashOf(M.Seed, static_cast<uint32>(Fl(E.Hours))) % static_cast<uint32>(Tale->Texts.Num())] : E.Id.ToString();
		const FAmbition& A = Content->Ambitions[AmbitionIndex(E.Ambition.IsNone() ? AmbitionOf(M).Id : E.Ambition)];
		const FMind* Other = Find(FName(*E.Other));
		const FPlace* P = FindPlace(E.Place);
		const bool bOwn = E.Id == TEXT("won") || E.Id == TEXT("gave_up") || E.Id == TEXT("start") || E.Id.ToString().StartsWith(TEXT("next"));
		Out = Out.Replace(TEXT("{b}"), E.Id == TEXT("killed") ? TEXT("{He} never got what {he} was after") : E.Extra > 0 ? *Money(E.Extra) : TEXT("nothing"));
		if (bOwn)
		{
			Out = Out.Replace(TEXT("{w}"), *(E.Id == TEXT("won") ? A.Win : E.Id == TEXT("gave_up") ? A.Lose : TEXT("\"") + A.Tell + TEXT("\"")));
			const FName Love = M.Love.IsNone() ? M.Spouse : M.Love;
			Out = Out.Replace(TEXT("{a}"), *(!M.Lost.IsEmpty() ? M.Lost : Love.IsNone() ? FString(TEXT("someone")) : NameOf(Love.ToString())));
		}
		Out = Out.Replace(TEXT("{n}"), *M.Name).Replace(TEXT("{a}"), *NameOf(E.Other)).Replace(TEXT("{p}"), P ? *P->Said : TEXT("home")).Replace(TEXT("{m}"), *Money(E.M)).Replace(TEXT("{m2}"), *FString::FromInt(E.M));
		Out = Out.Replace(TEXT("{he2}"), Other ? (Other->bFemale ? TEXT("she") : TEXT("he")) : TEXT("they")).Replace(TEXT("{him2}"), Other ? (Other->bFemale ? TEXT("her") : TEXT("him")) : TEXT("them"));
		// FString::Replace does not mind capitals unless told to.
		Out = Out.Replace(TEXT("{he}"), M.bFemale ? TEXT("she") : TEXT("he"), ESearchCase::CaseSensitive).Replace(TEXT("{He}"), M.bFemale ? TEXT("She") : TEXT("He"), ESearchCase::CaseSensitive);
		Out = Out.Replace(TEXT("{his}"), M.bFemale ? TEXT("her") : TEXT("his"), ESearchCase::CaseSensitive).Replace(TEXT("{His}"), M.bFemale ? TEXT("Her") : TEXT("His"), ESearchCase::CaseSensitive);
		Out = Out.Replace(TEXT("{him}"), M.bFemale ? TEXT("her") : TEXT("him"), ESearchCase::CaseSensitive);
		Out = Out.Left(1).ToUpper() + Out.Mid(1);
		const TCHAR Last = Out.IsEmpty() ? TEXT('.') : Out[Out.Len() - 1];
		return Last == TEXT('.') || Last == TEXT('!') || Last == TEXT('?') || Last == TEXT('"') ? Out : Out + TEXT(".");
	}
}
