#include "BCLawStateComponent.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLawCourts.h"
#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawHunter.h"
#include "BCLawPlayerComponent.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCLawStateComponent::UBCLawStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLawStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, CutLines, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Calls, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Verdicts, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Alarms, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Notices, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, HunterStage, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, HunterExpects, Params);
}

void UBCLawStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Notices.Num() > 0)
	{
		// What was said before we came in is history.
		LastNoticeId = Notices.Last().Id;
	}
	if (UBCInteractionServiceBase* Prompts = UBCInteractionServiceBase::Get(this))
	{
		Prompts->RegisterProvider(this);
	}
}

void UBCLawStateComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionServiceBase* Prompts = UBCInteractionServiceBase::Get(this))
	{
		Prompts->UnregisterProvider(this);
	}
	Super::EndPlay(Reason);
}

UBCLawSubsystem* UBCLawStateComponent::GetServer() const
{
	UBCLawSubsystem* Law = GetWorld() ? GetWorld()->GetSubsystem<UBCLawSubsystem>() : nullptr;
	return Law && Law->IsAuthority() && Law->IsReady() ? Law : nullptr;
}

void UBCLawStateComponent::OnRep_Any()
{
	OnChanged.Broadcast();
}

void UBCLawStateComponent::OnRep_Notices()
{
	if (!HasBegunPlay())
	{
		return;
	}
	for (const FBCLawNotice& Notice : Notices)
	{
		if (Notice.Id > LastNoticeId)
		{
			LastNoticeId = Notice.Id;
			OnNotice.Broadcast(Notice);
			ShowNotice(Notice);
		}
	}
}

void UBCLawStateComponent::AddNotice(const FString& Speaker, const FString& Text, FName About)
{
	FBCLawNotice Notice;
	Notice.Id = Notices.Num() > 0 ? Notices.Last().Id + 1 : LastNoticeId + 1;
	Notice.Speaker = Speaker;
	Notice.Text = Text;
	Notice.About = About;
	Notices.Add(Notice);
	if (Notices.Num() > 6)
	{
		Notices.RemoveAt(0);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Notices, this);
	OnRep_Notices();
}

void UBCLawStateComponent::SetCutLines(const TArray<FBCLawCutLine>& Lines)
{
	CutLines = Lines;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, CutLines, this);
	OnRep_Any();
}

void UBCLawStateComponent::SetCalls(const TArray<FBCLawCall>& NewCalls)
{
	bool bSame = NewCalls.Num() == Calls.Num();
	for (int32 Index = 0; bSame && Index < Calls.Num(); ++Index)
	{
		bSame = Calls[Index].Id == NewCalls[Index].Id && Calls[Index].Stage == NewCalls[Index].Stage && Calls[Index].Witness == NewCalls[Index].Witness && Calls[Index].bPlayers == NewCalls[Index].bPlayers
			&& FVector::DistSquared(Calls[Index].Location, NewCalls[Index].Location) < FMath::Square(300.0);
	}
	if (!bSame)
	{
		Calls = NewCalls;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Calls, this);
		OnRep_Any();
	}
}

void UBCLawStateComponent::SetVerdicts(const TArray<FBCTownVerdict>& NewVerdicts)
{
	bool bSame = NewVerdicts.Num() == Verdicts.Num();
	for (int32 Index = 0; bSame && Index < Verdicts.Num(); ++Index)
	{
		const FBCTownVerdict& Old = Verdicts[Index];
		const FBCTownVerdict& New = NewVerdicts[Index];
		bSame = Old.Town == New.Town && Old.OutlawId == New.OutlawId && Old.Opinion == New.Opinion && Old.Fame == New.Fame;
	}
	if (!bSame)
	{
		Verdicts = NewVerdicts;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Verdicts, this);
		OnRep_Any();
	}
}

void UBCLawStateComponent::SetHunter(int32 Stage, FName Expects)
{
	if (HunterStage != Stage || HunterExpects != Expects)
	{
		HunterStage = static_cast<uint8>(FMath::Clamp(Stage, 0, 5));
		HunterExpects = Expects;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, HunterStage, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, HunterExpects, this);
		OnRep_Any();
	}
}

void UBCLawStateComponent::RingAlarm(FName Place, const FVector& Location, float Seconds)
{
	FBCLawAlarm Alarm;
	Alarm.Place = Place;
	Alarm.Location = Location;
	Alarm.Until = static_cast<float>(GetWorld()->GetTimeSeconds()) + Seconds;
	Alarms.Add(Alarm);
	if (Alarms.Num() > 3)
	{
		Alarms.RemoveAt(0);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Alarms, this);
	OnRep_Any();
}

// ---- Service, server side

void UBCLawStateComponent::ReportCrime(const FBCCrimeReport& Report)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ReportCrime(Report);
	}
}

void UBCLawStateComponent::ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ReportHelp(Helper, Helped, Help);
	}
}

void UBCLawStateComponent::SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->Courts().Spread(OutlawId, Deed, FMath::Clamp(Sympathy, -1.f, 1.f), FMath::Clamp(Weight, 0.f, 3.f), Where);
		if (Deed == TEXT("eastham_raid"))
		{
			Law->Hunter().Begin();
		}
	}
}

void UBCLawStateComponent::HearRumour(FName Town, FName OutlawId, FName Deed, float Sympathy, float Weight, bool bHome)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->Courts().Hear(OutlawId, Deed, FMath::Clamp(Sympathy, -1.f, 1.f), FMath::Clamp(Weight, 0.f, 3.f), Town, bHome);
	}
}

void UBCLawStateComponent::Misdirect(FName OutlawId, const FVector& Where, float Trust)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->Misdirect(OutlawId, Where, Trust);
	}
}

bool UBCLawStateComponent::SilenceWitness(AActor* Witness)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->Witnesses().Silence(Witness);
}

bool UBCLawStateComponent::CutPhoneLine(AActor* By, FName LineKey)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->Witnesses().Cut(Law->OutlawOf(By), LineKey);
}

void UBCLawStateComponent::NotifySleep(const APlayerState* Player, FName LocationId)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->NotifySleep(Player, LocationId);
	}
}

void UBCLawStateComponent::SetHeat(const APlayerState* Player, float Stars)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->SetHeat(Player, Stars);
	}
}

void UBCLawStateComponent::ClearHeat(const APlayerState* Player)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ClearHeat(Player);
	}
}

void UBCLawStateComponent::SetSuppressed(FName Reason, bool bSuppressed, const APlayerState* Who)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->SetSuppressed(Reason, bSuppressed, Who);
	}
}

bool UBCLawStateComponent::CarryToCell(APawn* Helpless)
{
	UBCLawSubsystem* Law = GetServer();
	FBCOutlaw* Outlaw = Law && Helpless ? Law->OutlawOf(Helpless) : nullptr;
	return Outlaw && Law->Custody().Carry(*Outlaw);
}

void UBCLawStateComponent::SpawnPolice(FName Agency, const FVector& Near, int32 Cars)
{
	UBCLawSubsystem* Law = GetServer();
	EBCLawAgency Kind = EBCLawAgency::Deputy;
	if (Law && BCLawTables::FindAgency(Agency, Kind))
	{
		for (int32 Index = 0; Index < FMath::Clamp(Cars, 1, 6); ++Index)
		{
			FBCLawUnit* Unit = Law->Director().SpawnNear(Kind, Near, 120.f, nullptr, nullptr);
			bool bWanted = false;
			for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law->GetOutlaws())
			{
				const APawn* Person = Pair.Value.IsValid() ? Pair.Value->GetPawn() : nullptr;
				bWanted |= Person && Pair.Value->Shown >= 1.f && FVector::DistSquared2D(Person->GetActorLocation(), Near) < FMath::Square(20000.0);
			}
			if (Unit && !bWanted)
			{
				// Nobody to chase: they drive there, get out and look round. Whoever is wanted then and near is their business.
				Unit->State = EBCUnitState::Investigate;
				Unit->Post = Near;
				Unit->Until = 0.0;
				Unit->InState = 0.f;
			}
		}
	}
}

FString UBCLawStateComponent::ExportSave() const
{
	const UBCLawSubsystem* Law = GetServer();
	return Law ? Law->ExportSave() : FString();
}

bool UBCLawStateComponent::ImportSave(const FString& Json)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->ImportSave(Json);
}

// ---- Service, everywhere: from replicated state only

float UBCLawStateComponent::GetHeat(const APlayerState* Player) const
{
	const UBCLawPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
	return Component ? Component->Heat10 / 10.f : 0.f;
}

EBCCustody UBCLawStateComponent::GetCustody(const APlayerState* Player) const
{
	const UBCLawPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
	return Component ? Component->Custody : EBCCustody::Free;
}

bool UBCLawStateComponent::IsWanted(const AActor* Actor) const
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		const FBCOutlaw* Outlaw = Law->OutlawOf(Actor);
		return Outlaw && Outlaw->Shown >= 1.f;
	}
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && GetHeat(Pawn->GetPlayerState()) >= 1.f;
}

bool UBCLawStateComponent::IsPhoneWorking(FName LocationId) const
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		return Law->Witnesses().IsWorking(LocationId);
	}
	FName Trunk;
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FBCLocation* Place = Data ? Data->FindLocation(LocationId) : nullptr;
	if (Place)
	{
		double Best = 1.0e12;
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Edge = FVector::Dist2D(Pair.Value.Position, Place->Position) - Pair.Value.Radius;
			if (Pair.Value.Radius > 0.f && Edge < Best)
			{
				Best = Edge;
				Trunk = FName(*(TEXT("trunk_") + Pair.Key.ToString()));
			}
		}
	}
	return !CutLines.ContainsByPredicate([LocationId, Trunk](const FBCLawCutLine& Line) { return Line.Key == LocationId || Line.Key == Trunk; });
}

float UBCLawStateComponent::GetOpinion(FName OutlawId, FName TownId) const
{
	for (const FBCTownVerdict& Verdict : Verdicts)
	{
		if (Verdict.Town == TownId && Verdict.OutlawId == OutlawId)
		{
			return Verdict.Opinion / 100.f;
		}
	}
	return 0.f;
}

FName UBCLawStateComponent::GetRegion(const FVector& Location) const
{
	return BCLawTables::GetRegion(Location);
}

// ---- Things to do

#define LOCTEXT_NAMESPACE "BCLaw"

const UBCLawPlayerComponent* UBCLawStateComponent::FindPlayer(const AActor* Character) const
{
	const APawn* Pawn = Cast<APawn>(Character);
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!Pawn || !GameState)
	{
		return nullptr;
	}
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	const FName CastId = Person ? Person->GetCastId() : FName();
	for (const APlayerState* Player : GameState->PlayerArray)
	{
		const ABCPlayerState* Known = Cast<ABCPlayerState>(Player);
		if (Player && (Player->GetPawn() == Pawn || (Known && !CastId.IsNone() && Known->CastId == CastId)))
		{
			return Player->FindComponentByClass<UBCLawPlayerComponent>();
		}
	}
	return nullptr;
}

const UBCLawPlayerComponent* UBCLawStateComponent::PrisonerNear(const FVector& Where, const UBCLawPlayerComponent* Except) const
{
	const AGameStateBase* Game = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const UBCLawPlayerComponent* Best = nullptr;
	int32 BestNumber = MAX_int32;
	if (!Game)
	{
		return nullptr;
	}
	for (const APlayerState* Player : Game->PlayerArray)
	{
		const UBCLawPlayerComponent* Theirs = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		// The lowest number, so that the text on every machine and the deed on the server mean the same person.
		if (Theirs && Theirs != Except && Theirs->Custody == EBCCustody::Jailed && Theirs->Bail > 0 && Pawn && FVector::Dist2D(Pawn->GetActorLocation(), Where) < 6000.0 && Player->GetPlayerId() < BestNumber)
		{
			Best = Theirs;
			BestNumber = Player->GetPlayerId();
		}
	}
	return Best;
}

void UBCLawStateComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCLawPlayerComponent* Mine = FindPlayer(By);
	const bool bMyCell = Mine && Mine->Custody == EBCCustody::Jailed && Target.Fixture != 0 && Target.Fixture == Mine->CellDoor;
	if (!Mine || (Mine->Custody != EBCCustody::Free && !bMyCell))
	{
		return;
	}
	const auto Add = [&Out](FName Action, const FText& Label, float Hold, bool bCrime) -> FBCInteractOption&
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = Label;
		Option.Hold = Hold;
		Option.bCrime = bCrime;
		return Option;
	};
	const auto Dollars = [](int32 Cents) { return FText::AsNumber(Cents / 100); };
	const ABCPlayerState* Purse = Cast<ABCPlayerState>(Mine->GetOwner());
	if (bMyCell)
	{
		// At the door of the own cell: what costs nothing first.
		if (Mine->Jail.Step == EBCBookStep::Cell)
		{
			Add(TEXT("law_cell_lock"), Mine->Jail.bPicking ? LOCTEXT("StopLock", "Stop picking the lock") : LOCTEXT("PickLock", "Pick the lock"), 0.3f, !Mine->Jail.bPicking).Order = -6;
		}
		if (Purse && Mine->Jail.Fine > 0 && Purse->Money >= Mine->Jail.Fine)
		{
			Add(TEXT("law_cell_pay"), FText::Format(LOCTEXT("PayMine", "Pay the fine of ${0} and go"), Dollars(Mine->Jail.Fine)), 0.8f, false).Order = -5;
		}
		return;
	}

	if (Target.Actor)
	{
		const UBCLawPlayerComponent* Friend = FindPlayer(Target.Actor);
		if (Friend && Friend != Mine && Friend->Custody == EBCCustody::Held)
		{
			Add(TEXT("law_free"), LOCTEXT("Free", "Pull them loose"), 3.f, true).Order = -5;
			return;
		}
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Target.Actor.Get());
		if (Person && Person->GetFaction() == EBCAIFaction::Police && Person->IsAliveAndUp() && Mine->BribePrice > 0)
		{
			FBCInteractOption& Option = Add(TEXT("law_bribe"), FText::Format(LOCTEXT("Bribe", "Slip him ${0}"), Dollars(Mine->BribePrice)), 0.7f, true);
			Option.Range = 330.f;
			if (Purse && Purse->Money < Mine->BribePrice)
			{
				Option.Refusal = LOCTEXT("Poor", "Not enough money");
			}
		}
		return;
	}
	if (Target.Fixture == 0)
	{
		return;
	}
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* Player : GameState->PlayerArray)
		{
			const UBCLawPlayerComponent* Prisoner = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
			if (Prisoner && Prisoner->CellDoor == Target.Fixture)
			{
				if (Prisoner == Mine)
				{
					return;
				}
				Add(TEXT("law_open_cell"), FText::Format(LOCTEXT("OpenCell", "Get {0} out"), FText::FromString(Player->GetPlayerName())), 6.f, true).Order = -5;
				return;
			}
		}
	}
	const UBCInteractionServiceBase* Houses = Mine->Heat10 < 10 ? UBCInteractionServiceBase::Get(this) : nullptr;
	const FBCMark* Mark = Houses ? Houses->FindMark(Target.Fixture) : nullptr;
	if (!Mark || Mark->Role != TEXT("desk_sergeant"))
	{
		return;
	}
	if (const UBCLawPlayerComponent* Theirs = PrisonerNear(Mark->Location, Mine))
	{
		const APlayerState* Friend = Cast<APlayerState>(Theirs->GetOwner());
		const FText Who = FText::FromString(Friend ? Friend->GetPlayerName() : FString());
		FBCInteractOption& Pay = Add(TEXT("law_pay_for"), FText::Format(LOCTEXT("PayFor", "Pay the fine of ${0} for {1}"), Dollars(Theirs->Bail), Who), 0.8f, false);
		Pay.Order = -5;
		if (Purse && Purse->Money < Theirs->Bail)
		{
			Pay.Refusal = LOCTEXT("Poor", "Not enough money");
		}
		const IBCWalletInterface* Wallet = IBCWalletInterface::Get(Purse);
		if (Wallet && Wallet->CountItem(TEXT("whole_pie")) > 0 && Wallet->CountItem(TEXT("hacksaw")) > 0)
		{
			Add(TEXT("law_pie"), FText::Format(LOCTEXT("Pie", "Hand in a pie for {0} with the hacksaw in it"), Who), 1.2f, true).Order = -4;
		}
	}
	if (Mine->GreasePrice > 0)
	{
		FBCInteractOption& Option = Add(TEXT("law_grease"), FText::Format(LOCTEXT("Grease", "Have your file lost for ${0}"), Dollars(Mine->GreasePrice)), 0.8f, true);
		if (Purse && Purse->Money < Mine->GreasePrice)
		{
			Option.Refusal = LOCTEXT("Poor", "Not enough money");
		}
	}
}

bool UBCLawStateComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	const bool bMine = Action == TEXT("law_free") || Action == TEXT("law_bribe") || Action == TEXT("law_open_cell") || Action == TEXT("law_grease") || Action == TEXT("law_pay_for") || Action == TEXT("law_pie")
		|| Action == TEXT("law_cell_lock") || Action == TEXT("law_cell_pay");
	UBCLawSubsystem* Law = bMine ? GetServer() : nullptr;
	bOutWorked = false;
	FBCOutlaw* Me = Law ? Law->OutlawOf(By) : nullptr;
	if (!Me)
	{
		return bMine;
	}
	if (Action == TEXT("law_cell_lock") || Action == TEXT("law_cell_pay"))
	{
		bOutWorked = Me->Custody == EBCCustody::Jailed && Target.Fixture != 0 && Target.Fixture == Me->CellDoor;
		if (bOutWorked)
		{
			Law->Custody().JailChoice(*Me, Action == TEXT("law_cell_pay") ? EBCJailChoice::PayFine : Me->bPicking ? EBCJailChoice::StopPicking : EBCJailChoice::StartPicking);
		}
	}
	else if (Action == TEXT("law_free"))
	{
		FBCOutlaw* Friend = Law->OutlawOf(Target.Actor);
		bOutWorked = Friend && Friend->Custody == EBCCustody::Held && Law->Custody().Free(*Me, *Friend);
	}
	else if (Action == TEXT("law_open_cell"))
	{
		FBCOutlaw* Friend = Law->Custody().PrisonerBehind(Target.Fixture);
		bOutWorked = Friend && Law->Custody().Free(*Me, *Friend);
	}
	else if (Action == TEXT("law_bribe"))
	{
		// Only men the law system sent out have a price; the others are too frightened of their captain.
		FBCLawMan* Officer = Law->Director().FindMan(Target.Actor);
		bOutWorked = Officer && Law->Custody().Bribe(*Me, Officer);
		if (!bOutWorked)
		{
			OutMessage = LOCTEXT("NotForSale", "He looks straight through you.");
		}
	}
	else if (Action == TEXT("law_pay_for") || Action == TEXT("law_pie"))
	{
		const UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this);
		const FBCMark* Counter = Service ? Service->FindMark(Target.Fixture) : nullptr;
		const UBCLawPlayerComponent* Theirs = Counter && Counter->Role == TEXT("desk_sergeant") ? PrisonerNear(Counter->Location, FindPlayer(By)) : nullptr;
		FBCOutlaw* Prisoner = Theirs ? Law->OutlawOfPlayer(Cast<APlayerState>(Theirs->GetOwner())) : nullptr;
		bOutWorked = Prisoner && (Action == TEXT("law_pie") ? Law->Custody().HandInPie(*Me, *Prisoner) : Law->Custody().PayFor(*Me, *Prisoner));
	}
	else
	{
		const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(this);
		const FBCMark* Mark = Houses ? Houses->FindMark(Target.Fixture) : nullptr;
		const FBCPlace* Station = Mark && Houses->GetPlaces().IsValidIndex(Mark->Building) ? &Houses->GetPlaces()[Mark->Building] : nullptr;
		bOutWorked = Station && Mark->Role == TEXT("desk_sergeant") && Law->Custody().GreaseDesk(*Me, Station->Id);
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
