// The papers of an arrest, and what there is to do behind bars. Everything here happens to one player only. Friends see where they are and nothing of what was said:
// the words go to the prisoner alone, and what the office learned goes to IBCWordInterface, which decides who else hears of it, and when.

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawMan.h"
#include "BCLawProps.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "BCTestMap.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCFilmInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWordInterface.h"

namespace BCLawDesk
{
	constexpr float SearchSeconds = 2.5f;
	constexpr float PhotoSeconds = 2.f;
	constexpr float PrintSeconds = 2.f;
	/** Then silence is taken for an answer. */
	constexpr float QuestionSeconds = 15.f;
	constexpr int32 BladeCents = 500;
	/** How far somebody hears a call from the window, and how near they must stand to be handed a note or keep watch. */
	constexpr double CallReach = 6000.0;
	constexpr double WatchReach = 800.0;
	/** How near a car must stand to be tied to the bars, how long the rope is, and how fast the car must be going when it pulls tight. */
	constexpr double RopeReach = 900.0;
	constexpr double RopeLength = 1500.0;
	constexpr double PullSpeed = 400.0;
	/** A truck driven by the computer starts more slowly. */
	constexpr double TruckPullSpeed = 250.0;
	/** Seconds from the word until they come: time to say no. */
	constexpr float HelpWay = 20.f;
	/** With less time left than this nobody sets out. */
	constexpr float HelpWorth = 45.f;
	/** How much a companion (0 to 100) or a resident (-100 to 100) must like them. */
	constexpr float HelpLoyalty = 50.f;
	constexpr int32 HelpOpinion = 30;

	/** What a policeman keeps when he finds it in a pocket. From the word "legal" in items.json. */
	bool IsContraband(UBCDataSubsystem* Data, FName Item)
	{
		// photo_print_123 has the row of photo_print.
		const FName Row = BCFilm::BaseOf(Item);
		if (Data)
		{
			for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("items")))
			{
				const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
				FString Text;
				if (Entry.IsValid() && Entry->TryGetStringField(TEXT("id"), Text) && (FName(*Text) == Item || FName(*Text) == Row))
				{
					Text.Reset();
					Entry->TryGetStringField(TEXT("legal"), Text);
					return Text == TEXT("illegal") || Text == TEXT("quiet");
				}
			}
		}
		return false;
	}

	UBCDataSubsystem* DataOf(const UBCLawSubsystem& Law)
	{
		return UBCDataSubsystem::Get(Law.GetWorld());
	}

	/** As it is said in a sentence, with its article. */
	FString PlaceName(const UBCLawSubsystem& Law, FName Id)
	{
		UBCDataSubsystem* Data = UBCDataSubsystem::Get(Law.GetWorld());
		return Data ? Data->GetPlaceText(Id) : FString();
	}

	/** "clyde" to "Clyde", "ma_barker" to "Ma Barker". */
	FString PersonName(FName CastId)
	{
		FString Out;
		bool bStart = true;
		for (const TCHAR Letter : CastId.ToString())
		{
			Out.AppendChar(Letter == TEXT('_') ? TEXT(' ') : (bStart ? FChar::ToUpper(Letter) : Letter));
			bStart = Letter == TEXT('_');
		}
		return Out;
	}

	/** Where this station keeps what it has taken from people. */
	FVector EvidenceAt(const FBCPlace& Station, FString& OutRoom)
	{
		const FBCMark* Best = nullptr;
		int32 BestRank = 9;
		for (const FBCMark& Mark : Station.Marks)
		{
			const int32 Rank = Mark.Kind == TEXT("stash") && Mark.Item == TEXT("stock") ? (Mark.RoomKind == TEXT("back") ? 0 : 1)
				: (Mark.Kind == TEXT("safe") ? 2 : (Mark.Role == TEXT("desk_sergeant") ? 3 : 9));
			if (Rank < BestRank)
			{
				Best = &Mark;
				BestRank = Rank;
			}
		}
		OutRoom = BestRank == 0 ? TEXT("the back room") : (BestRank == 1 ? TEXT("the records room") : (BestRank == 2 ? TEXT("the office, by the safe") : TEXT("the front desk")));
		return Best ? Best->Location : Station.GetDoorLocation();
	}
}

// ---- The papers

void FBCLawCustody::StartBooking(FBCOutlaw& Outlaw)
{
	Outlaw.Booking = FBCLawBooking();
	FBCLawBooking& Desk = Outlaw.Booking;
	Desk.Step = EBCBookStep::Search;
	Desk.Left = BCLawDesk::SearchSeconds;
	Desk.Words = TEXT("Empty your pockets. We keep everything until you leave.");
	const FBCLawMan* Captor = Law.Director().FindMan(Outlaw.Captor.Get());
	Desk.Officer = Captor ? Captor->Name : FString(TEXT("the desk sergeant"));
	Desk.Look = UBCLawSubsystem::LookOf(Outlaw);
	Desk.Stars = FMath::Clamp(FMath::Max(Outlaw.Peak, Outlaw.Shown), 1.f, 5.f);
	Desk.bSearchDue = !Outlaw.Pawn.IsValid() || !Outlaw.PlayerState.IsValid();
	if (!Desk.bSearchDue)
	{
		Search(Outlaw);
		if (BCTestMap::IsTownGame(Law.GetWorld()))
		{
			// The small game has no photograph, no fingers and no questions: at once in the cell, with everything that can be done there.
			Desk.Step = EBCBookStep::Cell;
			Desk.Left = 0.f;
			Desk.Words = Desk.Taken;
		}
	}
}

void FBCLawCustody::BookLater(FBCOutlaw& Outlaw, float Stars)
{
	Outlaw.Booking = FBCLawBooking();
	FBCLawBooking& Desk = Outlaw.Booking;
	Desk.Step = EBCBookStep::Search;
	Desk.Left = BCLawDesk::SearchSeconds;
	Desk.Words = TEXT("Empty your pockets. We keep everything until you leave.");
	Desk.Officer = TEXT("the desk sergeant");
	Desk.Stars = FMath::Clamp(Stars, 1.f, 5.f);
	Desk.bSearchDue = true;
}

void FBCLawCustody::Search(FBCOutlaw& Outlaw)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	APlayerState* Player = Outlaw.PlayerState.Get();
	UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	const FBCPlace* Station = Houses ? Houses->FindPlace(Outlaw.JailId) : nullptr;
	if (!Pawn || !Player || !Station)
	{
		return;
	}
	FBCLawBooking& Desk = Outlaw.Booking;
	FVector Shelf = BCLawDesk::EvidenceAt(*Station, Desk.Room) + FVector(0.0, 0.0, 40.0);
	TArray<FString> Taken;
	Outlaw.Evidence = nullptr;
	Outlaw.EvidenceAt = FVector::ZeroVector;

	// Sacks go to the station as they are: their shares still count for whoever steals them back.
	TArray<AActor*> Sacks;
	Houses->GetCarried(Pawn, Sacks);
	for (AActor* Sack : Sacks)
	{
		IBCBagInterface* Bag = Cast<IBCBagInterface>(Sack);
		FBCBagContents Contents;
		if (Bag && Bag->TakeBag(Contents))
		{
			Outlaw.Evidence = Houses->SpawnBag(Contents, Shelf, nullptr);
			Shelf += FVector(0.0, 0.0, 30.0);
			Taken.Add(TEXT("a sack"));
		}
	}

	UBCDataSubsystem* Data = BCLawDesk::DataOf(Law);
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Law.GetWorld());
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Player);
	FBCBagContents Evidence;
	Evidence.Source = Station->Id;
	Evidence.Weight = 2.f;
	if (Wallet && Economy)
	{
		// A map with crosses on it, or a deed, says where somebody lives.
		const bool bTelling = Wallet->CountItem(TEXT("road_map_marked")) > 0 || Wallet->CountItem(TEXT("house_deed")) > 0;
		if (bTelling && Economy->GetSafehouses().Num() > 0)
		{
			Desk.FoundPlace = Economy->GetSafehouses()[0].Place;
		}
		const TArray<FBCItemStack> Pockets = Wallet->GetItems();
		for (const FBCItemStack& Stack : Pockets)
		{
			if (BCLawDesk::IsContraband(Data, Stack.Item) && Economy->TakeItem(Player, Stack.Item, Stack.Count))
			{
				Evidence.Items.Add(Stack);
				if (IBCFilmInterface* Film = IBCFilmInterface::Get(Law.GetWorld()))
				{
					// Pictures say more than a prisoner. They lie in the sack until somebody has looked at them.
					Film->Seized(Stack.Item, Shelf, NAME_None);
				}
			}
		}
	}
	if (Evidence.Items.Num() > 0)
	{
		Taken.Add(Evidence.Items.Num() == 1 ? FString(TEXT("something you should not have")) : FString::Printf(TEXT("%d things you should not have"), Evidence.Items.Num()));
	}

	// Guns. A mission keeps its own account of them and gives them back at a checkpoint: there they are left alone, or they would exist twice.
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(Law.GetWorld());
	FBCMissionView View;
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
	if (Combatant && !(Missions && Missions->GetMissionView(Player, View)))
	{
		TArray<FBCLoadoutEntry> Loadout;
		Combatant->GetLoadout(Loadout);
		for (const FBCLoadoutEntry& Gun : Loadout)
		{
			if (Gun.Weapon.IsNone() || Gun.Weapon == TEXT("fists") || !Combatant->TakeWeapon(Gun.Weapon))
			{
				continue;
			}
			FBCItemStack Kept;
			Kept.Item = Gun.Weapon;
			Kept.Count = FMath::Max(1, Gun.Clip);
			if (BCLawDesk::IsContraband(Data, Gun.Weapon))
			{
				Evidence.Items.Add(Kept);
			}
			else
			{
				Desk.Property.Add(Kept);
			}
			Taken.Add(TEXT("a gun"));
		}
	}
	if (Evidence.Items.Num() > 0)
	{
		Outlaw.Evidence = Houses->SpawnBag(Evidence, Shelf, nullptr);
	}
	FString List;
	for (int32 Index = 0; Index < FMath::Min(Taken.Num(), 4); ++Index)
	{
		List += (Index == 0 ? TEXT("") : TEXT(", ")) + Taken[Index];
	}
	Desk.Taken = Taken.IsEmpty() ? FString(TEXT("They found nothing.")) : FString::Printf(TEXT("They took %s and carried everything to %s."), *List, *Desk.Room);
	if (!Desk.FoundPlace.IsNone())
	{
		Desk.Taken += TEXT(" He looked at the map for a long time.");
	}
}

void FBCLawCustody::ReturnProperty(FBCOutlaw& Outlaw, bool bAtTheDesk)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	TArray<FBCItemStack> Things = MoveTemp(Outlaw.Booking.Property);
	Outlaw.Booking.Property.Reset();
	if (Things.IsEmpty())
	{
		return;
	}
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
	if (bAtTheDesk && Combatant)
	{
		for (const FBCItemStack& Gun : Things)
		{
			Combatant->GiveWeapon(Gun.Item, Gun.Count, false);
		}
		return;
	}
	// Left behind. It lies with the rest until somebody comes for it.
	UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	const FBCPlace* Station = Houses ? Houses->FindPlace(Outlaw.JailId) : nullptr;
	if (Station)
	{
		FString Room;
		FBCBagContents Left;
		Left.Source = Station->Id;
		Left.Weight = 4.f;
		Left.Items = Things;
		AActor* Sack = Houses->SpawnBag(Left, BCLawDesk::EvidenceAt(*Station, Room) + FVector(0.0, 0.0, 70.0), nullptr);
		if (!Outlaw.Evidence.IsValid())
		{
			Outlaw.Evidence = Sack;
		}
	}
}

void FBCLawCustody::AskQuestion(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	const UWorld* World = Law.GetWorld();
	const IBCWordInterface* Word = IBCWordInterface::Get(World);
	const FName Office = Word ? Word->OfficeAt(Outlaw.CellPlace) : FName();
	Desk.bKnown = Word && Word->OfficeNames(Office, Outlaw.Id);
	Desk.Words = Desk.bKnown ? FString::Printf(TEXT("We know who you are, %s. "), *BCLawDesk::PersonName(Outlaw.Id)) : FString(TEXT("You have no papers, and we do not know who you are. "));

	// Only what lies in this office's own file may be asked about.
	TArray<FBCWordNote> File;
	if (Word)
	{
		Word->GetFile(Office, File);
	}
	FName Asked;
	FString About;
	for (int32 Index = File.Num() - 1; Index >= 0 && About.IsEmpty(); --Index)
	{
		const FBCWordNote& Note = File[Index];
		const FString Where = BCLawDesk::PlaceName(Law, Note.Place);
		if (!Where.IsEmpty() && (Note.Names.Contains(Outlaw.Id) || Note.Names.IsEmpty()))
		{
			Asked = Note.Place;
			About = Note.Who.IsEmpty() ? FString::Printf(TEXT("There was trouble near %s. "), *Where) : FString::Printf(TEXT("%s told us about %s. "), *Note.Who, *Where);
		}
	}
	Desk.Words += About;
	// Whoever sent them to an empty house once is not believed the next time.
	for (int32 Index = File.Num() - 1; Index >= 0 && !Desk.bCaughtLying; --Index)
	{
		const FBCWordNote& Note = File[Index];
		const FString Empty = Note.bExposed && Note.Kind == EBCWordKind::Statement && Note.Truth.Contains(Outlaw.Id) ? BCLawDesk::PlaceName(Law, Note.Place) : FString();
		if (!Empty.IsEmpty())
		{
			Desk.bCaughtLying = true;
			Desk.Words += FString::Printf(TEXT("Last time you sent us to %s, and nobody was there. "), *Empty);
		}
	}
	if (!Desk.FoundPlace.IsNone())
	{
		Desk.Words += FString::Printf(TEXT("Your map has a cross at %s. What is there? "), *BCLawDesk::PlaceName(Law, Desk.FoundPlace));
	}
	Desk.Words += TEXT("Where is your hideout?");

	// What there is to say.
	if (const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World))
	{
		Desk.TruePlace = Economy->GetSafehouses().Num() > 0 ? Economy->GetSafehouses()[0].Place : FName();
	}
	TArray<FName> Elsewhere;
	if (const UBCDataSubsystem* Data = BCLawDesk::DataOf(Law))
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const bool bRoof = Pair.Value.Type != TEXT("town") && Pair.Value.Type != TEXT("police") && Pair.Value.Type != TEXT("prison") && Pair.Value.Type != TEXT("bank");
			if (bRoof && Pair.Value.Region == Outlaw.Region && Pair.Key != Desk.TruePlace && Pair.Key != Desk.FoundPlace && Pair.Key != Asked && !Pair.Value.Name.IsEmpty())
			{
				Elsewhere.Add(Pair.Key);
			}
		}
	}
	Desk.FalsePlace = Elsewhere.Num() > 0 ? Elsewhere[FMath::RandHelper(Elsewhere.Num())] : FName();
	// Somebody they were seen with, else anybody else the law might have heard of.
	const FBCCrewFile* Crew = Law.CrewOf(Outlaw);
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		if (Pair.Key != Outlaw.Id && !Pair.Key.ToString().StartsWith(TEXT("player_")) && (Desk.Friend.IsNone() || (Crew && Crew->Members.Contains(Pair.Key))))
		{
			Desk.Friend = Pair.Key;
		}
	}
}

void FBCLawCustody::Answer(FBCOutlaw& Outlaw, EBCJailChoice Choice)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	if (Desk.Step != EBCBookStep::Question)
	{
		return;
	}
	FBCWordBooking Papers;
	Papers.CastId = Outlaw.Id;
	Papers.Position = Outlaw.CellPlace;
	Papers.bPhotograph = true;
	Papers.bPrints = true;
	Papers.Look = Desk.Look;
	Papers.FoundPlace = Desk.FoundPlace;
	Papers.Officer = Desk.Officer;
	Papers.Stars = Desk.Stars;
	float Time = 1.f;
	switch (Choice)
	{
	case EBCJailChoice::TellTruth:
		if (Desk.TruePlace.IsNone())
		{
			return;
		}
		Papers.Answer = EBCWordAnswer::Truth;
		Papers.SaidPlace = Desk.TruePlace;
		Time = 0.5f;
		Desk.Words = TEXT("He wrote it down and read it back to you. \"That will be remembered in your favor.\"");
		break;
	case EBCJailChoice::TellLie:
		if (Desk.FalsePlace.IsNone())
		{
			return;
		}
		if (!Desk.FoundPlace.IsNone())
		{
			// The map lies on the table between them.
			Time = 1.15f;
			Desk.Words = FString::Printf(TEXT("He put a finger on the cross. \"That isn't %s, friend.\" He writes it down as a lie."), *BCLawDesk::PlaceName(Law, Desk.FalsePlace));
		}
		else
		{
			Papers.Answer = EBCWordAnswer::Lie;
			Papers.SaidPlace = Desk.FalsePlace;
			Papers.bFalseName = !Desk.bKnown;
			// They still have to drive out and look, but nobody gets time off for it twice.
			Time = Desk.bCaughtLying ? 1.f : 0.75f;
			Desk.Words = Desk.bCaughtLying ? FString::Printf(TEXT("He wrote down %s. \"We'll look. You stay here until we know.\""), *BCLawDesk::PlaceName(Law, Desk.FalsePlace))
				: FString::Printf(TEXT("He wrote down %s. Somebody will drive out there. Be gone when he comes back."), *BCLawDesk::PlaceName(Law, Desk.FalsePlace));
		}
		break;
	case EBCJailChoice::NameSomebody:
		if (Desk.Friend.IsNone())
		{
			return;
		}
		Papers.Answer = EBCWordAnswer::Named;
		Papers.SaidCast = Desk.Friend;
		Time = 0.6f;
		Desk.Words = FString::Printf(TEXT("\"%s,\" he said slowly, and underlined it."), *BCLawDesk::PersonName(Desk.Friend));
		break;
	case EBCJailChoice::KeepSilent:
		Desk.Words = TEXT("He waited. You waited longer. He closed the book.");
		break;
	default:
		return;
	}
	if (IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld()))
	{
		Word->Book(Papers);
	}
	// Never above the most anybody can get.
	Outlaw.SentenceLeft = FMath::Clamp(Outlaw.SentenceLeft * Time, 8.f, LongestSentence());
	Desk.Step = EBCBookStep::Cell;
	Desk.Left = 0.f;
}

void FBCLawCustody::CloseBook(FBCOutlaw& Outlaw)
{
	const FBCLawBooking& Desk = Outlaw.Booking;
	if (Desk.Step == EBCBookStep::Question)
	{
		Answer(Outlaw, EBCJailChoice::KeepSilent);
		return;
	}
	IBCWordInterface* Word = Desk.Step == EBCBookStep::Prints ? IBCWordInterface::Get(Law.GetWorld()) : nullptr;
	if (Word)
	{
		FBCWordBooking Papers;
		Papers.CastId = Outlaw.Id;
		Papers.Position = Outlaw.CellPlace;
		Papers.bPhotograph = true;
		Papers.Look = Desk.Look;
		Papers.FoundPlace = Desk.FoundPlace;
		Papers.Officer = Desk.Officer;
		Papers.Stars = Desk.Stars;
		Word->Book(Papers);
	}
}

void FBCLawCustody::TickBooking(FBCOutlaw& Outlaw, float DeltaTime)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	if (Desk.Step == EBCBookStep::Cell)
	{
		return;
	}
	Desk.Left -= DeltaTime;
	if (Desk.Left > 0.f)
	{
		return;
	}
	switch (Desk.Step)
	{
	case EBCBookStep::Search:
		if (Desk.bSearchDue)
		{
			Desk.bSearchDue = false;
			Desk.Look = UBCLawSubsystem::LookOf(Outlaw);
			Search(Outlaw);
		}
		if (BCTestMap::IsTownGame(Law.GetWorld()))
		{
			Desk.Step = EBCBookStep::Cell;
			Desk.Words = Desk.Taken;
			break;
		}
		if (const IBCWordInterface* Word = Outlaw.Arrests > 1 ? IBCWordInterface::Get(Law.GetWorld()) : nullptr)
		{
			TArray<FBCWordNote> File;
			Word->GetFile(Word->OfficeAt(Outlaw.CellPlace), File);
			if (File.ContainsByPredicate([&Outlaw](const FBCWordNote& Note) { return Note.Kind == EBCWordKind::Prints && Note.Names.Contains(Outlaw.Id); }))
			{
				// They have been here before: the picture and the fingers are in the drawer.
				Desk.Step = EBCBookStep::Question;
				Desk.Left = BCLawDesk::QuestionSeconds;
				AskQuestion(Outlaw);
				Desk.Words = Desk.Taken + TEXT(" \"You know how this works.\" ") + Desk.Words;
				break;
			}
		}
		Desk.Step = EBCBookStep::Photograph;
		Desk.Left = BCLawDesk::PhotoSeconds;
		Desk.Words = Desk.Taken + TEXT(" \"Chin up. Look at the box. Now to the left.\"");
		break;
	case EBCBookStep::Photograph:
		Desk.Step = EBCBookStep::Prints;
		Desk.Left = BCLawDesk::PrintSeconds;
		Desk.Words = TEXT("\"Right hand. Roll it, do not press.\" Ten black fingers on a card.");
		break;
	case EBCBookStep::Prints:
		Desk.Step = EBCBookStep::Question;
		Desk.Left = BCLawDesk::QuestionSeconds;
		AskQuestion(Outlaw);
		break;
	default:
		Answer(Outlaw, EBCJailChoice::KeepSilent);
		break;
	}
}

// ---- Behind bars

bool FBCLawCustody::WindowOf(const FBCOutlaw& Outlaw, FVector& OutPlace, float& OutYaw) const
{
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	const FBCPlace* Station = Houses ? Houses->FindPlace(Outlaw.JailId) : nullptr;
	if (!Station)
	{
		return false;
	}
	// A barred opening at the foot of the front wall, a little beside the door.
	const FVector Out = Station->Transform.GetUnitAxis(EAxis::X);
	const FVector Side = Station->Transform.GetUnitAxis(EAxis::Y);
	OutPlace = Station->GetDoorLocation() + Out * 25.0 + Side * 260.0 + FVector(0.0, 0.0, 55.0);
	OutYaw = static_cast<float>(Out.Rotation().Yaw);
	return true;
}

const APlayerState* FBCLawCustody::FriendAt(const FBCOutlaw& Outlaw, double Reach) const
{
	FVector Window;
	float Yaw = 0.f;
	if (!WindowOf(Outlaw, Window, Yaw))
	{
		return nullptr;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		const FBCOutlaw& Other = *Pair.Value;
		if (&Other != &Outlaw && Other.bPlayer && Other.Custody == EBCCustody::Free && Other.PlayerState.IsValid() && Other.Pawn.IsValid() && FVector::Dist(Other.Pawn->GetActorLocation(), Window) < Reach)
		{
			return Other.PlayerState.Get();
		}
	}
	return nullptr;
}

bool FBCLawCustody::HelpIsNear(const FBCOutlaw& Outlaw) const
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		const FBCOutlaw& Other = *Pair.Value;
		if (Pawn && &Other != &Outlaw && Other.bPlayer && Other.Custody == EBCCustody::Free && !Other.IsAway() && Other.Pawn.IsValid() && FVector::Dist2D(Other.Pawn->GetActorLocation(), Pawn->GetActorLocation()) < 50000.0)
		{
			return true;
		}
	}
	return false;
}

AActor* FBCLawCustody::CarAtWindow(const FBCOutlaw& Outlaw, FBCOutlaw*& OutDriver) const
{
	OutDriver = nullptr;
	FVector Window;
	float Yaw = 0.f;
	if (!WindowOf(Outlaw, Window, Yaw))
	{
		return nullptr;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Other = *Pair.Value;
		AActor* Car = &Other != &Outlaw && Other.bPlayer && Other.Custody == EBCCustody::Free && !Other.IsAway() ? UBCLawSubsystem::CarOf(Other) : nullptr;
		if (Car && FVector::Dist2D(Car->GetActorLocation(), Window) < BCLawDesk::RopeReach)
		{
			OutDriver = &Other;
			return Car;
		}
	}
	return nullptr;
}

void FBCLawCustody::TieRope(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	FBCOutlaw* Driver = nullptr;
	AActor* Car = Desk.RopeCar.IsValid() ? nullptr : CarAtWindow(Outlaw, Driver);
	UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	if (!Car || !Driver || !Houses)
	{
		return;
	}
	APlayerState* Player = Driver->PlayerState.Get();
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Player);
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Law.GetWorld());
	const FName Line = Wallet && Wallet->CountItem(TEXT("tow_chain")) > 0 ? FName(TEXT("tow_chain")) : FName(TEXT("rope"));
	// It is lost either way: nobody goes back for it.
	if (!Wallet || !Economy || Wallet->CountItem(Line) <= 0 || !Economy->TakeItem(Player, Line, 1))
	{
		Desk.Words = TEXT("Your friend has no rope. Hardware stores sell it.");
		Houses->Notify(Driver->Pawn.Get(), FText::FromString(TEXT("You need a rope or a tow chain to pull out the bars. Hardware stores sell them.")), true);
		return;
	}
	Desk.RopeCar = Car;
	FVector Window;
	float Yaw = 0.f;
	Desk.RopeFrom = WindowOf(Outlaw, Window, Yaw) ? FVector::Dist2D(Car->GetActorLocation(), Window) : 0.0;
	if (ABCLawBars* Seen = BarsOf(Outlaw))
	{
		Seen->SetRope(Car);
	}
	Desk.Words = TEXT("The rope is tied to the bars and to the car. Your friend has to drive away fast.");
	Houses->Notify(Driver->Pawn.Get(), FText::FromString(TEXT("Your car is tied to the bars of the window. Drive away from the wall as fast as you can.")), false);
}

bool FBCLawCustody::TickRope(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	const AActor* Car = Desk.RopeCar.Get();
	FVector Window;
	float Yaw = 0.f;
	if (!Car || !WindowOf(Outlaw, Window, Yaw) || FVector::Dist2D(Car->GetActorLocation(), Window) < FMath::Max(BCLawDesk::RopeLength, Desk.RopeFrom + 600.0))
	{
		return false;
	}
	Desk.RopeCar = nullptr;
	ABCLawBars* Seen = BarsOf(Outlaw);
	if (Seen)
	{
		Seen->SetRope(nullptr);
	}
	if (Car->GetVelocity().Size2D() < (Car == Outlaw.HelpCar.Get() ? BCLawDesk::TruckPullSpeed : BCLawDesk::PullSpeed))
	{
		Desk.Words = TEXT("The rope came loose, and the bars are still there. The car was too slow.");
		return false;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Other = *Pair.Value;
		if (&Other != &Outlaw && Other.bPlayer && Other.Custody == EBCCustody::Free && Other.Pawn.IsValid() && UBCLawSubsystem::CarOf(Other) == Car)
		{
			Law.Witnesses().RecordHelp(Other, Outlaw, 0.9f, Window);
		}
	}
	if (Seen)
	{
		Seen->SetOpen(true, Car->GetVelocity().GetSafeNormal2D() * 500.0 + FVector(0.0, 0.0, 120.0));
	}
	WalkOut(Outlaw, true, Car == Outlaw.HelpCar.Get() ? TEXT("The bars are gone, and you are in the street. Run!") : TEXT("The bars are gone, and you are in the street. Run to the car!"));
	Move(Outlaw, Window + FRotator(0.0, Yaw, 0.0).Vector() * 120.0 - FVector(0.0, 0.0, 55.0), Yaw);
	return true;
}

bool FBCLawCustody::PayFor(FBCOutlaw& Payer, FBCOutlaw& Prisoner)
{
	if (&Payer == &Prisoner || Payer.Custody != EBCCustody::Free || Payer.Shown >= 1.f || Prisoner.Custody != EBCCustody::Jailed || !Law.TakeMoney(Payer, Prisoner.Fine, TEXT("fine")))
	{
		return false;
	}
	Law.Say(TEXT("Desk sergeant"), TEXT("The fine is paid. Your friend is outside, in front of the door."), Payer.Id);
	WalkOut(Prisoner, false, TEXT("A friend paid your fine. You can go."));
	return true;
}

bool FBCLawCustody::HandInPie(FBCOutlaw& Bringer, FBCOutlaw& Prisoner)
{
	APlayerState* Player = Bringer.PlayerState.Get();
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Player);
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Law.GetWorld());
	FBCLawBooking& Desk = Prisoner.Booking;
	const APawn* Pawn = Bringer.Pawn.Get();
	if (&Bringer == &Prisoner || !Pawn || !Wallet || !Economy || Bringer.Custody != EBCCustody::Free || Bringer.Shown >= 1.f || Prisoner.Custody != EBCCustody::Jailed
		|| Wallet->CountItem(TEXT("whole_pie")) <= 0 || Wallet->CountItem(TEXT("hacksaw")) <= 0)
	{
		return false;
	}
	if (Desk.Step != EBCBookStep::Cell)
	{
		Law.Say(TEXT("Desk sergeant"), TEXT("We're still asking questions. Come back in a minute."), Bringer.Id);
		return false;
	}
	Economy->TakeItem(Player, TEXT("whole_pie"), 1);
	Economy->TakeItem(Player, TEXT("hacksaw"), 1);
	// He cuts the pie of somebody whose name is in his drawer much more often than one from a stranger.
	const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	const bool bNamed = Word && Word->OfficeNames(Word->OfficeAt(Prisoner.CellPlace), Bringer.Id);
	if (FMath::FRand() < (bNamed ? 0.6f : 0.2f))
	{
		Law.Say(TEXT("Desk sergeant"), TEXT("I always cut the pie first. That's a saw. Stay right where you are!"), Bringer.Id);
		Law.Witnesses().Record(BCLawTables::GetCrime(TEXT("resisting")), Bringer, nullptr, Pawn->GetActorLocation(), 1.f, Prisoner.JailId);
		return true;
	}
	Law.Say(TEXT("Desk sergeant"), TEXT("That smells good. I'll take it back to the cell."), Bringer.Id);
	Desk.Words = TEXT("A friend sent you a pie, and there is a hacksaw in it. Two pins of the lock are cut already.");
	CutPins(Prisoner);
	return true;
}

bool FBCLawCustody::CutPins(FBCOutlaw& Prisoner)
{
	Prisoner.PinProgress = 0.f;
	SetPin(Prisoner);
	if (Prisoner.Custody == EBCCustody::Jailed)
	{
		SetPin(Prisoner);
	}
	return Prisoner.Custody != EBCCustody::Jailed;
}

ABCLawBars* FBCLawCustody::BarsOf(const FBCOutlaw& Outlaw)
{
	TWeakObjectPtr<ABCLawBars>& Slot = Bars.FindOrAdd(Outlaw.JailId);
	FVector Window;
	float Yaw = 0.f;
	if (!Slot.IsValid() && WindowOf(Outlaw, Window, Yaw))
	{
		// The view stands 25 cm before the wall, the bars almost in it.
		const FRotator Facing(0.0, Yaw, 0.0);
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Slot = Law.GetWorld()->SpawnActor<ABCLawBars>(ABCLawBars::StaticClass(), FTransform(Facing, Window - Facing.Vector() * 11.0), Spawn);
	}
	return Slot.Get();
}

// ---- Somebody comes by themselves

void FBCLawCustody::OfferHelp(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	UWorld* World = Law.GetWorld();
	const AGameStateBase* State = World->GetGameState();
	IBCAIService* Minds = IBCAIService::Get(World);
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	const auto IsFree = [](const FBCOutlaw& One)
	{
		const IBCCombatantInterface* Body = IBCCombatantInterface::Get(One.Pawn.Get());
		return !One.bPlayer && One.Custody == EBCCustody::Free && One.Pawn.IsValid() && (!Body || Body->GetCondition() == EBCCondition::Able);
	};
	// The partner first, then whoever of the gang is most loyal.
	const FBCOutlaw* Mate = nullptr;
	const IBCPartyInterface* Party = State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr;
	const APawn* Partner = Party ? Party->GetPartner() : nullptr;
	float Best = BCLawDesk::HelpLoyalty;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		const FBCOutlaw& Other = *Pair.Value;
		if (!IsFree(Other))
		{
			continue;
		}
		if (Partner && Other.Pawn.Get() == Partner)
		{
			Mate = &Other;
			break;
		}
		const float Loyalty = Minds ? Minds->GetLoyalty(Other.Id) : 0.f;
		if (Loyalty >= Best)
		{
			Mate = &Other;
			Best = Loyalty;
		}
	}
	FVector Window;
	float Yaw = 0.f;
	if (Mate)
	{
		Desk.Helper = Mate->Id;
		Desk.HelperName = BCLawDesk::PersonName(Mate->Id);
		const bool bWanted = Mate->Shown >= 1.f;
		if (!bWanted && Economy && Economy->GetHiddenMoney() >= Outlaw.Fine)
		{
			Desk.Help = EBCCellHelp::Fine;
		}
		else if (Law.IsNight() && Minds && WindowOf(Outlaw, Window, Yaw) && Minds->FindRoadPoint(Window, 2000.f, Desk.HelpLane))
		{
			Desk.Help = EBCCellHelp::Truck;
		}
		else if (!bWanted)
		{
			Desk.Help = EBCCellHelp::Pie;
		}
	}
	const IBCLifePlayerInterface* Mine = Desk.Help == EBCCellHelp::None ? IBCLifePlayerInterface::Get(Outlaw.PlayerState.Get()) : nullptr;
	const IBCLifeInterface* Life = IBCLifeInterface::Get(World);
	if (Mine && Life)
	{
		int32 Most = BCLawDesk::HelpOpinion - 1;
		for (const FBCLifeAcquaintance& One : Mine->GetAcquaintances())
		{
			// They once did something for this person, who has not forgotten it.
			if (One.bFavourDone && !One.bDead && One.Away.IsNone() && One.Opinion > Most)
			{
				Most = One.Opinion;
				Desk.Helper = One.Resident;
				Desk.HelperName = Life->GetResidentName(One.Resident);
				Desk.Help = EBCCellHelp::Pie;
				Desk.bNeighbourly = true;
			}
		}
	}
	if (Desk.Help == EBCCellHelp::None)
	{
		return;
	}
	Desk.HelpIn = BCLawDesk::HelpWay;
	const TCHAR* Line = Desk.Help == EBCCellHelp::Fine ? TEXT("I'm getting the money from the hideout. I'll pay your fine.")
		: Desk.Help == EBCCellHelp::Truck ? TEXT("I've hired a man with a truck and a rope. When you hear him at the window, stand back.")
		: Desk.bNeighbourly ? TEXT("You helped me once. I'm bringing you a pie. Eat it carefully.") : TEXT("I'm bringing you a pie. Eat it carefully.");
	Desk.Words = FString::Printf(TEXT("%s sent word: \"%s\""), *Desk.HelperName, Line);
	Law.Say(Desk.HelperName, Line, Outlaw.Id);
}

bool FBCLawCustody::TickHelp(FBCOutlaw& Outlaw, float DeltaTime)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	if (Desk.Step != EBCBookStep::Cell || !Outlaw.bPlayer)
	{
		return false;
	}
	if (Desk.Help == EBCCellHelp::Truck && Desk.HelpStep > 0)
	{
		return TickTruck(Outlaw, DeltaTime);
	}
	if (Desk.bHelpAsked && Desk.Help == EBCCellHelp::None)
	{
		return false;
	}
	Desk.HelpIn -= DeltaTime;
	if (Desk.HelpIn > 0.f)
	{
		return false;
	}
	if (!Desk.bHelpAsked)
	{
		// Friends who play help each other better than anybody made up.
		Desk.bHelpAsked = true;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
		{
			if (Pair.Value.Get() != &Outlaw && Pair.Value->bPlayer && Pair.Value->Custody == EBCCustody::Free && !Pair.Value->IsAway())
			{
				return false;
			}
		}
		if (Outlaw.SentenceLeft > BCLawDesk::HelpWorth)
		{
			OfferHelp(Outlaw);
		}
		return false;
	}
	const EBCCellHelp Help = Desk.Help;
	const FString Name = Desk.HelperName;
	if (Help == EBCCellHelp::Truck)
	{
		Desk.HelpStep = 1;
		Desk.HelpIn = 35.f;
		return TickTruck(Outlaw, 0.f);
	}
	Desk.Help = EBCCellHelp::None;
	if (Help == EBCCellHelp::Fine)
	{
		IBCEconomyInterface* Economy = IBCEconomyInterface::Get(Law.GetWorld());
		if (Economy && Economy->TakeHiddenMoney(Outlaw.Fine))
		{
			WalkOut(Outlaw, false, FString::Printf(TEXT("%s paid your fine with the money from the hideout. You can go."), *Name));
			return true;
		}
		Desk.Words = FString::Printf(TEXT("%s could not find enough money in the hideout."), *Name);
		return false;
	}
	const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
	const bool bNamed = Word && Word->OfficeNames(Word->OfficeAt(Outlaw.CellPlace), Desk.Helper);
	if (FMath::FRand() < (bNamed ? 0.6f : 0.2f))
	{
		Desk.Words = FString::Printf(TEXT("The sergeant cut open the pie from %s and found the saw. There will be no more pies."), *Name);
		IBCLifeInterface* Life = Desk.bNeighbourly ? IBCLifeInterface::Get(Law.GetWorld()) : nullptr;
		if (Life)
		{
			// They had trouble because of it.
			Life->AddOpinion(Desk.Helper, Outlaw.Id, -10.f);
		}
		return false;
	}
	Desk.Words = FString::Printf(TEXT("There is a hacksaw in the pie from %s. Two pins of the lock are cut already."), *Name);
	return CutPins(Outlaw);
}

bool FBCLawCustody::TickTruck(FBCOutlaw& Outlaw, float DeltaTime)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	IBCAIService* Minds = IBCAIService::Get(Law.GetWorld());
	FVector Window;
	float Yaw = 0.f;
	if (!Minds || !WindowOf(Outlaw, Window, Yaw))
	{
		Desk.Help = EBCCellHelp::None;
		return false;
	}
	const FVector Lane = Desk.HelpLane.GetLocation();
	const FVector Along = Desk.HelpLane.GetUnitAxis(EAxis::X);
	Desk.HelpIn -= DeltaTime;
	if (Desk.HelpStep == 1 && !Outlaw.HelpCar.IsValid() && Desk.HelpIn > 34.f)
	{
		// From down the street, in the lane that leads past the window.
		FTransform From;
		if (!Minds->FindRoadPoint(Lane - Along * 6000.0, 3000.f, From) || FVector::DotProduct(From.GetUnitAxis(EAxis::X), Along) < 0.5)
		{
			From = Desk.HelpLane;
		}
		FBCAISpawn Driver;
		Driver.Transform = From;
		Driver.Name = TEXT("The man with the truck");
		Driver.Bravery = 0.8f;
		Outlaw.HelpCar = Minds->SpawnDrivenVehicle(TEXT("truck_flatbed"), From, Driver);
		Outlaw.HelpCarUntil = Law.Now() + 90.0;
		if (Outlaw.HelpCar.IsValid())
		{
			Minds->DriveTo(Outlaw.HelpCar.Get(), Lane, nullptr, 800.f, false);
		}
	}
	APawn* Truck = Outlaw.HelpCar.Get();
	if (!Truck || (Desk.HelpStep != 2 && Desk.HelpIn <= 0.f))
	{
		// Stuck, taken away or shot at.
		Desk.Help = EBCCellHelp::None;
		Desk.RopeCar = nullptr;
		if (ABCLawBars* Seen = BarsOf(Outlaw))
		{
			Seen->SetRope(nullptr);
		}
		Desk.Words = TEXT("The man with the truck did not get through. You have to find another way.");
		return false;
	}
	if (Desk.HelpStep == 1 && FVector::Dist2D(Truck->GetActorLocation(), Lane) < 900.0)
	{
		Minds->StopDriving(Truck);
		Desk.HelpStep = 2;
		Desk.HelpIn = 5.f;
		Desk.RopeCar = Truck;
		Desk.RopeFrom = FVector::Dist2D(Truck->GetActorLocation(), Window);
		if (ABCLawBars* Seen = BarsOf(Outlaw))
		{
			Seen->SetRope(Truck);
		}
		Desk.Words = TEXT("A truck stops at the window, and somebody ties a rope to the bars.");
	}
	else if (Desk.HelpStep == 2 && Desk.HelpIn <= 0.f)
	{
		Desk.HelpStep = 3;
		Desk.HelpIn = 20.f;
		FTransform Away;
		Minds->DriveTo(Truck, Minds->FindRoadPoint(Lane + Along * 20000.0, 8000.f, Away) ? Away.GetLocation() : Lane + Along * 20000.0, nullptr, 1800.f, false);
	}
	else if (Desk.HelpStep == 3 && !Desk.RopeCar.IsValid())
	{
		// The rope came loose: TickRope has said so.
		Desk.Help = EBCCellHelp::None;
	}
	return false;
}

void FBCLawCustody::ClearTruck(FBCOutlaw& Outlaw) const
{
	APawn* Truck = Outlaw.HelpCar.Get();
	if (!Truck || Law.Now() < Outlaw.HelpCarUntil)
	{
		return;
	}
	const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Truck);
	bool bOurs = false;
	for (int32 Seat = 0; Seats && Seat < Seats->GetNumSeats(); ++Seat)
	{
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Seats->GetOccupant(Seat));
		bOurs |= Person && Person->IsPlayerSide();
	}
	if (bOurs || (Seats && !Seats->GetLastDriver().IsNone()))
	{
		// Somebody has made it theirs.
		Outlaw.HelpCar = nullptr;
	}
	else if (Law.NearestPlayer(Truck->GetActorLocation()) > 120.f)
	{
		APawn* Driver = Seats ? Seats->GetOccupant(0) : nullptr;
		if (Driver && !Driver->GetPlayerState())
		{
			Driver->Destroy();
		}
		Truck->Destroy();
		Outlaw.HelpCar = nullptr;
	}
}

void FBCLawCustody::TalkToNeighbour(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	const UWorld* World = Law.GetWorld();
	const auto Tell = [&Desk](const FString& Text)
	{
		Desk.Words = TEXT("The man in the next cell: \"") + Text + TEXT("\"");
	};
	// Each thing once, and only things that are so. When he has nothing left he says that.
	while (Desk.Talks < 4)
	{
		const int32 Subject = Desk.Talks++;
		if (Subject == 0 && !Desk.Room.IsEmpty())
		{
			Tell(FString::Printf(TEXT("Your things are in %s. If you break out, get them on your way. If you pay, they keep everything that's against the law."), *Desk.Room));
			return;
		}
		if (Subject == 1)
		{
			// The turnkey talks. It is only what lies in this office.
			const IBCWordInterface* Word = IBCWordInterface::Get(World);
			TArray<FBCWordNote> File;
			if (Word)
			{
				Word->GetFile(Word->OfficeAt(Outlaw.CellPlace), File);
			}
			int32 Yours = 0;
			FString Where;
			for (const FBCWordNote& Note : File)
			{
				if (Note.Names.Contains(Outlaw.Id))
				{
					++Yours;
					const FString Place = BCLawDesk::PlaceName(Law, Note.Place);
					Where = Place.IsEmpty() ? Where : Place;
				}
			}
			if (Yours > 0)
			{
				Tell(FString::Printf(TEXT("They have %d %s about you%s. The jailer sometimes reads it out loud."), Yours, Yours == 1 ? TEXT("page") : TEXT("pages"), Where.IsEmpty() ? TEXT("") : *(TEXT(", the last about ") + Where)));
				return;
			}
		}
		if (Subject == 2)
		{
			const IBCLifeInterface* Life = IBCLifeInterface::Get(World);
			TArray<FBCNewsStory> News;
			if (Life)
			{
				Life->GetNews(NAME_None, 1, News);
			}
			if (News.Num() > 0 && !News[0].Headline.IsEmpty())
			{
				Tell(FString::Printf(TEXT("I sleep under the paper. It says %s. Was that you?"), *News[0].Headline));
				return;
			}
		}
		if (Subject == 3 && !Desk.bBlade)
		{
			Desk.bOffer = true;
			Tell(TEXT("I have a piece of a saw blade in my shoe. You can have it for five dollars."));
			return;
		}
	}
	Tell(TEXT("That's all I know."));
}

void FBCLawCustody::CallOut(FBCOutlaw& Outlaw)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	if (Law.Now() - Desk.LastCall < 5.0)
	{
		return;
	}
	Desk.LastCall = Law.Now();
	const FString Me = BCLawDesk::PersonName(Outlaw.Id);
	const APlayerState* Near = FriendAt(Outlaw, BCLawDesk::WatchReach);
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(Law.GetWorld());
	UBCInteractionServiceBase* Voice = const_cast<UBCInteractionServiceBase*>(Houses);
	FVector Window;
	float Yaw = 0.f;
	if (!Voice || !WindowOf(Outlaw, Window, Yaw))
	{
		return;
	}
	FString Heard;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		const FBCOutlaw& Other = *Pair.Value;
		if (&Other == &Outlaw || !Other.bPlayer || Other.Custody != EBCCustody::Free || !Other.PlayerState.IsValid() || !Other.Pawn.IsValid())
		{
			continue;
		}
		const double Distance = FVector::Dist(Other.Pawn->GetActorLocation(), Window);
		if (Distance > BCLawDesk::CallReach)
		{
			continue;
		}
		Heard = BCLawDesk::PersonName(Other.Id);
		if (Distance < BCLawDesk::WatchReach)
		{
			// A note between the bars.
			Voice->Notify(Other.Pawn.Get(), FText::FromString(FString::Printf(TEXT("A note from %s: my things are in %s. %d of %d pins to go. Stay here and keep watch."), *Me, Desk.Room.IsEmpty() ? TEXT("the station") : *Desk.Room, FMath::Max(0, 4 - Outlaw.PinsSet), 4)), false);
		}
		else
		{
			Voice->Notify(Other.Pawn.Get(), FText::FromString(FString::Printf(TEXT("%s calls from a barred window at the foot of the wall"), *Me)), false);
		}
	}
	Desk.Words = Near ? FString(TEXT("Your friend has the note. While somebody keeps watch, you can open the lock faster."))
		: (Heard.IsEmpty() ? FString(TEXT("A dog looks up. Nobody you know is in the street.")) : Heard + TEXT(" has heard you."));
}

bool FBCLawCustody::CellChoice(FBCOutlaw& Outlaw, EBCJailChoice Choice)
{
	FBCLawBooking& Desk = Outlaw.Booking;
	switch (Choice)
	{
	case EBCJailChoice::KeepSilent:
	case EBCJailChoice::TellTruth:
	case EBCJailChoice::TellLie:
	case EBCJailChoice::NameSomebody:
		Answer(Outlaw, Choice);
		return true;
	case EBCJailChoice::Talk:
		if (Desk.Step == EBCBookStep::Cell)
		{
			TalkToNeighbour(Outlaw);
		}
		return true;
	case EBCJailChoice::BuyBlade:
		if (Desk.Step == EBCBookStep::Cell && Desk.bOffer && !Desk.bBlade)
		{
			if (Law.TakeMoney(Outlaw, BCLawDesk::BladeCents, TEXT("bribe")))
			{
				Desk.bBlade = true;
				Desk.bOffer = false;
				Desk.Words = TEXT("He pushes a sock across the floor. The saw blade is in it. Now the lock has one pin fewer.");
				Outlaw.PinProgress = 0.f;
				SetPin(Outlaw);
			}
			else
			{
				Desk.Words = TEXT("The man in the next cell: \"Then come back when you are rich.\"");
			}
		}
		return true;
	case EBCJailChoice::Window:
		if (Desk.Step == EBCBookStep::Cell)
		{
			Desk.bWindow = !Desk.bWindow;
			Desk.Words = Desk.bWindow ? TEXT("You stand on the bunk. You can see the street.") : TEXT("You climb down again.");
		}
		return true;
	case EBCJailChoice::CallOut:
		if (Desk.Step == EBCBookStep::Cell && Desk.bWindow)
		{
			CallOut(Outlaw);
		}
		return true;
	case EBCJailChoice::StayAway:
		if (Desk.Help != EBCCellHelp::None && Desk.HelpStep == 0)
		{
			Desk.Help = EBCCellHelp::None;
			Desk.Words = FString::Printf(TEXT("The man who sweeps the hall takes your message. %s will stay away."), *Desk.HelperName);
		}
		return true;
	case EBCJailChoice::TieRope:
		if (Desk.Step == EBCBookStep::Cell && Desk.bWindow)
		{
			TieRope(Outlaw);
		}
		return true;
	default:
		return false;
	}
}
