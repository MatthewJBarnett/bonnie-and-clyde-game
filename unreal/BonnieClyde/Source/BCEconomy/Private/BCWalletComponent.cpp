#include "BCWalletComponent.h"

#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCWalletComponent::UBCWalletComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Outfits = { TEXT("default"), TEXT("work") };
}

void UBCWalletComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Owner;
	Owner.bIsPushBased = true;
	Owner.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCWalletComponent, Items, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCWalletComponent, Outfits, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCWalletComponent, Owed, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCWalletComponent, Vest, Owner);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCWalletComponent, SleepUntil, Owner);
}

ABCPlayerState* UBCWalletComponent::GetPlayer() const
{
	return Cast<ABCPlayerState>(GetOwner());
}

APawn* UBCWalletComponent::GetPerson() const
{
	return UBCEconomySubsystem::PersonOf(GetPlayer());
}

UBCEconomySubsystem* UBCWalletComponent::GetService() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBCEconomySubsystem>() : nullptr;
}

bool UBCWalletComponent::IsLocal() const
{
	const APlayerState* Player = GetPlayer();
	const APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetOwner()) : nullptr;
	return Controller && Controller->IsLocalController();
}

// ---------------------------------------------------------------- pockets

int32 UBCWalletComponent::CountItem(FName Item) const
{
	return BCEconomyTables::CountOf(Items, Item);
}

FName UBCWalletComponent::FindTool(FName Tool) const
{
	for (const FBCItemStack& Stack : Items)
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
		if (Def && Def->Effect.Tool == Tool)
		{
			return Stack.Item;
		}
	}
	return NAME_None;
}

float UBCWalletComponent::GetPocketWeight() const
{
	float Weight = 0.f;
	for (const FBCItemStack& Stack : Items)
	{
		Weight += BCEconomyTables::GetWeight(this, Stack.Item) * Stack.Count;
	}
	return Weight;
}

bool UBCWalletComponent::AddItem(FName Item, int32 Count)
{
	if (!GetOwner()->HasAuthority() || Item.IsNone() || Count <= 0)
	{
		return false;
	}
	BCEconomyTables::AddStack(Items, Item, Count);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Items, this);
	return true;
}

bool UBCWalletComponent::RemoveItem(FName Item, int32 Count)
{
	if (!GetOwner()->HasAuthority() || !BCEconomyTables::RemoveStack(Items, Item, Count))
	{
		return false;
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Items, this);
	return true;
}

void UBCWalletComponent::AddOutfit(FName Outfit)
{
	if (GetOwner()->HasAuthority() && !Outfit.IsNone() && !Outfits.Contains(Outfit))
	{
		Outfits.Add(Outfit);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Outfits, this);
	}
}

void UBCWalletComponent::SetOwed(int64 Cents)
{
	if (Owed != Cents)
	{
		Owed = Cents;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Owed, this);
	}
}

void UBCWalletComponent::SetVest(float Health)
{
	Vest = FMath::Max(0.f, Health);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Vest, this);
}

void UBCWalletComponent::SetSleep(float Until)
{
	SleepUntil = Until;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, SleepUntil, this);
}

void UBCWalletComponent::RestoreItems(const TArray<FBCItemStack>& NewItems, const TArray<FName>& NewOutfits, float NewVest)
{
	Items = NewItems;
	if (!NewOutfits.IsEmpty())
	{
		Outfits = NewOutfits;
	}
	Vest = NewVest;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Items, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Outfits, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCWalletComponent, Vest, this);
}

// ---------------------------------------------------------------- requests, from the owner

void UBCWalletComponent::RequestDeal(FName Row, int32 Count)
{
	const FBCCounterRow* Shown = Counter.Rows.FindByPredicate([Row](const FBCCounterRow& Entry) { return Entry.Id == Row; });
	if (Counter.Session != 0 && Shown)
	{
		if (!Shown->Refusal.IsEmpty())
		{
			Receipt.Broadcast(Row, false, Shown->Refusal, 0);
			return;
		}
		// The page changes one round trip after the click; people click again meanwhile.
		const double Time = GetWorld()->GetTimeSeconds();
		if (WaitingRow == Row && Time - WaitingSince < 1.5)
		{
			return;
		}
		WaitingRow = Row;
		WaitingSince = Time;
		ServerDeal(Counter.Session, ++NextRequest, Row, FMath::Clamp(Count, 1, 99), Shown->Price);
	}
}

void UBCWalletComponent::RequestCloseCounter()
{
	if (Counter.Session != 0)
	{
		Counter = FBCCounterView();
		CounterChanged.Broadcast();
		ServerClose();
	}
}

void UBCWalletComponent::RequestOpenPlan()
{
	ServerOpenPlan();
}

void UBCWalletComponent::RequestUseItem(FName Item)
{
	ServerUseItem(++NextRequest, Item);
}

void UBCWalletComponent::RequestShout()
{
	ServerShout();
}

void UBCWalletComponent::RequestHandOver(APlayerState* To, FName Item, int32 Count)
{
	ServerHandOver(++NextRequest, To, Item, Count);
}

void UBCWalletComponent::RequestHandMoney(APlayerState* To, int64 Cents)
{
	ServerHandMoney(++NextRequest, To, Cents);
}

// ---------------------------------------------------------------- requests, on the server

bool UBCWalletComponent::AcceptRate()
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time - RateWindow > 1.0)
	{
		RateWindow = Time;
		RateCount = 0;
	}
	return ++RateCount <= 12;
}

bool UBCWalletComponent::Accept(uint32 Request)
{
	if (Request <= LastRequest || !AcceptRate())
	{
		return false;
	}
	LastRequest = Request;
	return true;
}

void UBCWalletComponent::ServerDeal_Implementation(int32 SessionId, uint32 Request, FName Row, int32 Count, int32 ShownPrice)
{
	UBCEconomySubsystem* Service = GetService();
	if (!Accept(Request) || !Service || SessionId == 0 || SessionId != Session.Id)
	{
		return;
	}
	// The rows are worked out anew: what the client believes to see does not matter.
	FBCCounterView View;
	Service->BuildCounter(*this, Session, View);
	const FBCCounterRow* Found = View.Rows.FindByPredicate([Row](const FBCCounterRow& Entry) { return Entry.Id == Row; });
	if (!Found || !Found->Refusal.IsEmpty() || Found->Price > ShownPrice)
	{
		ClientReceipt(Row, false, !Found ? FString(TEXT("Not any more")) : Found->Refusal.IsEmpty() ? FString(TEXT("The price has gone up")) : Found->Refusal, 0);
		RefreshCounter();
		return;
	}
	const FBCCounterRow Chosen = *Found;
	int32 Times = FMath::Clamp(Count, 1, 99);
	if (Chosen.Stock >= 0)
	{
		Times = FMath::Min(Times, Chosen.Stock);
	}
	FString Text;
	int64 Cents = 0;
	const FName Place = Session.Place;
	const bool bWorked = Times > 0 && Service->RunRow(*this, Chosen, Times, Text, Cents);
	ClientReceipt(Row, bWorked, Text, Cents);
	if (bWorked && !Place.IsNone())
	{
		Service->RefreshPlace(Place);
	}
	else
	{
		RefreshCounter();
	}
}

void UBCWalletComponent::ServerClose_Implementation()
{
	Session = FBCCounterSession();
}

void UBCWalletComponent::ServerOpenPlan_Implementation()
{
	if (AcceptRate())
	{
		FBCCounterSession New;
		New.Kind = TEXT("plan");
		OpenCounter(MoveTemp(New));
	}
}

void UBCWalletComponent::ServerUseItem_Implementation(uint32 Request, FName Item)
{
	UBCEconomySubsystem* Service = GetService();
	if (Accept(Request) && Service)
	{
		FString Text;
		const bool bWorked = Service->UseItem(*this, Item, Text);
		ClientReceipt(Item, bWorked, Text, 0);
	}
}

void UBCWalletComponent::ServerShout_Implementation()
{
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	const double Time = GetWorld()->GetTimeSeconds();
	if (Robbery && Time - LastShout > 1.5)
	{
		LastShout = Time;
		Robbery->Shout(GetPerson());
	}
}

void UBCWalletComponent::ServerHandOver_Implementation(uint32 Request, APlayerState* To, FName Item, int32 Count)
{
	UBCEconomySubsystem* Service = GetService();
	if (Accept(Request) && Service)
	{
		FString Text;
		const bool bWorked = Service->HandOver(*this, To, Item, Count, Text);
		ClientReceipt(Item, bWorked, Text, 0);
	}
}

void UBCWalletComponent::ServerHandMoney_Implementation(uint32 Request, APlayerState* To, int64 Cents)
{
	UBCEconomySubsystem* Service = GetService();
	if (Accept(Request) && Service)
	{
		FString Text;
		const bool bWorked = Service->HandMoney(*this, To, Cents, Text);
		ClientReceipt(TEXT("money"), bWorked, Text, bWorked ? -Cents : 0);
	}
}

// ---------------------------------------------------------------- counter

void UBCWalletComponent::OpenCounter(FBCCounterSession&& NewSession)
{
	Session = MoveTemp(NewSession);
	Session.Id = ++NextSession;
	RefreshCounter();
}

void UBCWalletComponent::CloseCounter()
{
	if (Session.Id != 0)
	{
		Session = FBCCounterSession();
		ClientCounter(FBCCounterView());
	}
}

void UBCWalletComponent::RefreshCounter()
{
	const UBCEconomySubsystem* Service = GetService();
	if (Session.Id == 0 || !Service)
	{
		return;
	}
	FBCCounterView View;
	Service->BuildCounter(*this, Session, View);
	for (FBCCounterRow& Row : View.Rows)
	{
		// Both machines have the catalogue; its words need not travel.
		if (const FBCItemDef* Def = BCEconomyTables::FindItem(this, Row.Picture))
		{
			Row.Text = Row.Text == Def->Text ? FString() : Row.Text;
			Row.Name = Row.Name == Def->Name ? FString() : Row.Name;
		}
	}
	ClientCounter(View);
}

void UBCWalletComponent::ClientCounter_Implementation(const FBCCounterView& View)
{
	const bool bWasOpen = Counter.Session != 0;
	const bool bAnother = Counter.Session != View.Session;
	Counter = View;
	++Revision;
	for (FBCCounterRow& Row : Counter.Rows)
	{
		if (const FBCItemDef* Def = BCEconomyTables::FindItem(this, Row.Picture))
		{
			Row.Text = Row.Text.IsEmpty() ? Def->Text : Row.Text;
			Row.Name = Row.Name.IsEmpty() ? Def->Name : Row.Name;
		}
	}
	CounterChanged.Broadcast();
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(this))
	{
		// Asked for once more while the page was put away by somebody else: it opens again.
		if (Counter.Session != 0 && bAnother)
		{
			UI->OpenPage(EBCUIPage::Shop);
		}
		else if (Counter.Session == 0 && bWasOpen)
		{
			UI->ClosePage(EBCUIPage::Shop);
		}
	}
}

void UBCWalletComponent::SendReceipt(FName Row, bool bWorked, const FString& Text, int64 Cents)
{
	ClientReceipt(Row, bWorked, Text, Cents);
}

void UBCWalletComponent::ClientReceipt_Implementation(FName Row, bool bWorked, const FString& Text, int64 Cents)
{
	if (WaitingRow == Row)
	{
		WaitingRow = NAME_None;
	}
	Receipt.Broadcast(Row, bWorked, Text, Cents);
	UBCUIServiceBase* UI = UBCUIServiceBase::Get(this);
	if (UI && !Text.IsEmpty())
	{
		UI->ShowToast(Text, !bWorked ? EBCUITone::Bad : Cents != 0 ? EBCUITone::Money : EBCUITone::Good, NAME_None, TEXT("economy"));
	}
	if (bWorked && Cents != 0)
	{
		ClientCue_Implementation(TEXT("pay"));
	}
}

void UBCWalletComponent::SendCue(FName Cue)
{
	ClientCue(Cue);
}

void UBCWalletComponent::ClientCue_Implementation(FName Cue)
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const APawn* Person = GetPerson();
	static const TSet<FName> InTheRoom = { TEXT("telephone"), TEXT("dog_bark"), TEXT("shop_bell") };
	if (UBCAudioServiceBase* Audio = InTheRoom.Contains(Cue) && Person ? UBCAudioServiceBase::Get(this) : nullptr)
	{
		Audio->PlayAt(Cue, Person->GetActorLocation() + Person->GetActorForwardVector() * 300.f);
		return;
	}
	if (Events)
	{
		Events->Broadcast(BCEconomyTags::Cue, GetOwner(), nullptr, Person ? Person->GetActorLocation() : FVector::ZeroVector, Cue, 1.f);
	}
}

// ---------------------------------------------------------------- the interface asks

bool UBCWalletComponent::GetUIShop(const APlayerController* Player, FBCUIShop& Out) const
{
	if (Counter.Session == 0 || !Player || Player->PlayerState != GetOwner())
	{
		return false;
	}
	Out.Id = Counter.Kind;
	Out.Title = Counter.Title;
	Out.Greeting = Counter.Speaker.IsEmpty() ? Counter.Line : FString::Printf(TEXT("%s: \"%s\""), *Counter.Speaker, *Counter.Line);
	const IBCLegendInterface* Legend = IBCLegendInterface::Get(this);
	if (const FString Card = Legend ? Legend->GetSignText(static_cast<int32>(GetTypeHash(Counter.Title) & 0xFFFF)) : FString(); !Card.IsEmpty())
	{
		// What the shop thinks of the gang, on a card.
		Out.Footer = FString::Printf(TEXT("A card in the store window says: %s"), *Card);
	}
	Out.Revision = Revision;
	TArray<FName> Names;
	for (const FBCCounterRow& Row : Counter.Rows)
	{
		int32 Index = Names.Find(Row.Tab);
		if (Index == INDEX_NONE)
		{
			Index = Names.Add(Row.Tab);
			Out.Tabs.AddDefaulted_GetRef().Name = Row.Tab.ToString();
		}
		FBCUIShopRow& Line = Out.Tabs[Index].Rows.AddDefaulted_GetRef();
		Line.Id = Row.Id;
		Line.Icon = Row.Picture;
		Line.Name = Row.Name;
		Line.Description = Row.Text;
		Line.Price = Row.Price;
		Line.PriceText = Row.Price == 0 ? FString(TEXT("-")) : FString();
		Line.Verb = Row.Tab.ToString();
		Line.bEnabled = Row.Refusal.IsEmpty();
		Line.Why = Row.Refusal;
		Line.Owned = Row.Owned;
		Line.Sub = Row.Stock >= 0 && Row.Stock < 20 ? FString::Printf(TEXT("%d left"), Row.Stock) : FString();
	}
	return true;
}

bool UBCWalletComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	if (!Player || Player->PlayerState != GetOwner() || Counter.Session == 0)
	{
		return false;
	}
	if (Action == TEXT("shop.use"))
	{
		RequestDeal(Id, FMath::Max(1, Amount));
		return true;
	}
	if (Action == TEXT("shop.close"))
	{
		RequestCloseCounter();
		return true;
	}
	return false;
}

bool UBCWalletComponent::GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const
{
	const UBCEconomyStateComponent* State = UBCEconomyStateComponent::Get(this);
	const AGameStateBase* Game = GetWorld()->GetGameState();
	if (!State || !Game || !Player || Player->PlayerState != GetOwner())
	{
		return false;
	}
	const FBCRobberyView* Mine = State->Robberies.FindByPredicate([this](const FBCRobberyView& View)
	{
		return View.Phase != EBCRobberyPhase::Over && View.Crew.ContainsByPredicate([this](const FBCHeistMember& Member) { return Member.Player == GetOwner(); });
	});
	const APawn* Person = GetPerson();
	const UBCInteractionServiceBase* Around = UBCInteractionServiceBase::Get(this);
	if (!Mine && Person && Around)
	{
		// Somebody who has just come sees what is going on, and may help.
		Mine = State->Robberies.FindByPredicate([Person, Around](const FBCRobberyView& View)
		{
			const FBCPlace* Place = View.Phase != EBCRobberyPhase::Over ? Around->FindPlace(View.Place) : nullptr;
			return Place && FVector::DistSquared2D(Place->GetDoorLocation(), Person->GetActorLocation()) < FMath::Square(15000.0);
		});
	}
	if (!Mine)
	{
		return false;
	}
	const float Time = static_cast<float>(Game->GetServerWorldTimeSeconds());
	const IBCLawPlayerInterface* File = IBCLawPlayerInterface::Get(Player->PlayerState);
	if (Mine->Phase == EBCRobberyPhase::Getaway && Mine->LawAt <= Time && BCTestMap::IsTownGame(GetWorld()) && !(File && File->GetStars() >= 1.f))
	{
		// Nobody is after them, or no longer: "Get away" would lead nowhere for up to four minutes, and hide the next goal.
		return false;
	}
	Out.Title = Mine->Name;
	Out.Text = Mine->Phase == EBCRobberyPhase::Getaway ? TEXT("Get *away*")
		: Mine->Safe == EBCSafeState::Fuse ? TEXT("Get back from the *dynamite*")
		: Mine->DrawersLeft > 0 ? TEXT("Get the *money*")
		: Mine->Safe == EBCSafeState::Open ? TEXT("Empty the *safe*")
		: Mine->Safe == EBCSafeState::Locked ? TEXT("Open the *safe* or leave") : TEXT("Leave with the *money*");
	const FBCPlace* Here = Around && Person ? Around->FindPlace(Mine->Place) : nullptr;
	if (Here && Mine->Phase == EBCRobberyPhase::Inside && !Here->Contains(Person->GetActorLocation(), 60.f))
	{
		// Out here there are no drawers. What matters is who comes, and that the car is ready.
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		Out.Text = Mine->Tasks.Num() > 0 ? TEXT("Go to the *mark*")
			: Mine->LawAt > 0.f ? TEXT("The *police* are coming")
			: Body && Body->GetSeat().Vehicle ? TEXT("Wait in the *car*") : TEXT("Watch the *street*");
	}
	if (Mine->Drawers > 0)
	{
		Out.Extra.Add(FString::Printf(TEXT("Drawers %d of %d"), Mine->Drawers - Mine->DrawersLeft, Mine->Drawers));
	}
	if (Mine->Loads > 0 && Mine->Safe == EBCSafeState::Open)
	{
		Out.Count = Mine->Loads - Mine->LoadsLeft;
		Out.Needed = Mine->Loads;
	}
	if (Mine->Fighting > 0 || Mine->Restless > 0)
	{
		Out.Extra.Add(FString::Printf(TEXT("People to watch: %d"), Mine->Fighting + Mine->Restless));
	}
	Out.Extra.Add(FString::Printf(TEXT("Taken: %s"), *BCEconomyTables::Money(Mine->Taken)));
	const float Clock = Mine->Safe == EBCSafeState::Fuse || Mine->Safe == EBCSafeState::TimeLocked ? Mine->SafeAt : Mine->LawAt;
	// Once it has run out it says nothing more: the getaway goes on for minutes, and a clock that stands at 0:00 looks broken.
	Out.TimeLeft = Clock > Time ? Clock - Time : -1.f;
	return true;
}

void UBCWalletComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	const UBCEconomyStateComponent* State = UBCEconomyStateComponent::Get(this);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	if (!State || !Things || !Player || Player->PlayerState != GetOwner())
	{
		return;
	}
	const auto Add = [&Out](FName Id, const TCHAR* Kind, const FVector& Where, const FString& Label) -> FBCUIMarker&
	{
		FBCUIMarker& Marker = Out.AddDefaulted_GetRef();
		Marker.Id = Id;
		Marker.Kind = Kind;
		Marker.Position = Where;
		Marker.Label = Label;
		return Marker;
	};
	for (const FBCSafehouse& House : State->GetSafehouses())
	{
		if (const FBCPlace* Place = Things->FindPlace(House.Place))
		{
			Add(House.Place, TEXT("safehouse"), Place->GetDoorLocation(), Place->Name + TEXT(" (a safe place to sleep)"));
		}
	}
	if (const FBCPlace* Target = Things->FindPlace(State->Plan.Place))
	{
		Add(TEXT("plan_bank"), TEXT("objective"), Target->GetDoorLocation(), Target->Name).bEdge = true;
	}
	if (State->Plan.Done & BCHeistSetup::HiddenCar)
	{
		Add(TEXT("plan_car"), TEXT("car"), State->Plan.HiddenCarAt, TEXT("The hidden car")).Actor = State->Plan.HiddenCar;
	}
	const APawn* Self = GetPerson();
	if (Self)
	{
		// Every door near by that lets people in: a small square on the map, without a word. What stands on the map with a sign of its own needs none.
		TArray<const FBCPlace*> Near;
		Things->GetPlacesNear(Self->GetActorLocation(), 12000.f, Near);
		for (const FBCPlace* House : Near)
		{
			if (House->bEnter && !House->bBoarded && !House->bHasHours && House->LocationId.IsNone() && House->Use != TEXT("privy") && House->Use != TEXT("shed") && House->MainDoor())
			{
				Add(House->BuildingId, TEXT("door"), House->GetDoorLocation(), FString());
			}
		}
	}
	for (const FBCRobberyView& View : State->Robberies)
	{
		const FBCPlace* Place = Self ? Things->FindPlace(View.Place) : nullptr;
		if (!Place || FVector::DistSquared2D(Place->GetDoorLocation(), Self->GetActorLocation()) > FMath::Square(10000.0))
		{
			continue;
		}
		for (const FBCRobberyTaskView& Task : View.Tasks)
		{
			const FBCMark* Spot = Task.Mark != 0 ? Things->FindMark(Task.Mark) : nullptr;
			if (Task.Who || Spot)
			{
				FBCUIMarker& Marker = Add(Task.Id, Spot ? TEXT("phone") : TEXT("danger"), Spot ? Spot->Location : Task.Who->GetActorLocation(), FString());
				Marker.Actor = Task.Who;
				Marker.bInWorld = true;
				Marker.bEdge = true;
			}
		}
	}
	TArray<AActor*> Bags;
	Things->GetBags(Bags);
	for (AActor* Actor : Bags)
	{
		const IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor);
		if (Bag && Bag->GetBagContents().Job != 0 && !Bag->GetBagHolder())
		{
			FBCUIMarker& Marker = Add(Actor->GetFName(), TEXT("loot"), Actor->GetActorLocation(), BCEconomyTables::Money(Bag->GetBagContents().Cents));
			Marker.Actor = Actor;
			Marker.bInWorld = true;
			Marker.bEdge = true;
		}
	}
}
