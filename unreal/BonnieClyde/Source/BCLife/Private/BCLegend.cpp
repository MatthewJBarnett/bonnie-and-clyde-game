// Who people believe you are: stories that bend towards what is believed already, three numbers that nobody is shown, and the ways to do something about it.

#include "BCLegend.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLegendStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCRecordComponent.h"
#include "BCWord.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	const FName Gang(TEXT("gang"));
	const FName Killing(TEXT("killing"));

	/** The worst thing that can be seen comes last. */
	int32 Rank(FName Clue)
	{
		static const TCHAR* const Order[] = { TEXT("nothing"), TEXT("kind"), TEXT("voice"), TEXT("mask"), TEXT("coat"), TEXT("car"), TEXT("plate"), TEXT("face"), TEXT("name"), TEXT("dead") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Order); ++Index)
		{
			if (Clue == Order[Index])
			{
				return Index;
			}
		}
		return 0;
	}
}

float FBCLegend::Now() const { return Life.Now(); }

FName FBCLegend::KeyOf(EBCDeed Deed)
{
	switch (Deed)
	{
	case EBCDeed::Robbery: return TEXT("robbery");
	case EBCDeed::BankRobbery: return TEXT("bank_robbery");
	case EBCDeed::Mugging: return TEXT("mugging");
	case EBCDeed::Assault: return TEXT("assault");
	case EBCDeed::Murder: return TEXT("murder");
	case EBCDeed::OfficerKilled: return TEXT("officer_killed");
	case EBCDeed::Arson: return TEXT("arson");
	case EBCDeed::Explosion: return TEXT("explosion");
	case EBCDeed::RunOver: return TEXT("run_over");
	case EBCDeed::HostageTaken: return TEXT("hostage_taken");
	case EBCDeed::HostageFreed: return TEXT("hostage_freed");
	case EBCDeed::Kindness: return TEXT("kindness");
	case EBCDeed::Favour: return TEXT("favour");
	case EBCDeed::Escape: return TEXT("escape");
	case EBCDeed::Arrest: return TEXT("arrest");
	default: return NAME_None;
	}
}

FName FBCLegend::KeyOf(FName Crime)
{
	return Crime == TEXT("murder_cop") ? FName(TEXT("officer_killed")) : Crime == TEXT("hit_and_run") ? FName(TEXT("run_over")) : Crime == TEXT("mortgages_burned") ? FName(TEXT("kindness")) : Crime;
}

// ---------------------------------------------------------------- the numbers

float FBCLegend::Ceiling(const FPerson& Who) const
{
	return 100.f - Book.Rule(TEXT("deadCeiling")) * FMath::Min(static_cast<float>(Who.Dead), Book.Rule(TEXT("deadMost")));
}

void FBCLegend::Feel(FPerson& Who, float Weight) const
{
	Who.Heart += Weight > 0.f ? Weight * FMath::Clamp((Ceiling(Who) - Who.Heart) / 100.f, 0.f, 1.f) : Weight * FMath::Clamp((100.f + Who.Heart) / 100.f, 0.1f, 1.f);
	Who.Heart = FMath::Clamp(Who.Heart, -100.f, FMath::Max(Who.Heart, Ceiling(Who)));
}

EBCLegendKind FBCLegend::KindOf(const FPerson& Who) const
{
	const float Known = Book.Rule(TEXT("kinds.name"));
	return Who.Name >= Known && Who.Heart <= Book.Rule(TEXT("kinds.butcher")) ? EBCLegendKind::Butcher : Who.Name >= Known && Who.Heart >= Book.Rule(TEXT("kinds.hero")) ? EBCLegendKind::Hero
		: Who.Name >= Book.Rule(TEXT("kinds.famous")) ? EBCLegendKind::Famous : Who.Name < Known && Who.Quiet >= Book.Rule(TEXT("kinds.quiet")) ? EBCLegendKind::Ghost : EBCLegendKind::Nobody;
}

void FBCLegend::ShowFace(FName CastId, float Points)
{
	if (!CastId.IsNone() && Points > 0.f)
	{
		FPerson& Who = Person(CastId);
		Who.Face = FMath::Clamp(Who.Face + Points * (1.f - Who.Face / 110.f), 0.f, 100.f);
	}
}

void FBCLegend::SetPhotograph(FName CastId, bool bOut)
{
	if (CastId.IsNone())
	{
		return;
	}
	FPerson& Who = Person(CastId);
	Who.bPhoto = bOut;
	if (bOut)
	{
		Who.Face = FMath::Max(Who.Face, Book.Rule(TEXT("photoFace")));
	}
}

float FBCLegend::FaceOf(FName CastId) const
{
	const FPerson* Who = People.Find(CastId);
	return Who ? Who->Face : 0.f;
}

float FBCLegend::Prejudice(FName Town, FName CastId) const
{
	const FPerson* Who = People.Find(CastId);
	const FPerson* All = People.Find(Gang);
	if ((!Who && !All) || !Life.Word().TownKnows(Town, CastId))
	{
		return 0.f;
	}
	const float Own = Book.Rule(TEXT("own"), 0.5f);
	const float Heart = Own * (Who ? Who->Heart : 0.f) + (1.f - Own) * (All ? All->Heart : 0.f);
	const float Name = FMath::Max(Who ? Who->Name : 0.f, Own * (All ? All->Name : 0.f));
	return Book.Rule(TEXT("effect.prejudice")) * Heart / 100.f * FMath::Min(1.f, Name / 50.f);
}

float FBCLegend::HideBonus(FName CastId) const
{
	const FPerson* Who = People.Find(CastId);
	return Who && KindOf(*Who) == EBCLegendKind::Hero ? Book.Rule(TEXT("effect.hide")) : 0.f;
}

float FBCLegend::Greed(FName CastId) const
{
	const FPerson* Who = People.Find(CastId);
	return Who ? Book.Rule(TEXT("effect.greed")) * Who->Name / 100.f : 0.f;
}

// ---------------------------------------------------------------- stories

void FBCLegend::OnTownHears(const FBCWordNote& Note, FName Town, EBCWordChannel Channel)
{
	if (Note.Kind == EBCWordKind::Photograph)
	{
		if (Channel == EBCWordChannel::Paper)
		{
			for (const FName Name : Note.Names)
			{
				SetPhotograph(Name, true);
			}
		}
		return;
	}
	if (Note.Kind != EBCWordKind::Report || Note.bExposed)
	{
		return;
	}
	const int32 Key = Note.Deed > 0 ? Note.Deed : 1000000 + (Note.Parent > 0 ? Note.Parent : Note.Id);
	if (FTale* Old = FindTale(Key))
	{
		if (Old->Public.Names.IsEmpty() && !Old->Public.bRivals && Note.Names.Num() > 0)
		{
			Name(*Old, Note.Names);
		}
		else if (Old->Public.Names.IsEmpty() && !Old->Public.bRivals && Old->Public.Suspect.IsEmpty() && !Note.Suspect.IsEmpty())
		{
			Old->Public.Suspect = Note.Suspect;
			PublishIn = 0;
		}
		return;
	}
	const UBCRecordComponent* Record = Life.Record();
	const FBCDeedRecord* Deed = Record ? Record->FindDeed(Note.Deed) : nullptr;
	const FBCLegendBook::FDeedRule* Rule = Book.FindDeed(Deed ? KeyOf(Deed->Deed) : KeyOf(Note.Crime));
	if (!Rule || (Deed && !Deed->Mission.IsNone() && Deed->Deed == EBCDeed::Mission))
	{
		return;
	}
	FTale Tale;
	Tale.Key = Key;
	Tale.Public.Id = Key;
	Tale.Public.Group = Rule->Group;
	Tale.Public.Place = Deed ? Deed->Place : Note.Place;
	Tale.Public.Town = Town;
	Tale.Public.Hours = Deed ? Deed->Hours : Note.Hours;
	Tale.Size = Rule->Size;
	Tale.Warm = Rule->Warm;
	Tale.Doers = Deed ? Deed->Doers : Note.Truth;
	Tale.Cents = Deed ? FMath::Abs(Deed->Cents) : 0;
	Tale.Count = FMath::Clamp(Tale.Doers.Num(), 1, 6);
	// The minds of BCAI write into the same record. What they did is talked about, but it is nobody's of the crew.
	const int32 Before = Tale.Doers.Num();
	Tale.Doers.RemoveAll([this](FName Doer) { return !IsCrew(Doer); });
	Tale.Public.bOthers = Before > 0 && Tale.Doers.IsEmpty();
	Tale.Public.Suspect = Note.Suspect;
	Tale.bAlone = Tale.Doers.Num() == 1 && Life.GetPlayers().Num() > 1;
	if (Deed)
	{
		Tale.Dead = Deed->Dead.Num();
		if (Rule->Group == Killing)
		{
			Tale.Size *= 1.f + 0.25f * FMath::Max(0, Tale.Dead - 1);
			Tale.Public.Victim = Tale.Dead > 0 ? Deed->Dead[0] : FString(TEXT("a man"));
		}
		// What is most worth telling about how it was done.
		TArray<FName> Ways = Deed->How;
		if (const FName* Told = Hows.Find(Deed->Place))
		{
			Ways.AddUnique(*Told);
		}
		for (const TCHAR* Best : { TEXT("notes"), TEXT("wages"), TEXT("con"), TEXT("dark"), TEXT("door") })
		{
			if (Ways.Contains(FName(Best)))
			{
				Tale.Warm = FMath::Clamp(Tale.Warm + Book.Rule(*FString::Printf(TEXT("hows.%s"), Best)), -1.f, 1.f);
				Tale.Public.How = Tale.Public.How.IsNone() ? FName(Best) : Tale.Public.How;
			}
		}
		if (const int32* Claim = Claims.Find(Deed->Place))
		{
			// The banker's own figure is the first thing anybody hears.
			Tale.Cents = *Claim;
			Tale.bLie = true;
		}
	}
	Tale.Public.Told = Tale.Public.How;
	Tale.Public.Amount = Tale.Cents;
	Tale.Public.Count = static_cast<uint8>(Tale.Count);
	TArray<FName> Names = Note.Names;
	for (const FMark& Left : Marks)
	{
		if (Left.Place != Tale.Public.Place || FMath::Abs(Left.Hours - Tale.Public.Hours) > 4.f)
		{
			continue;
		}
		if (Left.What == TEXT("sign"))
		{
			Names.AddUnique(Left.CastId);
		}
		else if (Left.What == TEXT("told") && Rule->Group != Killing)
		{
			Tale.FixedTwist = 1;
			Tale.Warm = FMath::Min(1.f, Tale.Warm + 0.2f);
		}
		else if (Left.What == TEXT("rivals") && Names.IsEmpty() && Rule->Group != Killing)
		{
			// The first time it is a clue. The third time it is a habit.
			int32 Uses = -1;
			for (const FMark& Other : Marks)
			{
				Uses += Other.What == TEXT("rivals") && Left.Hours - Other.Hours < Book.Rule(TEXT("clue.days")) * 24.f ? 1 : 0;
			}
			if (FMath::FRand() < Book.Rule(*FString::Printf(TEXT("clue.works.%d"), FMath::Clamp(Uses, 0, 2))))
			{
				Tale.Public.bRivals = true;
			}
			else
			{
				Names.AddUnique(Left.CastId);
				Tale.FixedTwist = 2;
			}
		}
	}
	for (const FName Doer : Tale.Doers)
	{
		Person(Doer).Quiet += Names.IsEmpty() ? Tale.Size : 0.f;
	}
	Tales.Add(Tale);
	FTale& Made = Tales.Last();
	if (Names.Num() > 0)
	{
		Name(Made, Names);
	}
	Grow(Made);
	const int32 Most = static_cast<int32>(Book.Rule(TEXT("tales"), 24.f));
	while (Tales.Num() > Most)
	{
		// What is finished and what is small goes first.
		int32 Least = 0;
		for (int32 Index = 1; Index < Tales.Num(); ++Index)
		{
			const auto Value = [](const FTale& One) { return One.Size * 24.f + One.Public.Hours - (One.Public.Stage >= 4 ? 2000.f : 0.f); };
			Least = Value(Tales[Index]) < Value(Tales[Least]) ? Index : Least;
		}
		Tales.RemoveAt(Least);
	}
	PublishIn = 0;
}

void FBCLegend::Name(FTale& Tale, const TArray<FName>& Names)
{
	Tale.Public.Names = Names;
	// Whoever did it stands first, if they were seen at all.
	if (Tale.Doers.Num() > 0 && Names.Contains(Tale.Doers[0]))
	{
		Tale.Public.Names.Remove(Tale.Doers[0]);
		Tale.Public.Names.Insert(Tale.Doers[0], 0);
	}
	for (const FName Who : Names)
	{
		ShowFace(Who, Book.Rule(TEXT("face.named")));
		FPerson& Somebody = Person(Who);
		Somebody.Quiet = Tale.Doers.Contains(Who) ? FMath::Max(0.f, Somebody.Quiet - Tale.Size) : Somebody.Quiet;
		// The dead weigh on those who did it, and only on them. The others in the car were there, and that is another thing.
		if (Tale.Dead > 0 && Tale.Doers.Num() > 0 && Who == Tale.Doers[0])
		{
			Somebody.Dead += Tale.Dead;
		}
	}
	if (Tale.Dead > 0 && Names.Num() > 0)
	{
		Person(Gang).Dead += Tale.Dead;
	}
}

void FBCLegend::Grow(FTale& Tale)
{
	FBCLegendTale& Public = Tale.Public;
	const int32 Stage = Public.Stage;
	const bool bKilling = Public.Group == Killing;
	Public.Amount = Tale.Cents <= 0 ? 0 : FMath::RoundToInt32(Tale.Cents * Book.Rule(*FString::Printf(TEXT("amount.%d"), Stage), 1.f) / (Stage >= 2 ? 10000.f : 1.f)) * (Stage >= 2 ? 10000 : 1);
	Public.Amount = Stage >= 2 && Public.Amount == 0 ? Tale.Cents : Public.Amount;
	Public.Count = static_cast<uint8>(FMath::Clamp(Tale.Count + static_cast<int32>(Book.Rule(*FString::Printf(TEXT("more.%d"), Stage))), 1, 12));
	const FPerson* Teller = Public.Names.Num() > 0 ? People.Find(Public.Names[0]) : nullptr;
	const float Heart = Teller ? Teller->Heart : 0.f;
	if (Stage == 2 || Stage == 3)
	{
		const float Bend = Book.Rule(TEXT("bend"));
		const float Lean = FMath::Max(1.f, Book.Rule(TEXT("lean"), 160.f));
		const float Most = Book.Rule(TEXT("most"), 0.7f);
		const float KindShare = bKilling ? 0.f : FMath::Clamp(Bend + Heart / Lean + (Teller && Teller->VerseUntil > Now() ? Book.Rule(TEXT("letters.verseBend")) : 0.f), 0.f, Most);
		const float CruelShare = FMath::Clamp(Bend - Heart / Lean, 0.f, Most);
		const float Roll = FMath::FRand();
		Public.Twist = Tale.FixedTwist >= 0 ? static_cast<uint8>(Tale.FixedTwist) : Roll < KindShare ? 1 : Roll < KindShare + CruelShare ? 2 : 0;
		if (!Public.How.IsNone() && FMath::FRand() < Book.Rule(TEXT("wrong")))
		{
			// Away from home they have it the wrong way round.
			Public.Told = NAME_None;
		}
	}
	if (Public.Names.IsEmpty())
	{
		return;
	}
	const float Wrong = !Public.How.IsNone() && Public.Told.IsNone() ? Book.Rule(*FString::Printf(TEXT("hows.%s"), *Public.How.ToString())) : 0.f;
	float Warm = FMath::Clamp(Tale.Warm - Wrong + (Public.Twist == 1 ? 1.f : Public.Twist == 2 ? -1.f : 0.f) * Book.Rule(TEXT("turn")), -1.f, 1.f);
	Warm = bKilling ? FMath::Min(Warm, -0.5f) : Warm;
	const float Talk = Tale.Size * Book.Rule(*FString::Printf(TEXT("talk.%d"), Stage));
	const float Moved = Warm * Tale.Size * Book.Rule(*FString::Printf(TEXT("feel.%d"), Stage));
	const int32 Heads = Public.Names.Num();
	const float Share = (1.f + 0.6f * (Heads - 1)) / Heads;
	const auto Add = [&](FName Id, float HowMuch, float HowWarm)
	{
		FPerson& Who = Person(Id);
		Who.Name = FMath::Clamp(Who.Name + Talk * HowMuch * (1.f - Who.Name / 110.f), 0.f, 100.f);
		Who.MostName = FMath::Max(Who.MostName, Who.Name);
		Feel(Who, Moved * HowWarm);
		Who.Songs += Stage == 4 ? 1 : 0;
	};
	for (int32 Index = 0; Index < Heads; ++Index)
	{
		// Cruelty is remembered against the one who did it.
		Add(Public.Names[Index], Share, Moved < 0.f && Index > 0 ? Share * Book.Rule(TEXT("alone")) : Share);
		if (Stage == 1 && Person(Public.Names[Index]).Name >= 30.f)
		{
			ShowFace(Public.Names[Index], Book.Rule(Person(Public.Names[Index]).bPhoto ? TEXT("face.photoPrint") : TEXT("face.print")));
		}
	}
	Add(Gang, 1.f, Tale.bAlone && Moved < 0.f ? Book.Rule(TEXT("alone")) : 1.f);
}

void FBCLegend::Hourly()
{
	const float Time = Now();
	for (int32 Index = 0; Index < Tales.Num(); ++Index)
	{
		FTale& Tale = Tales[Index];
		while (Tale.Public.Stage < 4 && Time >= Tale.Public.Hours + Book.Rule(*FString::Printf(TEXT("stages.%d"), Tale.Public.Stage + 1), 1.0e6f))
		{
			if (Tale.Public.Stage == 3 && Tale.Size < Book.Rule(TEXT("songSize")))
			{
				break;
			}
			++Tale.Public.Stage;
			Grow(Tale);
		}
	}
	// Songs stay a good while longer than talk.
	Tales.RemoveAll([Time](const FTale& Tale) { return Time - Tale.Public.Hours > (Tale.Public.Stage >= 4 ? 4800.f : 900.f); });
	Marks.RemoveAll([this, Time](const FMark& Left) { return Time - Left.Hours > Book.Rule(TEXT("clue.days"), 60.f) * 24.f; });
	ReadTurns();
	Rivals();
	if (const FPerson* All = People.Find(Gang))
	{
		const EBCLegendKind Kind = KindOf(*All);
		SetFlag(TEXT("legend_hero"), Kind == EBCLegendKind::Hero);
		SetFlag(TEXT("legend_butcher"), Kind == EBCLegendKind::Butcher);
		SetFlag(TEXT("legend_famous"), Kind == EBCLegendKind::Famous || All->Name >= 60.f);
		SetFlag(TEXT("legend_ghost"), Kind == EBCLegendKind::Ghost);
		// They were the talk of four states, and now people have to think.
		SetFlag(TEXT("legend_fading"), All->MostName >= 45.f && All->Name < 25.f);
		SetFlag(TEXT("legend_no_face"), !People.FindRef(TEXT("clyde")).bPhoto && !People.FindRef(TEXT("bonnie")).bPhoto && FaceOf(TEXT("clyde")) < 35.f && FaceOf(TEXT("bonnie")) < 35.f);
	}
}

void FBCLegend::Fade(float Days)
{
	const auto Half = [this, Days](const TCHAR* Key, float Quicker = 1.f) { return FMath::Pow(0.5f, Days * Quicker / FMath::Max(1.f, Book.Rule(Key, 60.f))); };
	const float Time = Now();
	for (TPair<FName, FPerson>& Pair : People)
	{
		FPerson& Who = Pair.Value;
		const float NameFloor = Who.Songs > 0 ? FMath::Min(Book.Rule(TEXT("songFloor")), Who.Name) : 0.f;
		const float FaceFloor = Who.bPhoto ? FMath::Min(Book.Rule(TEXT("photoFloor")), Who.Face) : 0.f;
		Who.Name = FMath::Max(NameFloor, Who.Name * Half(TEXT("fade.name"), Who.FarewellUntil > Time ? Book.Rule(TEXT("letters.farewell"), 3.f) : 1.f));
		Who.Heart *= Half(TEXT("fade.heart"));
		Who.Face = FMath::Max(FaceFloor, Who.Face * Half(TEXT("fade.face")));
		Who.Quiet *= Half(TEXT("fade.quiet"));
	}
}

void FBCLegend::ReadTurns()
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(&Life);
	if (!Missions)
	{
		return;
	}
	for (const FBCLegendBook::FTurn& Turn : Book.GetTurns())
	{
		const FString Value = TurnsDone.Contains(Turn.Flag) ? FString() : Missions->GetFlag(Turn.Flag);
		if (Value.IsEmpty() || Value == TEXT("0") || Value == TEXT("false"))
		{
			continue;
		}
		TurnsDone.Add(Turn.Flag);
		if (!Turn.How.IsNone())
		{
			Hows.Add(Turn.Place, Turn.How);
			if (UBCRecordComponent* Record = Life.Record())
			{
				Record->WriteHow(Record->FindRecent(Turn.Place, NAME_None, 30.f), Turn.How);
			}
		}
		if (Turn.Claim > 0)
		{
			Claims.Add(Turn.Place, Turn.Claim);
			for (FTale& Tale : Tales)
			{
				if (Tale.Public.Place == Turn.Place && Now() - Tale.Public.Hours < 48.f)
				{
					Tale.Cents = Turn.Claim;
					Tale.bLie = true;
				}
			}
		}
		if (Turn.Photo >= 0)
		{
			for (const FName Who : Turn.Cast)
			{
				SetPhotograph(Who, Turn.Photo > 0);
			}
		}
	}
}

void FBCLegend::Rivals()
{
	const float Time = Now();
	if (NextRival < 0.f)
	{
		NextRival = Time + Book.Rule(TEXT("rivals.every"), 9.f) * 24.f;
	}
	if (Time < NextRival || Book.GetRivals().Num() == 0)
	{
		return;
	}
	NextRival = Time + Book.Rule(TEXT("rivals.every"), 9.f) * 24.f * FMath::FRandRange(0.6f, 1.4f);
	const FBCLegendBook::FRival& Job = Book.GetRivals()[FMath::RandHelper(Book.GetRivals().Num())];
	FTale Tale;
	Tale.Key = 2000000 + FMath::FloorToInt32(Time);
	Tale.Public.Id = Tale.Key;
	Tale.Public.Group = Job.Group;
	Tale.Public.Place = Job.Place;
	Tale.Public.Town = Life.Word().TownAt(Life.DoorOf(Job.Place));
	Tale.Public.Hours = Time;
	Tale.Public.bRivals = true;
	Tale.bFalse = true;
	Tale.Cents = Job.Cents;
	Tale.Count = 3;
	Tale.Size = Job.Group == TEXT("bank") ? 10.f : 4.f;
	Tale.Warm = Job.Group == TEXT("bank") ? 0.f : -0.4f;
	// Somebody with a loud name gets the blame. Only ever a member who is here, and never for anybody's death.
	FName Loudest;
	float Most = Book.Rule(TEXT("rivals.blameName"), 50.f);
	for (const FBCLifePlayer& Player : Life.GetPlayers())
	{
		const FPerson* Who = People.Find(Player.CastId);
		if (Who && Who->Name >= Most)
		{
			Most = Who->Name;
			Loudest = Player.CastId;
		}
	}
	Tales.Add(Tale);
	if (!Loudest.IsNone() && FMath::FRand() < Book.Rule(TEXT("rivals.blame")))
	{
		Tales.Last().Public.bRivals = false;
		Tales.Last().Public.Names = { Loudest };
	}
	Grow(Tales.Last());
}

void FBCLegend::OnMission(FName Mission, const TArray<FName>& Doers)
{
	UBCDataSubsystem* Files = UBCDataSubsystem::Get(&Life);
	const TSharedPtr<FJsonObject> Entry = Files ? Files->FindEntry(TEXT("missions"), Mission) : nullptr;
	const TSharedPtr<FJsonObject>* Rewards = nullptr;
	if (!Entry.IsValid() || !Entry->TryGetObjectField(TEXT("rewards"), Rewards))
	{
		return;
	}
	double Fame = 0.0;
	double Sympathy = 0.0;
	(*Rewards)->TryGetNumberField(TEXT("fame"), Fame);
	(*Rewards)->TryGetNumberField(TEXT("sympathy"), Sympathy);
	TArray<FName> Who = Doers;
	FString Kind;
	if (Entry->TryGetStringField(TEXT("kind"), Kind) && Kind == TEXT("story"))
	{
		// It is their story, whoever carries the bags.
		Who = { TEXT("clyde"), TEXT("bonnie") };
	}
	else
	{
		for (const FBCLifePlayer& Player : Life.GetPlayers())
		{
			Who.AddUnique(Player.CastId);
		}
	}
	Who.Add(Gang);
	for (const FName Id : Who)
	{
		FPerson& One = Person(Id);
		One.Name = FMath::Clamp(One.Name + static_cast<float>(Fame) * Book.Rule(TEXT("mission.name")) * (1.f - One.Name / 110.f), 0.f, 100.f);
		One.MostName = FMath::Max(One.MostName, One.Name);
		Feel(One, static_cast<float>(Sympathy) * Book.Rule(TEXT("mission.heart")));
	}
	PublishIn = 0;
}

// ---------------------------------------------------------------- the truth beside it

bool FBCLegend::IsCrew(FName Id) const
{
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(&Life);
	return !Files || Files->GetCastIds().Contains(Id);
}

void FBCLegend::Count()
{
	const UBCRecordComponent* Record = Life.Record();
	if (!Record)
	{
		return;
	}
	for (const FBCDeedRecord& Deed : Record->GetDeeds())
	{
		FCounted& Before = Counted.FindOrAdd(Deed.Id);
		const bool bNew = !Before.bSeen;
		const int32 More = Deed.Cents - Before.Cents;
		const int32 Killed = Deed.Dead.Num() - Before.Dead;
		TArray<FName> Who = Deed.Doers;
		Who.RemoveAll([this](FName Doer) { return !IsCrew(Doer); });
		if (bRecount || (!bNew && More == 0 && Killed <= 0) || (Deed.Doers.Num() > 0 && Who.IsEmpty()))
		{
			// After loading everything in the record has been counted already. And what others did is theirs.
			Before.Cents = Deed.Cents;
			Before.Dead = Deed.Dead.Num();
			Before.bSeen = true;
			continue;
		}
		const bool bRobbery = Deed.Deed == EBCDeed::Robbery || Deed.Deed == EBCDeed::BankRobbery || Deed.Deed == EBCDeed::Mugging;
		const bool bGift = Deed.Deed == EBCDeed::Kindness || Deed.Deed == EBCDeed::Favour;
		if (Who.Num() > 0)
		{
			Who.Add(Gang);
		}
		for (const FName Id : Who)
		{
			FBCLegendTruth& Truth = Person(Id).Truth;
			Truth.Robberies += bNew && bRobbery ? 1 : 0;
			Truth.TakenCents += bRobbery ? FMath::Max(0, More) : 0;
			Truth.GivenCents += bGift ? FMath::Max(0, More) : 0;
			Truth.Spared += bNew && Deed.Deed == EBCDeed::HostageFreed ? 1 : 0;
			Truth.Killed += Id == Gang || Id == Deed.Doers[0] ? FMath::Max(0, Killed) : 0;
		}
		for (int32 Index = Before.Dead; Who.Num() > 0 && Index < Deed.Dead.Num(); ++Index)
		{
			FBCLegendDead& Somebody = Dead.AddDefaulted_GetRef();
			Somebody.Name = Deed.Dead[Index];
			Somebody.Place = Deed.Place;
			Somebody.Day = FMath::FloorToInt32(Deed.Hours / 24.f);
		}
		// Everybody has this list, and it is sent as a whole. A widow who has her money is forgotten first.
		while (Dead.Num() > 60)
		{
			const int32 Paid = Dead.IndexOfByPredicate([](const FBCLegendDead& One) { return One.bSent; });
			Dead.RemoveAt(FMath::Max(0, Paid));
		}
		Before.Cents = Deed.Cents;
		Before.Dead = Deed.Dead.Num();
		Before.bSeen = true;
	}
	bRecount = false;
}

void FBCLegend::SetFlag(const TCHAR* Flag, bool bOn)
{
	const FName Id(Flag);
	const bool* Old = Flags.Find(Id);
	if (Old && *Old == bOn)
	{
		return;
	}
	if (IBCMissionsInterface* Missions = IBCMissionsInterface::Get(&Life))
	{
		Flags.Add(Id, bOn);
		Missions->SetFlag(Id, bOn ? TEXT("true") : TEXT("false"));
	}
}

// ---------------------------------------------------------------- letters and false clues

void FBCLegend::OnPoem(FName CastId, float Score)
{
	FPerson& Who = Person(CastId);
	Who.PoemScore = FMath::Clamp(Score, 0.f, 1.f);
	Who.PoemHours = Now();
}

void FBCLegend::LetterChoices(FName CastId, TArray<FBCLifeOption>& Out) const
{
	const FPerson Who = People.FindRef(CastId);
	const float Time = Now();
	const auto Add = [this, &Out](const TCHAR* What, const FString& About, bool bEnabled)
	{
		TArray<FString> Lines;
		Book.At(FString(TEXT("letter/")) + What, 0).ParseIntoArray(Lines, TEXT("\n"));
		FBCLifeOption& Option = Out.AddDefaulted_GetRef();
		Option.Id = FName(What);
		Option.Label = (Lines.Num() > 0 ? Lines[0] : FString(What)) + (About.IsEmpty() ? FString() : TEXT(" (") + About + TEXT(")"));
		Option.bEnabled = bEnabled;
	};
	FBCLifeOption& Leave = Out.AddDefaulted_GetRef();
	Leave.Id = TEXT("back");
	Leave.Label = TEXT("Put the pen away");
	const bool bMay = Time - Who.LastLetter >= Book.Rule(TEXT("letters.pause"), 72.f);
	if (!bMay)
	{
		// The last one has hardly been opened.
		return;
	}
	if (Who.PoemScore >= 0.f && Time - Who.PoemHours < 240.f)
	{
		Add(TEXT("verse"), FString(), true);
	}
	for (int32 Index = Tales.Num() - 1; Index >= 0; --Index)
	{
		const FBCLegendTale& Tale = Tales[Index].Public;
		if (Tale.Names.Contains(CastId) && Tale.Group != Killing && Tale.Stage < 4 && !Tale.Place.IsNone())
		{
			Add(TEXT("deny"), BCLife::PlaceName(&Life, Tale.Place), true);
			break;
		}
	}
	for (int32 Index = Tales.Num() - 1; Index >= 0; --Index)
	{
		const FTale& Tale = Tales[Index];
		if (Tale.Public.Names.IsEmpty() && Tale.Doers.Contains(CastId) && Time - Tale.Public.Hours < 240.f)
		{
			Add(TEXT("claim"), BCLife::PlaceName(&Life, Tale.Public.Place), true);
			break;
		}
	}
	const FBCLegendDead* Unsent = Dead.FindByPredicate([](const FBCLegendDead& One) { return !One.bSent; });
	const FBCLifePlayer* Player = Life.FindPlayerByCast(CastId);
	if (Unsent && Player)
	{
		Add(TEXT("widow"), Unsent->Name, Player->State->Money >= static_cast<int64>(Book.Rule(TEXT("letters.widowCents"), 2000.f)));
	}
	if (Who.Name >= 20.f && Who.FarewellUntil < Time)
	{
		Add(TEXT("farewell"), FString(), true);
	}
}

void FBCLegend::SendLetter(const FBCLifePlayer& Player, FName What)
{
	TArray<FBCLifeOption> Allowed;
	LetterChoices(Player.CastId, Allowed);
	if (What == TEXT("back") || !Allowed.ContainsByPredicate([What](const FBCLifeOption& Option) { return Option.Id == What && Option.bEnabled; }))
	{
		return;
	}
	const float Time = Now();
	// Both are there before the first is held: a new entry may move the others.
	Person(Player.CastId);
	Person(Gang);
	FPerson& Who = Person(Player.CastId);
	FPerson& All = Person(Gang);
	const FName Town = Life.Word().TownAt(Player.Position);
	FName Place = Town;
	FString Victim;
	if (What == TEXT("verse"))
	{
		const float Worth = Book.Rule(TEXT("letters.verse")) * (0.4f + 0.6f * Who.PoemScore);
		for (FPerson* One : { &Who, &All })
		{
			One->Name = FMath::Clamp(One->Name + Worth * (1.f - One->Name / 110.f), 0.f, 100.f);
			Feel(*One, Worth);
			One->VerseUntil = Time + Book.Rule(TEXT("letters.verseDays")) * 24.f;
		}
		Who.PoemScore = -1.f;
	}
	else if (What == TEXT("deny"))
	{
		for (int32 Index = Tales.Num() - 1; Index >= 0; --Index)
		{
			FTale& Tale = Tales[Index];
			if (!Tale.Public.Names.Contains(Player.CastId) || Tale.Public.Group == Killing || Tale.Public.Stage >= 4 || Tale.Public.Place.IsNone())
			{
				continue;
			}
			Place = Tale.Public.Place;
			const bool bRight = Tale.bFalse || Tale.bLie || Tale.Public.Told != Tale.Public.How || !Tale.Doers.Contains(Player.CastId);
			if (FMath::FRand() < Book.Rule(bRight ? TEXT("letters.denyTrue") : TEXT("letters.denyLie")))
			{
				if (Tale.bFalse || !bRight)
				{
					// Believed. Whoever did it, it was not this one.
					Tale.Public.Names.Remove(Player.CastId);
					Tale.Public.bRivals = Tale.Public.Names.IsEmpty();
				}
				else
				{
					Tale.Public.Told = Tale.Public.How;
					if (Tale.bLie)
					{
						const UBCRecordComponent* Record = Life.Record();
						const FBCDeedRecord* Deed = Record ? Record->FindDeed(Tale.Key) : nullptr;
						Tale.Cents = Deed ? FMath::Abs(Deed->Cents) : 0;
						Tale.Public.Amount = Tale.Cents;
						Tale.bLie = false;
						Claims.Remove(Tale.Public.Place);
					}
				}
				Feel(Who, 3.f);
			}
			else if (!bRight)
			{
				Feel(Who, -Book.Rule(TEXT("letters.denyFine")));
			}
			break;
		}
	}
	else if (What == TEXT("claim"))
	{
		for (int32 Index = Tales.Num() - 1; Index >= 0; --Index)
		{
			FTale& Tale = Tales[Index];
			if (Tale.Public.Names.IsEmpty() && Tale.Doers.Contains(Player.CastId) && Time - Tale.Public.Hours < 240.f)
			{
				// Only the writer's own name: nobody signs for a friend.
				Place = Tale.Public.Place;
				Tale.Public.bRivals = false;
				Name(Tale, { Player.CastId });
				break;
			}
		}
	}
	else if (What == TEXT("widow"))
	{
		FBCLegendDead* Unsent = Dead.FindByPredicate([](const FBCLegendDead& One) { return !One.bSent; });
		const int32 Cents = static_cast<int32>(Book.Rule(TEXT("letters.widowCents"), 2000.f));
		if (!Unsent || !Player.State->AddMoney(-Cents))
		{
			return;
		}
		// It mends nothing, and nobody is told who sent it.
		Unsent->bSent = true;
		Victim = Unsent->Name;
		Feel(Who, Book.Rule(TEXT("letters.widow")));
		if (UBCRecordComponent* Record = Life.Record())
		{
			FBCDeedRecord Gift;
			Gift.Deed = EBCDeed::Kindness;
			Gift.Detail = TEXT("widow");
			Gift.Doers = { Player.CastId };
			Gift.Cents = Cents;
			Gift.Place = Unsent->Place;
			Gift.Town = Town;
			Gift.Position = Player.Position;
			Record->WriteDeed(Gift);
		}
	}
	else if (What == TEXT("farewell"))
	{
		Who.FarewellUntil = Time + Book.Rule(TEXT("letters.farewellDays")) * 24.f;
		All.FarewellUntil = Life.GetPlayers().Num() < 2 ? Who.FarewellUntil : All.FarewellUntil;
	}
	Who.LastLetter = Time;
	SetFlag(*FString::Printf(TEXT("legend_letter_%s"), *What.ToString()), true);

	TArray<FString> Lines;
	Book.Pick(FString(TEXT("letter/")) + What.ToString(), static_cast<uint32>(Time)).ParseIntoArray(Lines, TEXT("\n"));
	if (Lines.Num() >= 3)
	{
		FString Head = Lines[1];
		FString Body = Lines[2];
		for (FString* Text : { &Head, &Body })
		{
			const auto Put = [Text, &Head](const TCHAR* Token, const FString& Word) { BCLife::PutWord(*Text, Token, Word, Text == &Head); };
			BCLife::Speak(*Text, BCLife::VoiceOf({ Player.CastId }), BCLife::VoiceOfName(&Life, Victim));
			Put(TEXT("{o}"), BCLife::CastName(&Life, Player.CastId));
			Put(TEXT("{place}"), BCLife::PlaceText(&Life, Place));
			Put(TEXT("{town}"), BCLife::PlaceName(&Life, Town));
			Put(TEXT("{victim}"), Victim);
		}
		Life.Publish(Head, Body, NAME_None, 55);
	}
	if (What != TEXT("widow"))
	{
		// The editor keeps the letter. The police get the envelope.
		FBCWordNote Postmark;
		Postmark.Kind = EBCWordKind::Sighting;
		Postmark.Crime = TEXT("letter");
		Postmark.Names = { Player.CastId };
		Postmark.Truth = { Player.CastId };
		Postmark.Place = Town;
		Postmark.Position = Player.Position;
		Postmark.Who = TEXT("a postmark");
		Postmark.Stars = 0.5f;
		Life.Word().Learn(Postmark, Life.Word().OfficeAt(Player.Position), EBCWordChannel::Mail);
	}
	PublishIn = 0;
}

void FBCLegend::Mark(FName Place, FName CastId, FName What)
{
	if (!HasMark(Place))
	{
		Marks.Add(FMark{ Place, CastId, What, Now() });
	}
}

bool FBCLegend::HasMark(FName Place) const
{
	const float Time = Now();
	return Marks.ContainsByPredicate([Place, Time](const FMark& Left) { return Left.Place == Place && Time - Left.Hours < 4.f; });
}

// ---------------------------------------------------------------- One Last Look

void FBCLegend::BeginScene(FName Place, APawn* By)
{
	Scenes.RemoveAll([this, Place](const FScene& Scene) { return Scene.Place == Place || Now() - Scene.Hours > 6.f; });
	FScene& Scene = Scenes.AddDefaulted_GetRef();
	Scene.Place = Place;
	Scene.Hours = Now();
	Scene.By = By;
	if (By)
	{
		Snap(By->GetActorLocation(), false);
	}
}

void FBCLegend::Snap(const FVector& Where, bool bDeath)
{
	IBCAIService* Minds = Life.AI();
	FScene* Scene = Scenes.FindByPredicate([&](const FScene& One) { return One.By.IsValid() && FVector::DistSquared(One.By->GetActorLocation(), Where) < FMath::Square(6000.0); });
	if (!Minds || !Scene || Scene->Views.Num() >= 10)
	{
		return;
	}
	FBCLegendView Base;
	const FBCLifePlayer* Nearest = nullptr;
	for (const FBCLifePlayer& Player : Life.GetPlayers())
	{
		const double Distance = FVector::DistSquared(Player.Position, Where);
		if (Distance < FMath::Square(4000.0))
		{
			Base.Crew.Add(Player.Position);
			Nearest = !Nearest || Distance < FVector::DistSquared(Nearest->Position, Where) ? &Player : Nearest;
		}
	}
	if (!Nearest)
	{
		return;
	}
	TArray<AActor*> Eyes;
	Minds->GetWitnesses(Where, 3000.f, Nearest->Pawn, Eyes);
	int32 Taken = 0;
	for (AActor* Actor : Eyes)
	{
		const IBCAIPerson* Somebody = Cast<IBCAIPerson>(Actor);
		if (!Somebody || Taken >= 2 || Scene->Seen.Contains(Actor->GetFName()))
		{
			continue;
		}
		++Taken;
		Scene->Seen.Add(Actor->GetFName());
		FBCLegendView View = Base;
		View.Eye = Actor->GetActorLocation() + FVector(0.0, 0.0, 62.0);
		View.Who = Somebody->GetPersonName().IsEmpty() ? (Somebody->GetAIRole() == EBCAIRole::Clerk ? TEXT("Behind the counter") : Somebody->GetAIRole() == EBCAIRole::Guard ? TEXT("The guard") : TEXT("Somebody by the door")) : Somebody->GetPersonName();
		FBCLawLook Look;
		if (const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Nearest->Pawn))
		{
			Look = Suspect->GetLawLook();
			if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Suspect->GetLawVehicle()))
			{
				Vehicle->GetVehicleLook(Look);
			}
		}
		const double Metres = FVector::Dist(Actor->GetActorLocation(), Nearest->Position) / 100.0;
		if (bDeath)
		{
			View.Clue = TEXT("dead");
		}
		else if (Nearest->bInCar)
		{
			View.Clue = Metres < 14.0 && !Look.Plate.IsNone() ? TEXT("plate") : TEXT("car");
			View.Detail = View.Clue == TEXT("plate") ? Look.Plate : Look.CarModel;
		}
		else if (!Nearest->bMasked)
		{
			View.Clue = Metres < 16.0 ? TEXT("face") : TEXT("coat");
			View.Detail = Look.Outfit;
		}
		else
		{
			// Ringing ears remember no voice.
			const IBCHearingInterface* Ears = IBCHearingInterface::Get(&Life);
			View.Clue = Somebody->GetBehavior() == EBCAIBehavior::Cower && (!Ears || Ears->CanHear(Actor)) ? TEXT("voice") : Metres < 8.0 ? TEXT("mask") : TEXT("coat");
			View.Detail = Look.Outfit;
		}
		Scene->Views.Add(View);
	}
}

void FBCLegend::EndScene(FName Place)
{
	const int32 Index = Scenes.IndexOfByPredicate([Place](const FScene& Scene) { return Scene.Place == Place; });
	if (Index == INDEX_NONE)
	{
		return;
	}
	if (APawn* By = Scenes[Index].By.Get())
	{
		Snap(By->GetActorLocation(), false);
	}
	FScene Scene = Scenes[Index];
	Scenes.RemoveAt(Index);
	if (Marks.ContainsByPredicate([&](const FMark& Left) { return Left.Place == Place && Left.What == TEXT("told") && Now() - Left.Hours < 4.f; }) && Scene.Views.Num() > 0)
	{
		Scene.Views[0].Clue = TEXT("kind");
	}
	if (Scene.Views.IsEmpty())
	{
		FBCLegendView Nobody;
		Nobody.Eye = Life.DoorOf(Place) + FVector(0.0, 0.0, 165.0);
		Nobody.Who = TEXT("The keeper");
		Nobody.Clue = TEXT("nothing");
		for (const FBCLifePlayer& Player : Life.GetPlayers())
		{
			if (FVector::DistSquared(Player.Position, Nobody.Eye) < FMath::Square(6000.0))
			{
				Nobody.Crew.Add(Player.Position);
			}
		}
		Scene.Views.Add(Nobody);
	}
	Scene.Views.StableSort([](const FBCLegendView& A, const FBCLegendView& B) { return Rank(A.Clue) < Rank(B.Clue); });
	while (Scene.Views.Num() > 4)
	{
		Scene.Views.RemoveAt(0);
	}
	FBCLegendLook Look;
	Look.Id = NextLook++;
	Look.Place = Place;
	Look.Hours = Scene.Hours;
	Look.Views = Scene.Views;
	if (UBCLegendStateComponent* State = Life.LegendState())
	{
		State->SetLook(Look);
	}
}

// ---------------------------------------------------------------- every second

void FBCLegend::Tick()
{
	if (!Book.IsReady())
	{
		return;
	}
	const float Time = Now();
	if (LastHours < 0.f || Time < LastHours)
	{
		LastHours = Time;
	}
	if (Time - LastHours >= 1.f)
	{
		// A week in bed is one long step: the stories have made their rounds all the same.
		Fade((Time - LastHours) / 24.f);
		LastHours = Time;
		Hourly();
		PublishIn = 0;
	}
	Count();
	if (--PublishIn <= 0)
	{
		PublishIn = 5;
		Publish();
	}
}

void FBCLegend::Rehearse(float Days)
{
	const float Hours = Days * 24.f;
	for (FTale& Tale : Tales)
	{
		Tale.Public.Hours -= Hours;
	}
	Fade(Days);
	Hourly();
	Publish();
}

void FBCLegend::Publish()
{
	UBCLegendStateComponent* State = Life.LegendState();
	if (!State)
	{
		return;
	}
	TArray<FName> Ids;
	People.GetKeys(Ids);
	Ids.Sort(FNameLexicalLess());
	TArray<FBCLegendStanding> Standings;
	TArray<FBCLegendTruth> Truths;
	for (const FName Id : Ids)
	{
		const FPerson& Who = People[Id];
		FBCLegendStanding& One = Standings.AddDefaulted_GetRef();
		One.Id = Id;
		// In steps of two, so that a slow decline is not sent every hour.
		One.Name = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Who.Name / 2.f) * 2, 0, 100));
		One.Heart = FMath::Clamp(FMath::RoundToInt32(Who.Heart / 2.f) * 2, -100, 100);
		One.Face = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Who.Face / 2.f) * 2, 0, 100));
		One.Kind = KindOf(Who);
		One.bPhoto = Who.bPhoto;
		FBCLegendTruth Truth = Who.Truth;
		Truth.Id = Id;
		Truths.Add(Truth);
	}
	TArray<FBCLegendTale> Told;
	for (const FTale& Tale : Tales)
	{
		Told.Add(Tale.Public);
	}
	State->SetLegend(Standings, Told, Truths, Dead);
}

// ---------------------------------------------------------------- save and console

namespace
{
	FString JoinNames(const TArray<FName>& Names)
	{
		TArray<FString> Texts;
		for (const FName Name : Names)
		{
			Texts.Add(Name.ToString());
		}
		return FString::Join(Texts, TEXT(" "));
	}

	TArray<FName> SplitNames(const FString& Text)
	{
		TArray<FString> Texts;
		Text.ParseIntoArray(Texts, TEXT(" "));
		TArray<FName> Names;
		for (const FString& One : Texts)
		{
			Names.Add(FName(*One));
		}
		return Names;
	}

	FString StringIn(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		Json.TryGetStringField(Field, Text);
		return Text;
	}

	FName IdIn(const FJsonObject& Json, const TCHAR* Field)
	{
		const FString Text = StringIn(Json, Field);
		return Text.IsEmpty() || Text == TEXT("None") ? NAME_None : FName(*Text);
	}

	float NumberIn(const FJsonObject& Json, const TCHAR* Field, float Default = 0.f)
	{
		double Number = Default;
		return Json.TryGetNumberField(Field, Number) ? static_cast<float>(Number) : Default;
	}

	void PutNumber(FJsonObject& Json, const TCHAR* Field, float Value)
	{
		if (Value != 0.f)
		{
			Json.SetNumberField(Field, FMath::RoundToDouble(Value * 10.0) / 10.0);
		}
	}

	template <class TCallback>
	void ForEachObject(const FJsonObject& Json, const TCHAR* Field, TCallback&& Callback)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Entry))
				{
					Callback(**Entry);
				}
			}
		}
	}
}

void FBCLegend::Save(FJsonObject& Root) const
{
	TArray<FName> Ids;
	People.GetKeys(Ids);
	Ids.Sort(FNameLexicalLess());
	TArray<TSharedPtr<FJsonValue>> Persons;
	for (const FName Id : Ids)
	{
		const FPerson& Who = People[Id];
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetStringField(TEXT("id"), Id.ToString());
		PutNumber(*Json, TEXT("n"), Who.Name);
		PutNumber(*Json, TEXT("h"), Who.Heart);
		PutNumber(*Json, TEXT("f"), Who.Face);
		PutNumber(*Json, TEXT("q"), Who.Quiet);
		PutNumber(*Json, TEXT("ph"), Who.bPhoto ? 1.f : 0.f);
		PutNumber(*Json, TEXT("d"), static_cast<float>(Who.Dead));
		PutNumber(*Json, TEXT("so"), static_cast<float>(Who.Songs));
		PutNumber(*Json, TEXT("v"), Who.VerseUntil);
		PutNumber(*Json, TEXT("fw"), Who.FarewellUntil);
		PutNumber(*Json, TEXT("l"), Who.LastLetter);
		PutNumber(*Json, TEXT("ps"), Who.PoemScore);
		PutNumber(*Json, TEXT("pt"), Who.PoemHours);
		PutNumber(*Json, TEXT("m"), Who.MostName);
		Json->SetStringField(TEXT("t"), FString::Printf(TEXT("%d %d %d %d %d"), Who.Truth.Robberies, Who.Truth.TakenCents, Who.Truth.GivenCents, Who.Truth.Spared, Who.Truth.Killed));
		Persons.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root.SetArrayField(TEXT("persons"), Persons);
	TArray<TSharedPtr<FJsonValue>> Told;
	for (const FTale& Tale : Tales)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("k"), Tale.Key);
		Json->SetStringField(TEXT("g"), Tale.Public.Group.ToString());
		Json->SetStringField(TEXT("n"), JoinNames(Tale.Public.Names));
		Json->SetStringField(TEXT("who"), JoinNames(Tale.Doers));
		Json->SetStringField(TEXT("at"), Tale.Public.Place.ToString());
		Json->SetStringField(TEXT("town"), Tale.Public.Town.ToString());
		Json->SetStringField(TEXT("v"), Tale.Public.Victim);
		Json->SetStringField(TEXT("how"), Tale.Public.How.ToString());
		Json->SetStringField(TEXT("told"), Tale.Public.Told.ToString());
		Json->SetStringField(TEXT("x"), FString::Printf(TEXT("%d %d %d %d %d %d %d %d"), static_cast<int32>(Tale.Public.Stage), static_cast<int32>(Tale.Public.Twist), Tale.Public.Amount, static_cast<int32>(Tale.Public.Count), Tale.Cents, Tale.Count, Tale.Dead, Tale.FixedTwist));
		Json->SetNumberField(TEXT("b"), (Tale.Public.bRivals ? 1 : 0) + (Tale.bAlone ? 2 : 0) + (Tale.bFalse ? 4 : 0) + (Tale.bLie ? 8 : 0) + (Tale.Public.bOthers ? 16 : 0));
		if (!Tale.Public.Suspect.IsEmpty())
		{
			Json->SetStringField(TEXT("sus"), Tale.Public.Suspect);
		}
		PutNumber(*Json, TEXT("h"), Tale.Public.Hours);
		PutNumber(*Json, TEXT("s"), Tale.Size);
		Json->SetNumberField(TEXT("w"), FMath::RoundToDouble(Tale.Warm * 100.0) / 100.0);
		Told.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root.SetArrayField(TEXT("tales"), Told);
	TArray<TSharedPtr<FJsonValue>> Gone;
	for (const FBCLegendDead& One : Dead)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetStringField(TEXT("n"), One.Name);
		Json->SetStringField(TEXT("at"), One.Place.ToString());
		Json->SetNumberField(TEXT("d"), One.Day);
		PutNumber(*Json, TEXT("s"), One.bSent ? 1.f : 0.f);
		Gone.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root.SetArrayField(TEXT("dead"), Gone);
	FString Left;
	for (const FMark& One : Marks)
	{
		Left += FString::Printf(TEXT("%s%s %s %s %.1f"), Left.IsEmpty() ? TEXT("") : TEXT(";"), *One.Place.ToString(), *One.CastId.ToString(), *One.What.ToString(), One.Hours);
	}
	Root.SetStringField(TEXT("marks"), Left);
	TArray<FName> Done = TurnsDone.Array();
	Done.Sort(FNameLexicalLess());
	Root.SetStringField(TEXT("turns"), JoinNames(Done));
	PutNumber(Root, TEXT("rival"), NextRival);
	Root.SetNumberField(TEXT("look"), NextLook);
}

void FBCLegend::Load(const FJsonObject& Root)
{
	People.Reset();
	Tales.Reset();
	Dead.Reset();
	Marks.Reset();
	TurnsDone.Reset();
	Hows.Reset();
	Claims.Reset();
	Counted.Reset();
	Flags.Reset();
	Scenes.Reset();
	// The record may be read after this: whatever it brings has been counted already.
	bRecount = true;
	LastHours = -1.f;
	ForEachObject(Root, TEXT("persons"), [this](const FJsonObject& Json)
	{
		FPerson& Who = Person(IdIn(Json, TEXT("id")));
		Who.Name = FMath::Clamp(NumberIn(Json, TEXT("n")), 0.f, 100.f);
		Who.Heart = FMath::Clamp(NumberIn(Json, TEXT("h")), -100.f, 100.f);
		Who.Face = FMath::Clamp(NumberIn(Json, TEXT("f")), 0.f, 100.f);
		Who.Quiet = NumberIn(Json, TEXT("q"));
		Who.bPhoto = NumberIn(Json, TEXT("ph")) > 0.f;
		Who.Dead = static_cast<int32>(NumberIn(Json, TEXT("d")));
		Who.Songs = static_cast<int32>(NumberIn(Json, TEXT("so")));
		Who.VerseUntil = NumberIn(Json, TEXT("v"));
		Who.FarewellUntil = NumberIn(Json, TEXT("fw"));
		Who.LastLetter = NumberIn(Json, TEXT("l"), -1000.f);
		Who.PoemScore = NumberIn(Json, TEXT("ps"), 0.f);
		Who.PoemHours = NumberIn(Json, TEXT("pt"), -1000.f);
		Who.MostName = NumberIn(Json, TEXT("m"));
		TArray<FString> Parts;
		StringIn(Json, TEXT("t")).ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 5)
		{
			Who.Truth.Robberies = FCString::Atoi(*Parts[0]);
			Who.Truth.TakenCents = FCString::Atoi(*Parts[1]);
			Who.Truth.GivenCents = FCString::Atoi(*Parts[2]);
			Who.Truth.Spared = FCString::Atoi(*Parts[3]);
			Who.Truth.Killed = FCString::Atoi(*Parts[4]);
		}
	});
	ForEachObject(Root, TEXT("tales"), [this](const FJsonObject& Json)
	{
		FTale Tale;
		Tale.Key = static_cast<int32>(NumberIn(Json, TEXT("k")));
		Tale.Public.Id = Tale.Key;
		Tale.Public.Group = IdIn(Json, TEXT("g"));
		Tale.Public.Names = SplitNames(StringIn(Json, TEXT("n")));
		Tale.Doers = SplitNames(StringIn(Json, TEXT("who")));
		Tale.Public.Place = IdIn(Json, TEXT("at"));
		Tale.Public.Town = IdIn(Json, TEXT("town"));
		Tale.Public.Victim = StringIn(Json, TEXT("v"));
		Tale.Public.How = IdIn(Json, TEXT("how"));
		Tale.Public.Told = IdIn(Json, TEXT("told"));
		TArray<FString> Parts;
		StringIn(Json, TEXT("x")).ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 8)
		{
			Tale.Public.Stage = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[0]), 0, 4));
			Tale.Public.Twist = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[1]), 0, 2));
			Tale.Public.Amount = FCString::Atoi(*Parts[2]);
			Tale.Public.Count = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[3]), 1, 12));
			Tale.Cents = FCString::Atoi(*Parts[4]);
			Tale.Count = FCString::Atoi(*Parts[5]);
			Tale.Dead = FCString::Atoi(*Parts[6]);
			Tale.FixedTwist = FCString::Atoi(*Parts[7]);
		}
		const int32 Bits = static_cast<int32>(NumberIn(Json, TEXT("b")));
		Tale.Public.bRivals = (Bits & 1) != 0;
		Tale.bAlone = (Bits & 2) != 0;
		Tale.bFalse = (Bits & 4) != 0;
		Tale.bLie = (Bits & 8) != 0;
		Tale.Public.bOthers = (Bits & 16) != 0;
		Tale.Public.Suspect = StringIn(Json, TEXT("sus"));
		Tale.Public.Hours = NumberIn(Json, TEXT("h"));
		Tale.Size = NumberIn(Json, TEXT("s"));
		Tale.Warm = NumberIn(Json, TEXT("w"));
		if (Tale.bLie)
		{
			Claims.Add(Tale.Public.Place, Tale.Cents);
		}
		Tales.Add(Tale);
	});
	ForEachObject(Root, TEXT("dead"), [this](const FJsonObject& Json)
	{
		FBCLegendDead& One = Dead.AddDefaulted_GetRef();
		One.Name = StringIn(Json, TEXT("n"));
		One.Place = IdIn(Json, TEXT("at"));
		One.Day = static_cast<int32>(NumberIn(Json, TEXT("d")));
		One.bSent = NumberIn(Json, TEXT("s")) > 0.f;
	});
	TArray<FString> Rows;
	StringIn(Root, TEXT("marks")).ParseIntoArray(Rows, TEXT(";"));
	for (const FString& Row : Rows)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 4)
		{
			Marks.Add(FMark{ FName(*Parts[0]), FName(*Parts[1]), FName(*Parts[2]), FCString::Atof(*Parts[3]) });
		}
	}
	for (const FName Flag : SplitNames(StringIn(Root, TEXT("turns"))))
	{
		TurnsDone.Add(Flag);
	}
	NextRival = NumberIn(Root, TEXT("rival"), -1.f);
	NextLook = FMath::Max(1, static_cast<int32>(NumberIn(Root, TEXT("look"), 1.f)));
	Publish();
}

FString FBCLegend::Describe() const
{
	static const TCHAR* const Kinds[] = { TEXT("nobody"), TEXT("ghost"), TEXT("famous"), TEXT("hero"), TEXT("butcher") };
	FString Text;
	for (const TPair<FName, FPerson>& Pair : People)
	{
		const FPerson& Who = Pair.Value;
		Text += FString::Printf(TEXT("%s: %s. name %.0f heart %.0f (at most %.0f) face %.0f%s quiet %.0f | in truth %d robberies, %s taken, %s given, %d let go, %d dead\n"), *Pair.Key.ToString(), Kinds[static_cast<int32>(KindOf(Who))], Who.Name, Who.Heart, Ceiling(Who), Who.Face, Who.bPhoto ? TEXT(" with a photograph") : TEXT(""), Who.Quiet,
			Who.Truth.Robberies, *BCLife::Money(Who.Truth.TakenCents), *BCLife::Money(Who.Truth.GivenCents), Who.Truth.Spared, Who.Truth.Killed);
	}
	for (const FTale& Tale : Tales)
	{
		Text += FString::Printf(TEXT("  %d %s at %s, stage %d, %s, how %s told %s, by %s%s\n"), Tale.Key, *Tale.Public.Group.ToString(), *Tale.Public.Place.ToString(), static_cast<int32>(Tale.Public.Stage), Tale.Public.Twist == 1 ? TEXT("kind") : Tale.Public.Twist == 2 ? TEXT("cruel") : TEXT("plain"),
			*Tale.Public.How.ToString(), *Tale.Public.Told.ToString(), Tale.Public.bRivals ? TEXT("the Satterlees") : Tale.Public.Names.IsEmpty() ? TEXT("nobody knows") : *JoinNames(Tale.Public.Names), Tale.bFalse || Tale.bLie ? TEXT(" (not so)") : TEXT(""));
	}
	return Text;
}
