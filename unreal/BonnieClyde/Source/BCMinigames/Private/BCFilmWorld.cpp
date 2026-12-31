// Second half of UBCFilmComponent: who sees the pictures. Counters, the law, the papers, walls and floors, and people who own a camera themselves.

#include "BCDates.h"
#include "BCTestMap.h"
#include "BCFilmComponent.h"

#include "BCDataSubsystem.h"
#include "BCFilmPlayerComponent.h"
#include "BCFilmPrint.h"
#include "BCGameFramework.h"
#include "BCMinigamePlayerComponent.h"
#include "CollisionQueryParams.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	const FName Opener(TEXT("darkroom_outfit"));
	const FName Tubes(TEXT("darkroom_chemicals"));
	constexpr int32 MostOnWalls = 24;

	FBCInteractOption& Offer(TArray<FBCInteractOption>& Out, const TCHAR* Action, const FString& Label, float Hold, int32 Order)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = FName(Action);
		Option.Label = FText::FromString(Label);
		Option.Hold = Hold;
		Option.Order = Order;
		Option.Range = 240.f;
		return Option;
	}

	FString Dollars(int32 Cents)
	{
		return Cents <= 0 ? FString(TEXT("nothing")) : Cents < 100 ? FString::Printf(TEXT("%dc"), Cents) : FString::Printf(TEXT("$%d.%02d"), Cents / 100, Cents % 100);
	}

	bool IsAble(const APawn* Pawn)
	{
		const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Pawn);
		return Body && Body->GetCondition() == EBCCondition::Able;
	}

	/** Letters can be posted here. */
	bool TakesMail(const FBCPlace* Place)
	{
		static const TSet<FName> Uses = { TEXT("general"), TEXT("drugs"), TEXT("train_station"), TEXT("hotel"), TEXT("newspaper"), TEXT("feed") };
		return Place && Uses.Contains(Place->Use);
	}
}

// ---------------------------------------------------------------- counters

const FBCFilmLab* UBCFilmComponent::LabAt(const FBCPlace& Place) const
{
	const FBCFilmLab* Lab = Labs.Find(Place.Id);
	Lab = Lab ? Lab : Labs.Find(Place.LocationId);
	return Lab ? Lab : LabsByUse.Find(Place.Use);
}

const FBCPlace* UBCFilmComponent::CounterOf(const FBCInteractTarget& Target) const
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = nullptr;
	if (const FBCMark* Mark = Things && Target.Fixture != 0 ? Things->FindMark(Target.Fixture) : nullptr)
	{
		Place = Mark->Kind == TEXT("counter") && Things->GetPlaces().IsValidIndex(Mark->Building) ? &Things->GetPlaces()[Mark->Building] : nullptr;
	}
	else if (const IBCAIPerson* Person = Things ? Cast<IBCAIPerson>(Target.Actor.Get()) : nullptr)
	{
		const FBCPlace* Here = Things->FindPlaceAt(Target.Actor->GetActorLocation(), 0.f);
		const FBCFilmLab* Lab = Here ? LabAt(*Here) : nullptr;
		const bool bServes = Lab && Person->IsAliveAndUp() && (Person->GetAIRole() == EBCAIRole::Clerk || (!Lab->Keeper.IsNone() && Person->GetPersonId() == Lab->Keeper));
		Place = bServes ? Here : nullptr;
	}
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (!Place || !LabAt(*Place) || (Economy && Economy->GetRobberies().ContainsByPredicate([Place](const FBCRobberyView& Job) { return Job.Place == Place->Id && Job.Phase != EBCRobberyPhase::Over; })))
	{
		return nullptr;
	}
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	return State && Place->IsOpenAt(State->Hour) ? Place : nullptr;
}

FBCFilmOrder* UBCFilmComponent::OrderAt(FName Place, bool bShort)
{
	return Orders.FindByPredicate([Place, bShort](const FBCFilmOrder& Order) { return Order.Place == Place && Order.bShort == bShort; });
}

const FBCFilmOrder* UBCFilmComponent::OrderAt(FName Place, bool bShort) const
{
	return Orders.FindByPredicate([Place, bShort](const FBCFilmOrder& Order) { return Order.Place == Place && Order.bShort == bShort; });
}

FString UBCFilmComponent::PickLine(const TCHAR* Event) const
{
	const TArray<FString>* Known = Lines.Find(FName(Event));
	return Known && Known->Num() > 0 ? (*Known)[Dice.RandHelper(Known->Num())] : FString();
}

void UBCFilmComponent::SayLine(const FBCPlace& Place, const TCHAR* Event) const
{
	const FString Line = PickLine(Event);
	const FBCFilmLab* Lab = LabAt(Place);
	IBCAIPerson* Speaker = nullptr;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		if (Person && Person->IsAliveAndUp() && Place.Contains(It->GetActorLocation()))
		{
			const bool bKeeper = Lab && !Lab->Keeper.IsNone() && Person->GetPersonId() == Lab->Keeper;
			if (bKeeper || (Person->GetAIRole() == EBCAIRole::Clerk && !Speaker))
			{
				Speaker = Person;
			}
			if (bKeeper)
			{
				break;
			}
		}
	}
	if (Speaker && !Line.IsEmpty())
	{
		Speaker->Say(Line);
	}
}

void UBCFilmComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (!By)
	{
		return;
	}
	if (Target.Actor)
	{
		const FBCFilmSnapper* Snapper = Snappers.FindByPredicate([&Target](const FBCFilmSnapper& One) { return One.Person && One.Person == Target.Actor; });
		if (Snapper)
		{
			FBCInteractOption& Buy = Offer(Out, TEXT("film_buy"), TEXT("Two dollars for the film in your camera"), 0.f, 6);
			const ABCPlayerState* Player = PlayerOf(By);
			if (!Player || Player->Money < 200)
			{
				Buy.Refusal = FText::FromString(TEXT("You don't have two dollars"));
			}
			FBCInteractOption& Grab = Offer(Out, TEXT("film_grab"), TEXT("Take the film out of his camera"), 1.2f, 7);
			Grab.bCrime = true;
			Grab.Clip = TEXT("search");
		}
	}
	const FBCPlace* Place = CounterOf(Target);
	const FBCFilmLab* Lab = Place ? LabAt(*Place) : nullptr;
	if (!Lab)
	{
		return;
	}
	if (InPocket(By, FilmItem) != INDEX_NONE && !OrderAt(Place->Id, false))
	{
		Offer(Out, TEXT("film_hand"), Lab->Price > 0 ? FString::Printf(TEXT("Have a roll of film developed, %s"), *Dollars(Lab->Price)) : FString(TEXT("Ask whether the X-ray room is free tonight")), 0.f, 12);
	}
	if (OrderAt(Place->Id, false))
	{
		Offer(Out, TEXT("film_fetch"), TEXT("Ask for your pictures"), 0.f, 11);
	}
	if (OrderAt(Place->Id, true))
	{
		Offer(Out, TEXT("film_short"), TEXT("Ask where the other picture is"), 0.f, 10);
	}
	if (InPocket(By, NegativeItem) != INDEX_NONE && Lab->Print > 0)
	{
		Offer(Out, TEXT("film_more"), FString::Printf(TEXT("One more print of each, %s apiece"), *Dollars(Lab->Print)), 0.f, 13);
	}
}

bool UBCFilmComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	if (!Action.ToString().StartsWith(TEXT("film_")))
	{
		return false;
	}
	bOutWorked = false;
	ABCPlayerState* Player = PlayerOf(By);
	if (!Player)
	{
		return true;
	}
	FString Text;
	if (Action == TEXT("film_buy") || Action == TEXT("film_grab"))
	{
		const int32 Index = Snappers.IndexOfByPredicate([&Target](const FBCFilmSnapper& One) { return One.Person && One.Person == Target.Actor; });
		if (Index == INDEX_NONE || (Action == TEXT("film_buy") && !Player->AddMoney(-200)))
		{
			return true;
		}
		const int32 Roll = Snappers[Index].Roll;
		IBCAIPerson* Man = Cast<IBCAIPerson>(Snappers[Index].Person.Get());
		const FVector Where = Snappers[Index].Person->GetActorLocation();
		Snappers.RemoveAt(Index);
		MarkSnappers();
		Give(Player, BCFilm::Numbered(FilmItem, Roll), 1);
		if (Man && Man->IsAliveAndUp())
		{
			Man->Say(PickLine(TEXT("sold")));
		}
		if (Action == TEXT("film_grab"))
		{
			if (IBCLawInterface* Law = IBCLawInterface::Get(this))
			{
				FBCCrimeReport Report;
				Report.Crime = TEXT("mugging");
				Report.Offender = By;
				Report.Victim = Target.Actor;
				Report.Location = Where;
				Report.Severity = 0.3f;
				Law->ReportCrime(Report);
			}
		}
		bOutWorked = true;
		return true;
	}
	const FBCPlace* Place = CounterOf(Target);
	const FBCFilmLab* Lab = Place ? LabAt(*Place) : nullptr;
	if (!Lab)
	{
		return true;
	}
	if (Action == TEXT("film_hand"))
	{
		bOutWorked = HandIn(*Place, By, Text);
	}
	else if (Action == TEXT("film_fetch"))
	{
		bOutWorked = Fetch(*Place, By, Text);
	}
	else if (Action == TEXT("film_short"))
	{
		if (const FBCFilmOrder* Order = OrderAt(Place->Id, true))
		{
			// He had not thought anybody would count.
			const int32 Roll = Order->Roll;
			const int32 Print = Roll * 10 + Order->Missing;
			Orders.RemoveAll([Roll](const FBCFilmOrder& One) { return One.Roll == Roll; });
			MarkOrders();
			Give(Player, BCFilm::Numbered(PrintItem, Print), 1);
			SayLine(*Place, TEXT("caught"));
			bOutWorked = true;
		}
	}
	else if (Action == TEXT("film_more"))
	{
		const int32 Number = InPocket(By, NegativeItem);
		const FBCFilmRoll* Found = FindRoll(Number);
		int32 Good = 0;
		for (int32 Frame = 0; Found && Frame < Found->Frames.Num(); ++Frame)
		{
			Good += Found->Prints(Frame) ? 1 : 0;
		}
		if (Good == 0)
		{
			Text = TEXT("None of these pictures can be printed");
		}
		else if (!Player->AddMoney(-static_cast<int64>(Good * Lab->Print)))
		{
			Text = TEXT("You don't have that much");
		}
		else
		{
			const FBCFilmRoll Roll = *Found;
			for (int32 Frame = 0; Frame < Roll.Frames.Num(); ++Frame)
			{
				if (Roll.Prints(Frame))
				{
					Give(Player, BCFilm::Numbered(PrintItem, Number * 10 + Frame), 1);
				}
			}
			Text = FString::Printf(TEXT("%d prints, still damp"), Good);
			bOutWorked = true;
		}
	}
	OutMessage = FText::FromString(Text);
	return true;
}

bool UBCFilmComponent::HandIn(const FBCPlace& Place, APawn* By, FString& OutText)
{
	ABCPlayerState* Player = PlayerOf(By);
	const FBCFilmLab* Lab = LabAt(Place);
	const int32 Number = InPocket(By, FilmItem);
	const FBCFilmRoll* Roll = FindRoll(Number);
	if (!Player || !Lab || Number == INDEX_NONE || OrderAt(Place.Id, false))
	{
		return false;
	}
	if (!Roll || Roll->Frames.IsEmpty())
	{
		OutText = TEXT("There's nothing on it yet");
		return false;
	}
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const bool bTrusted = Lab->Trust >= 0.f && Life && !Lab->Keeper.IsNone() && Life->GetOpinion(Lab->Keeper, Player->CastId) >= Lab->Trust;
	if (Lab->Trust >= 0.f && !bTrusted && Lab->Price <= 0)
	{
		SayLine(Place, TEXT("refuse"));
		return false;
	}
	const int32 Price = bTrusted ? 0 : Lab->Price;
	if (Price > 0 && Player->Money < Price)
	{
		OutText = TEXT("You don't have that much");
		return false;
	}
	if (!Take(Player, BCFilm::Numbered(FilmItem, Number), 1))
	{
		return false;
	}
	if (Price > 0)
	{
		Player->AddMoney(-Price);
	}
	const float Now = Hours();
	const float Midnight = FMath::FloorToFloat(Now / 24.f) * 24.f;
	FBCFilmOrder& Order = Orders.AddDefaulted_GetRef();
	Order.Roll = Number;
	Order.Place = Place.Id;
	Order.Keeper = Life && !Place.LocationId.IsNone() ? Life->GetKeeper(Place.LocationId) : NAME_None;
	Order.Cast = Player->CastId;
	Order.bTrusted = bTrusted;
	// In by ten, out by five; a studio in an afternoon; by post, when the post comes.
	Order.ReadyAt = Lab->Hours > 0.f ? Now + Lab->Hours : Midnight + (Now - Midnight < 10.f ? 17.f : 41.f);
	Order.SeenAt = Lab->bMail ? Order.ReadyAt - 14.f : FMath::Max(Now + 0.5f, Order.ReadyAt - 2.f);
	MarkOrders();
	SayLine(Place, bTrusted ? TEXT("trust") : TEXT("taken"));
	const FString Ticket = FMath::FloorToInt32(Order.ReadyAt / 24.f) == FMath::FloorToInt32(Now / 24.f) ? TEXT("today") : Order.ReadyAt - Midnight < 48.f ? TEXT("tomorrow") : TEXT("in a few days");
	OutText = FString::Printf(TEXT("A paper ticket: ready %s at %s"), *Ticket, *BCDates::TimeText(FMath::RoundToInt32(FMath::Fmod(Order.ReadyAt, 24.f)) % 24, 0));
	return true;
}

bool UBCFilmComponent::Fetch(const FBCPlace& Place, APawn* By, FString& OutText)
{
	ABCPlayerState* Player = PlayerOf(By);
	FBCFilmOrder* Order = OrderAt(Place.Id, false);
	const float Now = Hours();
	if (!Player || !Order)
	{
		return false;
	}
	const bool bExpected = Order->Clerk == EBCFilmClerk::Called && Now < Order->ComesAt + 10.f;
	const auto Warn = [this, &Place]()
	{
		// The men who were told to wait for whoever fetches them.
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			Law->SpawnPolice(TEXT("deputy"), Place.GetDoorLocation(), 1);
		}
	};
	if (Order->bSeized)
	{
		SayLine(Place, TEXT("seized"));
		const int32 Roll = Order->Roll;
		Orders.RemoveAll([Roll](const FBCFilmOrder& One) { return One.Roll == Roll; });
		MarkOrders();
		if (bExpected)
		{
			Warn();
		}
		return false;
	}
	const IBCCombatantInterface* Gun = IBCCombatantInterface::Get(By);
	const bool bGun = Gun && Gun->IsAimingWeapon();
	if (Now < Order->ReadyAt && !(bGun && Order->Clerk != EBCFilmClerk::NotSeen))
	{
		SayLine(Place, TEXT("wait"));
		return false;
	}
	if (bExpected && !Order->bStalled && !bGun)
	{
		// He plays for time, and he is no actor. Whoever asks again, or shows a gun, gets them.
		Order->bStalled = true;
		SayLine(Place, TEXT("nervous"));
		Warn();
		return false;
	}
	const FBCFilmOrder Mine = *Order;
	Orders.RemoveAll([&Mine](const FBCFilmOrder& One) { return One.Roll == Mine.Roll; });
	const FBCFilmRoll* Roll = FindRoll(Mine.Roll);
	const bool bOneShort = Mine.Clerk == EBCFilmClerk::Kept && Now < Mine.ComesAt && Roll && Roll->Prints(Mine.Missing);
	Develop(Mine.Roll, 0, Player, bOneShort ? Mine.Missing : INDEX_NONE);
	if (bOneShort)
	{
		FBCFilmOrder& Left = Orders.Add_GetRef(Mine);
		Left.bShort = true;
		SayLine(Place, TEXT("short"));
	}
	else
	{
		SayLine(Place, Mine.Clerk == EBCFilmClerk::Quiet ? TEXT("quiet") : TEXT("ready"));
	}
	MarkOrders();
	OutText = TEXT("An envelope with your pictures. The negatives are in the back pocket of it");
	return true;
}

void UBCFilmComponent::Look(FBCFilmOrder& Order)
{
	Order.Clerk = EBCFilmClerk::Quiet;
	const FBCFilmRoll* Roll = FindRoll(Order.Roll);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = Things ? Things->FindPlace(Order.Place) : nullptr;
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	if (!Roll || !Place || !Word || Order.bTrusted)
	{
		return;
	}
	TArray<FName> Faces;
	int32 Best = INDEX_NONE;
	FacesOf(*Roll, INDEX_NONE, Faces, Best);
	const FVector Door = Place->GetDoorLocation();
	const FName Town = Word->TownAt(Door);
	// He knows whom his town knows, from the paper and from the wall. Otherwise he sees strangers, perhaps with guns.
	const bool bKnows = Faces.ContainsByPredicate([&](FName Face) { return Word->TownKnows(Town, Face); });
	bool bGuns = false;
	for (const FBCFilmFrame& Frame : Roll->Frames)
	{
		bGuns |= Frame.People.ContainsByPredicate([](const FBCFilmPerson& Person) { return Person.bGun && Person.bFace; });
	}
	if (Faces.IsEmpty() || (!bKnows && !bGuns))
	{
		return;
	}
	FNature Nature;
	Nature.Call = 0.25f;
	Nature.Talk = 0.2f;
	Nature.Keep = 0.15f;
	float Liking = 0.f;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Resident = Data && !Order.Keeper.IsNone() ? Data->FindEntry(TEXT("residents"), Order.Keeper) : nullptr;
	if (Resident.IsValid())
	{
		TArray<FString> Traits;
		Resident->TryGetStringArrayField(TEXT("traits"), Traits);
		for (const FString& Trait : Traits)
		{
			if (const FNature* One = Natures.Find(FName(*Trait)))
			{
				Nature.Call += One->Call;
				Nature.Talk += One->Talk;
				Nature.Keep += One->Keep;
			}
		}
		const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		Liking = Life ? Life->GetOpinion(Order.Keeper, Order.Cast) : 0.f;
	}
	// A friend looks away. Somebody who was hurt by them does not. Strangers with guns are a hunting trip, more often than not.
	const float Share = FMath::Clamp(1.f - Liking / 45.f, 0.f, 1.6f) * (bKnows ? 1.f : 0.45f);
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const bool bLine = !Law || Place->LocationId.IsNone() || Law->IsPhoneWorking(Place->LocationId);
	const FDesk Desk = DeskAt(Door);
	const IBCLifeInterface* People = IBCLifeInterface::Get(this);
	const FString Who = Order.Keeper.IsNone() || !People ? FString(TEXT("a clerk")) : People->GetResidentName(Order.Keeper);
	const float Roll01 = Dice.FRand();
	if (Roll01 < Nature.Call * Share && bLine && !Desk.Office.IsNone())
	{
		Order.Clerk = EBCFilmClerk::Called;
		Order.ComesAt = Order.SeenAt + 1.f;
		// Over a wire goes what he says he saw. The pictures themselves lie in the drawer until somebody has driven there.
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Sighting;
		Note.Crime = TEXT("suspicion");
		Note.Truth = Faces;
		for (const FName Face : Faces)
		{
			if (Word->TownKnows(Town, Face))
			{
				Note.Names.Add(Face);
			}
		}
		Note.Place = Place->LocationId;
		Note.Position = Door;
		Note.Who = Who;
		Note.bFace = true;
		Note.Stars = 1.5f;
		Note.Look.CarModel = Roll->Frames[FMath::Max(Best, 0)].CarModel;
		Note.Look.Plate = Roll->Frames[FMath::Max(Best, 0)].Plate;
		IBCWordInterface::Get(this)->Learn(Note, Desk.Office, EBCWordChannel::Call);
	}
	else if (Roll01 < (Nature.Call + Nature.Keep) * Share && Best != INDEX_NONE)
	{
		Order.Clerk = EBCFilmClerk::Kept;
		Order.Missing = Best;
		Order.ComesAt = Order.ReadyAt + 12.f;
	}
	else if (Roll01 < (Nature.Call + Nature.Keep + Nature.Talk) * Share)
	{
		Order.Clerk = EBCFilmClerk::Talked;
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Sighting;
		Note.Crime = TEXT("suspicion");
		Note.Truth = Faces;
		Note.Names = bKnows ? Faces : TArray<FName>();
		Note.Place = Place->LocationId;
		Note.Position = Door;
		Note.Who = Who;
		Note.Stars = 0.5f;
		Note.Weight = 0.4f;
		IBCWordInterface::Get(this)->Learn(Note, FName(*(TEXT("town_") + Town.ToString())), EBCWordChannel::Talk);
	}
}

void UBCFilmComponent::TickOrders(float Now)
{
	bool bChanged = false;
	for (int32 Index = Orders.Num() - 1; Index >= 0; --Index)
	{
		FBCFilmOrder& Order = Orders[Index];
		if (Order.Clerk == EBCFilmClerk::NotSeen && Now >= Order.SeenAt)
		{
			Look(Order);
		}
		if (Order.Clerk == EBCFilmClerk::Called && !Order.bSeized && Now >= Order.ComesAt)
		{
			// The deputy with the paper. He carries the envelope to the office himself.
			Order.bSeized = true;
			if (FBCFilmRoll* Roll = EditRoll(Order.Roll))
			{
				Roll->bDeveloped = true;
			}
			FBCFilmEvidence& Found = Archive.Evidence.AddDefaulted_GetRef();
			Found.Item = BCFilm::Numbered(NegativeItem, Order.Roll);
			const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
			const FBCPlace* Place = Things ? Things->FindPlace(Order.Place) : nullptr;
			Found.Shelf = Place ? Place->GetDoorLocation() : FVector::ZeroVector;
			Found.Found = Place ? Place->LocationId : NAME_None;
			Found.Due = Now + 1.f;
		}
		if (Order.Clerk == EBCFilmClerk::Kept && Now >= Order.ComesAt)
		{
			Order.Clerk = EBCFilmClerk::Quiet;
			const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
			const FBCPlace* Place = Things ? Things->FindPlace(Order.Place) : nullptr;
			const FBCFilmRoll* Roll = FindRoll(Order.Roll);
			if (Place && Roll)
			{
				const FDesk Desk = DeskAt(Place->GetDoorLocation());
				TArray<FName> Named;
				if (Tell(*Roll, Order.Missing, Desk.Paper, EBCWordChannel::Mail, TEXT("a reader"), false, Named) > 0)
				{
					Write(TEXT("sold"), *Roll, Order.Missing, Named, NAME_None, Desk, 0);
				}
			}
			if (Order.bShort)
			{
				Orders.RemoveAt(Index);
				bChanged = true;
			}
		}
	}
	if (bChanged)
	{
		MarkOrders();
	}
}

// ---------------------------------------------------------------- the law and the papers

UBCFilmComponent::FDesk UBCFilmComponent::DeskAt(const FVector& Where) const
{
	FDesk Desk;
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	Desk.Office = Word ? Word->OfficeAt(Where) : FName();
	// Stringtown reads the paper of Dallas.
	const FName Town = Desk.Office == TEXT("joplin") || Desk.Office == TEXT("gibsland") || Desk.Office == TEXT("boise") ? Desk.Office : FName(TEXT("dallas"));
	Desk.Paper = FName(*(TEXT("paper_") + Town.ToString()));
	Desk.PaperTown = Town == TEXT("boise") ? FName(TEXT("boise_city")) : Town;
	return Desk;
}

void UBCFilmComponent::FacesOf(const FBCFilmRoll& Roll, int32 Only, TArray<FName>& Out, int32& OutBest) const
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	OutBest = INDEX_NONE;
	int32 Most = 0;
	for (int32 Frame = 0; Data && Frame < Roll.Frames.Num(); ++Frame)
	{
		if ((Only >= 0 && Frame != Only) || !Roll.Prints(Frame))
		{
			continue;
		}
		int32 Here = 0;
		for (const FBCFilmPerson& Person : Roll.Frames[Frame].People)
		{
			if (Person.bFace && Data->GetCastIds().Contains(Person.Id))
			{
				Out.AddUnique(Person.Id);
				++Here;
			}
		}
		const int32 Worth = Here > 0 ? Here * 100 + Roll.Quality(Frame) : 0;
		if (Worth > Most)
		{
			Most = Worth;
			OutBest = Frame;
		}
	}
}

int32 UBCFilmComponent::Tell(const FBCFilmRoll& Roll, int32 Only, FName Node, EBCWordChannel Channel, const FString& Who, bool bSigned, TArray<FName>& OutNames)
{
	IBCWordInterface* Word = IBCWordInterface::Get(this);
	TArray<FName> Faces;
	int32 Best = INDEX_NONE;
	FacesOf(Roll, Only, Faces, Best);
	if (!Word || Node.IsNone() || Faces.IsEmpty() || Best == INDEX_NONE)
	{
		return 0;
	}
	const FBCFilmFrame& Frame = Roll.Frames[Best];
	const FString Desk = Node.ToString();
	const bool bPaper = Desk.StartsWith(TEXT("paper_"));
	const FName Town = !bPaper ? FName() : Desk == TEXT("paper_boise") ? FName(TEXT("boise_city")) : FName(*Desk.RightChop(6));
	FBCWordNote Note;
	Note.Kind = EBCWordKind::Photograph;
	Note.Crime = TEXT("suspicion");
	Note.Truth = Faces;
	for (const FName Face : Faces)
	{
		// A face alone has no name. This desk has it from an earlier paper, or somebody has written it on the back.
		if (bSigned || (bPaper ? Word->TownKnows(Town, Face) : Word->OfficeNames(Node, Face)))
		{
			Note.Names.Add(Face);
		}
		Note.Stars = FMath::Max(Note.Stars, bPaper ? 0.f : Word->OfficeStars(Node, Face));
	}
	Note.Stars = FMath::Clamp(Note.Stars, 1.5f, 5.f);
	Note.bFace = true;
	Note.Look.CarModel = Frame.CarModel;
	Note.Look.Plate = Frame.Plate;
	Note.Place = Frame.Place;
	Note.Position = Frame.At;
	Note.Hours = Frame.Hours;
	Note.Who = Who;
	Note.Weight = 0.8f;
	OutNames = Note.Names;
	return Word->Learn(Note, Node, Channel);
}

void UBCFilmComponent::Write(const TCHAR* Event, const FBCFilmRoll& Roll, int32 Only, const TArray<FName>& Named, FName Found, const FDesk& Desk, int32 AfterNote)
{
	TArray<const FStory*> Fitting;
	for (const FStory& Story : Stories)
	{
		if (Story.Event == Event)
		{
			Fitting.Add(&Story);
		}
	}
	if (Fitting.IsEmpty())
	{
		return;
	}
	const FStory& Story = *Fitting[Dice.RandHelper(Fitting.Num())];
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const auto PlaceName = [Data](FName Id, const TCHAR* Else)
	{
		const FBCLocation* Location = Data ? Data->FindLocation(Id) : nullptr;
		return Location ? Location->Name : FString(Else);
	};
	FString Who;
	for (int32 Index = 0; Index < Named.Num(); ++Index)
	{
		Who += (Index == 0 ? TEXT("") : Index == Named.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + NameOf(this, Named[Index]);
	}
	Who = Who.IsEmpty() ? FString(TEXT("persons unknown")) : Who;
	TArray<FName> Faces;
	int32 Best = INDEX_NONE;
	FacesOf(Roll, Only, Faces, Best);
	const FString Place = PlaceName(Roll.Frames.IsValidIndex(Best) ? Roll.Frames[Best].Place : NAME_None, TEXT("a place nobody has recognised"));
	const auto Fill = [&](const FString& Text)
	{
		return Text.Replace(TEXT("{WHO}"), *Who.ToUpper(), ESearchCase::CaseSensitive).Replace(TEXT("{Who}"), *(Who.Left(1).ToUpper() + Who.Mid(1)), ESearchCase::CaseSensitive).Replace(TEXT("{who}"), *Who, ESearchCase::CaseSensitive)
			.Replace(TEXT("{place}"), *Place).Replace(TEXT("{found}"), *PlaceName(Found, TEXT("the roadside")));
	};
	FBCFilmNews News;
	News.Note = AfterNote;
	News.Paper = Desk.Paper;
	News.Town = Desk.PaperTown;
	News.Headline = Fill(Story.Headline);
	News.Body = Fill(Story.Body);
	News.Until = Hours() + 96.f;
	Archive.News.Add(News);
}

void UBCFilmComponent::Seized(FName Item, const FVector& Shelf, FName Found)
{
	const FName Base = BCFilm::BaseOf(Item);
	if (!GetOwner()->HasAuthority() || BCFilm::NumberOf(Item) == INDEX_NONE || !IsFilm(Item))
	{
		return;
	}
	FBCFilmEvidence& Mine = Archive.Evidence.AddDefaulted_GetRef();
	Mine.Item = Item;
	Mine.Shelf = Shelf;
	Mine.Found = Found;
	Mine.bInSack = true;
	// A print is looked at over the coffee. A roll goes to the man who does the booking photographs, who works at night.
	Mine.Due = Hours() + (Base == FilmItem ? 12.f : 1.5f);
}

void UBCFilmComponent::TickEvidence(float Now)
{
	for (int32 Index = Archive.Evidence.Num() - 1; Index >= 0; --Index)
	{
		if (Archive.Evidence[Index].Due > Now)
		{
			continue;
		}
		const FBCFilmEvidence Thing = Archive.Evidence[Index];
		Archive.Evidence.RemoveAt(Index);
		if (Thing.bInSack)
		{
			// Is it still there? A sack that has been carried off tells them nothing.
			const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
			TArray<AActor*> Bags;
			if (Things)
			{
				Things->GetBags(Bags);
			}
			const bool bHere = Bags.ContainsByPredicate([&Thing](const AActor* Bag)
			{
				const IBCBagInterface* Sack = Cast<IBCBagInterface>(Bag);
				return Sack && !Sack->GetBagHolder() && FVector::DistSquared(Bag->GetActorLocation(), Thing.Shelf) < FMath::Square(1500.0)
					&& Sack->GetBagContents().Items.ContainsByPredicate([&Thing](const FBCItemStack& Stack) { return Stack.Item == Thing.Item; });
			});
			if (!bHere)
			{
				continue;
			}
		}
		const bool bPrint = BCFilm::BaseOf(Thing.Item) == PrintItem;
		const int32 Number = BCFilm::NumberOf(Thing.Item);
		const FBCFilmRoll* Roll = FindRoll(bPrint ? Number / 10 : Number);
		if (!Roll)
		{
			continue;
		}
		const FDesk Desk = DeskAt(Thing.Shelf);
		TArray<FName> Named;
		const int32 Note = Tell(*Roll, bPrint ? Number % 10 : INDEX_NONE, Desk.Office, EBCWordChannel::Seen, bPrint ? TEXT("a photograph") : TEXT("a roll of film"), false, Named);
		if (Thing.bNoNews)
		{
			continue;
		}
		if (Note > 0)
		{
			Write(TEXT("evidence"), *Roll, bPrint ? Number % 10 : INDEX_NONE, Named, Thing.Found, Desk, Note);
		}
		else if (!bPrint)
		{
			Write(TEXT("evidence_blank"), *Roll, INDEX_NONE, Named, Thing.Found, Desk, 0);
		}
	}
}

void UBCFilmComponent::TickNews(float Now)
{
	if (Archive.News.IsEmpty())
	{
		return;
	}
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	for (int32 Index = Archive.News.Num() - 1; Index >= 0; --Index)
	{
		const FBCFilmNews& News = Archive.News[Index];
		bool bThere = News.Note == 0;
		if (!bThere && Word)
		{
			// Somebody may have taken the picture from the desk before the mail went. Then there is no story.
			TArray<FBCWordNote> File;
			Word->GetFile(News.Paper, File);
			bThere = File.ContainsByPredicate([&News](const FBCWordNote& Note) { return Note.Id == News.Note || Note.Parent == News.Note; });
		}
		if (bThere && Life)
		{
			Life->PublishStory(News.Headline, News.Body, News.Town, 82);
		}
		if (bThere || Now > News.Until)
		{
			Archive.News.RemoveAt(Index);
		}
	}
}

void UBCFilmComponent::TickStory()
{
	// The camera on the windowsill in Joplin. The mission prints its own paper; what was on the roll is what they really took at the quarry.
	const IBCMissionsInterface* Story = Archive.JoplinRoll > 0 ? IBCMissionsInterface::Get(this) : nullptr;
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Station = Data ? Data->FindLocation(TEXT("joplin_police")) : nullptr;
	if (!Story || !Station || Story->GetFlag(TEXT("st_joplin")).IsEmpty())
	{
		return;
	}
	FBCFilmEvidence& Thing = Archive.Evidence.AddDefaulted_GetRef();
	Thing.Item = BCFilm::Numbered(FilmItem, Archive.JoplinRoll);
	Thing.Shelf = Station->Position;
	Thing.Found = TEXT("joplin_hideout");
	Thing.Due = Hours() + 6.f;
	Thing.bNoNews = true;
	Archive.JoplinRoll = 0;
}

// ---------------------------------------------------------------- walls and floors

void UBCFilmComponent::Show(FBCFilmPlaced& Placed)
{
	if (Placed.bPinned)
	{
		const FTransform Where(FRotator(0.f, Placed.Yaw, 0.f), Placed.At);
		ABCFilmPrint* Print = GetWorld()->SpawnActorDeferred<ABCFilmPrint>(ABCFilmPrint::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Print)
		{
			Print->Item = Placed.Item;
			Print->FinishSpawning(Where);
		}
		Placed.Thing = Print;
	}
	else if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		const FName Base = BCFilm::BaseOf(Placed.Item);
		const TCHAR* Label = Base == FilmItem ? TEXT("Roll of film") : Base == NegativeItem ? TEXT("Negatives") : TEXT("Photograph");
		Placed.Thing = Things->SpawnPickup(TEXT("film_dropped"), Placed.Item, 1, Placed.At, FText::FromString(Label));
	}
}

void UBCFilmComponent::PutDown(ABCPlayerState* Player, FName Item, bool bPin)
{
	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	if (!Person || !Things)
	{
		return;
	}
	FBCFilmPlaced Placed;
	Placed.Item = Item;
	Placed.Hours = Hours();
	Placed.bPinned = bPin;
	const FBCPlace* Place = Things->FindPlaceAt(Person->GetActorLocation(), 0.f);
	Placed.Place = Place ? Place->Id : NAME_None;
	const FVector Feet = Person->GetActorLocation() - FVector(0.0, 0.0, Person->GetDefaultHalfHeight());
	const FVector Ahead = Person->GetActorForwardVector().GetSafeNormal2D();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFilmPlace), false, Person);
	FHitResult Hit;
	if (bPin)
	{
		const FVector Eye = Feet + FVector(0.0, 0.0, 155.0);
		if (Archive.Placed.Num() >= MostOnWalls || !GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + Ahead * 220.0, FCollisionObjectQueryParams(ECC_WorldStatic), Params) || FMath::Abs(Hit.ImpactNormal.Z) > 0.3)
		{
			Notify(Player, TEXT("Stand in front of a bare piece of wall"), true);
			return;
		}
		Placed.At = Hit.ImpactPoint + Hit.ImpactNormal * 0.6;
		Placed.Yaw = static_cast<float>(Hit.ImpactNormal.Rotation().Yaw);
	}
	else
	{
		const FVector From = Feet + Ahead * 45.0 + FVector(0.0, 0.0, 90.0);
		const bool bFloor = GetWorld()->LineTraceSingleByChannel(Hit, From, From - FVector(0.0, 0.0, 260.0), ECC_Visibility, Params);
		Placed.At = (bFloor ? Hit.ImpactPoint : Feet) + FVector(0.0, 0.0, 6.0);
	}
	if (!Take(Player, Item, 1))
	{
		return;
	}
	Show(Archive.Placed.Add_GetRef(Placed));
}

void UBCFilmComponent::SearchWalls(FName Place, TArray<FName>& Out)
{
	for (int32 Index = Archive.Placed.Num() - 1; Index >= 0; --Index)
	{
		FBCFilmPlaced& Placed = Archive.Placed[Index];
		if (Placed.Place != Place || !Placed.Thing.IsValid())
		{
			continue;
		}
		Out.Add(Placed.Item);
		Placed.Thing->Destroy();
		Archive.Placed.RemoveAt(Index);
	}
}

void UBCFilmComponent::TickPlaced(float Now)
{
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	for (int32 Index = Archive.Placed.Num() - 1; Index >= 0; --Index)
	{
		FBCFilmPlaced& Placed = Archive.Placed[Index];
		if (!Placed.Thing.IsValid())
		{
			// Somebody has it in the pocket again.
			Archive.Placed.RemoveAt(Index);
			continue;
		}
		const bool bHome = Economy && Economy->GetSafehouses().ContainsByPredicate([&Placed](const FBCSafehouse& House) { return House.Place == Placed.Place; });
		if (bHome || Now - Placed.Hours < 14.f)
		{
			continue;
		}
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APawn* Person = It->Get() ? UBCMinigamePlayerComponent::GetPerson(It->Get()->PlayerState) : nullptr;
			bNear |= Person && FVector::DistSquared(Person->GetActorLocation(), Placed.At) < FMath::Square(8000.0);
		}
		if (bNear)
		{
			continue;
		}
		// Lost. In a town somebody picks it up, and sometimes that is somebody who takes it to the sheriff. On the prairie the wind has it.
		if (Word && !Word->TownAt(Placed.At).IsNone() && Dice.FRand() < 0.5f)
		{
			FBCFilmEvidence& Found = Archive.Evidence.AddDefaulted_GetRef();
			Found.Item = Placed.Item;
			Found.Shelf = Placed.At;
			Found.Found = Placed.Place;
			Found.Due = Now + 14.f;
		}
		Placed.Thing->Destroy();
		Archive.Placed.RemoveAt(Index);
	}
}

// ---------------------------------------------------------------- passers-by with a camera

void UBCFilmComponent::OnRobbery(const FBCEvent& Event)
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	// By daylight, and not every time: a box camera costs two and a half dollars.
	if (State && !BCTestMap::IsLeftOut(GetWorld(), TEXT("film")) && State->Hour > 8.f && State->Hour < 18.f && Snappers.Num() < 2 && Dice.FRand() < 0.3f)
	{
		WatchAt = Event.Position;
		WatchUntil = GetWorld()->GetTimeSeconds() + 120.0;
	}
}

void UBCFilmComponent::TakeSnapshot()
{
	IBCAIService* People = IBCAIService::Get(this);
	const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	if (!People)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerState* Player = It->Get() ? It->Get()->PlayerState.Get() : nullptr;
		APawn* Target = UBCMinigamePlayerComponent::GetPerson(Player);
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Target);
		if (!Body || Body->IsMasked() || FVector::DistSquared(Target->GetActorLocation(), WatchAt) > FMath::Square(4500.0) || (Things && Things->FindPlaceAt(Target->GetActorLocation(), 0.f)))
		{
			continue;
		}
		TArray<AActor*> Witnesses;
		People->GetWitnesses(Target->GetActorLocation(), 3000.f, Target, Witnesses);
		for (AActor* Witness : Witnesses)
		{
			APawn* Man = Cast<APawn>(Witness);
			IBCAIPerson* Person = Cast<IBCAIPerson>(Witness);
			const double Distance = Man ? FVector::Dist(Man->GetActorLocation(), Target->GetActorLocation()) : 0.0;
			if (!Person || Person->GetFaction() != EBCAIFaction::Civilian || Person->GetAIRole() != EBCAIRole::Civilian || Distance < 400.0 || Person->GetBehavior() == EBCAIBehavior::Cower || Person->GetBehavior() == EBCAIBehavior::Ride
				|| Person->GetBehavior() == EBCAIBehavior::Phone || (Story && Story->IsMissionActor(Man)))
			{
				continue;
			}
			const FVector Eye = Man->GetActorLocation() + FVector(0.0, 0.0, 58.0);
			FBCFilmFrame Frame;
			Compose(Man, Eye, (Target->GetActorLocation() + FVector(0.0, 0.0, 40.0) - Eye).GetSafeNormal(), 0.f, Dice.RandRange(35, 74), Frame);
			if (!Frame.People.ContainsByPredicate([](const FBCFilmPerson& One) { return One.bFace; }))
			{
				continue;
			}
			const int32 Roll = NewRoll(NAME_None);
			Expose(Roll, Frame);
			FBCFilmSnapper& Snapper = Snappers.AddDefaulted_GetRef();
			Snapper.Person = Man;
			Snapper.Roll = Roll;
			Snapper.At = Man->GetActorLocation();
			// The drugstore first, the newspaper after that.
			Snapper.Due = Hours() + 20.f;
			MarkSnappers();
			Person->Say(PickLine(TEXT("bystander")));
			WatchUntil = 0.0;
			return;
		}
	}
}

void UBCFilmComponent::TickSnappers(float Now)
{
	if (WatchUntil > GetWorld()->GetTimeSeconds())
	{
		TakeSnapshot();
	}
	for (int32 Index = Snappers.Num() - 1; Index >= 0; --Index)
	{
		if (Snappers[Index].Due > Now)
		{
			continue;
		}
		const FBCFilmSnapper Snapper = Snappers[Index];
		Snappers.RemoveAt(Index);
		MarkSnappers();
		const IBCAIPerson* Man = Cast<IBCAIPerson>(Snapper.Person.Get());
		FBCFilmRoll* Roll = EditRoll(Snapper.Roll);
		if (!Roll || (Man && Man->GetBehavior() == EBCAIBehavior::Dead))
		{
			continue;
		}
		// Developed at the newspaper, and not by the crew: what is on it is not sent to anybody. They read about it.
		FBCFilmRoll Copy = *Roll;
		Copy.bDeveloped = true;
		const FDesk Desk = DeskAt(Snapper.At);
		TArray<FName> Named;
		if (Tell(Copy, INDEX_NONE, Desk.Paper, EBCWordChannel::Call, TEXT("a man with a box camera"), false, Named) > 0)
		{
			Write(TEXT("bystander"), Copy, INDEX_NONE, Named, NAME_None, Desk, 0);
		}
	}
}

// ---------------------------------------------------------------- a thing in the hand

APawn* UBCFilmComponent::SubjectNear(const APawn* By, FName Item) const
{
	const int32 Number = BCFilm::NumberOf(Item);
	const FBCFilmRoll* Roll = FindRoll(Number / 10);
	if (!By || !Roll || !Roll->Frames.IsValidIndex(Number % 10))
	{
		return nullptr;
	}
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		if (Person && Person->IsAliveAndUp() && !Person->GetPersonId().IsNone() && FVector::DistSquared(It->GetActorLocation(), By->GetActorLocation()) < FMath::Square(350.0)
			&& Roll->Frames[Number % 10].People.ContainsByPredicate([Person](const FBCFilmPerson& One) { return One.bFace && One.Id == Person->GetPersonId(); }))
		{
			return *It;
		}
	}
	return nullptr;
}

void UBCFilmComponent::OptionsFor(const ABCPlayerState* Player, FName Item, TArray<FName>& OutIds, TArray<FString>& OutLabels) const
{
	const auto Add = [&](const TCHAR* Id, const FString& Label)
	{
		OutIds.Add(FName(Id));
		OutLabels.Add(Label);
	};
	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = Person && Things ? Things->FindPlaceAt(Person->GetActorLocation(), 100.f) : nullptr;
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const bool bHome = Place && Economy && Economy->GetSafehouses().ContainsByPredicate([Place](const FBCSafehouse& House) { return House.Place == Place->Id; });
	const FName Base = BCFilm::BaseOf(Item);
	if (Base == FilmItem)
	{
		if (Economy && Economy->CountItem(Player, Opener) > 0 && Economy->CountItem(Player, Tubes) > 0)
		{
			Add(TEXT("develop"), IsDark(Person) ? TEXT("Develop it here in the red light") : TEXT("Develop it here (too much light: a cellar, a closet, or wait for night)"));
		}
		Add(TEXT("light"), TEXT("Pull the film out into the light, so nobody can ever see the pictures"));
	}
	else if (Base == PrintItem)
	{
		Add(TEXT("look"), TEXT("Look at it"));
		if (bHome)
		{
			Add(TEXT("pin"), TEXT("Pin it to the wall"));
		}
		if (const APawn* Subject = SubjectNear(Person, Item))
		{
			const IBCAIPerson* Known = Cast<IBCAIPerson>(Subject);
			Add(TEXT("show"), FString::Printf(TEXT("Show it to %s"), Known ? *Known->GetPersonName() : TEXT("them")));
		}
		if (Place && Place->Use == TEXT("newspaper"))
		{
			Add(TEXT("sell"), TEXT("Sell it to the newspaper, with names on the back"));
		}
		else if (TakesMail(Place))
		{
			Add(TEXT("paper"), TEXT("Mail it to the newspaper, with names on the back, 3c"));
		}
		if (TakesMail(Place) && Player && (Player->CastId == TEXT("clyde") || Player->CastId == TEXT("buck") || Player->CastId == TEXT("blanche") || Player->CastId == TEXT("bonnie")))
		{
			Add(TEXT("home"), TEXT("Post it home, 3c"));
		}
		Add(TEXT("burn"), TEXT("Burn it"));
	}
	else
	{
		Add(TEXT("burn"), TEXT("Burn them"));
	}
	Add(TEXT("drop"), TEXT("Put it down here"));
	Add(TEXT("back"), TEXT("Put it back"));
}

bool UBCFilmComponent::UseItem(APlayerState* Player, FName Item, FString& OutText)
{
	ABCPlayerState* Mine = Cast<ABCPlayerState>(Player);
	UBCFilmPlayerComponent* Hands = HandsOf(Player);
	if (!Mine || !Hands || !GetOwner()->HasAuthority())
	{
		return false;
	}
	if (BCFilm::NumberOf(Item) == INDEX_NONE)
	{
		OutText = InPocket(UBCMinigamePlayerComponent::GetPerson(Player), FilmItem) == INDEX_NONE ? TEXT("You need an exposed roll to go with it") : TEXT("Take the roll of film in your hand first");
		return false;
	}
	TArray<FName> Ids;
	TArray<FString> Labels;
	OptionsFor(Mine, Item, Ids, Labels);
	Hands->OpenChoice(Item, Ids, Labels);
	return true;
}

bool UBCFilmComponent::Blackmail(ABCPlayerState* Player, FName Item)
{
	const APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	APawn* Subject = SubjectNear(Person, Item);
	IBCAIPerson* Man = Cast<IBCAIPerson>(Subject);
	const int32 Number = BCFilm::NumberOf(Item);
	const FBCFilmRoll* Roll = FindRoll(Number / 10);
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Man || !Roll || !Life || !Data)
	{
		return false;
	}
	const FBCFilmFrame& Frame = Roll->Frames[Number % 10];
	const FName Id = Man->GetPersonId();
	const TSharedPtr<FJsonObject> Row = Data->FindEntry(TEXT("residents"), Id);
	FString Home;
	FString Work;
	double Wealth = 0.0;
	TArray<FString> Traits;
	if (Row.IsValid())
	{
		Row->TryGetStringField(TEXT("home"), Home);
		Row->TryGetStringField(TEXT("work"), Work);
		Row->TryGetNumberField(TEXT("wealth"), Wealth);
		Row->TryGetStringArrayField(TEXT("traits"), Traits);
	}
	// What is there to be ashamed of: the company, or the house.
	const bool bCompany = Frame.People.ContainsByPredicate([Data](const FBCFilmPerson& One) { return One.bFace && Data->GetCastIds().Contains(One.Id); });
	const FBCLocation* Where = Data->FindLocation(Frame.Place);
	const bool bHouse = Where && Frame.Place.ToString() != Work && Frame.Place.ToString() != Home && (Where->Type == TEXT("speakeasy") || Where->Type == TEXT("dancehall") || Where->Type == TEXT("still") || Where->Type == TEXT("fence") || Where->Type == TEXT("racetrack"));
	if (!bCompany && !bHouse)
	{
		// Only a picture of somebody. That is a present.
		if (Take(Player, Item, 1))
		{
			Life->AddOpinion(Id, Player->CastId, 5.f);
			Notify(Player, FString::Printf(TEXT("%s asks to keep the picture, and you say yes"), *Man->GetPersonName()), false);
		}
		return true;
	}
	const bool bDares = Traits.Contains(TEXT("brave")) || Traits.Contains(TEXT("stubborn")) || (Traits.Contains(TEXT("lawful")) && !Traits.Contains(TEXT("crooked")));
	Life->AddOpinion(Id, Player->CastId, bDares ? -30.f : -22.f);
	if (bDares)
	{
		Man->Say(PickLine(TEXT("dares")));
		if (IBCWordInterface* Word = IBCWordInterface::Get(this))
		{
			FBCWordNote Note;
			Note.Kind = EBCWordKind::Sighting;
			Note.Crime = TEXT("suspicion");
			Note.Truth = { Player->CastId };
			Note.Position = Subject->GetActorLocation();
			Note.Who = Man->GetPersonName();
			Note.bFace = true;
			Note.Stars = 1.5f;
			const FDesk Desk = DeskAt(Subject->GetActorLocation());
			if (Word->TownKnows(Word->TownAt(Subject->GetActorLocation()), Player->CastId))
			{
				Note.Names = { Player->CastId };
			}
			Word->Learn(Note, Desk.Office, EBCWordChannel::Call);
		}
		return true;
	}
	if (!Take(Player, Item, 1))
	{
		return false;
	}
	const int64 Cents = (Wealth > 0.0 ? 4000 : 600) + (bCompany ? 500 : 0) + Dice.RandRange(0, 6) * 100;
	Player->AddMoney(Cents);
	Man->Say(PickLine(TEXT("pays")));
	if (IBCMissionsInterface* Story = IBCMissionsInterface::Get(this))
	{
		Story->AddSympathy(-1.f);
	}
	return true;
}

void UBCFilmComponent::Choose(ABCPlayerState* Player, FName Item, FName Option)
{
	APawn* Person = UBCMinigamePlayerComponent::GetPerson(Player);
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Player);
	if (!GetOwner()->HasAuthority() || !Person || !IsAble(Person) || !Wallet || Wallet->CountItem(Item) <= 0 || Option == TEXT("back"))
	{
		return;
	}
	// Worked out anew: they may have walked away from the counter meanwhile.
	TArray<FName> Ids;
	TArray<FString> Labels;
	OptionsFor(Player, Item, Ids, Labels);
	if (!Ids.Contains(Option))
	{
		return;
	}
	const FName Base = BCFilm::BaseOf(Item);
	const int32 Number = BCFilm::NumberOf(Item);
	const FBCFilmRoll* Roll = FindRoll(Base == PrintItem ? Number / 10 : Number);
	IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	if (Option == TEXT("look"))
	{
		if (UBCFilmPlayerComponent* Hands = HandsOf(Player))
		{
			Hands->ClientLook(Item);
		}
	}
	else if (Option == TEXT("develop"))
	{
		IBCMinigameService* Games = IBCMinigameService::Get(this);
		if (!IsDark(Person))
		{
			Notify(Player, TEXT("There's too much light here. The film would be ruined"), true);
		}
		else if (!Roll || Roll->Frames.IsEmpty())
		{
			Notify(Player, TEXT("There's nothing on it yet"), true);
		}
		else if (Games)
		{
			FBCMinigameRequest Request;
			Request.Game = EBCMinigame::Develop;
			Request.Players.Add(Person);
			Request.Item = Item;
			Request.bOpen = false;
			Request.Label = TEXT("Red light");
			Games->StartMinigame(Request, FBCMinigameDone());
		}
	}
	else if (Option == TEXT("light") || Option == TEXT("burn"))
	{
		if (Take(Player, Item, 1))
		{
			Notify(Player, Option == TEXT("burn") ? TEXT("You pull out the film, and the light ruins the pictures") : TEXT("The film turns gray. All eight pictures are gone"), false);
		}
	}
	else if (Option == TEXT("pin") || Option == TEXT("drop"))
	{
		PutDown(Player, Item, Option == TEXT("pin"));
	}
	else if (Option == TEXT("show"))
	{
		Blackmail(Player, Item);
	}
	else if (Option == TEXT("home"))
	{
		if (Player->Money >= 3 && Take(Player, Item, 1))
		{
			Player->AddMoney(-3);
			if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
			{
				Life->AddOpinion(Player->CastId == TEXT("bonnie") ? FName(TEXT("emma_parker")) : FName(TEXT("cumie_barrow")), Player->CastId, 8.f);
			}
			Notify(Player, TEXT("You mail it for three cents, without a return address"), false);
		}
	}
	else if (Option == TEXT("paper") || Option == TEXT("sell"))
	{
		const FDesk Desk = DeskAt(Person->GetActorLocation());
		TArray<FName> Faces;
		int32 Best = INDEX_NONE;
		if (Roll)
		{
			FacesOf(*Roll, Number % 10, Faces, Best);
		}
		if (Faces.IsEmpty())
		{
			Notify(Player, TEXT("The newspaper doesn't want it. Nobody on it is famous"), true);
			return;
		}
		const bool bSell = Option == TEXT("sell");
		if ((!bSell && Player->Money < 3) || !Take(Player, Item, 1))
		{
			return;
		}
		const FBCFilmRoll Copy = *Roll;
		const FBCFilmFrame& Frame = Copy.Frames[Number % 10];
		TArray<FName> Named;
		Tell(Copy, Number % 10, Desk.Paper, bSell ? EBCWordChannel::Seen : EBCWordChannel::Mail, NameOf(this, Player->CastId), true, Named);
		Write(TEXT("sent"), Copy, Number % 10, Named, NAME_None, Desk, 0);
		const float Fame = Story ? Story->GetFame() : 0.f;
		const int32 Cents = bSell ? 200 + FMath::RoundToInt32(Fame * 14.f * Copy.Quality(Number % 10) / 100.f) : -3;
		Player->AddMoney(Cents);
		if (Story)
		{
			// They wanted to be seen laughing. A gun in the picture is what people remember.
			const bool bGun = Frame.People.ContainsByPredicate([](const FBCFilmPerson& One) { return One.bGun; });
			Story->AddFame(2.f);
			Story->AddSympathy(bGun ? -1.f : 1.5f);
		}
		Notify(Player, bSell ? FString::Printf(TEXT("They paid you %s. It will be in the newspaper, and the police will use it too"), *Dollars(Cents)) : FString(TEXT("You mailed it. Now everybody will know those faces")), false);
	}
}
