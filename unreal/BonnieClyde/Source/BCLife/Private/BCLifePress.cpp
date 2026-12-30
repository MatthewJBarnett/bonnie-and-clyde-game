// Stories for the papers and the radio, made on each machine from the replicated facts. The same fact reads the same everywhere.

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeStateComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"

namespace
{
	struct FStoryForm
	{
		EBCDeed Deed;
		/** 0 either, 1 only when somebody was recognised, 2 only when nobody was. */
		int32 Known;
		const TCHAR* Headline;
		const TCHAR* Body;
	};

	/** {Who} {who} the doers, {Place} {Town} {Victim} {Amount} {Count} {Day}. Written the way small papers of 1932 wrote. */
	const FStoryForm StoryForms[] = {
		{ EBCDeed::BankRobbery, 1, TEXT("{Who} TAKE {Amount} FROM {Place}"), TEXT("{who} walked into {place} {day} and walked out with {amount}. A teller who was made to lie on the floor said the bandits were civil, and that this made it worse. Officers have the description and little else.") },
		{ EBCDeed::BankRobbery, 1, TEXT("{Place} LOOTED; {Who} NAMED BY WITNESSES"), TEXT("Witnesses picked {who} from photographs after the robbery of {place} {day}. The loss is put at {amount}. A line of depositors formed before noon. The bank has asked them to be patient, a thing it has not always been with them.") },
		{ EBCDeed::BankRobbery, 2, TEXT("MASKED BANDITS EMPTY {Place}"), TEXT("Persons unknown robbed {place} {day} of {amount}. Nobody saw a face. Several saw the guns. The sheriff asks anyone who noticed a strange car to telephone, and asks the rest not to.") },
		{ EBCDeed::Robbery, 1, TEXT("{Who} HOLD UP {Place}"), TEXT("{who} held up {place} {day} and drove off with {amount}. The keeper says it was not much and that it was all there was.") },
		{ EBCDeed::Robbery, 2, TEXT("HOLD-UP AT {Place}"), TEXT("Somebody took {amount} from {place} {day} at the point of a gun. The keeper has engaged a man with a shotgun and regrets that prices will go up to pay him.") },
		{ EBCDeed::Mugging, 0, TEXT("ROBBED IN BROAD STREET"), TEXT("{victim} was relieved of money {where} {day}. The police advise citizens to carry less, which most already do.") },
		{ EBCDeed::Assault, 0, TEXT("{Victim} BEATEN"), TEXT("{victim} was set upon {where} {day}. Neighbours have sent soup.") },
		{ EBCDeed::Murder, 1, TEXT("{Victim} SLAIN; {Who} SOUGHT"), TEXT("{victim} was killed {where} {day}. Those who were there name {who}. There was coffee still warm on the table. The county has offered a reward, and the family has asked to be left alone.") },
		{ EBCDeed::Murder, 2, TEXT("{Victim} FOUND DEAD"), TEXT("{victim} was found dead of gunshot wounds {where} {day}. Nobody has come forward. Somebody knows, the coroner said, and he looked at the crowd for some time.") },
		{ EBCDeed::OfficerKilled, 1, TEXT("OFFICER SHOT DOWN; {Who} HUNTED IN FOUR STATES"), TEXT("An officer of the law was shot {where} {day}. {who} are named in the warrant. He had eleven years of service and a boy who wanted to be a policeman. Every county on the road has been wired.") },
		{ EBCDeed::OfficerKilled, 2, TEXT("OFFICER KILLED, SLAYER UNKNOWN"), TEXT("An officer was killed {where} {day}. The department will bury him on Saturday. Shops along the route have been asked to close, and have said they would have done so without being asked.") },
		{ EBCDeed::Arson, 0, TEXT("{Place} BURNS"), TEXT("Fire gutted {place} {day}. The engine came when the roof was already in the cellar. The marshal found a can that did not belong there.") },
		{ EBCDeed::Explosion, 0, TEXT("BLAST AT {Place}"), TEXT("A charge of dynamite went off at {place} {day}. Windows are out for two streets. A hen that was thought dead has been seen walking.") },
		{ EBCDeed::RunOver, 0, TEXT("STRUCK BY SPEEDING CAR"), TEXT("{victim} was struck by an automobile {where} {day}. The driver did not stop. Witnesses agree on the speed and on nothing else.") },
		{ EBCDeed::HostageTaken, 0, TEXT("TAKEN AT GUNPOINT"), TEXT("{victim} was carried off at the point of a gun {where} {day}. Officers followed as far as the county line.") },
		{ EBCDeed::HostageFreed, 0, TEXT("HOSTAGE HOME, UNHARMED"), TEXT("{victim} came home on foot {day} without a scratch, and with money for the bus that the kidnappers had pressed on them. The sheriff calls this a trick. He was not able to say what the trick was.") },
		{ EBCDeed::Kindness, 1, TEXT("BANDITS PAY POOR FAMILY'S BILLS"), TEXT("People {where} tell of money left by {who}, and of nothing asked for it. The pastor will not say from the pulpit what he thinks of that. He was seen to smile.") },
		{ EBCDeed::Kindness, 2, TEXT("MONEY LEFT AT DOOR BY STRANGER"), TEXT("A sum of money was left {where} {day} by somebody who did not give a name. The sheriff would like to know where it came from. The family would not.") },
		{ EBCDeed::Escape, 1, TEXT("{Who} SLIP THE NET AGAIN"), TEXT("Police lost {who} {where} {day} after a chase that cost the county two fenders and a mailbox. A search goes on. It has been going on for some time.") },
		{ EBCDeed::Arrest, 1, TEXT("{Who} BEHIND BARS"), TEXT("{who} was locked up {day}. The jailer has bought a second padlock. A crowd stood in the street until dark, and it was not clear which side it was on.") },
		{ EBCDeed::Betrayal, 1, TEXT("LAW ACTS ON TIP; NEST OF {Who} RAIDED"), TEXT("Officers went {where} {day} on the word of a citizen who asks not to be named. {who} had been there. The stove was warm.") }
	};

	FString Capitals(const FString& Text)
	{
		return Text.ToUpper();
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

FBCNewsStory UBCLifeStateComponent::Compose(const FBCPublicFact& Fact, FName PaperTown) const
{
	FBCNewsStory Story;
	if (Fact.Deed == EBCDeed::Mission)
	{
		Story = MissionStory(Fact);
	}
	else if (Fact.Deed == EBCDeed::Story)
	{
		Story.Headline = Fact.Headline;
		Story.Body = Fact.Body;
	}
	else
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
			const FString Place = BCLife::PlaceName(this, Fact.Place);
			const FString Who = WhoText(Fact);
			const bool bVictimKnown = !Fact.Victim.IsNone();
			const FString Victim = bVictimKnown ? GetResidentName(Fact.Victim) : Fact.Deed == EBCDeed::Murder && Fact.Amount > 1 ? FString::Printf(TEXT("%d people"), Fact.Amount) : FString(TEXT("a citizen"));
			// The day of the week, as it stood in the first line.
			const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromHours(Fact.Hours);
			static const TCHAR* const Days[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };
			const int32 Hour = Date.GetHour();
			const FString Day = FString::Printf(TEXT("on %s %s"), Days[FMath::Clamp(static_cast<int32>(Date.GetDayOfWeek()), 0, 6)], Hour < 5 ? TEXT("before dawn") : Hour < 12 ? TEXT("morning") : Hour < 18 ? TEXT("afternoon") : TEXT("night"));
			const FString Amount = Fact.Amount > 0 ? BCLife::Money(Fact.Amount) : FString(TEXT("an amount that was not given out"));

			Story.Headline = Form.Headline;
			Story.Body = Form.Body;
			for (FString* Text : { &Story.Headline, &Story.Body })
			{
				const bool bHead = Text == &Story.Headline;
				const auto Put = [Text, bHead](const TCHAR* Key, const FString& Value)
				{
					const FString Word = bHead ? Capitals(Value) : Value;
					Text->ReplaceInline(Key, *Word, ESearchCase::IgnoreCase);
				};
				Put(TEXT("{who}"), Who);
				Put(TEXT("{where}"), Place.IsEmpty() ? FString(TEXT("on the open road")) : TEXT("at ") + Place);
				Put(TEXT("{place}"), Place.IsEmpty() ? FString(TEXT("a roadside store")) : Place);
				Put(TEXT("{victim}"), Victim);
				Put(TEXT("{amount}"), bHead && Fact.Amount <= 0 ? FString(TEXT("cash")) : Amount);
				Put(TEXT("{day}"), Day);
				if (!bHead && Text->Len() > 0)
				{
					(*Text)[0] = FChar::ToUpper((*Text)[0]);
				}
			}
			// One bandit takes, two take.
			if (Fact.Names.Num() == 1)
			{
				Story.Headline.ReplaceInline(TEXT(" TAKE "), TEXT(" TAKES "), ESearchCase::CaseSensitive);
				Story.Headline.ReplaceInline(TEXT(" HOLD UP "), TEXT(" HOLDS UP "), ESearchCase::CaseSensitive);
				Story.Headline.ReplaceInline(TEXT(" SLIP THE "), TEXT(" SLIPS THE "), ESearchCase::CaseSensitive);
				Story.Body.ReplaceInline(TEXT(" are named in the warrant"), TEXT(" is named in the warrant"), ESearchCase::CaseSensitive);
			}
		}
	}
	Story.Paper = BCLife::PaperName(PaperTown);
	Story.Day = Fact.PrintDay;
	Story.Importance = Fact.Importance;
	Story.Deed = Fact.Deed;
	Story.Place = Fact.Place;
	return Story;
}

FString UBCLifeStateComponent::ComposeRadio(const FBCPublicFact& Fact) const
{
	const FString Place = BCLife::PlaceName(this, Fact.Place);
	const FString Where = Place.IsEmpty() ? FString(TEXT("on the open road")) : TEXT("at ") + Place;
	const FString Who = WhoText(Fact);
	const FString Victim = Fact.Victim.IsNone() ? FString(TEXT("a man")) : GetResidentName(Fact.Victim);
	switch (Fact.Deed)
	{
	case EBCDeed::BankRobbery:
		return FString::Printf(TEXT("The robbery %s. The bank gives the loss as %s. %s."), *Where, Fact.Amount > 0 ? *BCLife::Money(Fact.Amount) : TEXT("still being counted"), Fact.Names.Num() > 0 ? *(TEXT("Police are looking for ") + Who) : TEXT("Nobody saw a face"));
	case EBCDeed::Robbery:
		return FString::Printf(TEXT("A hold-up %s by %s. Keep your doors locked, friends, and your radio on."), *Where, *Who);
	case EBCDeed::Murder:
		return FString::Printf(TEXT("We are sorry to report that %s has been killed %s. %s"), *Victim, *Where, Fact.Names.Num() > 0 ? *FString::Printf(TEXT("Officers want to speak to %s."), *Who) : TEXT("There is no name yet."));
	case EBCDeed::OfficerKilled:
		return FString::Printf(TEXT("An officer has been shot dead %s. %s"), *Where, Fact.Names.Num() > 0 ? *FString::Printf(TEXT("The names on the wire are %s. Do not go near them."), *Who) : TEXT("Every road is being watched."));
	case EBCDeed::Arson:
		return FString::Printf(TEXT("Fire tonight %s. The smoke can be seen from the highway."), *Where);
	case EBCDeed::Explosion:
		return FString::Printf(TEXT("If that was your window: it was dynamite, %s."), *Where);
	case EBCDeed::HostageTaken:
		return FString::Printf(TEXT("%s has been taken by armed persons %s. If you see them, do nothing, and then telephone."), *Victim, *Where);
	case EBCDeed::HostageFreed:
		return FString::Printf(TEXT("Good news for once. %s is home and unharmed."), *Victim);
	case EBCDeed::Escape:
		return FString::Printf(TEXT("The police have lost %s again, %s. You did not hear me laugh."), *Who, *Where);
	case EBCDeed::Arrest:
		return FString::Printf(TEXT("%s, arrested. It is official, and we shall see for how long."), *Who);
	case EBCDeed::Kindness:
		return FString::Printf(TEXT("And somebody has been paying other people's bills %s. This next song is for them, whoever they are."), *Where);
	case EBCDeed::Betrayal:
		return FString::Printf(TEXT("A citizen's word sent the law out %s, after %s. The bed was still warm."), *Where, *Who);
	case EBCDeed::Mission:
	{
		const FBCNewsStory Story = MissionStory(Fact);
		return Story.Body.IsEmpty() ? Story.Headline : Story.Body;
	}
	case EBCDeed::Story:
		return Fact.Body.IsEmpty() ? Fact.Headline : Fact.Body;
	default:
		return FString();
	}
}
