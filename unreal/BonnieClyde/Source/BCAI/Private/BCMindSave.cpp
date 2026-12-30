#include "BCMindCore.h"
#include "BCMindUtil.h"

// The save text: one line for the world, one for each place that was robbed, one for each person. Fields are split by |, lists by a comma, parts by a colon.
// Plans are not saved: everybody makes up their mind again, from what they are, have and know.

namespace BCMind
{
	namespace
	{
		FString IdText(FName Name) { return Name.IsNone() ? FString() : Name.ToString(); }
		FString Tenth(double X) { return FString::Printf(TEXT("%.1f"), X); }
		int32 Mille(double X) { return Fl(X * 1000.0 + .5); }

		/** Reads the fields of a line one after the other. A missing one is empty. */
		struct FReader
		{
			TArray<FString> Parts;
			int32 At = 0;

			FReader(const FString& Line, const TCHAR* By) { Line.ParseIntoArray(Parts, By, false); }
			FString Str() { return Parts.IsValidIndex(At) ? Parts[At++] : FString(); }
			FName Name() { const FString S = Str(); return S.IsEmpty() ? FName() : FName(*S); }
			int32 Int() { const FString S = Str(); return FCString::Atoi(*S); }
			double Num() { const FString S = Str(); return FCString::Atod(*S); }
			/** A list field, cut into its members. */
			TArray<FString> List()
			{
				TArray<FString> Out;
				const FString S = Str();
				if (!S.IsEmpty())
				{
					S.ParseIntoArray(Out, TEXT(","), true);
				}
				return Out;
			}
		};
	}

	FString FCore::Save() const
	{
		FString Out = FString::Printf(TEXT("minds1|%u|%s|%d|%d|%d|%d|%d|%s|%s|%s|%s|%s|%s|"), Seed, *Tenth(Now), NextNews, DayDone, MadeUp, Tills, Election, *Tenth(LastBank), *Tenth(LastBlood), *Tenth(LastTurn), *Tenth(LastNew), *Tenth(LastLeft), *Tenth(LastTruck));
		for (const TCHAR* Town : Word::Towns)
		{
			Out += FString::Printf(TEXT("%d,"), Mille(GetWatch(Town)));
		}
		Out += TEXT("|");
		for (const FFeeling& F : Fame)
		{
			Out += FString::Printf(TEXT("%s:%d,"), *F.Id.ToString(), Mille(F.V));
		}
		for (const FPlace& P : Places)
		{
			if (P.Cap && P.Last > -1.0e8 && Now - P.Last < 1440.0)
			{
				Out += FString::Printf(TEXT("\nP|%s|%d|%s|%s|%d|%s|%s"), *P.Id.ToString(), P.Cash, *Tenth(P.Last), *IdText(P.LastBy), P.Times, *Tenth(P.GuardUntil), *Tenth(P.ShutUntil));
			}
		}
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			const FMind& M = *Entry;
			if (M.State == EState::Waiting || (M.Made && M.State == EState::Gone))
			{
				continue;
			}
			Out += TEXT("\nM|") + M.Id.ToString() + TEXT("|");
			if (M.Made)
			{
				Out += FString::Printf(TEXT("%d:%s:%s:%d:%d:%s:%s:%s:%d"), M.Made, *M.Name, *IdText(M.Look), M.bFemale ? 1 : 0, M.Age, *Places[M.Home].Id.ToString(), M.Haunt >= 0 ? *Places[M.Haunt].Id.ToString() : TEXT(""), M.Job >= 0 ? *Places[M.Job].Id.ToString() : TEXT(""), (M.bBound ? 1 : 0) + (M.bResident ? 2 : 0));
			}
			Out += FString::Printf(TEXT("|%d|%d|%u|%d|%s|%d|%d|%d|%d|%s|%d|%d|%d|"), static_cast<int32>(M.State), static_cast<int32>(M.Side), M.Rolls, M.Plans, *Tenth(M.State == EState::Jail ? M.JailUntil : M.QuietUntil), M.Cash, M.Has, Mille(M.Heat),
				M.bNamed ? 1 : 0, *AmbitionOf(M).Id.ToString(), M.Step, M.Stall, M.Day);
			for (int32 K = 0; K < TraitCount; ++K)
			{
				Out += FString::Printf(TEXT("%d,"), Mille(M.T[K]));
			}
			for (int32 K = 0; K < SkillCount; ++K)
			{
				Out += FString::Printf(TEXT("%d,"), Mille(M.S[K]));
			}
			Out += FString::Printf(TEXT("|%s:%s:%s:%d:%s:%s|"), *IdText(M.Love), *IdText(M.Spouse), *IdText(M.Foe), M.bBlood ? 1 : 0, *IdText(M.Ally), *Tenth(M.AllyUntil));
			for (const FName Id : M.Crew)
			{
				Out += Id.ToString() + TEXT(",");
			}
			Out += TEXT("|");
			for (const FTally& X : M.Tally)
			{
				// "at:<place>" has a colon of its own.
				Out += FString::Printf(TEXT("%s=%d,"), *X.K.ToString(), X.N);
			}
			Out += TEXT("|");
			for (const FFeeling& F : M.Feel)
			{
				const FFeeling* First = M.FeltFirst.FindByPredicate([&F](const FFeeling& X) { return X.Id == F.Id; });
				// Acquaintance is not worth a line; friends, enemies and whatever a player has done are.
				if (FMath::Abs(F.V - (First ? First->V : 0.0)) >= (M.bBound ? 40.0 : 24.0))
				{
					Out += FString::Printf(TEXT("%s:%d,"), *F.Id.ToString(), Fl(F.V + .5));
				}
			}
			Out += TEXT("|");
			for (const FBelief& B : M.Known)
			{
				const bool bKeep = B.K == EKnow::Killer || (B.K == EKnow::Till && B.Sure >= .6) || (B.K == EKnow::Crook && B.Sure >= .9) || (B.K == EKnow::Job && B.Who == Word::Me);
				if (bKeep && (B.K == EKnow::Killer || Now - B.At < 480.0))
				{
					// The dead man of a belief about a killing is a name, not an id: it may hold a space, never a colon.
					Out += FString::Printf(TEXT("%d:%s:%s:%d:%d:%s,"), static_cast<int32>(B.K), *B.About.ToString(), *IdText(B.Who), B.Val, Mille(B.Sure), *Tenth(B.At));
				}
			}
			Out += TEXT("|");
			for (const FTry& X : M.Tries)
			{
				if (X.Bad <= 0.0 && Now - X.Last > 480.0)
				{
					continue;
				}
				Out += FString::Printf(TEXT("%s:%d:%d:%s,"), *Methods[X.Method].Id.ToString(), Fl(X.N), Fl(X.Bad + .5), *Tenth(X.Last));
			}
			Out += TEXT("|");
			for (const FUrge& U : M.Urges)
			{
				Out += FString::Printf(TEXT("%d:%s:%d:%s,"), static_cast<int32>(U.K), *IdText(U.Who), Mille(U.Worth), *Tenth(U.Until));
			}
			Out += TEXT("|");
			for (const FDebt& X : M.Owes)
			{
				Out += FString::Printf(TEXT("%s:%d:%s,"), *X.Who.ToString(), X.Cents, *Tenth(X.Due));
			}
			Out += TEXT("|");
			for (int32 Index = 0; Index < M.Log.Num(); ++Index)
			{
				const FEntry& E = M.Log[Index];
				if (M.bBound ? Index >= M.Log.Num() - 1 : E.Weight >= 70 || Index >= M.Log.Num() - 3)
				{
					Out += FString::Printf(TEXT("%d:%s:%s:%s:%d:%s:%d,"), Fl(E.Hours), *E.Id.ToString(), *E.Other, *IdText(E.Place), E.M, *IdText(E.Ambition), E.Extra);
				}
			}
		}
		return Out;
	}

	bool FCore::Load(const FString& Saved)
	{
		TArray<FString> Lines;
		Saved.ParseIntoArray(Lines, TEXT("\n"), true);
		if (!Lines.Num() || Lines[0].Left(7) != TEXT("minds1|"))
		{
			return false;
		}
		FReader Head(Lines[0], TEXT("|"));
		Head.At = 2;
		Now = Head.Num();
		NextNews = Head.Int();
		DayDone = Head.Int();
		MadeUp = Head.Int();
		Tills = Head.Int();
		Election = Head.Int();
		LastBank = Head.Num();
		LastBlood = Head.Num();
		LastTurn = Head.Num();
		LastNew = Head.Num();
		LastLeft = Head.Num();
		LastTruck = Head.Num();
		const TArray<FString> Watches = Head.List();
		for (int32 Index = 0; Index < Watches.Num() && Index < 5; ++Index)
		{
			Watch.Add(Word::Towns[Index], FCString::Atoi(*Watches[Index]) / 1000.0);
		}
		Fame.Reset();
		for (const FString& Item : Head.List())
		{
			FReader R(Item, TEXT(":"));
			FFeeling& F = Fame.AddDefaulted_GetRef();
			F.Id = R.Name();
			F.V = R.Int() / 1000.0;
		}
		for (int32 Line = 1; Line < Lines.Num(); ++Line)
		{
			FReader R(Lines[Line], TEXT("|"));
			const FString Sort = R.Str();
			if (Sort == TEXT("P"))
			{
				const int32 Index = PlaceIndex(R.Name());
				if (Index >= 0)
				{
					FPlace& P = Places[Index];
					P.Cash = R.Int();
					P.Last = R.Num();
					P.LastBy = R.Name();
					P.Times = R.Int();
					P.GuardUntil = R.Num();
					P.ShutUntil = R.Num();
				}
				continue;
			}
			const FName Id = R.Name();
			const FString New = R.Str();
			FMind* Found = Find(Id);
			if (!Found && !New.IsEmpty())
			{
				FReader N(New, TEXT(":"));
				FSeed From;
				From.Id = Id;
				From.Made = N.Int();
				From.Name = N.Str();
				From.Look = N.Name();
				From.bFemale = N.Int() != 0;
				From.Age = N.Int();
				From.HomePlace = N.Name();
				From.Haunt = N.Name();
				From.Job = N.Name();
				const int32 Kind = N.Int();
				From.bBound = (Kind & 1) != 0;
				From.bResident = (Kind & 2) != 0;
				if (const FPlace* Home = FindPlace(From.HomePlace))
				{
					From.HomeX = Home->X;
					From.HomeZ = Home->Z;
				}
				From.Ambition = TEXT("content");
				Found = &Add(From);
			}
			if (!Found)
			{
				// Somebody the content no longer has.
				continue;
			}
			FMind& M = *Found;
			M.State = static_cast<EState>(FMath::Min(4, FMath::Max(0, R.Int())));
			M.Side = static_cast<ESide>(FMath::Min(3, FMath::Max(0, R.Int())));
			M.Rolls = static_cast<uint32>(R.Num());
			M.Plans = R.Int();
			const double When = R.Num();
			M.Cash = R.Int();
			M.Has = R.Int();
			M.Heat = R.Int() / 1000.0;
			M.bNamed = R.Int() != 0;
			M.Ambition = AmbitionIndex(R.Name());
			M.Step = R.Int();
			if (!AmbitionOf(M).Steps.IsValidIndex(M.Step))
			{
				M.Step = 0;
			}
			M.Stall = R.Int();
			M.Day = R.Int();
			const TArray<FString> Numbers = R.List();
			for (int32 K = 0; K < Numbers.Num() && K < static_cast<int32>(TraitCount) + static_cast<int32>(SkillCount); ++K)
			{
				(K < TraitCount ? M.T[K] : M.S[K - TraitCount]) = FCString::Atoi(*Numbers[K]) / 1000.0;
			}
			{
				FReader Heart(R.Str(), TEXT(":"));
				M.Love = Heart.Name();
				M.Spouse = Heart.Name();
				M.Foe = Heart.Name();
				M.bBlood = Heart.Int() != 0;
				M.Ally = Heart.Name();
				M.AllyUntil = Heart.Num();
			}
			M.Crew.Reset();
			for (const FString& Item : R.List())
			{
				M.Crew.Add(FName(*Item));
			}
			M.Tally.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT("="));
				const FName K = X.Name();
				Count(M, K, X.Int());
			}
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				const FName About = X.Name();
				Like(M, About, X.Int() - Feels(M, About));
			}
			M.Known.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				FBelief& B = M.Known.AddDefaulted_GetRef();
				B.K = static_cast<EKnow>(FMath::Min(7, FMath::Max(0, X.Int())));
				B.About = X.Name();
				B.Who = X.Name();
				B.Val = X.Int();
				B.Sure = X.Int() / 1000.0;
				B.At = X.Num();
			}
			M.Tries.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				const FName Method = X.Name();
				const int32 Index = Methods.IndexOfByPredicate([Method](const FMethod& D) { return D.Id == Method; });
				if (Index != INDEX_NONE)
				{
					FTry& Try = M.Tries.AddDefaulted_GetRef();
					Try.Method = Index;
					Try.N = X.Int();
					Try.Bad = X.Int();
					Try.Last = X.Num();
				}
			}
			M.Urges.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				FUrge& U = M.Urges.AddDefaulted_GetRef();
				U.K = static_cast<EWant>(FMath::Min(11, FMath::Max(0, X.Int())));
				U.Who = X.Name();
				U.Worth = X.Int() / 1000.0;
				U.Until = X.Num();
			}
			M.Owes.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				FDebt& Debt = M.Owes.AddDefaulted_GetRef();
				Debt.Who = X.Name();
				Debt.Cents = X.Int();
				Debt.Due = X.Num();
			}
			M.Log.Reset();
			for (const FString& Item : R.List())
			{
				FReader X(Item, TEXT(":"));
				FEntry& E = M.Log.AddDefaulted_GetRef();
				E.Hours = X.Num();
				E.Id = X.Name();
				E.Other = X.Str();
				E.Place = X.Name();
				E.M = X.Int();
				E.Ambition = X.Name();
				E.Extra = X.Int();
				const FTale* Tale = Content->Tales.Find(E.Id);
				E.Weight = Tale ? Tale->Weight : 10;
			}
			M.Plan.Reset();
			M.Go = 0;
			M.At = -1;
			M.Lead = NAME_None;
			M.PX = M.FromX = M.X;
			M.PZ = M.FromZ = M.Z;
			M.Start = M.Arrive = Now;
			M.JailUntil = M.State == EState::Jail ? When : 0.0;
			M.QuietUntil = M.State == EState::Jail ? 0.0 : When;
			// Not all in the same second.
			M.Until = M.State == EState::Jail ? When : Now + Hash01(M.Seed, M.Rolls) * 1.5;
		}
		return true;
	}
}
