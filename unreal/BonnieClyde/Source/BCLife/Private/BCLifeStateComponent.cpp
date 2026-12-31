#include "BCLifeStateComponent.h"

#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	const FName KnockAction(TEXT("life_knock"));

	bool SameFacts(const TArray<FBCPublicFact>& A, const TArray<FBCPublicFact>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			const FBCPublicFact& X = A[Index];
			const FBCPublicFact& Y = B[Index];
			if (X.Id != Y.Id || X.PrintDay != Y.PrintDay || X.Importance != Y.Importance || X.Amount != Y.Amount || X.Doers != Y.Doers || X.Names != Y.Names || X.Mission != Y.Mission || X.Detail != Y.Detail || X.Town != Y.Town || X.Headline != Y.Headline || X.Papers != Y.Papers || X.DeadName != Y.DeadName)
			{
				return false;
			}
		}
		return true;
	}

	void RaiseHere(const UObject* From, const TCHAR* Tag, const FVector& Position, FName Name, float Amount)
	{
		UBCEventSubsystem* Events = UBCEventSubsystem::Get(From);
		const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
		if (Events && Found.IsValid())
		{
			Events->Broadcast(Found, nullptr, nullptr, Position, Name, Amount);
		}
	}
}

UBCLifeStateComponent::UBCLifeStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLifeStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifeStateComponent, Places, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifeStateComponent, Facts, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifeStateComponent, Dead, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLifeStateComponent, Moved, Params);
}

void UBCLifeStateComponent::BeginPlay()
{
	Super::BeginPlay();
	// What was in the papers before we came in is history: it can be read, but nobody shouts it out.
	for (const FBCPublicFact& Fact : Facts)
	{
		LastFactAnnounced = FMath::Max(LastFactAnnounced, Fact.Id);
		LastDayAnnounced = FMath::Max(LastDayAnnounced, Fact.PrintDay);
	}
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Service->RegisterProvider(this);
	}
}

void UBCLifeStateComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this))
	{
		Service->UnregisterProvider(this);
	}
	Super::EndPlay(Reason);
}

const FBCLifeData& UBCLifeStateComponent::GetData() const
{
	if (!Data.IsValid())
	{
		Data = MakeShared<FBCLifeData>();
		if (UBCDataSubsystem* Files = UBCDataSubsystem::Get(this))
		{
			Data->Load(*Files);
		}
	}
	return *Data;
}

void UBCLifeStateComponent::PrepareHouses() const
{
	GetData();
	Data->GiveHouses(this);
}

UBCLifeSubsystem* UBCLifeStateComponent::GetServer() const
{
	UBCLifeSubsystem* Life = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCLifeSubsystem>() : nullptr;
	return Life && Life->IsReady() ? Life : nullptr;
}

double UBCLifeStateComponent::Now() const
{
	return BCLife::TotalHours(this);
}

// ---------------------------------------------------------------- replicated state

void UBCLifeStateComponent::SetPlaces(const TArray<FBCPlaceState>& NewPlaces)
{
	if (NewPlaces != Places)
	{
		const TArray<FBCPlaceState> Old = Places;
		Places = NewPlaces;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifeStateComponent, Places, this);
		OnRep_Places(Old);
	}
}

void UBCLifeStateComponent::SetFacts(const TArray<FBCPublicFact>& NewFacts)
{
	if (!SameFacts(NewFacts, Facts))
	{
		Facts = NewFacts;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifeStateComponent, Facts, this);
		OnRep_Facts();
	}
}

void UBCLifeStateComponent::SetDead(const TArray<FName>& NewDead)
{
	if (NewDead != Dead)
	{
		Dead = NewDead;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifeStateComponent, Dead, this);
		OnRep_People();
	}
}

void UBCLifeStateComponent::SetMoved(const TArray<FName>& NewMoved)
{
	if (NewMoved != Moved)
	{
		Moved = NewMoved;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLifeStateComponent, Moved, this);
		OnRep_People();
	}
}

void UBCLifeStateComponent::OnRep_Places(const TArray<FBCPlaceState>& OldPlaces)
{
	WorldChanged.Broadcast();
	if (!HasBegunPlay())
	{
		return;
	}
	TSet<FName> Changed;
	for (const FBCPlaceState& Place : Places)
	{
		if (!OldPlaces.Contains(Place))
		{
			Changed.Add(Place.Id);
		}
	}
	for (const FBCPlaceState& Place : OldPlaces)
	{
		if (!Places.Contains(Place))
		{
			Changed.Add(Place.Id);
		}
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	for (const FName Id : Changed)
	{
		const FBCLocation* Location = Files ? Files->FindLocation(Id) : nullptr;
		RaiseHere(this, TEXT("BC.Event.Life.PlaceChanged"), Location ? Location->Position : FVector::ZeroVector, Id, 0.f);
	}
}

void UBCLifeStateComponent::OnRep_Facts()
{
	WorldChanged.Broadcast();
	if (HasBegunPlay())
	{
		AnnounceFacts();
	}
}

void UBCLifeStateComponent::OnRep_People()
{
	WorldChanged.Broadcast();
}

void UBCLifeStateComponent::AnnounceFacts()
{
	int32 Newest = LastFactAnnounced;
	int32 Day = LastDayAnnounced;
	FName Lead;
	int32 LeadImportance = -1;
	for (const FBCPublicFact& Fact : Facts)
	{
		Newest = FMath::Max(Newest, Fact.Id);
		if (Fact.PrintDay > Day || (Fact.PrintDay == Day && Day > LastDayAnnounced && Fact.Importance > LeadImportance))
		{
			Day = Fact.PrintDay;
			Lead = Fact.Place;
			LeadImportance = Fact.Importance;
		}
	}
	const bool bRadio = Newest > LastFactAnnounced;
	const bool bPaper = Day > LastDayAnnounced;
	LastFactAnnounced = Newest;
	LastDayAnnounced = Day;
	if (bRadio)
	{
		RaiseHere(this, TEXT("BC.Event.Life.RadioItem"), FVector::ZeroVector, NAME_None, 0.f);
	}
	if (bPaper)
	{
		RaiseHere(this, TEXT("BC.Event.Life.News"), FVector::ZeroVector, Lead, static_cast<float>(Day));
	}
}

// ---------------------------------------------------------------- answers for everybody

bool UBCLifeStateComponent::GetPlaceState(FName PlaceId, FBCPlaceState& Out) const
{
	const FBCPlaceState* Found = Places.FindByPredicate([PlaceId](const FBCPlaceState& Place) { return Place.Id == PlaceId; });
	Out = Found ? *Found : FBCPlaceState();
	Out.Id = PlaceId;
	return Found != nullptr;
}

bool UBCLifeStateComponent::IsPlaceOpen(FName PlaceId) const
{
	FBCPlaceState Place;
	if (GetPlaceState(PlaceId, Place) && (Place.bShut || Place.bBurnt || Place.bBoarded))
	{
		return false;
	}
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Building = Buildings ? Buildings->FindPlace(PlaceId) : nullptr;
	return !Building || (!Building->bBoarded && Building->IsOpenAt(static_cast<float>(FMath::Fmod(Now(), 24.0))));
}

float UBCLifeStateComponent::GetPriceFactor(FName PlaceId) const
{
	FBCPlaceState Place;
	GetPlaceState(PlaceId, Place);
	// A little off for people one is proud to serve; a little more from those one would rather not have in the shop.
	const IBCLegendInterface* Legend = IBCLegendInterface::Get(this);
	const FBCLegendStanding CrewName = Legend ? Legend->GetStanding(TEXT("gang")) : FBCLegendStanding();
	const float Known = FMath::Min(1.f, CrewName.Name / 50.f);
	return Place.PricePercent / 100.f * (1.f - 0.1f * Known * FMath::Clamp(CrewName.Heart / 60.f, -1.f, 1.f));
}

bool UBCLifeStateComponent::IsResident(FName ResidentId) const
{
	return GetData().Find(ResidentId) != nullptr;
}

bool UBCLifeStateComponent::IsResidentDead(FName ResidentId) const
{
	return Dead.Contains(ResidentId);
}

FString UBCLifeStateComponent::GetResidentName(FName ResidentId) const
{
	const IBCRippleInterface* Ripples = Dead.Contains(ResidentId) ? IBCRippleInterface::Get(this) : nullptr;
	FBCStandIn Next;
	if (Ripples && Ripples->GetStandIn(ResidentId, Next) && Next.bHere)
	{
		// Whoever stands there now. The dead keep their names in the record.
		return Next.Name;
	}
	const FBCResidentData* Resident = GetData().Find(ResidentId);
	return Resident ? Resident->Name : FString();
}

APawn* UBCLifeStateComponent::FindResident(FName ResidentId) const
{
	if (const UBCLifeSubsystem* Life = GetServer())
	{
		const FBCResidentState* Resident = Life->Find(ResidentId);
		return Resident ? Resident->Body.Get() : nullptr;
	}
	if (ResidentId.IsNone())
	{
		return nullptr;
	}
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		if (Person && Person->GetPersonId() == ResidentId)
		{
			return *It;
		}
	}
	return nullptr;
}

FName UBCLifeStateComponent::StageOf(FName ResidentId) const
{
	const FString Start = ResidentId.ToString() + TEXT(">");
	for (const FName Entry : Moved)
	{
		FString Text = Entry.ToString();
		if (Text.RemoveFromStart(Start))
		{
			return FName(*Text);
		}
	}
	return NAME_None;
}

FName UBCLifeStateComponent::GetKeeper(FName PlaceId) const
{
	if (PlaceId.IsNone())
	{
		return NAME_None;
	}
	const UBCLifeSubsystem* Server = GetServer();
	const IBCRippleInterface* Ripples = Dead.Num() > 0 ? IBCRippleInterface::Get(this) : nullptr;
	for (const TSharedPtr<FBCResidentData>& Resident : GetData().GetResidents())
	{
		FBCStandIn Next;
		const bool bGone = Dead.Contains(Resident->Id) && !(Ripples && Ripples->GetStandIn(Resident->Id, Next) && Next.bHere);
		const FName Stage = Resident->After.Num() > 0 ? StageOf(Resident->Id) : NAME_None;
		const FBCResidentLife* Later = Stage.IsNone() ? nullptr : Resident->After.Find(Stage);
		const FBCResidentLife& Life = Later ? *Later : Resident->Life;
		if (Life.Work.GetId() == PlaceId && !Life.bOffstage && !bGone)
		{
			const FBCResidentState* Live = Server ? Server->Find(Resident->Id) : nullptr;
			if (Live && Live->At != PlaceId)
			{
				// Off duty, at church, or lent to a mission: somebody else minds the counter.
				continue;
			}
			return Resident->Id;
		}
	}
	return NAME_None;
}

FString UBCLifeStateComponent::GetSecretText(FName SecretId) const
{
	const FBCResidentSecret* Secret = GetData().FindSecret(SecretId);
	return Secret ? Secret->Text : FString();
}

void UBCLifeStateComponent::GetRadioLines(int32 Max, TArray<FString>& Out) const
{
	int32 Count = 0;
	for (int32 Index = Facts.Num() - 1; Index >= 0 && Count < Max; --Index)
	{
		const FString Text = ComposeRadio(Facts[Index]);
		if (!Text.IsEmpty() && Now() - Facts[Index].Hours < 40.0)
		{
			Out.Add(Text);
			++Count;
		}
	}
}

// ---------------------------------------------------------------- requests, server only

bool UBCLifeStateComponent::TalkTo(APawn* Person, APawn* By)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life && Life->Talk(Person, By);
}

APawn* UBCLifeStateComponent::BorrowResident(FName ResidentId, FName Reason, const FTransform& At)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->Borrow(ResidentId, Reason, At) : nullptr;
}

bool UBCLifeStateComponent::SetAway(FName ResidentId, float Hours, FName Why)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life && Life->SetAway(ResidentId, Hours, Why);
}

FName UBCLifeStateComponent::GetAway(FName ResidentId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	const FBCResidentState* Resident = Life ? Life->Find(ResidentId) : nullptr;
	return Resident && Resident->Fate == EBCFate::Away ? Resident->AwayWhy : FName(NAME_None);
}

void UBCLifeStateComponent::BringBack(FName ResidentId)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->BringBack(ResidentId);
	}
}

void UBCLifeStateComponent::ReturnResident(FName ResidentId, FName Reason)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Return(ResidentId, Reason);
	}
}

float UBCLifeStateComponent::GetOpinion(FName ResidentId, FName CastId) const
{
	const UBCLifeSubsystem* Life = GetServer();
	const FBCResidentState* Resident = Life ? Life->Find(ResidentId) : nullptr;
	return Resident ? Life->OpinionOf(*Resident, CastId) : 0.f;
}

void UBCLifeStateComponent::AddOpinion(FName ResidentId, FName CastId, float Delta)
{
	UBCLifeSubsystem* Life = GetServer();
	if (FBCResidentState* Resident = Life ? Life->Find(ResidentId) : nullptr)
	{
		Life->Shift(*Resident, CastId, FMath::Clamp(Delta, -100.f, 100.f));
	}
}

void UBCLifeStateComponent::ReportDeed(const FBCDeedReport& Report)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Report(Report);
	}
}

void UBCLifeStateComponent::NotifyLodging(const APlayerState* Player, FName PlaceId)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->NotifyLodging(Player, PlaceId);
	}
}

void UBCLifeStateComponent::NotifyMissionDone(FName MissionId, FName CastId)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		TArray<FName> Doers;
		if (!CastId.IsNone())
		{
			Doers.Add(CastId);
		}
		Life->NotifyMission(MissionId, Doers);
	}
}

void UBCLifeStateComponent::ShutPlace(FName PlaceId, float Hours)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->ChangePlace(PlaceId, EBCPlaceChange::Shut, Hours);
	}
}

void UBCLifeStateComponent::BoardPlace(FName PlaceId, float Hours)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->ChangePlace(PlaceId, EBCPlaceChange::Board, Hours);
	}
}

void UBCLifeStateComponent::GuardPlace(FName PlaceId, float Hours)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->ChangePlace(PlaceId, EBCPlaceChange::Guard, Hours);
	}
}

void UBCLifeStateComponent::BurnPlace(FName PlaceId, float Hours)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->ChangePlace(PlaceId, EBCPlaceChange::Burn, Hours);
	}
}

void UBCLifeStateComponent::RestorePlace(FName PlaceId)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->ChangePlace(PlaceId, EBCPlaceChange::Restore, 0.f);
	}
}

void UBCLifeStateComponent::SetPriceFactor(FName PlaceId, float Factor, FName Source)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->SetPriceFactor(PlaceId, Factor, Source);
	}
}

void UBCLifeStateComponent::RegisterSpot(FName PlaceId, FName Activity, const FTransform& Spot)
{
	if (GetOwner() && GetOwner()->HasAuthority() && !PlaceId.IsNone())
	{
		FBCLifeSpot& Added = Spots.FindOrAdd(PlaceId).AddDefaulted_GetRef();
		Added.Activity = Activity;
		Added.Transform = Spot;
	}
}

void UBCLifeStateComponent::PublishStory(const FString& Headline, const FString& Body, FName PaperTown, int32 Importance)
{
	if (UBCLifeSubsystem* Life = GetServer())
	{
		Life->Publish(Headline, Body, PaperTown, Importance);
	}
}

FString UBCLifeStateComponent::ExportSave() const
{
	const UBCLifeSubsystem* Life = GetServer();
	return Life ? Life->ExportSave() : FString();
}

bool UBCLifeStateComponent::ImportSave(const FString& Json)
{
	UBCLifeSubsystem* Life = GetServer();
	return Life && Life->ImportSave(Json);
}

// ---------------------------------------------------------------- knocking

void UBCLifeStateComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCDoorInfo* Door = Buildings && Target.Fixture != 0 ? Buildings->FindDoor(Target.Fixture) : nullptr;
	if (!Door || !Door->bMain || !Buildings->GetPlaces().IsValidIndex(Door->Building) || Buildings->IsDoorOpen(Target.Fixture))
	{
		return;
	}
	const FBCPlace& Building = Buildings->GetPlaces()[Door->Building];
	PrepareHouses();
	TArray<const FBCResidentData*> Family;
	GetData().FindLivingAt(Building.Id, Family);
	// Nobody knocks at a shop that is open, or from the inside.
	const bool bOpenShop = Building.bHasHours && IsPlaceOpen(Building.Id);
	const bool bAnyone = Family.ContainsByPredicate([this](const FBCResidentData* Resident) { return !Dead.Contains(Resident->Id); });
	if (!bAnyone || bOpenShop || !By || Building.Contains(By->GetActorLocation(), -20.f))
	{
		return;
	}
	FBCInteractOption& Option = Out.AddDefaulted_GetRef();
	Option.Action = KnockAction;
	Option.Label = NSLOCTEXT("BCLife", "Knock", "Knock");
	Option.Order = 5;
}

bool UBCLifeStateComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	if (Action != KnockAction)
	{
		return false;
	}
	bOutWorked = false;
	UBCLifeSubsystem* Life = GetServer();
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCDoorInfo* Door = Buildings && Target.Fixture != 0 ? Buildings->FindDoor(Target.Fixture) : nullptr;
	if (Life && By && Door && Buildings->GetPlaces().IsValidIndex(Door->Building) && FVector::DistSquared(Door->Location, By->GetActorLocation()) < FMath::Square(400.0))
	{
		bOutWorked = Life->Knock(Buildings->GetPlaces()[Door->Building].Id, By);
		OutMessage = bOutWorked ? FText::GetEmpty() : NSLOCTEXT("BCLife", "NobodyOpens", "Nobody opens");
	}
	return true;
}

// ---------------------------------------------------------------- the interface

void UBCLifeStateComponent::GetUIArticles(const APlayerController* Player, TArray<FBCUIArticle>& Out) const
{
	const IBCPlayerInterface* PlayerInterface = Cast<IBCPlayerInterface>(Player);
	const APawn* Pawn = PlayerInterface ? PlayerInterface->GetPlayerCharacter() : Player ? ToRawPtr(Player->GetPawn()) : nullptr;
	TArray<FBCNewsStory> Stories;
	GetNews(Pawn ? BCLife::PaperTownAt(this, Pawn->GetActorLocation()) : FName(TEXT("dallas")), 9, Stories);
	for (int32 Index = 0; Index < Stories.Num(); ++Index)
	{
		FBCUIArticle& Article = Out.AddDefaulted_GetRef();
		Article.Headline = Stories[Index].Headline;
		Article.Body = Stories[Index].Body;
		Article.Day = Stories[Index].Day;
		Article.Paper = Stories[Index].Paper;
		Article.bLead = Index == 0;
		Article.bNotice = Stories[Index].Importance < 20;
		for (const FBCPublicFact& Fact : Facts)
		{
			if (Index == 0 && Fact.Place == Stories[0].Place && Fact.Deed == Stories[0].Deed && Fact.Names.Num() > 0)
			{
				Article.Picture = Fact.Names[0];
				break;
			}
		}
	}
}
