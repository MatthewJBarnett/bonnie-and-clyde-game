// Stories for the papers and the radio, made on each machine from the replicated facts. The same fact reads the same everywhere.

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeStateComponent.h"
#include "BCTestMap.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCWordInterface.h"

namespace
{
	const TCHAR* const CountWords[] = { TEXT("one"), TEXT("two"), TEXT("three"), TEXT("four"), TEXT("five"), TEXT("six") };

	struct FStoryForm
	{
		EBCDeed Deed;
		/** 0 either, 1 only when somebody was recognised, 2 only when nobody was. */
		int32 Known;
		const TCHAR* Headline;
		const TCHAR* Body;
	};

	/** For the first paper of a town when news.json has nothing that fits. {who} the doers, {where} {place} {victim} {amount} {day}, [one|several] and <he|she|they> as in BCLife::Speak. tools/pressroom.mjs reads this table. */
	const FStoryForm StoryForms[] = {
		{ EBCDeed::BankRobbery, 1, TEXT("{who} [TAKES|TAKE] {amount} FROM {place}"), TEXT("{who} robbed {place} {day} and took {amount}. Officers have a description.") },
		{ EBCDeed::BankRobbery, 1, TEXT("{place} ROBBED; POLICE NAME {who}"), TEXT("{place} was robbed {day}. From what witnesses told them, the police believe that it was {who}. The loss is put at {amount}. The bank has asked its customers to be patient.") },
		{ EBCDeed::BankRobbery, 2, TEXT("{place} ROBBED; NOBODY SAW A FACE"), TEXT("Somebody robbed {place} of {amount} {day}. Nobody saw a face. The sheriff asks anyone who noticed a strange car to telephone him.") },
		{ EBCDeed::Robbery, 1, TEXT("{who} [HOLDS|HOLD] UP {place}"), TEXT("{who} held up {place} {day} and drove off with {amount}. The owner said it was all the money there was.") },
		{ EBCDeed::Robbery, 2, TEXT("HOLDUP AT {place}"), TEXT("Somebody with a gun took {amount} from {place} {day}. The sheriff asks anyone who noticed a strange car to telephone him.") },
		{ EBCDeed::Mugging, 0, TEXT("<MAN|WOMAN|PEOPLE> ROBBED IN THE STREET"), TEXT("{victim} was robbed {where} {day}. The police advise people not to carry much money.") },
		{ EBCDeed::Assault, 0, TEXT("{victim} BEATEN"), TEXT("{victim} was beaten {where} {day}. Neighbors are helping the family.") },
		{ EBCDeed::Murder, 1, TEXT("{victim} KILLED; {who} SOUGHT"), TEXT("{victim} <was|were> killed {where} {day}. Those who were there name {who}. The county has offered a reward, and the family has asked to be left alone.") },
		{ EBCDeed::Murder, 2, TEXT("{victim} FOUND DEAD"), TEXT("{victim} <was|were> found dead {where} {day}. The coroner asks anyone who saw something to come forward.") },
		{ EBCDeed::OfficerKilled, 1, TEXT("OFFICER KILLED; {who} HUNTED"), TEXT("An officer of the law was killed {where} {day}. {who} [is|are] named in the warrant. Every county on the road has been wired.") },
		{ EBCDeed::OfficerKilled, 2, TEXT("OFFICER KILLED; NOBODY KNOWS BY WHOM"), TEXT("An officer was killed {where} {day}. The department will bury him on Saturday. Stores along the route will close during the funeral.") },
		{ EBCDeed::Arson, 0, TEXT("FIRE {where}"), TEXT("There was a fire {where} {day}. The roof had already fallen in when the fire engine arrived. The marshal found a gasoline can and believes the fire was set.") },
		{ EBCDeed::Explosion, 0, TEXT("EXPLOSION {where}"), TEXT("A charge of dynamite went off {where} {day}. Windows were broken in the houses nearby.") },
		{ EBCDeed::RunOver, 0, TEXT("{victim} STRUCK BY CAR"), TEXT("{victim} was struck by a car {where} {day}. The driver did not stop. Witnesses say the car was going very fast.") },
		{ EBCDeed::HostageTaken, 0, TEXT("{victim} TAKEN AT GUNPOINT"), TEXT("{victim} was taken away at gunpoint {where} {day}. The police ask anyone who saw the car to telephone them.") },
		{ EBCDeed::HostageFreed, 0, TEXT("HOSTAGE HOME, UNHARMED"), TEXT("{victim} came home unhurt {day}. The family has asked to be left alone.") },
		{ EBCDeed::Kindness, 1, TEXT("OUTLAWS' MONEY HELPS FAMILY"), TEXT("People {where} say that {who} gave money to a family there and asked for nothing. The pastor said it was still stolen money.") },
		{ EBCDeed::Kindness, 2, TEXT("MONEY FROM A STRANGER"), TEXT("Somebody gave money away {where} {day} and did not give a name. The sheriff is asking where the money came from.") },
		{ EBCDeed::Escape, 1, TEXT("{who} [GETS|GET] AWAY AGAIN"), TEXT("Police lost {who} {where} {day} after a chase. The search goes on.") },
		{ EBCDeed::Escape, 2, TEXT("CAR OUTRUNS POLICE"), TEXT("Police chased a car {where} {day} and lost it. Nobody could read the license plate.") },
		{ EBCDeed::Threat, 1, TEXT("{who} THREATENED <MAN|WOMAN|PEOPLE> WITH GUN"), TEXT("{victim} was threatened with a gun {where} {day}. Witnesses say that it was {who}.") },
		{ EBCDeed::Threat, 2, TEXT("<MAN|WOMAN|PEOPLE> THREATENED WITH GUN"), TEXT("{victim} was threatened with a gun {where} {day}. The police do not know who did it.") },
		{ EBCDeed::Arrest, 1, TEXT("{who} BEHIND BARS"), TEXT("{who} [was|were] locked up {day}. A crowd stood outside the jail until dark.") },
		{ EBCDeed::Betrayal, 1, TEXT("POLICE ACT ON TIP, FIND {who} GONE"), TEXT("Officers went out {day} after a call from a citizen who asks not to be named. They searched {where}. {who} had left shortly before.") }
	};

	struct FRadioForm
	{
		EBCDeed Deed;
		/** As in FStoryForm. */
		int32 Known;
		const TCHAR* Text;
	};

	/** What the announcer reads, with the same tokens. tools/pressroom.mjs reads this table too. */
	const FRadioForm RadioForms[] = {
		{ EBCDeed::BankRobbery, 1, TEXT("There was a bank robbery {where}. The bank has lost {amount}. Police are looking for {who}.") },
		{ EBCDeed::BankRobbery, 2, TEXT("There was a bank robbery {where}. The bank has lost {amount}. Nobody saw a face.") },
		{ EBCDeed::Robbery, 1, TEXT("There was a holdup {where}. Witnesses say it was {who}. Keep your doors locked, friends.") },
		{ EBCDeed::Robbery, 2, TEXT("There was a holdup {where}. The police don't know yet who did it. Keep your doors locked, friends.") },
		{ EBCDeed::Murder, 1, TEXT("We are sorry to report that {victim} has been killed {where}. Officers want to speak to {who}.") },
		{ EBCDeed::Murder, 2, TEXT("We are sorry to report that {victim} has been killed {where}. The police don't know yet who did it.") },
		{ EBCDeed::OfficerKilled, 1, TEXT("An officer has been killed {where}. The police are looking for {who}. If you see [him|her|them], stay away and call the police.") },
		{ EBCDeed::OfficerKilled, 2, TEXT("An officer has been killed {where}. The police are watching every road.") },
		{ EBCDeed::Arson, 0, TEXT("There has been a big fire {where}. The smoke could be seen from the highway.") },
		{ EBCDeed::Explosion, 0, TEXT("If you heard an explosion, that was dynamite. It went off {where}.") },
		{ EBCDeed::HostageTaken, 0, TEXT("{victim} was taken away at gunpoint {where}. If you see <him|her|them>, don't go near the car. Call the police.") },
		{ EBCDeed::HostageFreed, 0, TEXT("Here's some good news. {victim} is home and isn't hurt.") },
		{ EBCDeed::Escape, 1, TEXT("The police have lost {who} again. It happened {where}. The search goes on.") },
		{ EBCDeed::Arrest, 1, TEXT("{who} [has|have] been arrested. The police have confirmed it.") },
		{ EBCDeed::Kindness, 0, TEXT("Somebody has been paying other people's bills {where}. This next song is for whoever it was.") },
		{ EBCDeed::Betrayal, 1, TEXT("After a call from a citizen, the police went out to arrest {who}. They searched {where} and got there too late.") }
	};

	/** Those whose names are in the story, or as many as were seen. */
	BCLife::EVoice DoersOf(const FBCPublicFact& Fact)
	{
		return Fact.Names.Num() > 0 ? BCLife::VoiceOf(Fact.Names) : Fact.Doers > 1 ? BCLife::EVoice::Several : BCLife::EVoice::Somebody;
	}
}

bool UBCLifeStateComponent::HasNews(const FJsonObject& Mission)
{
	const TSharedPtr<FJsonObject>* News = nullptr;
	FString Headline;
	return Mission.TryGetObjectField(TEXT("news"), News) && (*News)->TryGetStringField(TEXT("headline"), Headline) && !Headline.IsEmpty();
}

FBCNewsStory UBCLifeStateComponent::MissionStory(const FBCPublicFact& Fact) const
{
	FBCNewsStory Story;
	if (UBCDataSubsystem* Files = UBCDataSubsystem::Get(this))
	{
		const TSharedPtr<FJsonObject> Mission = Files->FindEntry(TEXT("missions"), Fact.Mission);
		const TSharedPtr<FJsonObject>* News = nullptr;
		if (Mission.IsValid() && Mission->TryGetObjectField(TEXT("news"), News))
		{
			(*News)->TryGetStringField(TEXT("headline"), Story.Headline);
			(*News)->TryGetStringField(TEXT("body"), Story.Body);
		}
	}
	return Story;
}

FString UBCLifeStateComponent::WhoText(const FBCPublicFact& Fact) const
{
	if (Fact.Names.Num() == 0)
	{
		return Fact.Doers == 1 ? TEXT("a stranger") : Fact.Doers == 2 ? TEXT("two strangers") : TEXT("a gang of strangers");
	}
	FString Who;
	for (int32 Index = 0; Index < Fact.Names.Num(); ++Index)
	{
		Who += (Index == 0 ? TEXT("") : Index == Fact.Names.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + BCLife::CastName(this, Fact.Names[Index]);
	}
	return Who;
}

FBCNewsStory UBCLifeStateComponent::FromBook(const FBCPublicFact& Fact, FName Event, FName Paper, bool bHere) const
{
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Fact.Place) : nullptr;
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	const int32 Lived = FMath::FloorToInt32(Fact.Hours / 24.f);
	const ABCGameState* Calendar = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
	const int32 Day = Calendar ? Calendar->GetDateOfDay(Lived) : Lived;
	const bool bCounts = Fact.Deed == EBCDeed::Murder || Fact.Deed == EBCDeed::OfficerKilled || Fact.Deed == EBCDeed::RunOver;
	// Fact.Town says whose paper prints it, and for Grapevine that is Dallas. Where it happened is another question, or a bank in Grapevine is a Dallas bank.
	const IBCWordInterface* Word = Location ? IBCWordInterface::Get(this) : nullptr;
	const FName Near = Word ? Word->TownAt(Location->Position) : NAME_None;
	const FName Town = Near.IsNone() || Near == TEXT("west_dallas") ? Fact.Town : Near;
	TArray<const FBCStoryForm*> Fits;
	float Sum = 0.f;
	for (const FBCStoryForm& Form : GetData().GetStories())
	{
		if (Form.Event != Event || Form.Paper != Paper || (Form.Known >= 0 && (Form.Known == 1) != (Fact.Names.Num() > 0)) || (Form.bNeedsNames && Fact.Names.Num() == 0) || Fact.Doers < Form.LeastDoers
			|| (!Form.Town.IsNone() && Form.Town != Town) || (!Form.PlaceType.IsNone() && (!Location || Location->Type != Form.PlaceType)) || (Form.bDust && !Fact.bDust) || Day < Form.FromDay || Day >= Form.BeforeDay
			|| (!Form.After.IsNone() && (!Missions || !Missions->IsMissionDone(Form.After))) || (Form.bNeedsPlace && (!Location || Location->Radius > 0.f)) || (Form.bNeedsAmount && (Fact.Amount <= 0 || bCounts)) || (Form.bNeedsVictim && Fact.Victim.IsNone() && Fact.DeadName.IsEmpty()))
		{
			continue;
		}
		// Papers print abroad too, as long as the story does not say that it happened next door.
		if (!bHere && Form.Body.Contains(TEXT(" here")))
		{
			continue;
		}
		Fits.Add(&Form);
		Sum += Form.Weight;
	}
	FBCNewsStory Story;
	if (Fits.Num() == 0)
	{
		return Story;
	}
	float Pick = BCLife::Hash01(static_cast<uint32>(Fact.Id), BCLife::HashName(Paper)) * Sum;
	const FBCStoryForm* Chosen = Fits.Last();
	for (const FBCStoryForm* Form : Fits)
	{
		Pick -= Form->Weight;
		if (Pick <= 0.f)
		{
			Chosen = Form;
			break;
		}
	}
	static const TCHAR* const Weekdays[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };
	const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromDays(Day);
	Story.Headline = Chosen->Headline;
	Story.Body = Chosen->Body;
	const BCLife::EVoice Doers = DoersOf(Fact);
	const BCLife::EVoice Whom = BCLife::VoiceOfName(this, !Fact.DeadName.IsEmpty() ? Fact.DeadName : GetResidentName(Fact.Victim));
	for (FString* Text : { &Story.Headline, &Story.Body })
	{
		const bool bHead = Text == &Story.Headline;
		const auto Put = [Text, bHead](const TCHAR* Key, const FString& Value)
		{
			BCLife::PutWord(*Text, Key, Value, bHead);
		};
		BCLife::Speak(*Text, Doers, Whom);
		Put(TEXT("{o}"), WhoText(Fact));
		Put(TEXT("{place}"), BCLife::PlaceText(this, Fact.Place));
		Put(TEXT("{town}"), BCLife::PlaceName(this, Town.IsNone() ? FName(TEXT("dallas")) : Town));
		Put(TEXT("{amount}"), BCLife::Money(Fact.Amount));
		Put(TEXT("{victim}"), !Fact.DeadName.IsEmpty() ? Fact.DeadName : GetResidentName(Fact.Victim));
		Put(TEXT("{robbers}"), Fact.Doers > 1 ? FString(TEXT("robbers")) : FString(TEXT("a robber")));
		Put(TEXT("{n}"), CountWords[FMath::Clamp(static_cast<int32>(Fact.Doers), 1, 6) - 1]);
		Put(TEXT("{day}"), Weekdays[FMath::Clamp(static_cast<int32>(Date.GetDayOfWeek()), 0, 6)]);
	}
	return Story;
}

void UBCLifeStateComponent::ReadPaper(const FBCPaper& Paper, bool bFirstPaper, TArray<FBCNewsStory>& Out) const
{
	const int32 Today = FMath::FloorToInt32(Now() / 24.0);
	int32 Printed = 0;
	for (const FBCPublicFact& Fact : Facts)
	{
		const bool bHere = Fact.Town.IsNone() || Fact.Town == Paper.Town;
		// Small news stays at home, and news from away takes a day longer.
		if (Fact.PrintDay < 0 || (!bHere && Fact.Importance < 45) || (BCLife::IsNews(Fact.Deed) && (Fact.Papers & BCLife::PaperBit(Paper.Town)) == 0))
		{
			continue;
		}
		int32 Day = Fact.PrintDay + (bHere ? 0 : 1);
		if (Paper.bWeekly && !bFirstPaper)
		{
			// Out on Fridays. 1 March 1932 was a Tuesday, so Fridays are days 3, 10, 17 of the calendar, also counted backwards.
			const ABCGameState* Calendar = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
			Day += ((3 - (Calendar ? Calendar->GetDateOfDay(Day) : Day)) % 7 + 7) % 7;
		}
		if (Day > Today)
		{
			continue;
		}
		FBCNewsStory Story = Compose(Fact, Paper, bFirstPaper, bHere);
		if (Story.Headline.IsEmpty())
		{
			continue;
		}
		Story.Day = Day;
		Story.Importance = bHere ? Fact.Importance : Fact.Importance * 2 / 3;
		Out.Add(Story);
		++Printed;
	}
	if (Printed == 0)
	{
		// A week with nothing to print, which is also news.
		FBCPublicFact Nothing;
		Nothing.Id = 1000 + Today / 7;
		Nothing.Town = Paper.Town;
		Nothing.Hours = static_cast<float>(Today) * 24.f;
		FBCNewsStory Story = FromBook(Nothing, TEXT("quiet"), Paper.Id, true);
		if (!Story.Headline.IsEmpty())
		{
			Story.Paper = Paper.Name;
			Story.Day = Today;
			Story.Importance = 10;
			Out.Add(Story);
		}
	}
}

void UBCLifeStateComponent::GetNews(FName PaperTown, int32 Max, TArray<FBCNewsStory>& Out) const
{
	TArray<FBCNewsStory> Found;
	// The drugstore in Grapevine sells one newspaper, the Dallas Dispatch, and none from places that this map does not have.
	const bool bOnePaper = BCTestMap::IsTownGame(GetWorld());
	for (const TCHAR* TownText : { TEXT("dallas"), TEXT("joplin"), TEXT("gibsland"), TEXT("boise_city") })
	{
		const FName Town(TownText);
		if ((!PaperTown.IsNone() && PaperTown != Town) || (bOnePaper && Town != TEXT("dallas")))
		{
			continue;
		}
		bool bFirst = true;
		for (const FBCPaper& Paper : GetData().GetPapers())
		{
			if (Paper.Town == Town && (bFirst || !bOnePaper))
			{
				ReadPaper(Paper, bFirst, Found);
				bFirst = false;
			}
		}
		if (bFirst)
		{
			// No news.json: one plain paper for each town.
			FBCPaper Plain;
			Plain.Name = BCLife::PaperName(Town);
			Plain.Town = Town;
			ReadPaper(Plain, true, Found);
		}
	}
	Found.StableSort([](const FBCNewsStory& A, const FBCNewsStory& B) { return A.Day != B.Day ? A.Day > B.Day : A.Importance > B.Importance; });
	if (Found.Num() > Max)
	{
		Found.SetNum(FMath::Max(0, Max));
	}
	if (bOnePaper)
	{
		// A headline and two sentences (docs/unreal/WORDS.md).
		for (FBCNewsStory& Story : Found)
		{
			int32 Sentences = 0;
			for (int32 Index = 1; Index + 1 < Story.Body.Len(); ++Index)
			{
				const TCHAR Letter = Story.Body[Index];
				const FString Before = Story.Body.Left(Index);
				const bool bTitle = Before.EndsWith(TEXT("Mr")) || Before.EndsWith(TEXT("Mrs")) || Before.EndsWith(TEXT("Dr")) || Before.EndsWith(TEXT("St")) || FChar::IsUpper(Story.Body[Index - 1]);
				if ((Letter == TEXT('.') || Letter == TEXT('!') || Letter == TEXT('?')) && Story.Body[Index + 1] == TEXT(' ') && !bTitle && ++Sentences == 2)
				{
					Story.Body.LeftInline(Index + 1);
					break;
				}
			}
		}
	}
	Out.Append(Found);
}

FBCNewsStory UBCLifeStateComponent::Compose(const FBCPublicFact& Fact, const FBCPaper& Paper, bool bFirstPaper, bool bHere) const
{
	// In the order of EBCDeed.
	static const TCHAR* const Events[] = { TEXT("robbery"), TEXT("bank_robbery"), TEXT("mugging"), TEXT("assault"), TEXT("murder"), TEXT("officer_killed"), TEXT("arson"), TEXT("explosion"), TEXT("run_over"), TEXT("hostage_taken"),
		TEXT("hostage_freed"), TEXT("kindness"), TEXT("favour"), TEXT("threat"), TEXT("escape"), TEXT("arrest"), TEXT("informer"), TEXT("betrayal"), TEXT("mission"), TEXT("story") };
	FBCNewsStory Story;
	if (Fact.Deed == EBCDeed::Mission)
	{
		Story = bFirstPaper ? MissionStory(Fact) : FBCNewsStory();
	}
	else if (Fact.Deed == EBCDeed::Story && !Fact.Headline.IsEmpty())
	{
		Story.Headline = bFirstPaper ? Fact.Headline : FString();
		Story.Body = Fact.Body;
	}
	else
	{
		if (!Fact.Detail.IsNone())
		{
			Story = FromBook(Fact, Fact.Detail, Paper.Id, bHere);
		}
		if (Story.Headline.IsEmpty())
		{
			Story = FromBook(Fact, FName(Events[FMath::Clamp(static_cast<int32>(Fact.Deed), 0, 19)]), Paper.Id, bHere);
		}
	}
	if (Story.Headline.IsEmpty() && bFirstPaper && Fact.Deed != EBCDeed::Mission && Fact.Deed != EBCDeed::Story)
	{
		TArray<const FStoryForm*, TInlineAllocator<8>> Fits;
		for (const FStoryForm& Form : StoryForms)
		{
			if (Form.Deed == Fact.Deed && (Form.Known == 0 || (Form.Known == 1) == (Fact.Names.Num() > 0)))
			{
				Fits.Add(&Form);
			}
		}
		if (Fits.Num() > 0)
		{
			const FStoryForm& Form = *Fits[BCLife::Hash(static_cast<uint32>(Fact.Id), 77) % static_cast<uint32>(Fits.Num())];
			const FString Place = BCLife::PlaceText(this, Fact.Place);
			const FString Who = WhoText(Fact);
			const bool bVictimKnown = !Fact.Victim.IsNone();
			const FString Victim = !Fact.DeadName.IsEmpty() && (bVictimKnown || Fact.Amount <= 1) ? Fact.DeadName : bVictimKnown ? GetResidentName(Fact.Victim) : Fact.Deed == EBCDeed::Murder && Fact.Amount > 1 ? FString(Fact.Amount < 7 ? CountWords[Fact.Amount - 1] : TEXT("many")) + TEXT(" people") : FString(TEXT("a man"));
			// The day of the week, as it stood in the first line.
			const ABCGameState* Clock = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
			const int32 Lived = FMath::FloorToInt32(Fact.Hours / 24.f);
			const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromHours(Fact.Hours + ((Clock ? Clock->GetDateOfDay(Lived) : Lived) - Lived) * 24.f);
			static const TCHAR* const Days[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };
			const int32 Hour = Date.GetHour();
			const FString Day = FString::Printf(TEXT("on %s %s"), Days[FMath::Clamp(static_cast<int32>(Date.GetDayOfWeek()), 0, 6)], Hour < 5 ? TEXT("before dawn") : Hour < 12 ? TEXT("morning") : Hour < 18 ? TEXT("afternoon") : TEXT("night"));
			const FString Amount = Fact.Amount > 0 ? BCLife::Money(Fact.Amount) : FString(TEXT("an unknown amount"));

			Story.Headline = Form.Headline;
			Story.Body = Form.Body;
			for (FString* Text : { &Story.Headline, &Story.Body })
			{
				const bool bHead = Text == &Story.Headline;
				const auto Put = [Text, bHead](const TCHAR* Key, const FString& Value)
				{
					BCLife::PutWord(*Text, Key, Value, bHead);
				};
				BCLife::Speak(*Text, DoersOf(Fact), Fact.Deed == EBCDeed::Murder && Fact.Amount > 1 && !bVictimKnown ? BCLife::EVoice::Several : BCLife::VoiceOfName(this, Victim));
				Put(TEXT("{who}"), Who);
				Put(TEXT("{where}"), BCLife::WhereText(this, Fact.Place));
				Put(TEXT("{place}"), Place.IsEmpty() ? FString(TEXT("a roadside store")) : Place);
				Put(TEXT("{victim}"), Victim);
				Put(TEXT("{amount}"), bHead && Fact.Amount <= 0 ? FString(TEXT("cash")) : Amount);
				Put(TEXT("{day}"), Day);
			}
		}
	}
	Story.Paper = Paper.Name;
	Story.Day = Fact.PrintDay;
	Story.Importance = Fact.Importance;
	Story.Deed = Fact.Deed;
	Story.Place = Fact.Place;
	return Story;
}

FString UBCLifeStateComponent::ComposeRadio(const FBCPublicFact& Fact) const
{
	if (Fact.Deed == EBCDeed::Mission)
	{
		const FBCNewsStory Story = MissionStory(Fact);
		return Story.Body.IsEmpty() ? Story.Headline : Story.Body;
	}
	if (Fact.Deed == EBCDeed::Story)
	{
		return Fact.Body.IsEmpty() ? Fact.Headline : Fact.Body;
	}
	const FString Victim = !Fact.DeadName.IsEmpty() ? Fact.DeadName : Fact.Victim.IsNone() ? FString(TEXT("a man")) : GetResidentName(Fact.Victim);
	for (const FRadioForm& Form : RadioForms)
	{
		if (Form.Deed != Fact.Deed || (Form.Known != 0 && (Form.Known == 1) != (Fact.Names.Num() > 0)))
		{
			continue;
		}
		FString Text = Form.Text;
		BCLife::Speak(Text, DoersOf(Fact), BCLife::VoiceOfName(this, Victim));
		BCLife::PutWord(Text, TEXT("{who}"), WhoText(Fact));
		BCLife::PutWord(Text, TEXT("{where}"), BCLife::WhereText(this, Fact.Place));
		BCLife::PutWord(Text, TEXT("{victim}"), Victim);
		BCLife::PutWord(Text, TEXT("{amount}"), Fact.Amount > 0 ? BCLife::Money(Fact.Amount) : FString(TEXT("an unknown amount")));
		return Text;
	}
	return FString();
}
