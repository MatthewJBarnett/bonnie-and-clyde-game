#include "BCMindCore.h"
#include "BCMindUtil.h"

// The save text: one line for the world, one of words, one for each place that was robbed, one for each person. Everybody is first made again from the content and the
// seed, strangers too; a line holds only what has become of them since. Fields are split by |, each begins with its letter; lists by a comma, parts by a colon.
// Whole numbers are written in base 36, ids as their number in the line of words. Plans, small feelings and small memories are not saved: people make up their minds again.

namespace BCMind
{
	namespace
	{
		FString Tenth(double X) { return FString::Printf(TEXT("%.1f"), X); }
		int32 Mille(double X) { return Fl(X * 1000.0 + .5); }

		int32 Up(double X) { return -Fl(-X); }

		FString Short(int32 X)
		{
			TCHAR Text[12];
			int32 At = 11;
			Text[At] = 0;
			int64 Left = X < 0 ? -static_cast<int64>(X) : static_cast<int64>(X);
			do
			{
				const int32 Digit = static_cast<int32>(Left % 36);
				Text[--At] = static_cast<TCHAR>(Digit < 10 ? '0' + Digit : 'a' + Digit - 10);
				Left /= 36;
			}
			while (Left > 0);
			if (X < 0)
			{
				Text[--At] = '-';
			}
			return FString(&Text[At]);
		}

		int32 Long(const FString& Text)
		{
			int32 Out = 0;
			const bool bLess = Text.Len() > 0 && Text[0] == '-';
			for (int32 Index = bLess ? 1 : 0; Index < Text.Len(); ++Index)
			{
				const TCHAR C = Text[Index];
				Out = Out * 36 + (C >= 'a' && C <= 'z' ? C - 'a' + 10 : C >= '0' && C <= '9' ? C - '0' : 0);
			}
			return bLess ? -Out : Out;
		}

		/** Every id once, in the order of first use. */
		struct FWords
		{
			TArray<FString> All;
			TMap<FString, int32> By;

			FString Put(const FString& Word)
			{
				if (Word.IsEmpty())
				{
					return FString();
				}
				if (const int32* Found = By.Find(Word))
				{
					return Short(*Found);
				}
				const int32 New = All.Add(Word);
				By.Add(Word, New);
				return Short(New);
			}
			FString Put(FName Name) { return Name.IsNone() ? FString() : Put(Name.ToString()); }
			FString Get(const FString& Number) const { const int32 Index = Number.IsEmpty() ? -1 : Long(Number); return All.IsValidIndex(Index) ? All[Index] : FString(); }
		};

		/** Reads the parts of a text one after the other. A missing one is empty. */
		struct FReader
		{
			const FWords& Words;
			TArray<FString> Parts;
			int32 At = 0;

			FReader(const FWords& InWords, const FString& Text, const TCHAR* By) : Words(InWords) { Text.ParseIntoArray(Parts, By, false); }
			FString Raw() { return Parts.IsValidIndex(At) ? Parts[At++] : FString(); }
			FString Str() { return Words.Get(Raw()); }
			FName Name() { const FString S = Str(); return S.IsEmpty() ? FName() : FName(*S); }
			int32 Int() { return Long(Raw()); }
			double Num() { const FString S = Raw(); return FCString::Atod(*S); }
		};

		TArray<FString> Items(const FString& Text)
		{
			TArray<FString> Out;
			Text.ParseIntoArray(Out, TEXT(","), true);
			return Out;
		}

		/** Without the empty parts at its end. */
		FString Trim(FString Text)
		{
			while (Text.Len() > 0 && Text[Text.Len() - 1] == ':')
			{
				Text = Text.Left(Text.Len() - 1);
			}
			return Text;
		}

		void Field(FString& Out, const TCHAR* Letter, const FString& Text)
		{
			if (!Text.IsEmpty())
			{
				Out += FString(TEXT("|")) + Letter + Text;
			}
		}

		struct FLater
		{
			FString Key;
			TFunction<FString()> Text;
		};

		/** What is in one order now and in another after loading is written in the order of the alphabet; its words are counted only then. */
		FString Sorted(TArray<FLater>& Those)
		{
			FString Out;
			while (Those.Num())
			{
				int32 Least = 0;
				for (int32 Index = 1; Index < Those.Num(); ++Index)
				{
					Least = FCString::Strcmp(*Those[Index].Key, *Those[Least].Key) < 0 ? Index : Least;
				}
				Out += (Out.IsEmpty() ? FString() : FString(TEXT(","))) + Those[Least].Text();
				Those.RemoveAt(Least);
			}
			return Out;
		}

		const TCHAR* const Kept[] = {TEXT("route"), TEXT("runners"), TEXT("shop")};
	}

	FString FCore::Save() const
	{
		FWords Words;
		FString Body;
		const auto IsPlayer = [this](FName Id) { return !Id.IsNone() && !Find(Id); };
		for (const FPlace& P : Places)
		{
			if (P.Cap && P.Last > -1.0e8 && Now - Fl(P.Last) < 1440.0)
			{
				Body += TEXT("\nP|") + Words.Put(P.Id) + TEXT("|") + Trim(Short(P.Cash) + TEXT(":") + Short(Fl(P.Last)) + TEXT(":") + Words.Put(P.LastBy) + TEXT(":") + Short(P.Times) + TEXT(":") + (P.GuardUntil > Now ? Short(Up(P.GuardUntil)) : FString()) + TEXT(":")
					+ (P.ShutUntil > Now ? Short(Up(P.ShutUntil)) : FString()));
			}
		}
		for (const TUniquePtr<FMind>& Entry : Minds)
		{
			const FMind& M = *Entry;
			const bool bOver = M.State == EState::Dead || (M.State == EState::Gone && M.BackAt <= 0.0);
			if (M.State == EState::Waiting || (M.Made && M.State == EState::Gone && bOver))
			{
				continue;
			}
			Body += TEXT("\nM|") + Words.Put(M.Id) + TEXT("|");
			// What cannot be made again: who a stranger is.
			if (M.Made == 1)
			{
				Body += M.bBornCrook ? TEXT("1:1") : TEXT("1");
			}
			else if (M.Made)
			{
				Body += Trim(Short(M.Made) + TEXT(":") + Words.Put(M.Name) + TEXT(":") + (M.bFemale ? TEXT("1") : TEXT("")) + TEXT(":") + Short(M.Age) + TEXT(":") + (M.Made == 3 ? Words.Put(M.Of) : Words.Put(M.Look) + TEXT(":") + Words.Put(Places[M.Home].Id)));
			}
			Body += TEXT("|") + Short(static_cast<int32>(M.State) + 8 * static_cast<int32>(M.Side) + 32 * (M.bNamed ? 1 : 0) + 64 * (M.bBlood ? 1 : 0) + 128 * (M.bBound ? 1 : 0) + 256 * (M.bNeeded ? 1 : 0));
			if (bOver)
			{
				continue;
			}
			Body += TEXT(":") + Short(Fl(M.Cash / 100.0)) + TEXT(":") + Short(M.Has) + TEXT(":") + Words.Put(AmbitionOf(M).Id) + TEXT(":") + Short(M.Step) + TEXT(":") + Short(Fl(M.Since / 24.0));
			FString Text;
			for (int32 K = 0; K < AllCount; ++K)
			{
				// Not for somebody out of the crowd: of them only dealings and feelings count. Two letters for each that has moved by a tenth or more: which, and how far.
				const int32 D = FMath::Min(12, FMath::Max(-12, Fl(((K < TraitCount ? M.T[K] : M.S[K - TraitCount]) - M.First[K]) * 12.5 + .5)));
				if (D && M.Made != 2)
				{
					Text += Short(K) + Short(D + 13);
				}
			}
			Field(Body, TEXT("t"), Text);
			Field(Body, TEXT("h"), Fl(M.Heat * 10.0 + .5) ? Short(Fl(M.Heat * 10.0 + .5)) : FString());
			const double When = M.State == EState::Jail ? M.JailUntil : M.State == EState::Gone ? M.BackAt : M.QuietUntil;
			Field(Body, TEXT("u"), When > Now ? Short(Up(When)) : FString());
			Field(Body, TEXT("l"), Trim(Words.Put(M.Love) + TEXT(":") + Words.Put(M.Spouse) + TEXT(":") + Words.Put(M.Foe) + TEXT(":") + (Now < M.AllyUntil ? Words.Put(M.Ally) + TEXT(":") + Short(Up(M.AllyUntil)) : FString())));
			Field(Body, TEXT("q"), Trim((M.Mood != EMood::None ? Short(static_cast<int32>(M.Mood)) : FString()) + TEXT(":") + (M.RestUntil > Now ? Short(Up(M.RestUntil / 24.0)) : FString())));
			Text = FString();
			for (const FName Id : M.Crew)
			{
				Text += (Text.IsEmpty() ? TEXT("") : TEXT(",")) + Words.Put(Id);
			}
			Field(Body, TEXT("c"), Text);

			TArray<FLater> Those;
			const auto Put = [&Those](const FString& Key, TFunction<FString()> Later)
			{
				FLater& New = Those.AddDefaulted_GetRef();
				New.Key = Key;
				New.Text = MoveTemp(Later);
			};
			// Of what they have counted only what still counts: for the present goal, and for a trade.
			FString Customers;
			for (const FTally& X : M.Tally)
			{
				const FString Key = X.K.ToString();
				if (Key.StartsWith(TEXT("at:")))
				{
					if (Get(M, TEXT("route")) > 0)
					{
						Put(Key, [&Words, Key]() { return Words.Put(Key.Mid(3)); });
					}
				}
			}
			Customers = Sorted(Those);
			for (const FTally& X : M.Tally)
			{
				const FString Key = X.K.ToString();
				if (X.N && !Key.StartsWith(TEXT("at:")) && (Key == Kept[0] || Key == Kept[1] || Key == Kept[2] || AmbitionOf(M).Steps.ContainsByPredicate([&X](const FWant& W) { return W.T == EWant::Tally && W.K == X.K; })))
				{
					Put(Key, [&Words, Key, &X]() { return Words.Put(Key) + TEXT(":") + Short(X.N); });
				}
			}
			Field(Body, TEXT("y"), Sorted(Those));
			Field(Body, TEXT("n"), Customers);
			// Friends, enemies, partners, and whatever a player has done; at most the four that matter most.
			TArray<FFeeling> Hearts;
			for (const FFeeling& F : M.Feel)
			{
				const FFeeling* First = M.FeltFirst.FindByPredicate([&F](const FFeeling& X) { return X.Id == F.Id; });
				const bool bClose = M.Crew.Contains(F.Id) || F.Id == M.Spouse || F.Id == M.Love || IsPlayer(F.Id);
				FFeeling Is;
				Is.Id = F.Id;
				Is.V = Fl(F.V / 5.0 + .5);
				const double Off = FMath::Abs(Is.V * 5.0 - (First ? First->V : 0.0));
				if (Off >= (bClose ? 10.0 : M.bBound ? 200.0 : 45.0))
				{
					const double Weight = Off + (bClose ? 100.0 : 0.0);
					int32 At = 0;
					while (At < Hearts.Num() && (Hearts[At].V > Weight || (Hearts[At].V == Weight && FCString::Strcmp(*Hearts[At].Id.ToString(), *F.Id.ToString()) < 0)))
					{
						++At;
					}
					Is.V = Weight;
					Hearts.Insert(Is, At);
				}
			}
			for (int32 Index = 0; Index < Hearts.Num() && Index < 4; ++Index)
			{
				const FName Whom = Hearts[Index].Id;
				Put(Whom.ToString(), [this, &Words, &M, Whom]() { return Words.Put(Whom) + TEXT(":") + Short(Fl(Feels(M, Whom) / 5.0 + .5)); });
			}
			Field(Body, TEXT("e"), Sorted(Those));
			for (const FBelief& B : M.Known)
			{
				// Everybody hears the papers again; what they have seen, what they were told about a killing, and what they know of players stays.
				const bool bKeep = B.K == EKnow::Killer ? !B.From.IsNone() : Now - Fl(B.At) < 480.0 && ((B.K == EKnow::Till && B.Sure >= .6) || (B.K == EKnow::Crook && B.Sure >= .9 && IsPlayer(B.About)) || (B.K == EKnow::Job && B.Who == Word::Me));
				if (bKeep)
				{
					Put(Short(static_cast<int32>(B.K)) + B.About.ToString() + TEXT(" ") + B.Who.ToString(), [&Words, &B]() { return Trim(Short(static_cast<int32>(B.K)) + TEXT(":") + Words.Put(B.About) + TEXT(":") + Short(Fl(B.Sure * 10.0 + .5)) + TEXT(":") + Short(Fl(B.At)) + TEXT(":") + (Fl(B.Val / 100.0) ? Short(Fl(B.Val / 100.0)) : FString()) + TEXT(":") + Words.Put(B.Who) + TEXT(":") + Words.Put(B.K == EKnow::Killer ? B.From : FName())); });
				}
			}
			Field(Body, TEXT("k"), Sorted(Those));
			for (const FTry& X : M.Tries)
			{
				if (X.Bad >= 1.0)
				{
					Put(Methods[X.Method].Id.ToString(), [this, &Words, &X]() { return Words.Put(Methods[X.Method].Id) + TEXT(":") + Short(Fl(X.N)) + TEXT(":") + Short(Fl(X.Bad)) + TEXT(":") + Short(Fl(X.Last / 24.0)); });
				}
			}
			Field(Body, TEXT("r"), Sorted(Those));
			Text = FString();
			for (const FUrge& U : M.Urges)
			{
				if (U.Until > Now)
				{
					Text += (Text.IsEmpty() ? TEXT("") : TEXT(",")) + Short(static_cast<int32>(U.K)) + TEXT(":") + Words.Put(U.Who) + TEXT(":") + Short(Fl(U.Worth * 10.0 + .5)) + TEXT(":") + Short(Up(U.Until));
				}
			}
			Field(Body, TEXT("g"), Text);
			Text = FString();
			for (const FDebt& X : M.Owes)
			{
				Text += (Text.IsEmpty() ? TEXT("") : TEXT(",")) + Words.Put(X.Who) + TEXT(":") + Short(X.Cents) + TEXT(":") + Short(Fl(X.Due));
			}
			Field(Body, TEXT("o"), Text);
			Text = FString();
			for (const FChapter& X : M.Did)
			{
				// Goals they have had: one letter for the month, then which. After 18 months it may be the same again.
				if (M.Made != 2 && Content->Ambitions[X.Ambition].Id != TEXT("content") && Fl(Now / 720.0) - Fl(X.Hours / 720.0) <= 18)
				{
					Text += (Text.IsEmpty() ? TEXT("") : TEXT(",")) + Short(Fl(X.Hours / 720.0) % 36) + Words.Put(Content->Ambitions[X.Ambition].Id);
				}
			}
			Field(Body, TEXT("d"), Text);
			// One memory, two for criminals, four for residents of whom somebody may ask why: dealings with players first, then what weighed most. Told in the order in which it happened.
			TArray<int32> Best;
			const int32 Most = M.bBound ? 1 : M.bResident && (M.State != EState::Free || M.Side == ESide::Crook) ? 4 : M.Side == ESide::Crook ? 2 : 1;
			while (Best.Num() < Most)
			{
				int32 Chosen = -1;
				double High = M.bBound ? 100.0 : 49.0;
				for (int32 Index = 0; Index < M.Log.Num(); ++Index)
				{
					const FEntry& E = M.Log[Index];
					const double Weight = E.Weight + (Now - Fl(E.Hours) < 336.0 && !E.Other.IsEmpty() && E.Other[0] != '~' && IsPlayer(FName(*E.Other)) ? 100.0 : 0.0) + (E.Id == TEXT("first_crime") || (E.Id == TEXT("partner") && M.bResident) ? 40.0 : 0.0) + Fl(E.Hours) * .001;
					if (Weight > High && !Best.Contains(Index))
					{
						High = Weight;
						Chosen = Index;
					}
				}
				if (Chosen < 0)
				{
					break;
				}
				Best.Add(Chosen);
			}
			Text = FString();
			for (int32 Index = 0; Index < M.Log.Num(); ++Index)
			{
				const FEntry& E = M.Log[Index];
				if (Best.Contains(Index))
				{
					Text += (Text.IsEmpty() ? TEXT("") : TEXT(",")) + Trim(Short(Fl(E.Hours)) + TEXT(":") + Words.Put(E.Id) + TEXT(":") + Words.Put(E.Other) + TEXT(":") + Words.Put(E.Place) + TEXT(":") + (E.M ? Short(E.M) : FString()) + TEXT(":") + Words.Put(E.Ambition) + TEXT(":") + (E.Extra ? Short(E.Extra) : FString()));
				}
			}
			Field(Body, TEXT("s"), Text);
		}

		FString Out = FString::Printf(TEXT("minds2|%u|%s|%d|%d|%d|%d|%d|%s|%s|%s|%s|%s|%s|"), Seed, *Tenth(Now), NextNews, DayDone, MadeUp, Tills, Election, *Tenth(LastBank), *Tenth(LastBlood), *Tenth(LastTurn), *Tenth(LastNew), *Tenth(LastLeft), *Tenth(LastTruck));
		for (const TCHAR* Town : Word::Towns)
		{
			Out += FString::Printf(TEXT("%d,"), Mille(GetWatch(Town)));
		}
		Out += TEXT("|");
		for (const FFeeling& F : Fame)
		{
			Out += Words.Put(F.Id) + FString::Printf(TEXT(":%d,"), Mille(F.V));
		}
		Out += TEXT("\n");
		for (int32 Index = 0; Index < Words.All.Num(); ++Index)
		{
			Out += (Index ? TEXT(",") : TEXT("")) + Words.All[Index];
		}
		return Out + Body;
	}

	bool FCore::Load(const FString& Saved)
	{
		TArray<FString> SavedLines;
		Saved.ParseIntoArray(SavedLines, TEXT("\n"), false);
		if (SavedLines.Num() < 2 || SavedLines[0].Left(7) != TEXT("minds2|"))
		{
			return false;
		}
		FWords Words;
		Words.All = Items(SavedLines[1]);
		TArray<FString> Head;
		SavedLines[0].ParseIntoArray(Head, TEXT("|"), false);
		const auto Number = [&Head](int32 Index) { return Head.IsValidIndex(Index) ? FCString::Atod(*Head[Index]) : 0.0; };
		Now = Number(2);
		NextNews = Fl(Number(3));
		DayDone = Fl(Number(4));
		Tills = Fl(Number(6));
		Election = Fl(Number(7));
		LastBank = Number(8);
		LastBlood = Number(9);
		LastTurn = Number(10);
		LastNew = Number(11);
		LastLeft = Number(12);
		LastTruck = Number(13);
		const TArray<FString> Watches = Items(Head.IsValidIndex(14) ? Head[14] : FString());
		for (int32 Index = 0; Index < Watches.Num() && Index < 5; ++Index)
		{
			Watch.Add(Word::Towns[Index], FCString::Atoi(*Watches[Index]) / 1000.0);
		}
		Fame.Reset();
		for (const FString& Item : Items(Head.IsValidIndex(15) ? Head[15] : FString()))
		{
			FReader R(Words, Item, TEXT(":"));
			FFeeling& F = Fame.AddDefaulted_GetRef();
			F.Id = R.Name();
			F.V = R.Num() / 1000.0;
		}
		const int32 Today = Fl(Now / 24.0);
		bReading = true;
		for (int32 Line = 2; Line < SavedLines.Num(); ++Line)
		{
			FReader R(Words, SavedLines[Line], TEXT("|"));
			const FString Kind = R.Raw();
			if (Kind == TEXT("P"))
			{
				const int32 Index = PlaceIndex(R.Name());
				if (Index >= 0)
				{
					FReader X(Words, R.Raw(), TEXT(":"));
					FPlace& P = Places[Index];
					P.Cash = X.Int();
					P.Last = X.Int();
					P.LastBy = X.Name();
					P.Times = X.Int();
					P.GuardUntil = X.Int();
					P.ShutUntil = X.Int();
				}
				continue;
			}
			const FName Id = R.Name();
			const FString New = R.Raw();
			FMind* Found = Find(Id);
			if (!Found && !New.IsEmpty())
			{
				FReader N(Words, New, TEXT(":"));
				const int32 Made = N.Int();
				if (Made == 1)
				{
					// new_<number>: the number is all it takes.
					MadeUp = FCString::Atoi(*Id.ToString().Mid(4)) - 1;
					Found = &Stranger(1, N.Int() != 0);
				}
				else
				{
					const FString Name = N.Str();
					const bool bFemale = N.Int() != 0;
					const int32 Age = N.Int();
					const FName Other = N.Name();
					if (Made == 3)
					{
						StandIn(Other, Id, Name, bFemale, Age);
						Found = Find(Id);
					}
					else
					{
						Found = MeetStranger(Id, Name, bFemale, Age, Other, N.Name());
					}
				}
			}
			if (!Found)
			{
				// Somebody the content no longer has.
				continue;
			}
			FMind& M = *Found;
			FReader First(Words, R.Raw(), TEXT(":"));
			const int32 Bits = First.Int();
			M.State = static_cast<EState>(FMath::Min(4, Bits & 7));
			M.Side = static_cast<ESide>((Bits >> 3) & 3);
			M.bNamed = (Bits & 32) != 0;
			M.bBlood = (Bits & 64) != 0;
			M.bBound = (Bits & 128) != 0;
			M.bNeeded = (Bits & 256) != 0;
			M.Plan.Reset();
			M.Go = 0;
			M.At = -1;
			M.Lead = NAME_None;
			M.PX = M.FromX = M.X;
			M.PZ = M.FromZ = M.Z;
			M.Start = M.Arrive = Now;
			M.Day = Today;
			M.Rolls = HashOf(M.Seed, static_cast<uint32>(Fl(Now))) % 100000u;
			if (!M.Made)
			{
				// Birthdays since the first of March 1932.
				for (int32 D = 1; D <= Today; ++D)
				{
					M.Age += D % 365 == M.Born ? 1 : 0;
				}
			}
			if (First.At >= First.Parts.Num())
			{
				continue;
			}
			M.Cash = First.Int() * 100;
			M.Has = First.Int();
			M.Ambition = AmbitionIndex(First.Name());
			M.Step = First.Int();
			if (!AmbitionOf(M).Steps.IsValidIndex(M.Step))
			{
				M.Step = 0;
			}
			M.Since = First.Int() * 24.0;
			M.Tally.Reset();
			M.Crew.Reset();
			M.Log.Reset();
			M.Love = M.Spouse = M.Foe = NAME_None;
			double When = 0.0;
			for (; R.At < R.Parts.Num(); ++R.At)
			{
				const FString Text = R.Parts[R.At].Mid(1);
				const TCHAR Letter = R.Parts[R.At].Len() ? R.Parts[R.At][0] : ' ';
				if (Letter == 'h')
				{
					M.Heat = Long(Text) / 10.0;
					continue;
				}
				if (Letter == 'u')
				{
					When = Long(Text);
					continue;
				}
				if (Letter == 't')
				{
					for (int32 At = 0; At + 1 < Text.Len(); At += 2)
					{
						const int32 K = Long(Text.Mid(At, 1));
						if (K < AllCount)
						{
							(K < TraitCount ? M.T[K] : M.S[K - TraitCount]) = M.First[K] + (Long(Text.Mid(At + 1, 1)) - 13) / 12.5;
						}
					}
					continue;
				}
				for (const FString& Item : Items(Text))
				{
					FReader X(Words, Item, TEXT(":"));
					switch (Letter)
					{
					case 'l':
						M.Love = X.Name();
						M.Spouse = X.Name();
						M.Foe = X.Name();
						M.Ally = X.Name();
						M.AllyUntil = X.Int();
						break;
					case 'q':
						M.Mood = static_cast<EMood>(FMath::Min(7, FMath::Max(0, X.Int())));
						M.RestUntil = X.Int() * 24.0;
						break;
					case 'c':
						M.Crew.Add(X.Name());
						break;
					case 'y':
					{
						const FName K = X.Name();
						Count(M, K, X.Int());
						break;
					}
					case 'n':
						Count(M, FName(*(FString(TEXT("at:")) + X.Str())), 1);
						break;
					case 'e':
					{
						const FName About = X.Name();
						const double V = X.Int() * 5.0;
						if (FFeeling* F = M.Feel.FindByPredicate([About](const FFeeling& Y) { return Y.Id == About; }))
						{
							F->V = V;
						}
						else
						{
							FFeeling& Fresh = M.Feel.AddDefaulted_GetRef();
							Fresh.Id = About;
							Fresh.V = V;
						}
						break;
					}
					case 'k':
					{
						FBelief B;
						B.K = static_cast<EKnow>(FMath::Min(7, FMath::Max(0, X.Int())));
						B.About = X.Name();
						B.Sure = X.Int() / 10.0;
						B.At = X.Int();
						B.Val = X.Int() * 100;
						B.Who = X.Name();
						B.From = X.Name();
						M.Known.RemoveAll([&B](const FBelief& Y) { return Y.K == B.K && Y.About == B.About && (B.K != EKnow::Killer || Y.Who == B.Who); });
						if (M.Known.Num() >= 14)
						{
							M.Known.RemoveAt(0);
						}
						M.Known.Add(B);
						break;
					}
					case 'r':
					{
						const FName Method = X.Name();
						const int32 Index = Methods.IndexOfByPredicate([Method](const FMethod& D) { return D.Id == Method; });
						if (Index != INDEX_NONE)
						{
							FTry& Try = M.Tries.AddDefaulted_GetRef();
							Try.Method = Index;
							Try.N = X.Int();
							Try.Bad = X.Int();
							Try.Last = X.Int() * 24.0;
						}
						break;
					}
					case 'g':
					{
						FUrge& U = M.Urges.AddDefaulted_GetRef();
						U.K = static_cast<EWant>(FMath::Min(11, FMath::Max(0, X.Int())));
						U.Who = X.Name();
						U.Worth = X.Int() / 10.0;
						U.Until = X.Int();
						break;
					}
					case 'o':
					{
						FDebt& Debt = M.Owes.AddDefaulted_GetRef();
						Debt.Who = X.Name();
						Debt.Cents = X.Int();
						Debt.Due = X.Int();
						break;
					}
					case 'd':
					{
						FChapter& Past = M.Did.AddDefaulted_GetRef();
						Past.Ambition = AmbitionIndex(FName(*Words.Get(Item.Mid(1))));
						Past.Hours = Long(Item.Left(1)) * 720.0;
						break;
					}
					case 's':
					{
						FEntry& E = M.Log.AddDefaulted_GetRef();
						E.Hours = X.Int();
						E.Id = X.Name();
						E.Other = X.Str();
						E.Place = X.Name();
						E.M = X.Int();
						E.Ambition = X.Name();
						E.Extra = X.Int();
						const FTale* Tale = Content->Tales.Find(E.Id);
						E.Weight = Tale ? Tale->Weight : 10;
						break;
					}
					default:
						break;
					}
				}
			}
			M.JailUntil = M.State == EState::Jail ? When : 0.0;
			M.BackAt = M.State == EState::Gone ? When : 0.0;
			M.QuietUntil = M.State == EState::Free ? When : 0.0;
			// Not all in the same second.
			M.Until = M.State == EState::Free ? Now + Hash01(M.Seed, M.Rolls) * 1.5 : When;
		}
		// Making strangers again has counted, killed and told; the first line has the last word.
		MadeUp = Fl(Number(5));
		LastBlood = Number(9);
		bReading = false;
		CountStrays();
		return true;
	}
}
