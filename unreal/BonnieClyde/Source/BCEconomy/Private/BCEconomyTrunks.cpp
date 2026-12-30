// Trunks, the book at the counter, and people who collect. Things and persons tell of them; there is no page and no meter.

#include "BCDataSubsystem.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCGameFramework.h"
#include "BCWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/Crc.h"

namespace
{
	struct FBCCarOwner
	{
		/** What lies about in front. One look, and one knows them. */
		const TCHAR* Line;
		const TCHAR* Things;
	};

	const FBCCarOwner TownOwners[] = {
		{ TEXT("An order book. Whoever drives this sells hymnals, and has not sold one since March."), TEXT("business_card chewing_gum prayer_book") },
		{ TEXT("A school register, with stars beside the names of those who came without breakfast."), TEXT("notebook apple peppermints") },
		{ TEXT("Two tickets for Saturday, and a comb."), TEXT("chocolates flowers") },
		{ TEXT("A list in a careful hand: rent, coal, shoes for Ada. Coal is crossed out."), TEXT("canned_beans bread_day_old blanket") },
		{ TEXT("Sheet music, a reed, and a cough drop stuck to both."), TEXT("sheet_music harmonica whiskey") },
		{ TEXT("Racing slips. All of them lost."), TEXT("marked_cards cigar hip_flask") },
		{ TEXT("A tin of worms, for the love of God, on the seat."), TEXT("bait_worms fishing_rod sandwich") },
		{ TEXT("Everything they own, by the look of it, and a doll belted into the back."), TEXT("quilt rag_doll alarm_clock canned_peaches") },
		{ TEXT("Insurance forms. He insures against hail."), TEXT("fountain_pen umbrella aspirin") } };
	const FBCCarOwner RichOwners[] = {
		{ TEXT("Gloves, a silver cigarette case with somebody else's initials, and a cheque that has come back."), TEXT("cigarette_case gloves scotch") },
		{ TEXT("A doctor's bag of peppermints, and the bills he has not sent."), TEXT("bandage_roll aspirin peppermints laudanum") },
		{ TEXT("Bank letters, unopened. Eleven of them."), TEXT("fountain_pen bonds cigar_box") },
		{ TEXT("A lady's hat, a man's shoe, and a map of Mexico."), TEXT("perfume champagne road_map") } };
	const FBCCarOwner TruckOwners[] = {
		{ TEXT("Seed catalogues, and a dog hair on everything."), TEXT("rope gloves_work eggs_dozen") },
		{ TEXT("A way bill for twelve crates of canned goods. There is a note: count them twice."), TEXT("canned_tomatoes sardines crowbar") },
		{ TEXT("It smells of corn, and not of the kind one eats."), TEXT("moonshine moonshine sugar_sack") },
		{ TEXT("A foreman's whistle and half a week's wages in a sock, mostly sock."), TEXT("hammer nails sandwich work_boots") } };
	const FBCCarOwner PoliceOwners[] = {
		{ TEXT("A list of plates, a thermos, and three wanted bills nobody has put up."), TEXT("wanted_poster flashlight handcuffs") },
		{ TEXT("A report, two lines long, begun four times."), TEXT("flashlight rope bandage") } };
}

// ---------------------------------------------------------------- trunks

bool UBCEconomySubsystem::IsAtTrunk(const AActor* Car, const APawn* By) const
{
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
	const APawn* Driver = Vehicle && Vehicle->GetNumSeats() > 0 ? Vehicle->GetOccupant(0) : nullptr;
	if (!Vehicle || !By || Driver)
	{
		return false;
	}
	// Behind the car, and not beside it: at the doors the key means the doors.
	const FVector At = Car->GetActorTransform().InverseTransformPosition(By->GetActorLocation());
	const FBox Box = Car->CalculateComponentsBoundingBoxInLocalSpace(false);
	return Box.IsValid && At.X < Box.Min.X + 25.0 && At.X > Box.Min.X - 160.0 && FMath::Abs(At.Y) < 95.0;
}

void UBCEconomySubsystem::DescribeOwner(const AActor* Car, FString& OutLine, TArray<FName>& OutThings) const
{
	// Somebody with plans of their own: a sketch of a bank and the crowbar for it.
	const IBCMindInterface* Minds = IBCMindInterface::Get(this);
	if (Minds && Minds->GetCarThings(Car, OutLine, OutThings))
	{
		return;
	}
	FBCVehicleRecord Record;
	Cast<IBCVehicleInterface>(Car)->WriteRecord(Record);
	if (Record.Owner != TEXT("civilian") && Record.Owner != TEXT("police"))
	{
		return;
	}
	const uint32 Dice = FCrc::StrCrc32(*Record.Plate);
	const FString Model = Record.Model.ToString();
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	const bool bTruck = Model.Contains(TEXT("truck")) || Model.Contains(TEXT("pickup"));
	const bool bRich = Vehicles && Vehicles->GetValue(Record.Model) >= 1300;
	const FBCCarOwner& Owner = Record.Owner == TEXT("police") ? PoliceOwners[Dice % UE_ARRAY_COUNT(PoliceOwners)]
		: bTruck ? TruckOwners[Dice % UE_ARRAY_COUNT(TruckOwners)]
		: bRich ? RichOwners[Dice % UE_ARRAY_COUNT(RichOwners)]
		: TownOwners[Dice % UE_ARRAY_COUNT(TownOwners)];
	OutLine = Owner.Line;
	TArray<FString> Words;
	FString(Owner.Things).ParseIntoArray(Words, TEXT(" "));
	for (int32 Index = 0; Index < Words.Num(); ++Index)
	{
		// Two of three are there on an ordinary day.
		if ((Dice >> (8 + Index * 3)) % 3 != 0)
		{
			OutThings.Add(FName(*Words[Index]));
		}
	}
}

bool UBCEconomySubsystem::SearchTrunk(AActor* Car, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage)
{
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
	ABCPlayerState* Player = Wallet.GetPlayer();
	if (!Vehicle || !Player || !IsAtTrunk(Car, By))
	{
		return false;
	}
	FBCVehicleRecord Record;
	Vehicle->WriteRecord(Record);
	FString Line;
	TArray<FName> Things;
	DescribeOwner(Car, Line, Things);
	if (Things.IsEmpty() || TrunksSeen.Contains(Record.Plate))
	{
		OutMessage = FText::FromString(TEXT("A spare wheel, a jack and an old blanket"));
		return true;
	}
	TArray<FString> Found;
	int32 Full = 0;
	for (const FName Thing : Things)
	{
		if (Give(Player, Thing, 1))
		{
			Found.Add(BCEconomyTables::GetName(this, Thing));
		}
		else
		{
			++Full;
		}
	}
	if (Found.IsEmpty())
	{
		OutMessage = FText::FromString(TEXT("Your pockets are full"));
		return false;
	}
	// Remembered by the plate, so that a saved game does not fill it again. Eighty are enough.
	TrunksSeen.Add(Record.Plate);
	if (TrunksSeen.Num() > 80)
	{
		TrunksSeen.RemoveAt(0);
	}
	OutMessage = FText::FromString(FString::Join(Found, TEXT(", ")) + (Full > 0 ? TEXT(". The rest does not fit") : TEXT("")));
	if (!Record.bStolen)
	{
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			FBCCrimeReport Report;
			Report.Crime = TEXT("theft");
			Report.Offender = By;
			Report.Location = Car->GetActorLocation();
			Report.Severity = Record.Owner == TEXT("police") ? 1.4f : 0.7f;
			Law->ReportCrime(Report);
		}
	}
	Wallet.SendCue(TEXT("cloth"));
	return true;
}

void UBCEconomySubsystem::OnCarStolen(const FBCEvent& Event)
{
	// Behind a stranger's wheel one sees for a moment whose car it is.
	const APawn* Thief = Cast<APawn>(Event.Instigator);
	UBCInteractionServiceBase* Things = GetThings();
	if (!IsServer() || !Things || !PlayerOf(Thief) || !Cast<IBCVehicleInterface>(Event.Target))
	{
		return;
	}
	FString Line;
	TArray<FName> Unused;
	DescribeOwner(Event.Target, Line, Unused);
	if (!Line.IsEmpty())
	{
		Things->Notify(Thief, FText::FromString(TEXT("On the seat: ") + Line), false);
	}
}

// ---------------------------------------------------------------- on the book

int32 UBCEconomySubsystem::GetOwedAt(FName Place, FName CastId) const
{
	const TMap<FName, int32>* Book = Books.Find(Place);
	return Book ? Book->FindRef(CastId) : 0;
}

int32 UBCEconomySubsystem::GetBookLeft(const FBCPlace& Place, const FBCTrade& Trade, const ABCPlayerState* Player) const
{
	const IBCLifeInterface* Life = Trade.Credit > 0 && Player ? IBCLifeInterface::Get(this) : nullptr;
	const FName Keeper = Life && !Place.LocationId.IsNone() ? Life->GetKeeper(Place.LocationId) : NAME_None;
	if (Keeper.IsNone() || Life->GetOpinion(Keeper, Player->CastId) < 20.f)
	{
		return 0;
	}
	return FMath::Max(0, Trade.Credit - GetOwedAt(Place.Id, Player->CastId));
}

int32 UBCEconomySubsystem::GetShelfPrice(const FBCPlace& Place, const FBCTrade& Trade, FName Item, const APawn* By) const
{
	const FBCShelfRow* Shelf = Trade.Stock.FindByPredicate([Item](const FBCShelfRow& Row) { return Row.Item == Item; });
	const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
	if (!Shelf || !Def)
	{
		return 0;
	}
	// The same sum as on the shelf (ShopRows).
	const float Mood = FMath::Clamp(GetPriceFactor(Place, By), 0.72f, 1.9f);
	const float Cents = (Shelf->Price >= 0 ? static_cast<float>(Shelf->Price) : Def->Price * Trade.Price) * GetEventFactor(Place, Def);
	return Cents <= 0.f ? 0 : FMath::Max(1, FMath::RoundToInt32(Cents * Mood));
}

// ---------------------------------------------------------------- people who collect

void UBCEconomySubsystem::AngerOwners(int64 Cents)
{
	IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	if (!Story || Cents <= 0)
	{
		return;
	}
	OwnersDue += Cents * 6 / 10;
	OwnersUntil = GetToday() + 21;
	// The encounter enc_green_packard asks for this flag.
	Story->SetFlag(TEXT("enc_mob_hunt"), TEXT("true"));
}

void UBCEconomySubsystem::OnMissionEnded(const FBCEvent& Event)
{
	const IBCMissionsInterface* Story = Event.Name == TEXT("enc_green_packard") ? IBCMissionsInterface::Get(this) : nullptr;
	if (IsServer() && Story && Story->GetFlag(TEXT("enc_mob_paid")) == TEXT("true"))
	{
		SettleOwners();
	}
}

void UBCEconomySubsystem::SettleOwners()
{
	// The one with the most pays first. What nobody has stays owed.
	while (OwnersDue > 0)
	{
		ABCPlayerState* Best = nullptr;
		for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
		{
			ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			Best = Member && !Member->IsInactive() && Member->Money > 0 && (!Best || Member->Money > Best->Money) ? Member : Best;
		}
		const int64 Part = Best ? FMath::Min<int64>(Best->Money, OwnersDue) : 0;
		if (Part <= 0 || !Best->AddMoney(-Part))
		{
			break;
		}
		OwnersDue -= Part;
		if (UBCWalletComponent* Wallet = WalletOf(Best))
		{
			Wallet->SendReceipt(TEXT("owners"), true, FString::Printf(TEXT("%s, counted twice"), *BCEconomyTables::Money(Part)), -Part);
		}
	}
	if (IBCMissionsInterface* Story = IBCMissionsInterface::Get(this))
	{
		Story->SetFlag(TEXT("enc_mob_paid"), TEXT("false"));
		if (OwnersDue <= 0)
		{
			OwnersDue = 0;
			OwnersUntil = 0;
			Story->SetFlag(TEXT("enc_mob_hunt"), TEXT("false"));
		}
	}
}
