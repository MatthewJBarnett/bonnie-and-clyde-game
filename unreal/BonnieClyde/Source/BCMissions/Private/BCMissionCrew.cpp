#include "BCMissionCrew.h"

#include "BCVoiceLines.h"

namespace
{
	struct FCrewName
	{
		const TCHAR* Id;
		const TCHAR* Full;
		/** How strangers address them, and how the crew does. */
		const TCHAR* Formal;
		const TCHAR* Short;
		bool bFemale;
	};

	const FCrewName CrewNames[] = {
		{ TEXT("clyde"), TEXT("Clyde Barrow"), TEXT("Mr. Barrow"), TEXT("Clyde"), false }, { TEXT("bonnie"), TEXT("Bonnie Parker"), TEXT("Miss Parker"), TEXT("Bonnie"), true },
		{ TEXT("buck"), TEXT("Buck Barrow"), TEXT("Mr. Barrow"), TEXT("Buck"), false }, { TEXT("blanche"), TEXT("Blanche Barrow"), TEXT("Mrs. Barrow"), TEXT("Blanche"), true },
		{ TEXT("dillinger"), TEXT("John Dillinger"), TEXT("Mr. Dillinger"), TEXT("John"), false }, { TEXT("floyd"), TEXT("Charley Floyd"), TEXT("Mr. Floyd"), TEXT("Charley"), false },
		{ TEXT("nelson"), TEXT("George Nelson"), TEXT("Mr. Nelson"), TEXT("George"), false }, { TEXT("kelly"), TEXT("Machine Gun Kelly"), TEXT("Mr. Kelly"), TEXT("Kelly"), false },
		{ TEXT("ma_barker"), TEXT("Kate Barker"), TEXT("Mrs. Barker"), TEXT("Mrs. Barker"), true }, { TEXT("st_clair"), TEXT("Stephanie St. Clair"), TEXT("Madame St. Clair"), TEXT("Stephanie"), true }
	};

	const FCrewName* NameOf(FName Id)
	{
		for (const FCrewName& Entry : CrewNames)
		{
			if (Id == Entry.Id)
			{
				return &Entry;
			}
		}
		return nullptr;
	}

	bool IsMark(TCHAR Letter)
	{
		return Letter == TEXT(',') || Letter == TEXT('.') || Letter == TEXT('!') || Letter == TEXT('?');
	}

	/** Nobody is spoken to: the name goes, with the comma that belongs to it. */
	FString DropOther(FString Text)
	{
		const FString Token = TEXT("{other}");
		for (int32 At = Text.Find(Token); At != INDEX_NONE; At = Text.Find(Token))
		{
			int32 From = At;
			int32 To = At + Token.Len();
			const bool bStarts = At == 0 || (At >= 2 && Text[At - 1] == TEXT(' ') && (Text[At - 2] == TEXT('.') || Text[At - 2] == TEXT('!') || Text[At - 2] == TEXT('?')));
			if (bStarts)
			{
				while (To < Text.Len() && (IsMark(Text[To]) || Text[To] == TEXT(':')))
				{
					++To;
				}
				while (To < Text.Len() && Text[To] == TEXT(' '))
				{
					++To;
				}
			}
			else if (To < Text.Len() && IsMark(Text[To]))
			{
				if (From > 0 && Text[From - 1] == TEXT(' '))
				{
					--From;
				}
				if (From > 0 && Text[From - 1] == TEXT(','))
				{
					--From;
				}
			}
			else if (To < Text.Len() && Text[To] == TEXT(' '))
			{
				++To;
			}
			Text = Text.Left(From) + Text.Mid(To);
			if (bStarts && From < Text.Len())
			{
				Text[From] = FChar::ToUpper(Text[From]);
			}
		}
		return Text.TrimStartAndEnd();
	}

	/** Me: the player who speaks, or none for anybody else. */
	FString Fill(FString Text, FName Me, FName Other, const TArray<FName>& Party)
	{
		if (!Text.Contains(TEXT("{")))
		{
			return Text;
		}
		const FCrewName* Mine = NameOf(Me);
		const FCrewName* Theirs = NameOf(Other);
		if (!Theirs)
		{
			Text = DropOther(Text);
		}
		const FCrewName* Spoken = Theirs ? Theirs : Mine;
		const FCrewName* Speaker = Mine ? Mine : Spoken;
		if (!Spoken || !Speaker)
		{
			return Text;
		}
		FString Crew;
		for (int32 Index = 0; Index < Party.Num(); ++Index)
		{
			const FCrewName* Entry = NameOf(Party[Index]);
			Crew += Index == 0 ? TEXT("") : Index == Party.Num() - 1 ? TEXT(" and ") : TEXT(", ");
			Crew += Entry ? FString(Entry->Full) : Party[Index].ToString();
		}
		Text.ReplaceInline(TEXT("{other}"), Spoken->Short);
		Text.ReplaceInline(TEXT("{name}"), Spoken->Formal);
		Text.ReplaceInline(TEXT("{full}"), Spoken->Full);
		Text.ReplaceInline(TEXT("{me}"), Speaker->Full);
		Text.ReplaceInline(TEXT("{crew}"), *Crew);
		// {sir|ma'am}
		int32 Open = Text.Find(TEXT("{"));
		while (Open != INDEX_NONE)
		{
			const int32 Bar = Text.Find(TEXT("|"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
			const int32 Close = Text.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
			if (Close == INDEX_NONE)
			{
				break;
			}
			if (Bar == INDEX_NONE || Bar > Close)
			{
				Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Close);
				continue;
			}
			const FString Word = Speaker->bFemale ? Text.Mid(Bar + 1, Close - Bar - 1) : Text.Mid(Open + 1, Bar - Open - 1);
			Text = Text.Left(Open) + Word + Text.Mid(Close + 1);
			Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
		}
		return Text;
	}

	/** What Speaker says: without the name when that is recorded in their voice, else with it. */
	FString Choose(const FString& Text, FName Speaker, FName Me, FName Other, const TArray<FName>& Party)
	{
		if (Text.Contains(TEXT("{other}")) || Text.Contains(TEXT("{full}")))
		{
			const FString Plain = BCMissionCrew::DropNames(Text);
			if (BCVoiceLines::Find(Plain, Speaker))
			{
				return Plain;
			}
		}
		return Fill(Text, Me, Other, Party);
	}
}

FString BCMissionCrew::DropNames(const FString& Text)
{
	return DropOther(Text.Replace(TEXT(" \"{full}.\""), TEXT("")));
}

bool BCMissionCrew::IsPair(const TArray<FName>& Party)
{
	return Party.Num() == 2 && Party.Contains(FName(TEXT("clyde"))) && Party.Contains(FName(TEXT("bonnie")));
}

bool BCMissionCrew::Resolve(FBCLineDef& Line, const TArray<FName>& Party, FBCCrewMemory& Memory, TFunctionRef<bool(FName)> IsHere)
{
	const FName Who = Line.Speaker;
	const auto Has = [&Party](FName Id) { return Party.Contains(Id); };
	const auto Talks = [&Memory](FName Id)
	{
		++Memory.Count.FindOrAdd(Id);
		if (Memory.Last != Id)
		{
			Memory.Before = Memory.Last;
		}
		Memory.Last = Id;
	};
	if (Party.IsEmpty())
	{
		return true;
	}
	if (IsPair(Party))
	{
		if (Has(Who))
		{
			Talks(Who);
		}
		return true;
	}
	if (Line.IfParty > Party.Num() || (!Line.IfCast.IsNone() && !Has(Line.IfCast)) || (!Line.UnlessCast.IsNone() && Has(Line.UnlessCast)))
	{
		return false;
	}

	const auto Rank = [&](const TArray<FName>& Of)
	{
		FName Best;
		for (const FName Id : Of)
		{
			if (Best.IsNone())
			{
				Best = Id;
				continue;
			}
			// Not the one who spoke last, then the quietest, then the one it was written for, then whoever joined first.
			const int32 Last = (Id == Memory.Last ? 1 : 0) - (Best == Memory.Last ? 1 : 0);
			const int32 Said = Memory.Count.FindRef(Id) - Memory.Count.FindRef(Best);
			const int32 Written = (Best == Who ? 1 : 0) - (Id == Who ? 1 : 0);
			const int32 Joined = Party.IndexOfByKey(Id) - Party.IndexOfByKey(Best);
			if (Last != 0 ? Last < 0 : Said != 0 ? Said < 0 : Written != 0 ? Written < 0 : Joined < 0)
			{
				Best = Id;
			}
		}
		return Best;
	};
	const auto Words = [&Line](FName Id)
	{
		const FString* Own = Line.Own.Find(Id);
		return Own ? *Own : Line.Any.IsEmpty() ? Line.Text : Line.Any;
	};

	if (NameOf(Who) && (Has(Who) || !IsHere(Who)))
	{
		TArray<FName> Own = Party.FilterByPredicate([&](FName Id) { return Id == Who || Line.Own.Contains(Id); });
		FName Id;
		if (!Line.As.IsNone())
		{
			if (const FName* Holder = Memory.Parts.Find(Line.As))
			{
				Id = *Holder;
			}
			else
			{
				const TArray<FName>& All = Own.IsEmpty() ? Party : Own;
				const TArray<FName> Free = All.FilterByPredicate([&Memory](FName One) { return Memory.Parts.FindKey(One) == nullptr; });
				Id = Has(Who) ? Who : Rank(Free.IsEmpty() ? All : Free);
				Memory.Parts.Add(Line.As, Id);
			}
			if (Id != Who && !Line.Own.Contains(Id) && !Line.bAny)
			{
				return false;
			}
		}
		else
		{
			Id = !Own.IsEmpty() ? Rank(Own) : Line.bAny ? Rank(Party) : FName();
			if (!Id.IsNone() && Id == Memory.Last && Id != Who && Memory.For != Who && Line.bAny && Party.Num() > 1)
			{
				Id = Rank(Party);
			}
		}
		if (Id.IsNone())
		{
			return false;
		}
		Memory.For = Who;
		FName To;
		TArray<FName> Order = { Memory.Last, Memory.Before };
		Order.Append(Party);
		for (const FName One : Order)
		{
			if (!One.IsNone() && One != Id && Has(One))
			{
				To = One;
				break;
			}
		}
		Line.Text = Choose(Line.Own.Contains(Id) || Id != Who ? Words(Id) : Line.Text, Id, Id, To, Party);
		Line.Speaker = Id;
		Talks(Id);
		return true;
	}

	// Somebody else speaks to one of us.
	const FName Part = Line.As.IsNone() ? FName() : Memory.Parts.FindRef(Line.As);
	FName To = !Part.IsNone() ? Part : Has(Memory.Last) ? Memory.Last : Party[0];
	if (Part.IsNone() && !Line.Own.Contains(To))
	{
		if (const FName* Other = Party.FindByPredicate([&Line](FName Id) { return Line.Own.Contains(Id); }))
		{
			To = *Other;
		}
	}
	Line.Text = Choose(Words(To), Who, NAME_None, To, Party);
	return true;
}
