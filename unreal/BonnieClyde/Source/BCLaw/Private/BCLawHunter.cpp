#include "BCLawHunter.h"

#include "BCTestMap.h"
#include "BCGameFramework.h"

#include "BCDataSubsystem.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawMan.h"
#include "BCLawRoadNet.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCLegendInterface.h"

namespace BCLawHamer
{
	static const FName Desk(TEXT("hamer"));
	static const FName Parts[] = { FName(TEXT("0")), FName(TEXT("1")), FName(TEXT("2")), FName(TEXT("3")) };

	/** Numbers of src/content/legend/rules.js, "hamer". The simulation runs on those: change both. */
	constexpr float Forget = 0.88f;
	constexpr float PerDay = 0.995f;
	constexpr float Unknown = 0.35f;
	constexpr float Spotted = 0.5f;
	constexpr float Letter = 0.6f;
	constexpr float Liars = 0.4f;
	constexpr float Talkers = 0.6f;
	constexpr float Evidence = 2.5f;
	constexpr float Enough = 0.45f;
	constexpr double Rest = 7.0;
	constexpr double Home = 14.0;
	constexpr double Days = 3.0;
	constexpr float Fooled = 0.7f;
	constexpr float Sprung = 0.4f;
	constexpr float Idle = 0.9f;

	static int32 PartOf(double Day)
	{
		const double Hour = (Day - FMath::FloorToDouble(Day)) * 24.0;
		return FMath::Clamp(FMath::FloorToInt32(FMath::Fmod(Hour + 19.0, 24.0) / 6.0), 0, 3);
	}

	static double Metres(const FVector& A, const FVector& B)
	{
		return FVector::Dist2D(A, B) / 100.0;
	}

	/** Hamer is real; the men beside him have invented names. */
	static TArray<FString> Names(int32 Count, bool bHamer)
	{
		static const TCHAR* Others[] = { TEXT("Silas Maddern"), TEXT("Bert Aldous"), TEXT("Ned Hanlon"), TEXT("Deputy Jorgens"), TEXT("Pat Oakley") };
		TArray<FString> Out;
		if (bHamer)
		{
			Out.Add(TEXT("Frank Hamer"));
		}
		for (int32 Index = 0; Out.Num() < Count && Index < UE_ARRAY_COUNT(Others); ++Index)
		{
			Out.Add(Others[Index]);
		}
		return Out;
	}
}

void FBCLawHunter::StartUp(UBCDataSubsystem& Data)
{
	static const TSet<FName> Types = { "safehouse", "house", "camp", "motel", "hotel", "speakeasy" };
	for (const TPair<FName, FBCLocation>& Pair : Data.GetLocations())
	{
		if (Pair.Value.Radius > 0.f)
		{
			TownPlaces.Add(Pair.Key, Pair.Value.Position);
		}
		else if (Types.Contains(Pair.Value.Type))
		{
			FHaunt& Haunt = Haunts.AddDefaulted_GetRef();
			Haunt.Id = Pair.Key;
			Haunt.Type = Pair.Value.Type;
			Haunt.Location = Pair.Value.Position;
		}
	}
	if (GetDefault<UBCLawSettings>()->bHunterFromStart)
	{
		Begin();
	}
}

int32 FBCLawHunter::SquareOf(const FVector& Where)
{
	return FMath::FloorToInt32(Where.X / 20000.0) * 1000 + FMath::FloorToInt32(Where.Y / 20000.0);
}

bool FBCLawHunter::TopPlace(const FHabits& Habits, FName& OutPlace, float& OutCount)
{
	OutPlace = NAME_None;
	OutCount = 0.f;
	for (const TPair<FName, FHabit>& Pair : Habits.Places)
	{
		if (Pair.Value.Count > OutCount)
		{
			OutCount = Pair.Value.Count;
			OutPlace = Pair.Key;
		}
	}
	return !OutPlace.IsNone();
}

float FBCLawHunter::Pattern(const FHabits& Habits) const
{
	FName Place;
	float Top = 0.f;
	TopPlace(Habits, Place, Top);
	float Sum = 0.f;
	for (const TPair<FName, FHabit>& Pair : Habits.Places)
	{
		Sum += Pair.Value.Count;
	}
	float Road = 0.f;
	for (const TPair<int32, float>& Pair : Habits.Roads)
	{
		Road = FMath::Max(Road, Pair.Value);
	}
	const float Bed = FMath::Clamp(Top / 6.f, 0.f, 1.f) * (Sum > 0.f ? Top / Sum : 0.f);
	const float When = FMath::Sqrt(SureOf(Habits.Towns, 0.2f) * SureOf(Habits.Parts, 0.25f));
	return FMath::Max(Bed, When) * 0.7f + FMath::Clamp(Road / 12.f, 0.f, 1.f) * 0.3f;
}

FBCOutlaw* FBCLawHunter::Quarry() const
{
	// Whoever is easiest to read among those worth reading. Players with clean hands are never his business.
	FBCOutlaw* Best = nullptr;
	float BestScore = 0.f;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		if (!Outlaw.bPlayer || Outlaw.IsAway() || !Outlaw.Pawn.IsValid() || Outlaw.Custody != EBCCustody::Free || !Files.Contains(Outlaw.Id))
		{
			continue;
		}
		const FHabits* Habits = Files.Find(Outlaw.Id);
		const float Score = 0.1f + (Habits ? Pattern(*Habits) : 0.f) + Outlaw.Federal / 200.f + FMath::Min(0.5f, Outlaw.Bounty / 4000.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = &Outlaw;
		}
	}
	return Best;
}

// ---- The file

bool FBCLawHunter::ShouldStart() const
{
	// Hired in February 1934, sooner if they force the matter. In the small game it is May 1933, and nobody has heard of him.
	if (BCTestMap::IsLeftOut(Law.GetWorld(), TEXT("hamer")))
	{
		return false;
	}
	const ABCGameState* Calendar = Law.GetWorld() ? Law.GetWorld()->GetGameState<ABCGameState>() : nullptr;
	if (Calendar && Calendar->GetDateDay() >= 700)
	{
		return true;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Value->Federal >= 60.f && Pair.Value->OfficersKilled >= 2)
		{
			return true;
		}
	}
	return false;
}

void FBCLawHunter::Begin()
{
	if (!bOn)
	{
		bOn = true;
		NextMoveDay = Law.Day() + 0.35;
		float Head = 0.f;
		for (const TPair<FName, FHabits>& Pair : Files)
		{
			Head = FMath::Max(Head, Pattern(Pair.Value));
		}
		Closeness = FMath::Max(Closeness, 5.f + Head * 20.f);
		Restage();
	}
}

void FBCLawHunter::Add(float Amount)
{
	if (bOn)
	{
		Closeness = FMath::Clamp(Closeness + Amount, 0.f, 100.f);
		Restage();
	}
}

void FBCLawHunter::Restage()
{
	const int32 New = !bOn ? 0 : Closeness >= 90.f ? 5 : Closeness >= 70.f ? 4 : Closeness >= 45.f ? 3 : Closeness >= 20.f ? 2 : 1;
	if (New == Stage)
	{
		return;
	}
	if (New > Stage && New == 1)
	{
		// That much was in the papers. How close he is stands in his notebook, and nowhere else.
		Law.Say(FString(), TEXT("Texas has hired Frank Hamer, who used to be a Texas Ranger, to find you. He learns where you sleep and which roads you take."));
	}
	Stage = New;
	Law.Raise(TEXT("BC.Event.Law.Hunter"), nullptr, nullptr, FVector::ZeroVector, GetExpectedPlace(), static_cast<float>(Stage));
}

FName FBCLawHunter::GetExpectedPlace() const
{
	// Players know it only while they remember what they read.
	const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	if (Word && (Word->GetDesk().Node != BCLawHamer::Desk || Law.Day() * 24.0 - Word->GetDesk().Hours > 72.0))
	{
		return NAME_None;
	}
	const FBCOutlaw* Target = Stage >= 3 ? Quarry() : nullptr;
	const FHabits* Habits = Target ? Files.Find(Target->Id) : nullptr;
	FName Place;
	float Count = 0.f;
	return Habits && TopPlace(*Habits, Place, Count) && Count >= 2.f ? Place : FName();
}

void FBCLawHunter::NoteCrime(const FBCOutlaw& Outlaw, const FBCCrimeSpec& Crime)
{
	// With the word, a crime counts when he reads of it: Weigh.
	if (Crime.Bounty > 0 && !IBCWordInterface::Get(Law.GetWorld()))
	{
		Add(Crime.Floor >= 1.6f ? 1.5f : 0.6f);
	}
}

void FBCLawHunter::NoteCrossing(const FBCOutlaw& Outlaw)
{
	Add(-2.5f);
}

void FBCLawHunter::NoteEscape(const FBCOutlaw& Outlaw)
{
	if (bOn && bMetThem)
	{
		// They slipped him. He starts again from the last good clue.
		bMetThem = false;
		if (Wait.bOn)
		{
			Scale(Wait.Target, BCLawHamer::Sprung);
			Jot(TEXT("lost"), Wait.Town);
			Wait.bOn = false;
			NextMoveDay = Law.Day() + BCLawHamer::Rest;
			WriteNotebook();
		}
		Closeness *= 0.62f;
		Restage();
		NextMoveDay = FMath::Max(NextMoveDay, Law.Day() + 0.8);
	}
}

void FBCLawHunter::NoteSighting()
{
	bMetThem = true;
	if (Law.Now() > NextSighting)
	{
		NextSighting = Law.Now() + 60.0;
		Add(1.f);
	}
}

void FBCLawHunter::NoteHurt()
{
	if (WoundedUntilDay < Law.Day())
	{
		WoundedUntilDay = Law.Day() + 3.0;
		Law.Say(FString(), TEXT("Hamer is hit. He will be back."));
	}
}

void FBCLawHunter::Count(TMap<FName, float>& Tally, FName Key, float Weight, float Keep)
{
	// Every new entry makes the old ones a little older: he believes the last month, not the first.
	for (TPair<FName, float>& Pair : Tally)
	{
		Pair.Value *= FMath::Pow(Keep, FMath::Min(1.f, Weight));
	}
	if (!Key.IsNone())
	{
		Tally.FindOrAdd(Key) += Weight;
	}
}

FName FBCLawHunter::TopOf(const TMap<FName, float>& Tally)
{
	FName Best;
	float Most = 0.f;
	for (const TPair<FName, float>& Pair : Tally)
	{
		if (Pair.Value > Most)
		{
			Most = Pair.Value;
			Best = Pair.Key;
		}
	}
	return Best;
}

float FBCLawHunter::SureOf(const TMap<FName, float>& Tally, float Chance) const
{
	float Sum = 0.f;
	float Most = 0.f;
	for (const TPair<FName, float>& Pair : Tally)
	{
		Sum += Pair.Value;
		Most = FMath::Max(Most, Pair.Value);
	}
	return Sum > 0.f ? (1.f - FMath::Exp(-Sum / BCLawHamer::Evidence)) * FMath::Clamp((Most / Sum - Chance) / (1.f - Chance), 0.f, 1.f) : 0.f;
}

void FBCLawHunter::Scale(FName Id, float Share)
{
	if (FHabits* Habits = Files.Find(Id))
	{
		for (TMap<FName, float>* Tally : { &Habits->Towns, &Habits->Cars, &Habits->Parts })
		{
			for (TPair<FName, float>& Pair : *Tally)
			{
				Pair.Value *= Share;
			}
		}
		for (TPair<FName, FHabit>& Pair : Habits->Places)
		{
			Pair.Value.Count *= Share;
		}
	}
}

void FBCLawHunter::ReadFiles()
{
	IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	const double Today = Law.Day();
	if (!bOn || !Word || Today - LastRead < 0.3)
	{
		return;
	}
	const bool bFirst = LastRead < 0.0;
	LastRead = Today;
	if (bFirst)
	{
		// Before he starts he drives round and reads everything there is.
		for (const TPair<FName, FVector>& Town : TownPlaces)
		{
			Word->CopyFile(Word->OfficeAt(Town.Value), BCLawHamer::Desk);
		}
	}
	else
	{
		// Dallas keeps the main file; the rest he reads where he happens to sleep.
		const FVector* Dallas = TownPlaces.Find(TEXT("dallas"));
		const FHaunt* Room = Haunts.FindByPredicate([this](const FHaunt& Entry) { return Entry.Id == Lodging; });
		if (Dallas)
		{
			Word->CopyFile(Word->OfficeAt(*Dallas), BCLawHamer::Desk);
		}
		if (Room)
		{
			Word->CopyFile(Word->OfficeAt(Room->Location), BCLawHamer::Desk);
		}
	}
	TArray<FBCWordNote> File;
	Word->GetFile(BCLawHamer::Desk, File);
	File.Sort([](const FBCWordNote& A, const FBCWordNote& B) { return A.Hours < B.Hours; });
	TSet<int32> Still;
	for (const FBCWordNote& Note : File)
	{
		Still.Add(Note.Id);
		if (!Read.Contains(Note.Id))
		{
			Weigh(Note);
		}
	}
	Read = Still;
	WriteNotebook();
}

void FBCLawHunter::Weigh(const FBCWordNote& Note)
{
	if (Note.bExposed || Note.Kind == EBCWordKind::Gap || Note.Kind == EBCWordKind::Photograph || Note.Kind == EBCWordKind::Prints)
	{
		return;
	}
	const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	const IBCLegendInterface* Legend = IBCLegendInterface::Get(Law.GetWorld());
	const FVector Where = Note.Position;
	const bool bNamed = Note.Names.Num() > 0;
	// Work without a name goes into a file of its own, the careful one. Its habits are somebody's habits all the same.
	for (const FName Who : bNamed ? Note.Names : Note.Truth)
	{
		if (!bNamed && Note.Stars < 1.f)
		{
			continue;
		}
		float Weight = !bNamed ? BCLawHamer::Unknown : Note.Crime == TEXT("letter") ? BCLawHamer::Letter : Note.Kind == EBCWordKind::Report ? 1.f : BCLawHamer::Spotted;
		Weight *= Note.Trust / 100.f;
		if (Legend)
		{
			// The famous are reported by everybody. About heroes he is lied to.
			const FBCLegendStanding Known = Legend->GetReputation(Who);
			Weight *= (BCLawHamer::Talkers + 0.8f * Known.Name / 100.f) * (1.f - BCLawHamer::Liars * FMath::Max(0.f, Known.Heart / 100.f));
		}
		FHabits& Habits = Files.FindOrAdd(Who);
		const FName Town = Word ? Word->TownAt(Where) : NAME_None;
		if (Note.Kind != EBCWordKind::Question && Note.Kind != EBCWordKind::Statement)
		{
			Count(Habits.Towns, Town, Weight, BCLawHamer::Forget);
			Count(Habits.Parts, BCLawHamer::Parts[BCLawHamer::PartOf(Note.Hours / 24.0)], Weight, BCLawHamer::Forget);
			if (!Note.Look.CarModel.IsNone())
			{
				Count(Habits.Cars, Note.Look.CarModel, Weight, BCLawHamer::Forget);
			}
			float& Square = Habits.Roads.FindOrAdd(SquareOf(Where));
			Square = FMath::Min(20.f, Square + 1.5f * Weight);
		}
		for (const FHaunt& Haunt : Haunts)
		{
			if (Haunt.Id == Note.Place || BCLawHamer::Metres(Haunt.Location, Where) < 90.0)
			{
				FHabit& Habit = Habits.Places.FindOrAdd(Haunt.Id);
				Habit.Count = FMath::Min(20.f, Habit.Count + (Note.Kind == EBCWordKind::Question || Note.Kind == EBCWordKind::Statement ? 2.f : 1.f));
				Habit.LastDay = Note.Hours / 24.0;
				break;
			}
		}
		if (Wait.bOn && Who == Wait.Target && Note.Hours / 24.0 >= Wait.From && Town != Wait.Town)
		{
			Wait.bElsewhere = true;
		}
		Add(!bNamed ? 0.2f : Note.Stars >= 2.f ? 1.5f : 0.6f);
	}
}

const FBCLawHunter::FHaunt* FBCLawHunter::SpotOf(const FWait& Plan, const FHabits& Habits) const
{
	const FVector* Middle = TownPlaces.Find(Plan.Town);
	if (!Middle)
	{
		return nullptr;
	}
	FName Bed;
	float Nights = 0.f;
	TopPlace(Habits, Bed, Nights);
	const FHaunt* Best = nullptr;
	for (const FHaunt& Haunt : Haunts)
	{
		const double Away = BCLawHamer::Metres(Haunt.Location, *Middle);
		if (Haunt.Id == Bed && Away < 900.0)
		{
			return &Haunt;
		}
		if (!Best || Away < BCLawHamer::Metres(Best->Location, *Middle))
		{
			Best = &Haunt;
		}
	}
	return Best;
}

void FBCLawHunter::SitDown()
{
	const double Today = Law.Day();
	if (!bOn || Wait.bOn || Stage < 1 || Today < NextMoveDay || Today < WoundedUntilDay)
	{
		return;
	}
	FName Target;
	float Best = 0.f;
	for (const TPair<FName, FHabits>& Pair : Files)
	{
		const FBCOutlaw* Outlaw = Law.FindOutlaw(Pair.Key);
		const float Sure = 0.01f + FMath::Sqrt(SureOf(Pair.Value.Towns, 0.2f) * SureOf(Pair.Value.Parts, 0.25f));
		if (Outlaw && Outlaw->bPlayer && Pair.Value.Towns.Num() > 0 && Sure > Best)
		{
			Best = Sure;
			Target = Pair.Key;
		}
	}
	const bool bHome = Today - LastHome >= BCLawHamer::Home;
	const FHabits* Habits = Files.Find(Target);
	if (!Habits || (Best < BCLawHamer::Enough && !bHome))
	{
		return;
	}
	Wait = FWait();
	Wait.bOn = true;
	Wait.Target = Target;
	Wait.Town = TopOf(Habits->Towns);
	Wait.Part = FMath::Clamp(FCString::Atoi(*TopOf(Habits->Parts).ToString()), 0, 3);
	Wait.From = Today;
	Wait.To = Today + BCLawHamer::Days;
	Wait.bHome = Best < BCLawHamer::Enough;
	LastHome = Today;
	// A room near by, but never the one he watches.
	const FHaunt* Spot = SpotOf(Wait, *Habits);
	const FVector* Middle = TownPlaces.Find(Wait.Town);
	const FHaunt* Room = nullptr;
	for (const FHaunt& Haunt : Haunts)
	{
		const bool bRoom = Haunt.Type == TEXT("hotel") || Haunt.Type == TEXT("motel") || Haunt.Type == TEXT("camp");
		if (Middle && bRoom && &Haunt != Spot && (!Room || BCLawHamer::Metres(Haunt.Location, *Middle) < BCLawHamer::Metres(Room->Location, *Middle)))
		{
			Room = &Haunt;
		}
	}
	Lodging = Room ? Room->Id : NAME_None;
	Jot(Wait.bHome ? TEXT("home") : TEXT("wait"), Wait.Town, Wait.Part);
	WriteNotebook();
}

void FBCLawHunter::GetUp()
{
	if (!Wait.bOn || Law.Day() < Wait.To || WatchUnit != 0 || AmbushUnit != 0 || RaidUnits.Num() > 0)
	{
		return;
	}
	if (Wait.bElsewhere)
	{
		// They struck somewhere else while he sat here. He holds it against his own arithmetic.
		Scale(Wait.Target, BCLawHamer::Fooled);
		Add(-8.f);
		Jot(TEXT("fooled"), Wait.Town);
	}
	else
	{
		Scale(Wait.Target, BCLawHamer::Idle);
	}
	Wait.bOn = false;
	NextMoveDay = Law.Day() + BCLawHamer::Rest;
	WriteNotebook();
}

void FBCLawHunter::Jot(const TCHAR* Topic, FName About, int32 Part)
{
	FBCWordLine Line;
	Line.Topic = Topic;
	Line.About = About;
	Line.Part = static_cast<uint8>(FMath::Clamp(Part, 0, 3));
	Line.Hours = static_cast<float>(FMath::RoundToDouble(Law.Day() * 24.0));
	Pages.Insert(Line, 0);
	Pages.SetNum(FMath::Min(Pages.Num(), 4));
}

void FBCLawHunter::WriteNotebook()
{
	IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	if (!Word)
	{
		return;
	}
	TArray<FBCWordLine> Lines = Pages;
	const auto Put = [this, &Lines](const TCHAR* Topic, FName About, int32 Part = 0)
	{
		FBCWordLine Line;
		Line.Topic = Topic;
		Line.About = About;
		Line.Part = static_cast<uint8>(FMath::Clamp(Part, 0, 3));
		Line.Hours = static_cast<float>(FMath::RoundToDouble(Law.Day() * 24.0));
		Lines.Add(Line);
	};
	FName Subject = Wait.bOn ? Wait.Target : NAME_None;
	const FBCOutlaw* Easiest = Subject.IsNone() ? Quarry() : nullptr;
	Subject = Easiest ? Easiest->Id : Subject;
	if (const FHabits* Habits = Files.Find(Subject))
	{
		// Only what he is fairly sure of. That is also the list of what to change.
		if (SureOf(Habits->Towns, 0.2f) > 0.3f)
		{
			Put(TEXT("town"), TopOf(Habits->Towns));
		}
		if (SureOf(Habits->Parts, 0.25f) > 0.3f)
		{
			Put(TEXT("part"), NAME_None, FCString::Atoi(*TopOf(Habits->Parts).ToString()));
		}
		if (SureOf(Habits->Cars, 0.15f) > 0.3f)
		{
			Put(TEXT("car"), TopOf(Habits->Cars));
		}
		FName Bed;
		float Nights = 0.f;
		if (TopPlace(*Habits, Bed, Nights) && Nights >= 2.f)
		{
			Put(TEXT("bed"), Bed);
		}
		if (const IBCLegendInterface* Legend = IBCLegendInterface::Get(Law.GetWorld()))
		{
			const EBCLegendKind Kind = Legend->GetReputation(Subject).Kind;
			const TCHAR* Topic = Kind == EBCLegendKind::Hero ? TEXT("hero") : Kind == EBCLegendKind::Butcher ? TEXT("butcher") : Kind == EBCLegendKind::Famous ? TEXT("famous") : Kind == EBCLegendKind::Ghost ? TEXT("ghost") : nullptr;
			if (Topic)
			{
				Put(Topic, NAME_None);
			}
		}
	}
	if (Lines.IsEmpty())
	{
		Put(TEXT("blank"), NAME_None);
	}
	Word->SetNotebook(Lines, Lodging);
}

void FBCLawHunter::Daily()
{
	const double Today = Law.Day();
	if (LastDay < 0.0)
	{
		LastDay = Today;
	}
	const double Passed = Today - LastDay;
	if (Passed < 0.25)
	{
		return;
	}
	LastDay = Today;
	const float Fade = static_cast<float>(FMath::Pow(0.93, FMath::Min(Passed, 20.0)));
	for (TPair<FName, FHabits>& File : Files)
	{
		Scale(File.Key, FMath::Pow(BCLawHamer::PerDay, static_cast<float>(FMath::Min(Passed, 60.0))));
	}
	for (TPair<FName, FHabits>& File : Files)
	{
		for (auto It = File.Value.Places.CreateIterator(); It; ++It)
		{
			It.Value().Count *= Fade;
			if (It.Value().Count < 0.3f)
			{
				It.RemoveCurrent();
			}
		}
		for (auto It = File.Value.Roads.CreateIterator(); It; ++It)
		{
			It.Value() *= Fade;
			if (It.Value() < 0.3f)
			{
				It.RemoveCurrent();
			}
		}
	}
	if (const FBCOutlaw* Target = bOn ? Quarry() : nullptr)
	{
		const FHabits* Habits = Files.Find(Target->Id);
		Add(static_cast<float>(FMath::Min(Passed, 5.0)) * ((Habits ? Pattern(*Habits) : 0.f) * 9.f + Target->Federal * 0.02f - 1.2f));
	}
}

// ---- Moves

void FBCLawHunter::MoveMade(EMove Move, double RestDays)
{
	LastMove = Move;
	NextMoveDay = FMath::Max(NextMoveDay, Law.Day() + RestDays);
	CoolUntil = Law.Now() + 420.0;
}

void FBCLawHunter::PlanMove()
{
	if (!bOn || !Wait.bOn || Law.IsSuppressed() || Law.Now() < CoolUntil || Law.Day() < WoundedUntilDay || WatchUnit != 0 || AmbushUnit != 0 || RaidUnits.Num() > 0)
	{
		return;
	}
	for (const TSharedPtr<FBCLawUnit>& Unit : Law.Director().GetUnits())
	{
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			if (Man->bEssential && Man->Pawn.IsValid())
			{
				// There is only one Frank Hamer.
				return;
			}
		}
	}
	// He sits where he has decided to sit. The men and the car only have to exist when somebody comes near.
	FBCOutlaw* Target = Wait.bOn ? Law.FindOutlaw(Wait.Target) : nullptr;
	const FHabits* Habits = Target ? Files.Find(Target->Id) : nullptr;
	const FHaunt* Spot = Habits ? SpotOf(Wait, *Habits) : nullptr;
	const FVector* Middle = TownPlaces.Find(Wait.Town);
	if (!Target || !Spot || !Middle || !Target->bPlayer || Target->IsAway() || !Target->Pawn.IsValid() || Target->Custody != EBCCustody::Free || Target->Shown >= 1.f || BCLawHamer::PartOf(Law.Day()) != Wait.Part)
	{
		return;
	}
	const FVector Where = Target->Pawn->GetActorLocation();
	const double Away = BCLawHamer::Metres(Spot->Location, Where);
	const AActor* Car = UBCLawSubsystem::CarOf(*Target);
	if (Stage >= 3 && Car && BCLawHamer::Metres(*Middle, Where) < 1000.0 && Car->GetVelocity().Size2D() > 800.0 && Habits->Roads.FindRef(SquareOf(Where)) >= 1.5f && LastMove != EMove::Ambush && FMath::FRand() < 0.35f && StartAmbush(*Target))
	{
		return;
	}
	const FHabit* Bed = Habits->Places.Find(Spot->Id);
	if (Stage >= 4 && Bed && Bed->Count >= 3.f && Away < 60.0 && LastMove != EMove::Raid && StartRaid(Spot->Id, *Target))
	{
		return;
	}
	if (Away > 170.0 && Away < 1200.0)
	{
		StartStakeout(Spot->Id, *Target);
	}
}

bool FBCLawHunter::StartStakeout(FName Place, FBCOutlaw& Target)
{
	// A plain sedan near a place they favour.
	const FHaunt* Haunt = Haunts.FindByPredicate([Place](const FHaunt& Entry) { return Entry.Id == Place; });
	if (!Haunt)
	{
		return false;
	}
	FBCUnitOrder Order;
	Order.State = EBCUnitState::Stakeout;
	Order.Men = 2;
	Order.bHamer = Stage >= 4;
	Order.bDark = true;
	Order.Names = BCLawHamer::Names(2, Order.bHamer);
	FBCLawUnit* Unit = Law.Director().SpawnNear(EBCLawAgency::Hunter, Haunt->Location, 62.f, nullptr, &Order);
	if (!Unit)
	{
		return false;
	}
	Unit->bQuiet = true;
	Unit->Until = Law.Now() + 900.0;
	WatchUnit = Unit->Id;
	bWatchHinted = false;
	MoveMade(EMove::Stakeout, 0.9);
	return true;
}

bool FBCLawHunter::StartAmbush(FBCOutlaw& Target)
{
	// The stopped truck by the road they always take, and men in the brush.
	const AActor* Car = UBCLawSubsystem::CarOf(Target);
	FBCRoadHit Spot;
	if (!Car || !Law.Roads().Ahead(Car->GetActorLocation(), Car->GetVelocity(), 27000.f, Spot) || !Law.Witnesses().TownOf(Spot.Point, 0.f).IsNone() || !Law.FindGround(Spot.Point) || !Law.IsUnseen(Spot.Point, 150.f))
	{
		return false;
	}
	const FVector Forward = Spot.Direction;
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const double Side = FMath::RandBool() ? 1.0 : -1.0;
	FVector Brush = Spot.Point + Right * Side * (Spot.Width * 0.5 + 950.0);
	if (!Law.FindGround(Brush) || FMath::Abs(Brush.Z - Spot.Point.Z) > 400.0)
	{
		return false;
	}
	FBCUnitOrder Order;
	Order.Agency = EBCLawAgency::Hunter;
	Order.State = EBCUnitState::Script;
	Order.TargetId = Target.Id;
	Order.Men = 5;
	Order.bOnFoot = true;
	Order.bHamer = true;
	Order.bDark = true;
	Order.CarModel = TEXT("truck_flatbed");
	Order.Names = BCLawHamer::Names(5, true);
	Order.Location = Spot.Point + Forward * 400.0 - Right * Side * (Spot.Width * 0.5 - 100.0);
	Order.Yaw = static_cast<float>(Forward.Rotation().Yaw);
	FBCLawUnit* Unit = Law.Director().Spawn(Order);
	if (!Unit)
	{
		return false;
	}
	Unit->bQuiet = true;
	for (int32 Index = 0; Index < Unit->Men.Num(); ++Index)
	{
		FBCLawMan& Man = *Unit->Men[Index];
		FVector Place = Brush + Forward * ((Index - 2) * 420.0) + Right * Side * ((Index % 2) * 160.0);
		Law.FindGround(Place);
		if (APawn* Body = Man.Pawn.Get())
		{
			Body->TeleportTo(Place + FVector(0.0, 0.0, 95.0), (Spot.Point - Place).GetSafeNormal2D().Rotation());
		}
		Man.bLurking = true;
	}
	AmbushUnit = Unit->Id;
	AmbushPoint = Spot.Point;
	AmbushTarget = Target.Id;
	AmbushFor = 0.f;
	bAmbushHinted = false;
	MoveMade(EMove::Ambush, 2.2);
	return true;
}

void FBCLawHunter::SpringAmbush()
{
	FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
	FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
	AmbushUnit = 0;
	if (!Unit)
	{
		return;
	}
	Unit->State = EBCUnitState::Hold;
	Unit->Post = Law.Director().PlaceOf(*Unit);
	Unit->bSawTarget = true;
	Unit->bQuiet = false;
	for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
	{
		Man->bLurking = false;
	}
	if (Target)
	{
		Target->LastSeen = AmbushPoint;
		Target->bLethal = true;
		Target->DispatchAt = Law.Now() + 14.0;
		Law.SetPersonal(*Target, FMath::Max(4.f, Target->Personal));
		Law.RefreshNow();
		const FBCLawMan* First = Unit->Men.Num() > 0 ? Unit->Men[0].Get() : nullptr;
		if (Target->Pawn.IsValid() && BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint) < 90.0)
		{
			Law.Spot(*Target, First ? First->Pawn.Get() : nullptr);
		}
		if (First)
		{
			First->Say(TEXT("Now! Shoot!"));
		}
	}
	bMetThem = true;
}

bool FBCLawHunter::StartRaid(FName Place, FBCOutlaw& Target)
{
	// They come to the door before dawn, lamps out.
	const FHaunt* Haunt = Haunts.FindByPredicate([Place](const FHaunt& Entry) { return Entry.Id == Place; });
	if (!Haunt)
	{
		return false;
	}
	RaidUnits.Reset();
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FBCUnitOrder Order;
		Order.State = EBCUnitState::Script;
		Order.TargetId = Target.Id;
		Order.Men = Index == 0 ? 3 : 2;
		Order.bHamer = Index == 0;
		Order.bDark = true;
		Order.Names = BCLawHamer::Names(Order.Men, Order.bHamer);
		if (FBCLawUnit* Unit = Law.Director().SpawnNear(EBCLawAgency::Hunter, Haunt->Location, 190.f, nullptr, &Order))
		{
			Unit->bQuiet = true;
			Unit->Post = Haunt->Location;
			RaidUnits.Add(Unit->Id);
		}
	}
	if (RaidUnits.IsEmpty())
	{
		return false;
	}
	RaidPlace = Place;
	RaidTarget = Target.Id;
	RaidFor = 0.f;
	bRaidHinted = false;
	bRaidSprung = false;
	MoveMade(EMove::Raid, 2.5);
	return true;
}

void FBCLawHunter::NoteSleep(FBCOutlaw& Outlaw, FName LocationId)
{
	// Nobody has told him. He comes only when he has the place on paper already, and is sitting in that town.
	const FHabits* Habits = Files.Find(Outlaw.Id);
	const FHabit* Habit = Habits ? Habits->Places.Find(LocationId) : nullptr;
	const FHaunt* Spot = Habits && Wait.bOn && Wait.Target == Outlaw.Id ? SpotOf(Wait, *Habits) : nullptr;
	if (bOn && Habit && Spot && Spot->Id == LocationId && Stage >= 4 && Law.Day() >= WoundedUntilDay && Outlaw.Shown < 1.f && RaidUnits.IsEmpty() && !Law.IsSuppressed() && Habit->Count >= 3.f && FMath::FRand() < 0.25f + Closeness / 200.f)
	{
		StartRaid(LocationId, Outlaw);
	}
}

void FBCLawHunter::Tripped(FBCOutlaw& Outlaw, AActor& By, int32 UnitId)
{
	Outlaw.LastSeen = Outlaw.Pawn.IsValid() ? Outlaw.Pawn->GetActorLocation() : Outlaw.LastSeen;
	Outlaw.DispatchAt = Law.Now() + 9.0;
	Law.SetPersonal(Outlaw, FMath::Max(Outlaw.Personal, 3.2f));
	Law.RefreshNow();
	Law.Say(TEXT("Hamer"), TEXT("I can see them. Get ready."), Outlaw.Id);
	if (FBCLawUnit* Unit = Law.Director().FindUnit(UnitId))
	{
		if (Unit->State == EBCUnitState::Stakeout)
		{
			Unit->State = EBCUnitState::Chase;
			Unit->bQuiet = false;
		}
	}
	Law.Spot(Outlaw, &By);
	bMetThem = true;
	Add(4.f);
}

void FBCLawHunter::Hint(FName About, const TCHAR* First, const TCHAR* Second)
{
	Law.Say(FString(), FMath::RandBool() ? FString(First) : FString(Second), About);
}

void FBCLawHunter::Tick(float DeltaTime)
{
	if (!bOn && ShouldStart())
	{
		Begin();
	}
	ReadFiles();
	Daily();
	GetUp();
	SitDown();
	if ((PlanIn -= DeltaTime) <= 0.f)
	{
		PlanIn = 2.f;
		PlanMove();
	}

	if (WatchUnit != 0)
	{
		const FBCLawUnit* Unit = Law.Director().FindUnit(WatchUnit);
		if (!Unit || Unit->State != EBCUnitState::Stakeout || !FBCLawDirector::IsAlive(*Unit))
		{
			WatchUnit = 0;
		}
		else if (!bWatchHinted && Law.NearestPlayer(Law.Director().PlaceOf(*Unit)) < 115.f)
		{
			bWatchHinted = true;
			Hint(NAME_None, TEXT("Two men are sitting in that car. They're watching us."), TEXT("Don't slow down. That car has its lamps off, but there's somebody in it."));
		}
	}
	if (AmbushUnit != 0)
	{
		AmbushFor += DeltaTime;
		const FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
		const FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
		const double Away = Target && Target->Pawn.IsValid() ? BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint) : 1.0e9;
		if (!Unit)
		{
			AmbushUnit = 0;
		}
		else if (!bAmbushHinted && Away < 160.0)
		{
			// Always a warning, in time to brake.
			bAmbushHinted = true;
			Hint(AmbushTarget, TEXT("Why's that truck standing there? There's nobody near it. It may be a trap."), TEXT("Those birds flew up suddenly. I think somebody's hiding in the bushes."));
		}
		else if (Away > 420.0 || AmbushFor > 150.f)
		{
			if (Law.IsUnseen(AmbushPoint, 100.f))
			{
				Law.Director().Remove(*Law.Director().FindUnit(AmbushUnit));
				AmbushUnit = 0;
				Add(-3.f);
			}
		}
	}
}

void FBCLawHunter::Run(float DeltaTime)
{
	if (AmbushUnit != 0)
	{
		const FBCLawUnit* Unit = Law.Director().FindUnit(AmbushUnit);
		const FBCOutlaw* Target = Law.FindOutlaw(AmbushTarget);
		if (Unit && Target && Target->Pawn.IsValid())
		{
			bool bHurt = false;
			for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
			{
				bHurt |= !Man->IsActive() || Man->GetHealthShare() < 0.99f;
			}
			const double Away = BCLawHamer::Metres(Target->Pawn->GetActorLocation(), AmbushPoint);
			if (bHurt || Away < 30.0 || (Away < 60.0 && Law.Now() - Target->LastShot < 1.0))
			{
				SpringAmbush();
			}
		}
	}
	if (RaidUnits.IsEmpty())
	{
		return;
	}
	RaidFor += DeltaTime;
	if (!bRaidHinted && RaidFor > 4.f)
	{
		bRaidHinted = true;
		Hint(RaidTarget, TEXT("Listen. I can hear cars, but I can't see any lights."), TEXT("The dogs down the road are barking. I think somebody's coming."));
	}
	for (int32 Index = RaidUnits.Num() - 1; Index >= 0; --Index)
	{
		FBCLawUnit* Unit = Law.Director().FindUnit(RaidUnits[Index]);
		if (!Unit || Unit->State != EBCUnitState::Script)
		{
			RaidUnits.RemoveAt(Index);
			continue;
		}
		const AActor* Car = Unit->Car.Get();
		const bool bThere = !Car || BCLawHamer::Metres(Car->GetActorLocation(), Unit->Post) < 48.0;
		if (!bThere && RaidFor < 90.f)
		{
			Law.Director().DriveRoad(*Unit, Unit->Post, BCLawHamer::Metres(Car->GetActorLocation(), Unit->Post) > 120.0 ? 17.f : 9.f, DeltaTime, 40.f);
			continue;
		}
		if (Car)
		{
			Law.Director().DriveHalt(*Unit);
		}
		if (Car && Car->GetVelocity().Size2D() > 120.0)
		{
			continue;
		}
		Law.Director().GetOutOfCar(*Unit, false);
		Unit->State = EBCUnitState::Chase;
		Unit->bQuiet = false;
		RaidUnits.RemoveAt(Index);
		FBCOutlaw* Target = Law.FindOutlaw(RaidTarget);
		if (!bRaidSprung && Target && Target->Pawn.IsValid() && BCLawHamer::Metres(Target->Pawn->GetActorLocation(), Unit->Post) < 120.0)
		{
			bRaidSprung = true;
			bMetThem = true;
			Target->LastSeen = Target->Pawn->GetActorLocation();
			Target->DispatchAt = Law.Now() + 20.0;
			Law.SetPersonal(*Target, FMath::Max(Target->Personal, 3.4f));
			Law.RefreshNow();
			Law.Say(TEXT("Hamer"), TEXT("My men are all round the house. Nobody gets out."), RaidTarget);
		}
	}
}

// ---- Save

void FBCLawHunter::Save(FJsonObject& Root) const
{
	const TSharedRef<FJsonObject> Hunter = MakeShared<FJsonObject>();
	Hunter->SetBoolField(TEXT("on"), bOn);
	Hunter->SetNumberField(TEXT("closeness"), Closeness);
	Hunter->SetNumberField(TEXT("wounded"), WoundedUntilDay);
	Hunter->SetNumberField(TEXT("next"), NextMoveDay);
	Hunter->SetNumberField(TEXT("home"), LastHome);
	Hunter->SetNumberField(TEXT("readday"), LastRead);
	Hunter->SetStringField(TEXT("room"), Lodging.ToString());
	if (Wait.bOn)
	{
		Hunter->SetStringField(TEXT("wait"), FString::Printf(TEXT("%s %s %d %.2f %.2f %d"), *Wait.Target.ToString(), *Wait.Town.ToString(), Wait.Part, Wait.From, Wait.To, (Wait.bHome ? 1 : 0) + (Wait.bElsewhere ? 2 : 0)));
	}
	FString Seen;
	TArray<int32> Ids = Read.Array();
	Ids.Sort();
	for (const int32 Id : Ids)
	{
		Seen += (Seen.IsEmpty() ? TEXT("") : TEXT(" ")) + FString::FromInt(Id);
	}
	Hunter->SetStringField(TEXT("read"), Seen);
	FString Book;
	for (const FBCWordLine& Line : Pages)
	{
		Book += FString::Printf(TEXT("%s%s %s %d %.0f"), Book.IsEmpty() ? TEXT("") : TEXT(";"), *Line.Topic.ToString(), *Line.About.ToString(), static_cast<int32>(Line.Part), Line.Hours);
	}
	Hunter->SetStringField(TEXT("pages"), Book);
	const TSharedRef<FJsonObject> People = MakeShared<FJsonObject>();
	for (const TPair<FName, FHabits>& File : Files)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		const TSharedRef<FJsonObject> Places = MakeShared<FJsonObject>();
		for (const TPair<FName, FHabit>& Place : File.Value.Places)
		{
			Places->SetNumberField(Place.Key.ToString(), FMath::RoundToDouble(Place.Value.Count * 1000.0) / 1000.0);
		}
		const TSharedRef<FJsonObject> Roads = MakeShared<FJsonObject>();
		for (const TPair<int32, float>& Road : File.Value.Roads)
		{
			Roads->SetNumberField(FString::FromInt(Road.Key), FMath::RoundToDouble(Road.Value * 1000.0) / 1000.0);
		}
		Entry->SetObjectField(TEXT("places"), Places);
		const auto Tally = [&Entry](const TCHAR* Field, const TMap<FName, float>& Counts)
		{
			const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
			for (const TPair<FName, float>& Pair : Counts)
			{
				Json->SetNumberField(Pair.Key.ToString(), FMath::RoundToDouble(Pair.Value * 100.0) / 100.0);
			}
			Entry->SetObjectField(Field, Json);
		};
		Tally(TEXT("towns"), File.Value.Towns);
		Tally(TEXT("cars"), File.Value.Cars);
		Tally(TEXT("parts"), File.Value.Parts);
		Entry->SetObjectField(TEXT("roads"), Roads);
		People->SetObjectField(File.Key.ToString(), Entry);
	}
	Hunter->SetObjectField(TEXT("habits"), People);
	Root.SetObjectField(TEXT("hunter"), Hunter);
}

void FBCLawHunter::Load(const FJsonObject& Root)
{
	const TSharedPtr<FJsonObject>* Hunter = nullptr;
	if (!Root.TryGetObjectField(TEXT("hunter"), Hunter) || !Hunter)
	{
		return;
	}
	double Number = 0.0;
	bool bValue = false;
	Stage = 0;
	bOn = (*Hunter)->TryGetBoolField(TEXT("on"), bValue) && bValue;
	Closeness = (*Hunter)->TryGetNumberField(TEXT("closeness"), Number) ? static_cast<float>(FMath::Clamp(Number, 0.0, 100.0)) : 0.f;
	WoundedUntilDay = (*Hunter)->TryGetNumberField(TEXT("wounded"), Number) ? Number : 0.0;
	NextMoveDay = (*Hunter)->TryGetNumberField(TEXT("next"), Number) ? Number : 0.0;
	LastDay = Law.Day();
	Files.Reset();
	const TSharedPtr<FJsonObject>* People = nullptr;
	if ((*Hunter)->TryGetObjectField(TEXT("habits"), People) && People)
	{
		for (const auto& Person : (*People)->Values)
		{
			const TSharedPtr<FJsonObject> Entry = Person.Value.IsValid() ? Person.Value->AsObject() : nullptr;
			if (!Entry.IsValid())
			{
				continue;
			}
			FHabits& Habits = Files.FindOrAdd(FName(*Person.Key));
			const TSharedPtr<FJsonObject>* Places = nullptr;
			if (Entry->TryGetObjectField(TEXT("places"), Places) && Places)
			{
				for (const auto& Place : (*Places)->Values)
				{
					FHabit& Habit = Habits.Places.FindOrAdd(FName(*Place.Key));
					Habit.Count = static_cast<float>(Place.Value->AsNumber());
				}
			}
			const auto Tally = [&Entry](const TCHAR* Field, TMap<FName, float>& Counts)
			{
				const TSharedPtr<FJsonObject>* Json = nullptr;
				if (Entry->TryGetObjectField(Field, Json) && Json)
				{
					for (const auto& Pair : (*Json)->Values)
					{
						Counts.Add(FName(*FString(*Pair.Key)), static_cast<float>(Pair.Value->AsNumber()));
					}
				}
			};
			Tally(TEXT("towns"), Habits.Towns);
			Tally(TEXT("cars"), Habits.Cars);
			Tally(TEXT("parts"), Habits.Parts);
			const TSharedPtr<FJsonObject>* Roads = nullptr;
			if (Entry->TryGetObjectField(TEXT("roads"), Roads) && Roads)
			{
				for (const auto& Road : (*Roads)->Values)
				{
					Habits.Roads.Add(FCString::Atoi(*Road.Key), static_cast<float>(Road.Value->AsNumber()));
				}
			}
		}
	}
	LastHome = (*Hunter)->TryGetNumberField(TEXT("home"), Number) ? Number : -100.0;
	LastRead = (*Hunter)->TryGetNumberField(TEXT("readday"), Number) ? Number : -1.0;
	FString Text;
	Lodging = (*Hunter)->TryGetStringField(TEXT("room"), Text) && Text != TEXT("None") ? FName(*Text) : NAME_None;
	TArray<FString> Parts;
	Wait = FWait();
	if ((*Hunter)->TryGetStringField(TEXT("wait"), Text) && Text.ParseIntoArray(Parts, TEXT(" ")) == 6)
	{
		Wait.bOn = true;
		Wait.Target = FName(*Parts[0]);
		Wait.Town = FName(*Parts[1]);
		Wait.Part = FMath::Clamp(FCString::Atoi(*Parts[2]), 0, 3);
		Wait.From = FCString::Atod(*Parts[3]);
		Wait.To = FCString::Atod(*Parts[4]);
		Wait.bHome = (FCString::Atoi(*Parts[5]) & 1) != 0;
		Wait.bElsewhere = (FCString::Atoi(*Parts[5]) & 2) != 0;
	}
	Read.Reset();
	if ((*Hunter)->TryGetStringField(TEXT("read"), Text))
	{
		Text.ParseIntoArray(Parts, TEXT(" "));
		for (const FString& Id : Parts)
		{
			Read.Add(FCString::Atoi(*Id));
		}
	}
	Pages.Reset();
	if ((*Hunter)->TryGetStringField(TEXT("pages"), Text))
	{
		TArray<FString> Rows;
		Text.ParseIntoArray(Rows, TEXT(";"));
		for (const FString& Row : Rows)
		{
			if (Row.ParseIntoArray(Parts, TEXT(" ")) == 4)
			{
				FBCWordLine& Line = Pages.AddDefaulted_GetRef();
				Line.Topic = FName(*Parts[0]);
				Line.About = Parts[1] == TEXT("None") ? NAME_None : FName(*Parts[1]);
				Line.Part = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[2]), 0, 3));
				Line.Hours = FCString::Atof(*Parts[3]);
			}
		}
	}
	Restage();
	if (bOn)
	{
		// The book on his bed is not saved by itself.
		WriteNotebook();
	}
}
