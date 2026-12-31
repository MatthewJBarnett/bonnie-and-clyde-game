#include "BCRobberySubsystem.h"

#include "BCEconomyContent.h"
#include "BCEconomySettings.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCTestMap.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCSight.h"
#include "BCWalletComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWordInterface.h"

/** Where somebody who comes to this door can begin to walk without a player seeing them appear. On the ground; Else when there is no such place. Skip: for each of several people another one. */
static FVector BCHiddenNear(const UWorld* World, const FVector& Door, const FVector& Out, const FVector& Else, int32 Skip)
{
	const UBCBuildingService* Houses = UBCBuildingService::Get(World);
	const FVector Side(-Out.Y, Out.X, 0.0);
	for (const double Away : { 750.0, 1500.0, 2400.0 })
	{
		for (const double Along : { 900.0, -900.0, 1800.0, -1800.0, 3000.0, -3000.0 })
		{
			const FVector Spot = Door + Out * Away + Side * Along;
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Spot + FVector(0.0, 0.0, 250.0), Spot - FVector(0.0, 0.0, 400.0), ECC_WorldStatic) && !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.7
				&& !(Houses && Houses->GetBuildingAt(Hit.ImpactPoint + FVector(0.0, 0.0, 20.0))) && !BCSight::IsSeen(World, Hit.ImpactPoint) && --Skip < 0)
			{
				return Hit.ImpactPoint;
			}
		}
	}
	return Else;
}

namespace
{
	/** Seconds between two looks at the people in the room. */
	constexpr float PeopleStep = 0.2f;
	/** Kilograms of coin and notes in one load, and the most in one sack. */
	constexpr float LoadWeight = 6.f;
	constexpr float SackWeight = 19.f;

	FBCInteractOption& AddRob(TArray<FBCInteractOption>& Out, const TCHAR* Action, const TCHAR* Label, float Hold, int32 Order)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = FText::FromString(Label);
		Option.Hold = Hold;
		Option.Order = Order;
		Option.bCrime = true;
		return Option;
	}

	const TCHAR* const RobActions[] = { TEXT("rob_drawer"), TEXT("rob_crack"), TEXT("rob_crack_game"), TEXT("rob_dynamite"), TEXT("rob_load"), TEXT("rob_books"), TEXT("rob_boxes"), TEXT("rob_shout"), TEXT("rob_open_safe"), TEXT("rob_empty"),
		TEXT("rob_con"), TEXT("rob_twist"), TEXT("rob_close"), TEXT("rob_task"), TEXT("rob_calm"), TEXT("rob_car"), TEXT("plan_fast"), TEXT("plan_hide") };

	const TCHAR* const ComplyLines[] = { TEXT("Please. I have a family."), TEXT("Take the money. Just don't hurt anybody."), TEXT("Don't shoot! I'm doing what you say."), TEXT("All right! I'm not moving."), TEXT("My hands are up. Please don't shoot."), TEXT("All right. All right."), TEXT("Don't shoot, please."), TEXT("Take it. Take it all."), TEXT("I won't move."), TEXT("I'll do it."), TEXT("Please don't."), TEXT("I've got my hands up!") };
	const TCHAR* const VaultLines[] = { TEXT("I'll open it. Please point that gun somewhere else."), TEXT("My hands are shaking. Give me a moment."), TEXT("It's opening. Wait."), TEXT("Please, I'm trying."), TEXT("I'm turning it now.") };
	const TCHAR* const RefuseLines[] = { TEXT("No. It isn't my money, so I can't give it to you."), TEXT("I don't know the combination. Only the manager knows it."), TEXT("I can't open it. Only the manager can."), TEXT("I don't have the key.") };
	const TCHAR* const HelpLines[] = { TEXT("Help! We're being robbed!"), TEXT("Somebody help us!"), TEXT("It's a holdup!"), TEXT("Let me out!") };
	const TCHAR* const GuestLines[] = { TEXT("Help! Somebody's robbing the store!"), TEXT("There's a robbery in there!"), TEXT("Help! They have guns!") };

	/** One that was not heard lately. bAnswer: it answers a player, so there is always one. */
	template <int32 Num>
	void SayAny(APawn* Person, const TCHAR* const (&Lines)[Num], bool bAnswer)
	{
		if (IBCAIPerson* Speaker = Cast<IBCAIPerson>(Person))
		{
			TArray<FString> Words;
			for (const TCHAR* Line : Lines)
			{
				Words.Add(Line);
			}
			Speaker->SayOneOf(Words, true, bAnswer);
		}
	}

	bool IsAble(const AActor* Actor)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Actor);
		return IsValid(Actor) && (!Combatant || Combatant->GetCondition() == EBCCondition::Able);
	}
}

// ---------------------------------------------------------------- life

void UBCRobberySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Random.Initialize(static_cast<int32>(FPlatformTime::Cycles() ^ 0x5a17));
	if (InWorld.GetNetMode() != NM_Client)
	{
		Listen(TEXT("BC.Event.Combat.Threatened"), &UBCRobberySubsystem::OnThreat);
		Listen(TEXT("BC.Event.Interaction.BagTaken"), &UBCRobberySubsystem::OnBagTaken);
		Listen(TEXT("BC.Event.Character.Respawned"), &UBCRobberySubsystem::OnRespawned);
		Listen(TEXT("BC.Event.Combat.Shot"), &UBCRobberySubsystem::OnShot);
		Listen(TEXT("BC.Event.Combat.Explosion"), &UBCRobberySubsystem::OnExplosion);
		Listen(TEXT("BC.Event.Combat.Death"), &UBCRobberySubsystem::OnDeath);
		Listen(TEXT("BC.Event.Vehicle.Horn"), &UBCRobberySubsystem::OnHorn);
	}
}

void UBCRobberySubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const FListener& Listener : Listeners)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Listeners.Reset();
	Active.Reset();
	Super::Deinitialize();
}

TStatId UBCRobberySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCRobberySubsystem, STATGROUP_Tickables);
}

void UBCRobberySubsystem::Listen(const TCHAR* Tag, void (UBCRobberySubsystem::*Function)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	FListener Listener;
	Listener.Tag = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Listener.Tag.IsValid())
	{
		Listener.Handle = Events->Listen(Listener.Tag, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
		Listeners.Add(Listener);
	}
	else
	{
		UE_LOG(LogBCEconomy, Warning, TEXT("No tag %s"), Tag);
	}
}

UBCEconomySubsystem* UBCRobberySubsystem::GetEconomy() const
{
	return GetWorld()->GetSubsystem<UBCEconomySubsystem>();
}

UBCEconomyStateComponent* UBCRobberySubsystem::GetState() const
{
	return UBCEconomyStateComponent::Get(this);
}

UBCInteractionServiceBase* UBCRobberySubsystem::GetThings() const
{
	return UBCInteractionServiceBase::Get(this);
}

double UBCRobberySubsystem::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

float UBCRobberySubsystem::ServerNow() const
{
	const AGameStateBase* Game = GetWorld()->GetGameState();
	return Game ? static_cast<float>(Game->GetServerWorldTimeSeconds()) : 0.f;
}

const FBCPlace* UBCRobberySubsystem::PlaceOf(const FBCRobbery& Robbery) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	return Things && Things->GetPlaces().IsValidIndex(Robbery.PlaceIndex) ? &Things->GetPlaces()[Robbery.PlaceIndex] : nullptr;
}

FBCRobbery* UBCRobberySubsystem::Find(FName Place)
{
	const TSharedPtr<FBCRobbery>* Found = Active.FindByPredicate([Place](const TSharedPtr<FBCRobbery>& Robbery) { return Robbery->Place == Place; });
	return Found ? Found->Get() : nullptr;
}

bool UBCRobberySubsystem::IsRobbing(FName Place) const
{
	return Active.ContainsByPredicate([Place](const TSharedPtr<FBCRobbery>& Robbery) { return Robbery->Place == Place; });
}

bool UBCRobberySubsystem::IsInside(const FBCPlace& Place, const AActor* Actor) const
{
	return IsValid(Actor) && Place.Contains(Actor->GetActorLocation(), 60.f);
}

bool UBCRobberySubsystem::IsAbleToAct(const AActor* Actor)
{
	return IsAble(Actor);
}

bool UBCRobberySubsystem::IsArmed(const APawn* By)
{
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	return Combatant && !Combatant->IsHolstered() && !Combatant->GetEquipped().IsNone() && Combatant->GetEquipped() != TEXT("fists");
}

bool UBCRobberySubsystem::LooksImportant(const APawn* By) const
{
	const UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(By);
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(By);
	if (!Wallet || !Person || Person->IsMasked() || IsArmed(By))
	{
		return false;
	}
	FBCCharacterRecord Record;
	Person->WriteRecord(Record);
	const FBCOutfitOffer* Outfit = BCEconomyTables::FindOutfit(this, Record.Outfit);
	return Wallet->CountItem(TEXT("examiner_coat")) > 0 || (Outfit && (Outfit->Style == TEXT("rich") || Outfit->Style == TEXT("law")));
}

void UBCRobberySubsystem::GetCrewPawns(TArray<APawn*>& Out) const
{
	Out.Reset();
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(*It);
		if (Person && Person->IsPlayerSide() && IsAble(*It))
		{
			Out.Add(*It);
		}
	}
}

void UBCRobberySubsystem::Say(APawn* Person, const TCHAR* Line) const
{
	if (IBCAIPerson* Speaker = Cast<IBCAIPerson>(Person))
	{
		Speaker->Say(Line);
	}
}

uint32 UBCRobberySubsystem::FindSafePoint(const FBCPlace& Place, const FBCTakeProfile& Profile, FVector& OutLocation)
{
	if (Profile.Loads <= 0)
	{
		return 0;
	}
	for (const FBCDoorInfo& Door : Place.Doors)
	{
		if (Door.Kind == TEXT("vault") && Door.bLocked)
		{
			OutLocation = Door.Location;
			return Door.Id;
		}
	}
	const FBCMark* Best = nullptr;
	for (const FBCMark& Mark : Place.Marks)
	{
		if (Mark.Kind == TEXT("safe") && (!Best || (Mark.Item == TEXT("vault") && Best->Item != TEXT("vault"))))
		{
			Best = &Mark;
		}
	}
	// An armoury has racks and no safe: the first rack stands for it.
	for (const FBCMark& Mark : Place.Marks)
	{
		if (!Best && !Profile.Guns.IsEmpty() && Mark.Kind == TEXT("loot"))
		{
			Best = &Mark;
		}
	}
	OutLocation = Best ? Best->Location : FVector::ZeroVector;
	return Best ? Best->Id : 0;
}

bool UBCRobberySubsystem::IsTillMark(const FBCMark& Mark, const FBCPlace& Place)
{
	if (Mark.Kind == TEXT("register"))
	{
		return true;
	}
	if (Mark.Kind != TEXT("counter"))
	{
		return false;
	}
	// Small shops keep the money in a box under the counter.
	const FBCMark* First = nullptr;
	for (const FBCMark& Other : Place.Marks)
	{
		if (Other.Kind == TEXT("register"))
		{
			return false;
		}
		First = !First && Other.Kind == TEXT("counter") ? &Other : First;
	}
	return First && First->Id == Mark.Id;
}

bool UBCRobberySubsystem::IsLoadMark(const FBCMark& Mark, const FBCPlace& Place, const FBCTakeProfile& Profile)
{
	if (Mark.Kind == TEXT("loot") && Mark.RoomKind == TEXT("vault") && Mark.Item == TEXT("cash"))
	{
		return true;
	}
	if (Mark.Kind != TEXT("safe") && !(Mark.Kind == TEXT("loot") && !Profile.Guns.IsEmpty()))
	{
		return false;
	}
	FVector Unused;
	const uint32 Point = FindSafePoint(Place, Profile, Unused);
	return Mark.Id == Point || Mark.RoomKind == TEXT("vault") || (Mark.Kind == TEXT("loot") && !Profile.Guns.IsEmpty());
}

EBCHeistRole UBCRobberySubsystem::RoleOf(const FBCRobbery& Robbery, const APawn* By) const
{
	const FName CastId = UBCEconomySubsystem::CastOf(By);
	const FBCHeistMember* Member = Robbery.Crew.FindByPredicate([CastId](const FBCHeistMember& M) { return M.CastId == CastId; });
	return Member ? Member->Role : EBCHeistRole::None;
}

// ---------------------------------------------------------------- prompts

void UBCRobberySubsystem::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	const UBCEconomySubsystem* Economy = GetEconomy();
	const UBCEconomyStateComponent* State = GetState();
	if (!Things || !Economy || !State || !By)
	{
		return;
	}
	AddTaskOptions(Target, By, Out);

	if (Target.Fixture == 0)
	{
		const AActor* Actor = Target.Actor;
		if (!IsValid(Actor))
		{
			return;
		}
		if (Cast<IBCVehicleInterface>(Actor))
		{
			const FBCHeistPlan& Plan = State->Plan;
			if (Plan.Place.IsNone())
			{
				return;
			}
			if ((Plan.Chosen & BCHeistSetup::FastCar) && Plan.FastCar != Actor && Plan.HiddenCar != Actor)
			{
				FBCInteractOption& Fast = AddRob(Out, TEXT("plan_fast"), TEXT("Choose car"), 1.f, 15);
				Fast.Range = 280.f;
				Fast.bCrime = false;
			}
			const FBCPlace* Bank = Things->FindPlace(Plan.Place);
			if ((Plan.Chosen & BCHeistSetup::HiddenCar) && Plan.HiddenCar != Actor && Plan.FastCar != Actor && Bank)
			{
				FBCInteractOption& Hide = AddRob(Out, TEXT("plan_hide"), TEXT("Hide car"), 1.f, 16);
				Hide.Range = 280.f;
				Hide.bCrime = false;
				const double Away = FVector::Dist2D(Bank->GetDoorLocation(), Actor->GetActorLocation());
				if (Away < 25000.0)
				{
					Hide.Refusal = FText::FromString(TEXT("Too close to the bank"));
				}
			}
			return;
		}
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor);
		const FBCPlace* Place = Person && Person->IsAliveAndUp() ? Things->FindPlaceAt(Actor->GetActorLocation(), 0.f) : nullptr;
		if (!Place)
		{
			return;
		}
		const FBCRobberyView* View = State->FindRobbery(Place->Id);
		const FBCTakeProfile* Profile = BCEconomyTables::FindProfile(this, *Place);
		if (!View && IsBarred(Place->Id))
		{
			return;
		}
		if (!View)
		{
			if (Profile && Profile->bBank && Person->GetAIRole() == EBCAIRole::Clerk && Economy->IsPlaceOpen(*Place) && LooksImportant(By))
			{
				AddRob(Out, TEXT("rob_con"), TEXT("Bluff"), 2.f, 3).Range = 260.f;
			}
			return;
		}
		if (Person->GetAIRole() == EBCAIRole::Clerk && View->Mode != EBCRobberyMode::Burglary)
		{
			if (View->Safe == EBCSafeState::Locked || View->Safe == EBCSafeState::TimeLocked)
			{
				FBCInteractOption& Safe = AddRob(Out, TEXT("rob_open_safe"), View->Mode == EBCRobberyMode::Con ? TEXT("See vault") : TEXT("Open safe"), 0.f, -3);
				Safe.Range = 420.f;
			}
			const FBCShopTwist* Twist = View->Twist.IsNone() ? nullptr : FBCEconomyContent::Get(this).Twists.FindByPredicate([View](const FBCShopTwist& One) { return One.Id == View->Twist; });
			if (Twist && !Twist->Ask.IsEmpty())
			{
				AddRob(Out, TEXT("rob_twist"), *Twist->Ask, 0.f, -4).Range = 420.f;
			}
			// In a shop the gun says it: they fill the bag without being told.
			if (Profile && Profile->bBank && View->DrawersLeft > 0 && View->Mode == EBCRobberyMode::HoldUp)
			{
				AddRob(Out, TEXT("rob_empty"), TEXT("Take money"), 0.f, -2).Range = 420.f;
			}
		}
		if (Profile && Profile->bBank && View->Mode == EBCRobberyMode::HoldUp && Person->GetBehavior() != EBCAIBehavior::Cower)
		{
			AddRob(Out, TEXT("rob_shout"), TEXT("On the floor!"), 0.f, -1).Range = 600.f;
		}
		return;
	}

	const FBCMark* Mark = Things->FindMark(Target.Fixture);
	const FBCDoorInfo* Door = Mark ? nullptr : Things->FindDoor(Target.Fixture);
	const int32 Building = Mark ? Mark->Building : Door ? Door->Building : INDEX_NONE;
	const FBCPlace* Place = Things->GetPlaces().IsValidIndex(Building) ? &Things->GetPlaces()[Building] : nullptr;
	const FBCTakeProfile* Profile = Place && !Economy->IsHideout(Place->Id) ? BCEconomyTables::FindProfile(this, *Place) : nullptr;
	if (!Profile)
	{
		return;
	}
	const FBCRobberyView* View = State->FindRobbery(Place->Id);
	const FBCPlaceNote* Note = State->FindNote(Place->Id);
	if (!View && IsBarred(Place->Id))
	{
		return; // a mission has other plans here
	}
	if (!View && ((Note && Note->ClosedUntil > Economy->GetGameHours()) || (!IsArmed(By) && Economy->IsPlaceOpen(*Place))))
	{
		return; // a customer with empty hands, or nothing left
	}
	if (Door && Door->bMain && View && View->Mode == EBCRobberyMode::HoldUp && !View->bDoorShut)
	{
		// Something for the one who has no hands in the till.
		FBCInteractOption& Close = AddRob(Out, TEXT("rob_close"), TEXT("Close up"), 1.4f, -6);
		Close.Range = 200.f;
		Close.bCrime = false;
	}
	const float Quick = UBCEconomySubsystem::Style(By, TEXT("robberySpeed"));
	const float Deft = UBCEconomySubsystem::Style(By, TEXT("vaultSpeed"));
	const uint8 Bits = Things->GetMarkBits(Target.Fixture);
	if (Mark && IsTillMark(*Mark, *Place) && !(Bits & BCRobBits::Emptied) && Profile->Drawers > 0 && (!View || View->DrawersLeft > 0))
	{
		FBCInteractOption& Till = AddRob(Out, TEXT("rob_drawer"), TEXT("Take money"), (BCTestMap::IsTownGame(GetWorld()) ? 0.5f : 1.7f) / Quick, View ? -10 : -7); // -10: wins over the teller beside it
		if (View && !View->Till.IsEmpty())
		{
			// The first one of the building is what the story talks about.
			const FBCMark* First = Place->Marks.FindByPredicate([Place](const FBCMark& Other) { return IsTillMark(Other, *Place); });
			if (First && First->Id == Mark->Id)
			{
				Till.Label = FText::FromString(View->Till);
			}
		}
		Till.Clip = TEXT("grab_money");
		Till.Range = 170.f;
	}

	FVector Unused;
	const uint32 Point = FindSafePoint(*Place, *Profile, Unused);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	// Before it begins nobody here knows that the money of this job is not in the safe. The mission does.
	const bool bNoSafe = !View && Missions && Missions->HoldsPlace(Place->Id);
	const EBCSafeState Safe = View ? View->Safe : bNoSafe ? EBCSafeState::None : EBCSafeState::Locked;
	if (Target.Fixture == Point && (Safe == EBCSafeState::Locked || Safe == EBCSafeState::TimeLocked))
	{
		Out.RemoveAll([](const FBCInteractOption& Option) { return Option.Action == TEXT("locked"); });
		if (Safe == EBCSafeState::Locked)
		{
			const bool bPlain = BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_crack_game"));
			if (IBCMinigameService::Get(this) && !bPlain)
			{
				AddRob(Out, TEXT("rob_crack_game"), TEXT("Open safe"), 0.f, -5).Range = 170.f;
			}
			else
			{
				const bool bListen = !UBCEconomySubsystem::WalletOf(By) ? false : !UBCEconomySubsystem::WalletOf(By)->FindTool(TEXT("listen")).IsNone();
				FBCInteractOption& Crack = AddRob(Out, TEXT("rob_crack"), TEXT("Open safe"), bPlain ? 4.f : (9.f + 4.f * Profile->Hardness) * (bListen ? 0.7f : 1.f) / Deft, -5);
				Crack.Clip = TEXT("crack_safe");
				Crack.Range = 170.f;
			}
		}
		if (Economy->Count(UBCEconomySubsystem::PlayerOf(By), TEXT("dynamite")) > 0)
		{
			FBCInteractOption& Blow = AddRob(Out, TEXT("rob_dynamite"), TEXT("Set dynamite"), 1.6f, 4);
			Blow.Clip = TEXT("plant");
			Blow.Range = 170.f;
		}
	}
	if (!Mark || !View || View->Safe != EBCSafeState::Open)
	{
		return;
	}
	if (IsLoadMark(*Mark, *Place, *Profile))
	{
		if (View->LoadsLeft > 0)
		{
			FBCInteractOption& Load = AddRob(Out, TEXT("rob_load"), TEXT("Take money"), Profile->LoadSeconds / Deft, -7);
			Load.Clip = TEXT("grab_money");
			Load.Range = 180.f;
		}
		if (View->bBooks)
		{
			FBCInteractOption& Books = AddRob(Out, TEXT("rob_books"), TEXT("Burn books"), 2.f, 5);
			Books.Clip = TEXT("use");
			Books.Range = 180.f;
		}
	}
	else if (Mark->Kind == TEXT("loot") && Mark->RoomKind == TEXT("vault") && !(Bits & BCRobBits::Emptied))
	{
		FBCInteractOption& Boxes = AddRob(Out, TEXT("rob_boxes"), TEXT("Break boxes"), 5.f / Quick, 3);
		Boxes.Clip = TEXT("pry");
		Boxes.Range = 170.f;
		const UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(By);
		if (!Wallet || Wallet->FindTool(TEXT("pry")).IsNone())
		{
			// With the butt of a gun it takes three times as long.
			Boxes.Hold = 15.f / Quick;
		}
	}
}

bool UBCRobberySubsystem::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, FText& OutMessage, bool& bOutWorked)
{
	bool bMine = false;
	for (const TCHAR* Known : RobActions)
	{
		bMine |= Action == Known;
	}
	UBCInteractionServiceBase* Things = GetThings();
	UBCEconomySubsystem* Economy = GetEconomy();
	UBCEconomyStateComponent* State = GetState();
	bOutWorked = false;
	if (!bMine || !Things || !Economy || !State || !Economy->IsServer())
	{
		return bMine;
	}

	if (Action == TEXT("plan_fast") || Action == TEXT("plan_hide"))
	{
		if (!IsValid(Target.Actor) || State->Plan.Place.IsNone())
		{
			return true;
		}
		if (Action == TEXT("plan_fast"))
		{
			State->Plan.FastCar = Target.Actor;
		}
		else
		{
			State->Plan.HiddenCar = Target.Actor;
			State->Plan.HiddenCarAt = Target.Actor->GetActorLocation();
		}
		State->MarkPlan();
		TickPlan();
		Economy->RefreshPlace(NAME_None);
		OutMessage = FText::FromString(Action == TEXT("plan_fast") ? TEXT("Now everybody knows which car to run to") : TEXT("Marked on the plan"));
		bOutWorked = true;
		return true;
	}

	if (Action == TEXT("rob_task") || Action == TEXT("rob_calm") || Action == TEXT("rob_car"))
	{
		// Often in the street, and not in any place.
		bOutWorked = DoTask(Target, By, Action, OutMessage);
		return true;
	}

	const FBCMark* Mark = Target.Fixture != 0 ? Things->FindMark(Target.Fixture) : nullptr;
	const FBCDoorInfo* Door = Target.Fixture != 0 && !Mark ? Things->FindDoor(Target.Fixture) : nullptr;
	const int32 Building = Mark ? Mark->Building : Door ? Door->Building : INDEX_NONE;
	const FBCPlace* Place = Things->GetPlaces().IsValidIndex(Building) ? &Things->GetPlaces()[Building] : IsValid(Target.Actor) ? Things->FindPlaceAt(Target.Actor->GetActorLocation(), 0.f) : nullptr;
	if (!Place)
	{
		return true;
	}
	FBCRobbery* Robbery = Find(Place->Id);
	if (!Robbery)
	{
		const EBCRobberyMode Mode = Action == TEXT("rob_con") ? EBCRobberyMode::Con : Economy->IsPlaceOpen(*Place) ? EBCRobberyMode::HoldUp : EBCRobberyMode::Burglary;
		if (Start(Place->Id, By, Mode, 0, false, OutMessage) == 0)
		{
			return true;
		}
		Robbery = Find(Place->Id);
		if (!Robbery || Action == TEXT("rob_con"))
		{
			bOutWorked = Robbery != nullptr;
			return true;
		}
	}
	Join(*Robbery, By);
	bDirty = true;

	if (Action == TEXT("rob_drawer"))
	{
		bOutWorked = Mark && TakeDrawer(*Robbery, By, Mark->Id);
	}
	else if (Action == TEXT("rob_crack"))
	{
		if (Robbery->Safe == EBCSafeState::Locked)
		{
			OpenSafe(*Robbery, By, 1);
			bOutWorked = true;
		}
	}
	else if (Action == TEXT("rob_crack_game"))
	{
		bOutWorked = Crack(*Robbery, By, OutMessage);
	}
	else if (Action == TEXT("rob_dynamite"))
	{
		bOutWorked = PlantDynamite(*Robbery, By, OutMessage);
	}
	else if (Action == TEXT("rob_load"))
	{
		bOutWorked = TakeLoad(*Robbery, By, OutMessage);
	}
	else if (Action == TEXT("rob_books"))
	{
		if (Robbery->bBooks)
		{
			Robbery->bBooks = false;
			Robbery->bBooksBurnt = true;
			State->EditNote(Place->Id).bBooksBurnt = true;
			State->MarkNotes();
			Economy->Raise(BCEconomyTags::Books, By, nullptr, By->GetActorLocation(), Place->Id, 0.f);
			if (IBCCombatWorldInterface* Fires = IBCCombatWorldInterface::Get(GetWorld()))
			{
				Fires->StartFire(By->GetActorLocation() + By->GetActorForwardVector() * 90.f - FVector(0.f, 0.f, 80.f), 45.f, 14.f, By);
			}
			OutMessage = FText::FromString(TEXT("The mortgage books are burning. The bank can't take these people's farms now."));
			bOutWorked = true;
		}
	}
	else if (Action == TEXT("rob_boxes"))
	{
		if (Mark && !(Things->GetMarkBits(Mark->Id) & BCRobBits::Emptied))
		{
			Economy->UseMark(Mark->Id, BCRobBits::Emptied, Robbery->Profile->CooldownDays);
			TArray<FBCItemStack> Items;
			int64 Coins = 0;
			BCEconomyTables::RollLoot(this, TEXT("boxes"), Random.RandRange(1, 2), Random, Items, &Coins);
			Pay(*Robbery, By, Coins + Random.RandRange(200, 1500), Items, 1.f);
			Robbery->Noise += 0.35f;
			bOutWorked = true;
		}
	}
	else if (Action == TEXT("rob_close"))
	{
		if (Door && Door->bMain && !Robbery->bDoorShut)
		{
			Things->SetDoorOpen(Door->Id, false, By);
			Robbery->bDoorShut = true;
			bOutWorked = true;
		}
	}
	else if (Action == TEXT("rob_twist"))
	{
		FBCRobbedPerson* Clerk = Robbery->People.FindByPredicate([&Target](const FBCRobbedPerson& P) { return P.Pawn.Get() == Target.Actor; });
		bOutWorked = Clerk && AnswerTwist(*Robbery, *Clerk, By);
	}
	else if (Action == TEXT("rob_shout"))
	{
		Shout(By);
		bOutWorked = true;
	}
	else if (Action == TEXT("rob_open_safe") || Action == TEXT("rob_empty"))
	{
		FBCRobbedPerson* Person = Robbery->People.FindByPredicate([&Target](const FBCRobbedPerson& P) { return P.Pawn.Get() == Target.Actor; });
		if (!Person || Person->Mood == EBCRobbedMood::Fighting || Person->Mood == EBCRobbedMood::Running || Person->Mood == EBCRobbedMood::Gone)
		{
			return true;
		}
		APawn* Pawn = Person->Pawn.Get();
		if (Action == TEXT("rob_empty"))
		{
			if (Person->Fear < 32.f || Robbery->DrawersLeft <= 0)
			{
				OutMessage = FText::FromString(TEXT("They aren't scared enough to help you"));
				return true;
			}
			Person->Work = TEXT("till");
			Person->Boss = By;
			Obey(*Robbery, *Person, EBCRobbedMood::Working, By);
			SayAny(Pawn, ComplyLines, true);
			bOutWorked = true;
			return true;
		}
		if (Robbery->Safe == EBCSafeState::TimeLocked)
		{
			Say(Pawn, TEXT("There's a clock in the lock. The safe won't open until it's time!"));
			bOutWorked = true;
			return true;
		}
		const float Charm = UBCEconomySubsystem::Style(By, TEXT("crowdControl"));
		const FBCPlaceNote* Note = State->FindNote(Place->Id);
		float Chance = Robbery->Mode == EBCRobberyMode::Con ? 0.62f + 0.1f * Person->bManager : (0.22f + Person->Fear * 0.0062f) * Charm - Person->Courage * 0.35f;
		Chance += Note && (Note->Facts & BCHeistFact::Manager) ? 0.15f : 0.f;
		Chance -= Person->bManager ? 0.f : 0.3f; // a teller may not know the numbers
		if (Random.FRand() > FMath::Clamp(Chance, 0.05f, 0.96f))
		{
			SayAny(Pawn, RefuseLines, true);
			++Person->Refused;
			Person->Fear = FMath::Min(100.f, Person->Fear + 12.f);
			Robbery->Trust -= 25.f;
			bOutWorked = true; // they said no, and everybody heard it
			return true;
		}
		if (Robbery->Mode == EBCRobberyMode::Con)
		{
			Say(Pawn, TEXT("Of course. This way."));
		}
		else
		{
			SayAny(Pawn, VaultLines, true);
		}
		Person->Work = TEXT("safe");
		Person->Boss = By;
		Obey(*Robbery, *Person, EBCRobbedMood::Working, By);
		bOutWorked = true;
	}
	return true;
}

// ---------------------------------------------------------------- beginning

void UBCRobberySubsystem::Prepare(FName Place, int64 MinimumCents, bool bInDrawers, const FString& Till)
{
	if (MinimumCents <= 0)
	{
		Prepared.Remove(Place);
		return;
	}
	FPrepared& Order = Prepared.FindOrAdd(Place);
	Order.Cents = MinimumCents;
	Order.bInDrawers = bInDrawers;
	Order.Till = Till;
	FBCRobbery* Running = Find(Place);
	if (!Running)
	{
		return;
	}
	// It has begun already. What is still there makes up the difference.
	Running->Till = Till;
	const int64 There = Running->Taken + static_cast<int64>(Running->DrawerCents) * Running->DrawersLeft + static_cast<int64>(Running->LoadCents) * Running->LoadsLeft;
	const int64 Missing = MinimumCents * 115 / 100 - There;
	if (Missing > 0 && Running->DrawersLeft > 0)
	{
		Running->DrawerCents += static_cast<int32>(Missing / Running->DrawersLeft + 1);
	}
	else if (Missing > 0 && Running->LoadsLeft > 0)
	{
		Running->LoadCents += static_cast<int32>(Missing / Running->LoadsLeft + 1);
	}
	bDirty = true;
}

void UBCRobberySubsystem::WriteTo(FJsonObject& Root) const
{
	const double Time = Now();
	TArray<TSharedPtr<FJsonValue>> List;
	for (const TSharedPtr<FBCRobbery>& Running : Active)
	{
		const FBCRobbery& R = *Running;
		if (R.Id < 0)
		{
			continue;
		}
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("id"), R.Place.ToString());
		Entry->SetNumberField(TEXT("mode"), static_cast<double>(R.Mode));
		Entry->SetNumberField(TEXT("job"), R.Job);
		Entry->SetNumberField(TEXT("taken"), static_cast<double>(R.Taken));
		Entry->SetNumberField(TEXT("drawers"), R.Drawers);
		Entry->SetNumberField(TEXT("drawersLeft"), R.DrawersLeft);
		Entry->SetNumberField(TEXT("drawer"), R.DrawerCents);
		Entry->SetNumberField(TEXT("loads"), R.Loads);
		Entry->SetNumberField(TEXT("loadsLeft"), R.LoadsLeft);
		Entry->SetNumberField(TEXT("load"), R.LoadCents);
		Entry->SetNumberField(TEXT("hard"), R.Hardness);
		// A burning fuse and a lock in somebody's hands are not saved: the safe is shut again.
		Entry->SetBoolField(TEXT("open"), R.Safe == EBCSafeState::Open);
		Entry->SetNumberField(TEXT("safeIn"), R.Safe == EBCSafeState::TimeLocked ? FMath::Max(1.0, R.SafeAt - Time) : 0.0);
		Entry->SetNumberField(TEXT("alarm"), static_cast<double>(R.Alarm));
		Entry->SetBoolField(TEXT("known"), R.bAlarmKnown);
		Entry->SetBoolField(TEXT("reported"), R.bReported);
		Entry->SetNumberField(TEXT("reportIn"), R.ReportAt > 0.0 ? FMath::Max(1.0, R.ReportAt - Time) : 0.0);
		Entry->SetNumberField(TEXT("lawIn"), R.LawAt > 0.0 ? FMath::Max(1.0, R.LawAt - Time) : 0.0);
		Entry->SetBoolField(TEXT("posse"), R.bPosseCame);
		Entry->SetBoolField(TEXT("books"), R.bBooks);
		Entry->SetBoolField(TEXT("burnt"), R.bBooksBurnt);
		Entry->SetNumberField(TEXT("dead"), R.Dead);
		Entry->SetNumberField(TEXT("trust"), R.Trust);
		TArray<TSharedPtr<FJsonValue>> Crew;
		for (const FBCHeistMember& Member : R.Crew)
		{
			const TSharedRef<FJsonObject> Who = MakeShared<FJsonObject>();
			Who->SetStringField(TEXT("who"), Member.CastId.ToString());
			Who->SetNumberField(TEXT("role"), static_cast<double>(Member.Role));
			Who->SetNumberField(TEXT("share"), Member.Share);
			Crew.Add(MakeShared<FJsonValueObject>(Who));
		}
		Entry->SetArrayField(TEXT("crew"), Crew);
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root.SetArrayField(TEXT("running"), List);
	List.Reset();
	for (const FWary& One : Wary)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("p"), One.Place.ToString());
		Entry->SetStringField(TEXT("who"), One.CastId.ToString());
		Entry->SetStringField(TEXT("wore"), One.Outfit.ToString());
		Entry->SetNumberField(TEXT("until"), One.Until);
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root.SetArrayField(TEXT("wary"), List);
	// Without these a mission that starts again after a change of host would fill the drawers and leave the old sacks lying about.
	const TSharedRef<FJsonObject> OfMissions = MakeShared<FJsonObject>();
	for (const TPair<FName, int32>& Pair : OrderedJobs)
	{
		OfMissions->SetNumberField(Pair.Key.ToString(), Pair.Value);
	}
	Root.SetObjectField(TEXT("ordered"), OfMissions);
}

void UBCRobberySubsystem::ReadFrom(const FJsonObject& Root)
{
	Active.Reset();
	bDirty = true;
	OrderedJobs.Reset();
	Wary.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Remembered = nullptr;
	if (Root.TryGetArrayField(TEXT("wary"), Remembered))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Remembered)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			FString Where;
			FString Who;
			FString Wore;
			if (Value.IsValid() && Value->TryGetObject(Entry) && (*Entry)->TryGetStringField(TEXT("p"), Where) && (*Entry)->TryGetStringField(TEXT("who"), Who) && (*Entry)->TryGetStringField(TEXT("wore"), Wore))
			{
				FWary& One = Wary.AddDefaulted_GetRef();
				One.Place = FName(*Where);
				One.CastId = FName(*Who);
				One.Outfit = FName(*Wore);
				(*Entry)->TryGetNumberField(TEXT("until"), One.Until);
			}
		}
	}
	const TSharedPtr<FJsonObject>* OfMissions = nullptr;
	if (Root.TryGetObjectField(TEXT("ordered"), OfMissions))
	{
		for (const auto& Pair : (*OfMissions)->Values)
		{
			double Job = 0.0;
			if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Job))
			{
				OrderedJobs.Add(FName(*FString(*Pair.Key)), static_cast<int32>(Job));
			}
		}
	}
	const UBCInteractionServiceBase* Things = GetThings();
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Things && Root.TryGetArrayField(TEXT("running"), List))
	{
		const double Time = Now();
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Found = nullptr;
			FString Id;
			if (!Value.IsValid() || !Value->TryGetObject(Found) || !(*Found)->TryGetStringField(TEXT("id"), Id))
			{
				continue;
			}
			const FJsonObject& Entry = **Found;
			const FBCPlace* Place = Things->FindPlace(FName(*Id));
			const FBCTakeProfile* Profile = Place ? BCEconomyTables::FindProfile(this, *Place) : nullptr;
			if (!Profile)
			{
				continue;
			}
			const auto Number = [&Entry](const TCHAR* Key, double Low, double High)
			{
				double Read = 0.0;
				Entry.TryGetNumberField(Key, Read);
				return FMath::Clamp(Read, Low, High);
			};
			const auto Whole = [&Number](const TCHAR* Key, double High)
			{
				return FMath::RoundToInt32(Number(Key, 0.0, High));
			};
			const auto Flag = [&Entry](const TCHAR* Key)
			{
				bool bRead = false;
				Entry.TryGetBoolField(Key, bRead);
				return bRead;
			};
			const TSharedRef<FBCRobbery> New = MakeShared<FBCRobbery>();
			FBCRobbery& R = *New;
			R.Id = ++LastId;
			R.PlaceIndex = Place->Index;
			R.Place = Place->Id;
			R.Profile = Profile;
			R.Mode = static_cast<EBCRobberyMode>(Whole(TEXT("mode"), 2.0));
			R.Job = Whole(TEXT("job"), 1.e9);
			R.Taken = static_cast<int64>(Number(TEXT("taken"), 0.0, 1.e12));
			R.Drawers = Whole(TEXT("drawers"), 9.0);
			R.DrawersLeft = FMath::Min(R.Drawers, Whole(TEXT("drawersLeft"), 9.0));
			R.DrawerCents = Whole(TEXT("drawer"), 1.e9);
			R.Loads = Whole(TEXT("loads"), 200.0);
			R.LoadsLeft = FMath::Min(R.Loads, Whole(TEXT("loadsLeft"), 200.0));
			R.LoadCents = Whole(TEXT("load"), 1.e9);
			R.Hardness = FMath::Max(1, Whole(TEXT("hard"), 5.0));
			R.SafePoint = FindSafePoint(*Place, *Profile, R.SafeLocation);
			const double SafeIn = Number(TEXT("safeIn"), 0.0, 1.e6);
			R.Safe = R.Loads == 0 ? EBCSafeState::None : (R.LoadsLeft == 0 ? EBCSafeState::Empty : Flag(TEXT("open")) ? EBCSafeState::Open : (SafeIn > 0.0 ? EBCSafeState::TimeLocked : EBCSafeState::Locked));
			R.SafeAt = SafeIn > 0.0 ? Time + SafeIn : 0.0;
			R.Alarm = static_cast<EBCAlarm>(Whole(TEXT("alarm"), static_cast<double>(EBCAlarm::Owners)));
			R.bAlarmKnown = Flag(TEXT("known"));
			R.bReported = Flag(TEXT("reported"));
			const double ReportIn = Number(TEXT("reportIn"), 0.0, 1.e6);
			const double LawIn = Number(TEXT("lawIn"), 0.0, 1.e6);
			R.ReportAt = ReportIn > 0.0 ? Time + ReportIn : 0.0;
			R.LawAt = LawIn > 0.0 ? Time + LawIn : 0.0;
			R.bPosseCame = Flag(TEXT("posse"));
			R.bBooks = Flag(TEXT("books"));
			R.bBooksBurnt = Flag(TEXT("burnt"));
			R.Dead = Whole(TEXT("dead"), 100.0);
			R.Trust = static_cast<float>(Number(TEXT("trust"), 0.0, 1000.0));
			R.Started = Time;
			R.HeldUntil = Time + 60.0;
			const TArray<TSharedPtr<FJsonValue>>* Crew = nullptr;
			if (Entry.TryGetArrayField(TEXT("crew"), Crew))
			{
				for (const TSharedPtr<FJsonValue>& Who : *Crew)
				{
					const TSharedPtr<FJsonObject>* Person = nullptr;
					FString CastId;
					if (!Who.IsValid() || !Who->TryGetObject(Person) || !(*Person)->TryGetStringField(TEXT("who"), CastId) || CastId.IsEmpty())
					{
						continue;
					}
					double Role = 0.0;
					double Share = 0.0;
					(*Person)->TryGetNumberField(TEXT("role"), Role);
					(*Person)->TryGetNumberField(TEXT("share"), Share);
					FBCHeistMember& Member = R.Crew.AddDefaulted_GetRef();
					Member.CastId = FName(*CastId);
					Member.Role = static_cast<EBCHeistRole>(FMath::Clamp(FMath::RoundToInt32(Role), 0, static_cast<int32>(EBCHeistRole::Fixer)));
					Member.Share = static_cast<uint8>(FMath::Clamp(Share, 0.0, 100.0));
				}
			}
			Active.Add(New);
		}
	}
	Publish();
}

void UBCRobberySubsystem::Reset(FName Place)
{
	UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Here = Things ? Things->FindPlace(Place) : nullptr;
	Prepared.Remove(Place);
	if (!Here)
	{
		return;
	}
	// Without the end of a robbery: no newspaper, no fame, and the people are made anew by the mission.
	Active.RemoveAll([Here](const TSharedPtr<FBCRobbery>& Robbery) { return Robbery->Place == Here->Id; });
	for (const FBCMark& Mark : Here->Marks)
	{
		const uint8 Bits = Things->GetMarkBits(Mark.Id);
		if (Bits & (BCRobBits::Emptied | BCRobBits::Opened))
		{
			Things->SetMarkBits(Mark.Id, static_cast<uint8>(Bits & ~(BCRobBits::Emptied | BCRobBits::Opened)));
		}
	}
	// Only the sacks of the attempt that did not count. What the crew took here on its own account stays theirs.
	int32 Job = 0;
	TArray<AActor*> Bags;
	if (OrderedJobs.RemoveAndCopyValue(Here->Id, Job))
	{
		Things->GetBags(Bags);
	}
	for (AActor* Actor : Bags)
	{
		IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor);
		FBCBagContents Gone;
		if (Bag && Bag->GetBagContents().Job == Job)
		{
			Bag->TakeBag(Gone);
		}
	}
	if (UBCEconomyStateComponent* State = GetState())
	{
		if (State->FindNote(Here->Id))
		{
			FBCPlaceNote& Note = State->EditNote(Here->Id);
			Note.ClosedUntil = 0.f;
			Note.LastRobbed = -1.f;
			State->MarkNotes();
		}
	}
	bDirty = true;
	Publish();
}

bool UBCRobberySubsystem::IsBarred(FName Place) const
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	return Missions && Missions->HoldsPlace(Place) && !Missions->WantsRobbery(Place);
}

int32 UBCRobberySubsystem::Start(FName PlaceId, APawn* By, EBCRobberyMode Mode, int64 MinimumCents, bool bForced, FText& OutMessage)
{
	UBCInteractionServiceBase* Things = GetThings();
	UBCEconomySubsystem* Economy = GetEconomy();
	UBCEconomyStateComponent* State = GetState();
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const FBCPlace* Place = Things ? Things->FindPlace(PlaceId) : nullptr;
	if (!Place || !Economy || !State || !Game || !IsValid(By))
	{
		return 0;
	}
	if (const FBCRobbery* Running = Find(Place->Id))
	{
		return Running->Id;
	}
	if (Mode == EBCRobberyMode::Burglary && BCTestMap::IsTownGame(GetWorld()) && Game->Hour >= 6.f && Game->Hour < 21.f)
	{
		// Nobody breaks in at noon: whoever takes money from a drawer by day robs the place.
		Mode = EBCRobberyMode::HoldUp;
	}
	const FPrepared* Ordered = Prepared.Find(Place->Id);
	if (Ordered)
	{
		bForced = true;
		MinimumCents = FMath::Max(MinimumCents, Ordered->Cents);
	}
	else if (!bForced && IsBarred(Place->Id))
	{
		return 0;
	}
	const FBCTakeProfile* Profile = BCEconomyTables::FindProfile(this, *Place);
	// A mission may rob a place that usually has nothing: a cash box under a bed.
	static const FBCTakeProfile CashBox = []() { FBCTakeProfile P; P.Id = TEXT("cashbox"); P.TillLow = 1000; P.TillHigh = 4000; P.Drawers = 1; P.Customers = 0; return P; }();
	if (!Profile && bForced)
	{
		Profile = &CashBox;
	}
	const FBCPlaceNote* Note = State->FindNote(Place->Id);
	if (!Profile || (!bForced && Note && Note->ClosedUntil > Economy->GetGameHours()))
	{
		OutMessage = FText::FromString(TEXT("There's nothing here worth taking"));
		return 0;
	}

	const TSharedRef<FBCRobbery> New = MakeShared<FBCRobbery>();
	FBCRobbery& R = *New;
	R.Id = ++LastId;
	R.PlaceIndex = Place->Index;
	R.Place = Place->Id;
	R.Profile = Profile;
	R.Mode = Mode;
	R.Started = Now();
	R.Leader = By;
	R.Trust = 100.f;

	// What there is to take
	const int32 Level = Note ? Note->Level : 0;
	const bool bPayday = Economy->IsPayday(*Profile);
	const bool bBig = bPayday && Profile->PaydayHigh > 0;
	// A place that was robbed lately has less; more hands find more, up to a point.
	int32 Hands = 0;
	TArray<APawn*> Crew;
	GetCrewPawns(Crew);
	for (const APawn* Pawn : Crew)
	{
		Hands += UBCEconomySubsystem::PlayerOf(Pawn) && FVector::DistSquared(Pawn->GetActorLocation(), By->GetActorLocation()) < FMath::Square(8000.0) ? 1 : 0;
	}
	const bool bRecent = Note && Note->LastRobbed >= 0.f && Economy->GetGameHours() - Note->LastRobbed < 45.0 * 24.0;
	// People who have been robbed, or whose neighbours have, send their money away (docs/RIPPLES.md). What a mission needs is made up below.
	const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
	const float Kept = Ripples ? Ripples->GetTakeFactor(PlaceId) : 1.f;
	const float Rich = Kept * (bRecent ? FMath::Max(0.4f, FMath::Pow(0.85f, static_cast<float>(Note->Level))) : 1.f) * (1.f + 0.1f * FMath::Clamp(Hands - 1, 0, 5)) * UBCEconomySettings::Get().TakeScale;
	double Till = Random.FRandRange(static_cast<float>(Profile->TillLow), static_cast<float>(Profile->TillHigh)) * Rich * (Mode == EBCRobberyMode::Burglary ? 0.45f : 1.f);
	double Vault = Random.FRandRange(static_cast<float>(bBig ? Profile->PaydayLow : Profile->SafeLow), static_cast<float>(bBig ? Profile->PaydayHigh : Profile->SafeHigh)) * Rich;
	for (const FBCMark& Mark : Place->Marks)
	{
		R.Drawers += IsTillMark(Mark, *Place) && !(Things->GetMarkBits(Mark.Id) & BCRobBits::Emptied) ? 1 : 0;
	}
	R.Drawers = Profile->Drawers > 0 ? FMath::Clamp(R.Drawers, 0, Profile->bBank ? 9 : 2) : 0;
	R.SafePoint = FindSafePoint(*Place, *Profile, R.SafeLocation);
	const bool bInDrawers = Ordered && Ordered->bInDrawers && R.Drawers > 0;
	R.Till = Ordered ? Ordered->Till : FString();
	R.Loads = R.SafePoint == 0 || bInDrawers ? 0 : bBig && Profile->PaydayLoads > 0 ? Profile->PaydayLoads : Profile->Loads;
	Till = R.Drawers > 0 ? Till : 0.0;
	Vault = R.Loads > 0 ? Vault : 0.0;
	if (R.Drawers == 0 && R.Loads == 0 && MinimumCents <= 0)
	{
		OutMessage = FText::FromString(TEXT("There's nothing here worth taking"));
		return 0;
	}
	R.Job = Economy->NewJob(TArray<FBCShare>());
	if (Ordered)
	{
		OrderedJobs.Add(Place->Id, R.Job);
	}
	if (Till + Vault < static_cast<double>(MinimumCents) * 1.15)
	{
		if (R.Drawers == 0 && R.Loads == 0)
		{
			// Nothing to open: the money is simply there.
			FBCBagContents Box;
			Box.Cents = FMath::Max<int64>(100, MinimumCents);
			Box.Source = Place->Id;
			Box.Weight = 3.f;
			Box.Job = R.Job;
			R.Taken = Box.Cents;
			Things->SpawnBag(Box, By->GetActorLocation() + By->GetActorForwardVector() * 120.f, nullptr);
		}
		else
		{
			const double Wanted = static_cast<double>(MinimumCents) * 1.15;
			const double Total = Till + Vault;
			Till = R.Drawers == 0 ? 0.0 : Total > 0.0 ? Till * Wanted / Total : R.Loads > 0 ? Wanted * 0.2 : Wanted;
			Vault = R.Loads == 0 ? 0.0 : Total > 0.0 ? Vault * Wanted / Total : Wanted - Till;
		}
	}
	R.DrawersLeft = R.Drawers;
	R.DrawerCents = R.Drawers > 0 ? FMath::RoundToInt32(Till / R.Drawers) : 0;
	R.LoadsLeft = R.Loads;
	R.LoadCents = R.Loads > 0 ? FMath::RoundToInt32(Vault / R.Loads) : 0;
	R.Hardness = FMath::Clamp(Profile->Hardness + (Level > 1 ? 1 : 0) - (Note && (Note->Facts & BCHeistFact::Safe) ? 1 : 0), 1, 5);
	R.Safe = R.Loads > 0 ? EBCSafeState::Locked : EBCSafeState::None;
	if (Profile->TimeLock >= 0.f && R.Loads > 0)
	{
		// The clock lets the wheel turn for an hour, once in the morning and once five hours later.
		const float Early = Profile->TimeLock;
		const float Late = Early + 5.f;
		const float Hour = Game->Hour;
		if (!((Hour >= Early && Hour < Early + 1.f) || (Hour >= Late && Hour < Late + 1.f)))
		{
			const float Until = Hour < Early ? Early - Hour : Hour < Late ? Late - Hour : 24.f + Early - Hour;
			R.Safe = EBCSafeState::TimeLocked;
			R.SafeAt = Now() + (Game->TimeScale > 0.f ? Until * 3600.f / Game->TimeScale : 1.e6f);
		}
	}
	R.bBooks = Profile->bBank && !bInDrawers && !(Note && Note->bBooksBurnt);

	// Preparations
	const uint8 Ready = GetReadySetups(Place->Id);
	if (Note && (Note->Facts & BCHeistFact::BackDoor))
	{
		for (const FBCDoorInfo& Door : Place->Doors)
		{
			if (Door.Kind == TEXT("back") && Door.bOutside)
			{
				Things->SetDoorLocked(Door.Id, false); // somebody left it on the latch on the way out
			}
		}
	}
	if (Ready & BCHeistSetup::FastCar)
	{
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(State->Plan.FastCar.Get()))
		{
			Car->AddFuel(1.f);
			Car->Repair(1.f, false);
		}
	}
	R.Trust = (Ready & BCHeistSetup::Disguise) ? 150.f : 100.f;

	Active.Add(New);
	Join(R, By);
	Gather(R);
	for (FBCRobbedPerson& Person : R.People)
	{
		Person.Fear = Mode == EBCRobberyMode::HoldUp ? Random.FRandRange(38.f, 62.f) + (Person.Role == EBCAIRole::Guard && Note && (Note->Facts & BCHeistFact::Guards) ? 22.f : 0.f) : 0.f;
	}
	// People behind a counter have heard things, if they can see who it is.
	const IBCCharacterInterface* Robber = Cast<IBCCharacterInterface>(By);
	const IBCLegendInterface* Legend = Mode == EBCRobberyMode::HoldUp && Robber && !Robber->IsMasked() ? IBCLegendInterface::Get(this) : nullptr;
	if (Legend)
	{
		float Dread = 0.f;
		float Fight = 0.f;
		Legend->GetNerves(Robber->GetCastId(), Dread, Fight);
		for (FBCRobbedPerson& Person : R.People)
		{
			Person.Fear = FMath::Clamp(Person.Fear + Dread, 0.f, 100.f);
			Person.Courage = FMath::Min(1.f, Person.Courage + (Person.bArmed ? Fight : 0.f));
		}
	}
	// Others were here a day or two ago. Nobody has slept well since.
	const IBCMindInterface* Minds = Mode == EBCRobberyMode::HoldUp ? IBCMindInterface::Get(this) : nullptr;
	const float Since = Minds ? Minds->GetHoursSinceRobbed(Place->Id) : -1.f;
	if (Since >= 0.f && Since < 72.f)
	{
		for (FBCRobbedPerson& Person : R.People)
		{
			Person.Fear = FMath::Min(100.f, Person.Fear + 15.f);
		}
	}
	if (Mode == EBCRobberyMode::HoldUp && !Ordered && !bForced)
	{
		DealTwist(R, By);
	}
	Economy->Raise(BCEconomyTags::RobBegin, By, nullptr, By->GetActorLocation(), Place->Id, static_cast<float>(Mode));
	bDirty = true;
	Publish();
	return R.Id;
}

void UBCRobberySubsystem::Abort(int32 Id)
{
	for (const TSharedPtr<FBCRobbery>& Robbery : TArray<TSharedPtr<FBCRobbery>>(Active))
	{
		if (Robbery->Id == Id)
		{
			Finish(*Robbery, false);
			Active.Remove(Robbery);
		}
	}
	Publish();
}

void UBCRobberySubsystem::Join(FBCRobbery& Robbery, APawn* By)
{
	ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(By);
	if (!Player || Player->CastId.IsNone())
	{
		return;
	}
	const FName CastId = Player->CastId;
	FBCHeistMember* Member = Robbery.Crew.FindByPredicate([CastId](const FBCHeistMember& M) { return M.CastId == CastId; });
	if (Member)
	{
		Member->bFell = false;
		Member->Player = Player;
		return;
	}
	Member = &Robbery.Crew.AddDefaulted_GetRef();
	Member->CastId = CastId;
	Member->Player = Player;
	const UBCEconomyStateComponent* State = GetState();
	if (State->Plan.Place == Robbery.Place)
	{
		const FBCHeistMember* Planned = State->Plan.Crew.FindByPredicate([CastId](const FBCHeistMember& M) { return M.CastId == CastId; });
		Member->Role = Planned ? Planned->Role : EBCHeistRole::None;
	}
	SetShares(Robbery);
	bDirty = true;
}

void UBCRobberySubsystem::SetShares(FBCRobbery& Robbery)
{
	if (Robbery.Crew.IsEmpty())
	{
		return;
	}
	const FBCHeistPlan& Plan = GetState()->Plan;
	// The agreement counts when everybody on the job agreed to it. Otherwise all get the same.
	bool bAgreed = Plan.Place == Robbery.Place;
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		const FBCHeistMember* Planned = Plan.Crew.FindByPredicate([&Member](const FBCHeistMember& M) { return M.CastId == Member.CastId; });
		bAgreed &= Planned && Planned->bAgreed;
	}
	TArray<FBCShare> Shares;
	int32 Left = 100;
	for (int32 Index = 0; Index < Robbery.Crew.Num(); ++Index)
	{
		FBCHeistMember& Member = Robbery.Crew[Index];
		const FBCHeistMember* Planned = bAgreed ? Plan.Crew.FindByPredicate([&Member](const FBCHeistMember& M) { return M.CastId == Member.CastId; }) : nullptr;
		Member.Share = static_cast<uint8>(Planned ? Planned->Share : Index == Robbery.Crew.Num() - 1 ? Left : 100 / Robbery.Crew.Num());
		Left -= Member.Share;
		FBCShare Share;
		Share.CastId = Member.CastId;
		Share.Percent = FMath::Max<int32>(1, Member.Share);
		Shares.Add(Share);
	}
	GetEconomy()->SetJobShares(Robbery.Job, Shares);
}

void UBCRobberySubsystem::Gather(FBCRobbery& Robbery)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	if (!Place)
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	const FVector Half(Place->HalfSize.X + 80.f, Place->HalfSize.Y + 80.f, Place->Height * 0.5f + 250.f);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Place->Transform.GetLocation() + FVector(0.f, 0.f, Place->Height * 0.5f), Place->Transform.GetRotation(), FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(Half));
	const FBCPlaceNote* Note = GetState()->FindNote(Place->Id);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* Pawn = Cast<APawn>(Overlap.GetActor());
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Pawn);
		if (!Person || !Person->IsAliveAndUp() || Person->GetFaction() == EBCAIFaction::Gang || Person->GetFaction() == EBCAIFaction::Police || Person->GetFaction() == EBCAIFaction::Ranger
			|| Robbery.People.ContainsByPredicate([Pawn](const FBCRobbedPerson& P) { return P.Pawn.Get() == Pawn; }))
		{
			continue;
		}
		FBCRobbedPerson& New = Robbery.People.AddDefaulted_GetRef();
		New.Pawn = Pawn;
		New.Role = Person->GetAIRole();
		New.bArmed = !Person->GetWeaponId().IsNone();
		New.bManager = Person->GetPersonName().Contains(TEXT("manager")) || (New.Role == EBCAIRole::Clerk && !Person->GetPersonId().IsNone());
		New.Courage = FMath::Clamp(Random.FRandRange(0.08f, 0.55f) + (New.Role == EBCAIRole::Guard ? 0.35f : 0.f) + (Note ? Note->Level * 0.06f : 0.f) + (Note && (Note->Facts & BCHeistFact::Wary) ? 0.12f : 0.f) + (New.bArmed ? 0.15f : 0.f), 0.f, 1.f);
		New.Fear = Robbery.Mode == EBCRobberyMode::HoldUp ? 30.f : 0.f;
	}
}

// ---------------------------------------------------------------- running

void UBCRobberySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client || !GetState() || !GetEconomy() || !GetThings())
	{
		return;
	}
	if ((PeopleIn -= DeltaTime) <= 0.f)
	{
		PeopleIn = PeopleStep;
		for (int32 Index = Active.Num() - 1; Index >= 0; --Index)
		{
			const TSharedPtr<FBCRobbery> Robbery = Active[Index];
			const int32 Before = Robbery->Id;
			TickRobbery(*Robbery, PeopleStep);
			if (Before < 0 || Robbery->Id < 0)
			{
				Active.Remove(Robbery);
				bDirty = true;
			}
		}
		if (bDirty)
		{
			Publish();
		}
	}
	if ((SlowIn -= DeltaTime) <= 0.f)
	{
		SlowIn = 0.5f;
		TickCasing(0.5f);
		TickPlan();
		TickWary();
		bDirty |= !Active.IsEmpty();
	}
}

void UBCRobberySubsystem::TickRobbery(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	UBCEconomySubsystem* Economy = GetEconomy();
	if (!Place)
	{
		Robbery.Id = -1;
		return;
	}
	const double Time = Now();

	// Who is there
	TArray<APawn*> Crew;
	GetCrewPawns(Crew);
	int32 Inside = 0;
	for (APawn* Pawn : Crew)
	{
		if (IsInside(*Place, Pawn))
		{
			++Inside;
			Join(Robbery, Pawn);
		}
	}
	bool bAnybodyLeft = false;
	double Nearest = 1.e9;
	for (FBCHeistMember& Member : Robbery.Crew)
	{
		if (!IsValid(Member.Player) || Member.Player->IsInactive())
		{
			Member.Player = nullptr;
			// Somebody may have come back with a new player state.
			for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
			{
				const ABCPlayerState* Mine = Cast<ABCPlayerState>(Player);
				if (Mine && !Mine->IsInactive() && Mine->CastId == Member.CastId)
				{
					Member.Player = Player;
				}
			}
		}
		const APawn* Pawn = UBCEconomySubsystem::PersonOf(Member.Player);
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (!Member.bFell && Pawn && IsAble(Pawn) && !(Law && Law->GetCustody(Member.Player) != EBCCustody::Free))
		{
			bAnybodyLeft = true;
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Pawn->GetActorLocation(), Place->GetDoorLocation()));
		}
	}
	if (Inside > 0)
	{
		Robbery.HeldUntil = 0.0;
	}
	else if (Time < Robbery.HeldUntil)
	{
		return; // loaded a moment ago, and the crew is not standing here yet
	}
	Robbery.Outside = Inside > 0 ? 0.f : Robbery.Outside + DeltaTime;
	if (Inside == 0 && !Robbery.bStreetSaw && Robbery.Taken > 0 && Robbery.Mode == EBCRobberyMode::HoldUp && Nearest < 1500.0)
	{
		// Armed people with a sack come out of the door: the pavement empties.
		Robbery.bStreetSaw = true;
		TellStreet(Robbery, true);
	}
	if (Inside == 0 && Robbery.Taken > 0 && !Robbery.bReported && Robbery.Mode == EBCRobberyMode::HoldUp && !Robbery.Profile->bBank)
	{
		// They are out of the door, and only now somebody shouts for the police.
		Report(Robbery);
	}
	if (!bAnybodyLeft)
	{
		// All down or taken. A friend has twenty seconds to change that.
		if (Robbery.Outside > 20.f || Time - Robbery.Started > 1200.0)
		{
			Finish(Robbery, false);
			return;
		}
	}
	else if (Inside == 0 && (Nearest > UBCEconomySettings::Get().EscapeMetres * 100.f || Robbery.Outside > 240.f))
	{
		Finish(Robbery, true);
		return;
	}

	// The safe
	if (Robbery.Safe == EBCSafeState::TimeLocked && Time >= Robbery.SafeAt)
	{
		Robbery.Safe = EBCSafeState::Locked;
		Robbery.Hardness = FMath::Min(Robbery.Hardness, 2);
		bDirty = true;
	}
	if (Robbery.Safe == EBCSafeState::Fuse && Time > Robbery.SafeAt + 2.5)
	{
		// Shot away, or put out: the event of the explosion never came.
		Robbery.Safe = EBCSafeState::Locked;
		bDirty = true;
	}

	if (Robbery.Mode == EBCRobberyMode::HoldUp)
	{
		TickPeople(Robbery, DeltaTime);
	}
	else
	{
		TickQuiet(Robbery, DeltaTime);
	}

	TickTasks(Robbery, DeltaTime);

	// The law
	if (Robbery.ReportAt > 0.0 && Time >= Robbery.ReportAt)
	{
		Report(Robbery);
	}
	const float Posse = Robbery.Profile->Posse;
	IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (Robbery.Alarm != EBCAlarm::None && !Robbery.bPosseCame && Robbery.LawAt > 0.0 && Time > Robbery.LawAt - (Posse > 0.f ? 45.0 : 0.0))
	{
		Robbery.bPosseCame = true;
		if (Robbery.Alarm == EBCAlarm::Owners)
		{
			if (IBCAIService* People = IBCAIService::Get(this))
			{
				for (int32 Index = 0; Index < 3; ++Index)
				{
					FBCAISpawn Friend;
					Friend.Transform = FTransform(FRotator(0.f, Place->Transform.Rotator().Yaw + 180.f, 0.f), Place->GetDoorLocation() + Place->Transform.GetUnitAxis(EAxis::X) * (500.f + 120.f * Index) + Place->Transform.GetUnitAxis(EAxis::Y) * (Index - 1) * 180.f + FVector(0.f, 0.f, 95.f));
					const FVector Outward = (Place->GetDoorLocation() - Place->Transform.GetLocation()).GetSafeNormal2D();
					Friend.Transform.SetLocation(BCHiddenNear(GetWorld(), Place->GetDoorLocation(), Outward, Friend.Transform.GetLocation(), Index));
					Friend.Role = EBCAIRole::Gunman;
					Friend.Faction = EBCAIFaction::Criminal;
					Friend.Look = TEXT("gangster");
					Friend.Weapon = Index == 0 ? TEXT("shotgun") : TEXT("colt45");
					Friend.Enemy = Robbery.Leader.Get();
					Friend.bPersistent = false;
					People->SpawnNPC(Friend);
				}
			}
		}
		else if (Law && Random.FRand() < Posse)
		{
			Law->SpawnPolice(TEXT("posse"), Place->GetDoorLocation(), 1);
		}
	}
}

void UBCRobberySubsystem::TickPeople(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	Gather(Robbery);
	TArray<APawn*> Crew;
	GetCrewPawns(Crew);
	float Sum = 0.f;
	int32 Count = 0;
	// Never two in the same moment.
	bool bOneGaveUp = false;
	for (FBCRobbedPerson& Person : Robbery.People)
	{
		APawn* Pawn = Person.Pawn.Get();
		const IBCAIPerson* Other = Cast<IBCAIPerson>(Pawn);
		if (Other && Other->GetLastLine() != Person.Heard)
		{
			Person.Heard = Other->GetLastLine();
			Robbery.VoiceAt = FMath::Max(Robbery.VoiceAt, Now() + 2.5);
		}
		if (Person.Mood == EBCRobbedMood::Gone)
		{
			continue;
		}
		if (!Other || !Other->IsAliveAndUp())
		{
			Person.Mood = EBCRobbedMood::Gone;
			continue;
		}
		Person.Time += DeltaTime;
		if (Person.Mood == EBCRobbedMood::Running)
		{
			// Seven seconds down the street somebody listens; without a telephone it takes longer.
			const IBCLawInterface* Law = IBCLawInterface::Get(this);
			if (!Place->Contains(Pawn->GetActorLocation(), 300.f) && Person.Time > (Law && !Law->IsPhoneWorking(Place->LocationId) ? 25.f : 8.f))
			{
				Person.Mood = EBCRobbedMood::Gone;
				if (!Person.bJustRuns)
				{
					Raise(Robbery, EBCAlarm::Silent);
				}
			}
			else if (Person.Time > 7.f && Place->Contains(Pawn->GetActorLocation(), 0.f))
			{
				// No way out.
				Person.Fear = FMath::Max(Person.Fear, 60.f);
				Person.Unwatched = 0.f;
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Robbery.Leader.Get());
			}
			continue;
		}

		// How much gun is pointed this way
		float Threat = 0.f;
		APawn* Closest = nullptr;
		double ClosestDistance = 1.e9;
		for (APawn* Robber : Crew)
		{
			const FVector To = Pawn->GetActorLocation() - Robber->GetActorLocation();
			const double Distance = To.Size();
			if (Distance > 1600.0)
			{
				continue;
			}
			if (Distance < ClosestDistance)
			{
				ClosestDistance = Distance;
				Closest = Robber;
			}
			if (!IsArmed(Robber))
			{
				continue;
			}
			FVector Eye;
			FVector Aim;
			const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Robber);
			Character->GetAimRay(Eye, Aim);
			const double Facing = FVector::DotProduct((Pawn->GetActorLocation() - Eye).GetSafeNormal(), Aim);
			const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Robber);
			float One = Facing > 0.93 ? (Combatant && Combatant->IsAimingWeapon() ? 1.f : 0.6f) : Facing > 0.5 ? 0.4f : Facing > -0.3 ? 0.2f : 0.f;
			One *= UBCEconomySubsystem::Style(Robber, TEXT("crowdControl")) * (RoleOf(Robbery, Robber) == EBCHeistRole::Crowd ? 1.25f : 1.f);
			Threat = FMath::Max(Threat, One);
		}
		Person.Unwatched = Threat > 0.15f ? 0.f : Person.Unwatched + DeltaTime;
		const float Change = Threat > 0.85f ? 34.f * Threat * (1.f - 0.4f * Person.Courage) : Threat > 0.15f ? 12.f * Threat : -(3.2f + 8.f * Person.Courage);
		const float Most = Threat > 0.85f ? 100.f : FMath::Max(Person.Fear, 78.f);
		Person.Fear = FMath::Clamp(Person.Fear + Change * DeltaTime, 0.f, Most);
		Sum += Person.Fear;
		++Count;

		const EBCAIBehavior Behavior = Other->GetBehavior();
		if (Person.Role == EBCAIRole::Guard && Behavior == EBCAIBehavior::Surrender)
		{
			// The gun lies on the floor, also when the mission made them give up before the robbery began. They do not start again.
			Person.bArmed = false;
		}
		if (Behavior == EBCAIBehavior::Held)
		{
			Person.Mood = EBCRobbedMood::Quiet; // a hostage does nothing by himself
			continue;
		}
		if (Person.Mood == EBCRobbedMood::Fighting)
		{
			if (Behavior == EBCAIBehavior::Surrender)
			{
				Person.bArmed = false;
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
			}
			else if (Person.Role != EBCAIRole::Guard && Person.Time > 1.5f && (Behavior == EBCAIBehavior::Idle || Behavior == EBCAIBehavior::Stroll || Behavior == EBCAIBehavior::Work
				|| Behavior == EBCAIBehavior::Sit || Behavior == EBCAIBehavior::Talk || Behavior == EBCAIBehavior::Gawk || Behavior == EBCAIBehavior::Watch))
			{
				// The fight is over for them, they are back at their place: from here on a gun counts again. Otherwise a teller who had once lost his temper never opened a drawer.
				Person.Mood = EBCRobbedMood::Up;
				Person.Time = 0.f;
				bDirty = true;
			}
			else if (Person.Role == EBCAIRole::Clerk && Person.Pawn != Robbery.TwistWho && Person.Time > 1.5f && Threat > 0.85f && Person.Fear > 90.f)
			{
				// Looks into the barrel and does not shoot: they give up. Only the one with the shotgun under the counter does not.
				Person.bArmed = false;
				Cast<IBCAIPerson>(Pawn)->SetEnemy(nullptr);
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
			}
			continue;
		}

		if (Person.Mood == EBCRobbedMood::Working)
		{
			const bool bTill = Person.Work == TEXT("till");
			if (Person.Fear < 12.f)
			{
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
				continue;
			}
			if (bTill && Behavior == EBCAIBehavior::MoveTo && Person.Walk < 5.f)
			{
				// Still on the way: no drawer opens by itself.
				Person.Walk += DeltaTime;
				Person.Time = 0.f;
				continue;
			}
			// Twice as fast after a shot into the wall.
			if (Person.Time < (bTill ? (Person.Fear > 90.f ? 1.8f : 3.6f) : 6.5f))
			{
				continue;
			}
			Person.Time = 0.f;
			APawn* Boss = Person.Boss.Get();
			if (!bTill)
			{
				if (Robbery.Safe == EBCSafeState::Locked)
				{
					OpenSafe(Robbery, Boss ? Boss : Closest, 0);
				}
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
				continue;
			}
			// One drawer after the other, into the sack of whoever gave the order.
			uint32 Next = 0;
			for (const FBCMark& Mark : Place->Marks)
			{
				if (Next == 0 && IsTillMark(Mark, *Place) && !(GetThings()->GetMarkBits(Mark.Id) & BCRobBits::Emptied))
				{
					Next = Mark.Id;
				}
			}
			if (!Boss || Next == 0 || !TakeDrawer(Robbery, Boss, Next) || Robbery.DrawersLeft <= 0)
			{
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
			}
			else if (IBCAIPerson* Clerk = Cast<IBCAIPerson>(Pawn))
			{
				Clerk->ShowAct(TEXT("counter_bag"));
			}
			continue;
		}

		if (Person.Mood == EBCRobbedMood::Quiet && Person.Role == EBCAIRole::Clerk && (!Robbery.Profile->bBank || !Robbery.Till.IsEmpty()) && Closest && Threat > 0.5f && Robbery.DrawersLeft > 0 && Person.Time > 0.6f
			&& Place->Marks.ContainsByPredicate([this, Place](const FBCMark& Mark) { return IsTillMark(Mark, *Place) && !(GetThings()->GetMarkBits(Mark.Id) & BCRobBits::Emptied); }))
		{
			// The gun points at them: they know what is wanted, and nobody has to press a key for it.
			Person.Work = TEXT("till");
			Person.Boss = Closest;
			if (Now() >= Robbery.VoiceAt)
			{
				Robbery.VoiceAt = Now() + 3.5;
				Say(Pawn, TEXT("Please don't shoot! I'll give you what's in the till!"));
			}
			Obey(Robbery, Person, EBCRobbedMood::Working, Closest);
			continue;
		}
		if (Person.Mood == EBCRobbedMood::Quiet && Person.Role == EBCAIRole::Clerk && Closest && Threat > 0.5f && Person.Time > 0.6f && Robbery.Safe == EBCSafeState::Locked && Robbery.LoadsLeft > 0
			&& BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_open_safe")) && !Robbery.People.ContainsByPredicate([](const FBCRobbedPerson& One) { return One.Mood == EBCRobbedMood::Working; }))
		{
			// The drawers are empty: one of them opens the safe, also without being told.
			Person.Work = TEXT("safe");
			Person.Boss = Closest;
			Obey(Robbery, Person, EBCRobbedMood::Working, Closest);
			continue;
		}
		const float Nerve = Person.Courage * 46.f;
		if (Person.Mood == EBCRobbedMood::Up && Person.Role != EBCAIRole::Guard && Closest)
		{
			// First the eyes, then the hands. Whoever stands beside the gun understands first, and it goes on from there through the room.
			if (Person.React < 0.f)
			{
				Person.React = Threat > 0.85f ? 0.1f : 0.25f + static_cast<float>(ClosestDistance) / 700.f + Random.FRandRange(0.f, 0.6f);
			}
			Person.Fear = FMath::Max(Person.Fear, 40.f);
			if (Person.Time < Person.React)
			{
				if (!Person.bLooks && Person.Time > Person.React * 0.35f && Behavior != EBCAIBehavior::Surrender && Behavior != EBCAIBehavior::Cower && Behavior != EBCAIBehavior::Sit)
				{
					Person.bLooks = true;
					Cast<IBCAIPerson>(Pawn)->CommandBehavior(EBCAIBehavior::Gawk, Closest);
				}
				continue;
			}
			if (!Robbery.bOneRan && Person.Role == EBCAIRole::Civilian && Threat < 0.55f && Behavior != EBCAIBehavior::Sit && Behavior != EBCAIBehavior::Surrender && Robbery.People.Num() > 2 && Random.FRand() < 0.5f && IsWayOut(Robbery, Pawn))
			{
				// One tries for the door, and is no reason for the police to come sooner.
				Robbery.bOneRan = true;
				Person.bJustRuns = true;
				Obey(Robbery, Person, EBCRobbedMood::Running, Closest);
				continue;
			}
		}
		if (Person.Mood == EBCRobbedMood::Up)
		{
			if (Person.Fear > 34.f && (Person.Role != EBCAIRole::Guard || Person.Fear > 70.f))
			{
				if (bOneGaveUp)
				{
					continue;
				}
				bOneGaveUp = true;
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
				if (Person.Role == EBCAIRole::Civilian && !Robbery.bScreamed && Now() >= Robbery.VoiceAt)
				{
					// One calls out, the first who understands. The others hold their breath.
					Robbery.bScreamed = true;
					Robbery.VoiceAt = Now() + 2.5;
					SayAny(Pawn, HelpLines, false);
				}
				else if (Now() >= Robbery.VoiceAt && Random.FRand() < 0.5f)
				{
					Robbery.VoiceAt = Now() + 2.5;
					SayAny(Pawn, ComplyLines, false);
				}
			}
			else if (Person.Role == EBCAIRole::Guard && Person.bArmed && Person.Time > 2.2f + Person.Courage)
			{
				Fight(Robbery, Person);
			}
			continue;
		}
		if (Person.Mood == EBCRobbedMood::Reaching)
		{
			if (Threat > 0.55f)
			{
				Person.Fear = FMath::Max(Person.Fear, 55.f);
				Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
			}
			else if (Person.Time > 3.2f)
			{
				Person.Fear = 30.f;
				if (Person.bArmed)
				{
					Fight(Robbery, Person);
				}
				else
				{
					Raise(Robbery, Robbery.Profile->bBank ? EBCAlarm::Silent : EBCAlarm::Bell);
					Obey(Robbery, Person, EBCRobbedMood::Quiet, Closest);
				}
			}
			continue;
		}
		// Quiet, but nobody is looking
		if (Person.Fear < Nerve && Person.Unwatched > 2.2f)
		{
			if (Person.Role == EBCAIRole::Guard && Person.bArmed)
			{
				Fight(Robbery, Person);
			}
			else if (Person.Role == EBCAIRole::Clerk && !Robbery.Profile->bBank)
			{
				// No button under the counter of a shop: they wait until the robbers are gone.
				Person.Fear = 48.f;
				Person.Unwatched = 0.f;
			}
			else if (Person.Role == EBCAIRole::Clerk && Robbery.Alarm == EBCAlarm::None)
			{
				Obey(Robbery, Person, EBCRobbedMood::Reaching, Closest);
				// The lookout and anybody working the crowd notice; the rest are busy.
				for (const FBCHeistMember& Member : Robbery.Crew)
				{
					const APawn* Mate = UBCEconomySubsystem::PersonOf(Member.Player);
					if (Mate && FVector::DistSquared(Mate->GetActorLocation(), Pawn->GetActorLocation()) < FMath::Square(1500.0))
					{
						GetThings()->Notify(Mate, FText::FromString(TEXT("The clerk is reaching under the counter!")), true);
					}
				}
			}
			else if (Person.Role != EBCAIRole::Guard && !IsWayOut(Robbery, Pawn))
			{
				// The door is shut, or somebody with a gun is nearer to it. They think better of it.
				Person.Fear = 48.f;
				Person.Unwatched = 0.f;
			}
			else if (Person.Role != EBCAIRole::Guard)
			{
				Obey(Robbery, Person, EBCRobbedMood::Running, Closest);
				SayAny(Pawn, HelpLines, false);
			}
		}
	}
	Robbery.FearNow = Count > 0 ? Sum / Count : 0.f;
	TickTwist(Robbery, DeltaTime);
}

// ---------------------------------------------------------------- what is different this time

FBCRobbedPerson* UBCRobberySubsystem::ClerkOf(FBCRobbery& Robbery)
{
	return Robbery.People.FindByPredicate([](const FBCRobbedPerson& P)
	{
		return P.Role == EBCAIRole::Clerk && P.Pawn.IsValid() && P.Mood != EBCRobbedMood::Fighting && P.Mood != EBCRobbedMood::Running && P.Mood != EBCRobbedMood::Gone;
	});
}

void UBCRobberySubsystem::TellCrew(const FBCRobbery& Robbery, const FString& Text, bool bBad, FName Sound) const
{
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		const APawn* Mate = UBCEconomySubsystem::PersonOf(Member.Player);
		if (Mate && !Text.IsEmpty())
		{
			GetThings()->Notify(Mate, FText::FromString(Text), bBad);
		}
		UBCWalletComponent* Wallet = Mate && !Sound.IsNone() ? UBCEconomySubsystem::WalletOf(Mate) : nullptr;
		if (Wallet)
		{
			Wallet->SendCue(Sound);
		}
	}
}

void UBCRobberySubsystem::DealTwist(FBCRobbery& Robbery, const APawn* By)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	FBCRobbedPerson* Clerk = ClerkOf(Robbery);
	const TArray<FBCShopTwist>& Deck = FBCEconomyContent::Get(this).Twists;
	if (!Place || !Clerk || Deck.IsEmpty() || Robbery.Profile->bBank || Robbery.Profile->bOwners || BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_surprises")))
	{
		return;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const IBCCharacterInterface* Robber = Cast<IBCCharacterInterface>(By);
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	const auto Fits = [&](const FBCShopTwist& One)
	{
		if (One.Places.Num() > 0 ? !One.Places.Contains(Place->Id) : One.Uses.Num() > 0 && !One.Uses.Contains(Place->Use))
		{
			return false;
		}
		if (One.Kind == TEXT("ring"))
		{
			return Place->Marks.ContainsByPredicate([](const FBCMark& Mark) { return Mark.Kind == TEXT("phone"); }) && (!Law || Place->LocationId.IsNone() || Law->IsPhoneWorking(Place->LocationId));
		}
		if (One.Kind == TEXT("known"))
		{
			return Robber && !Robber->IsMasked() && Word && Word->TownKnows(Word->TownAt(By->GetActorLocation()), Robber->GetCastId());
		}
		return One.Kind != TEXT("box") || Robbery.Drawers > 0;
	};
	// Shops with something of their own always have it. The others go through the deck: the first hold-up of a game is a plain one, to learn how it is done.
	int32 Before = 0;
	for (const FBCPlaceNote& Note : GetState()->GetPlaceNotes())
	{
		Before += Note.TimesRobbed;
	}
	Robbery.Twist = Deck.FindByPredicate([&Fits](const FBCShopTwist& One) { return One.Places.Num() > 0 && Fits(One); });
	for (int32 Try = 0; !Robbery.Twist && Before > 0 && Try < Deck.Num(); ++Try)
	{
		const FBCShopTwist& One = Deck[(Before - 1 + Try) % Deck.Num()];
		Robbery.Twist = One.Places.IsEmpty() && Fits(One) ? &One : nullptr;
	}
	if (!Robbery.Twist)
	{
		return;
	}
	if (Robbery.Twist->Kind == TEXT("box"))
	{
		// A third of the money lies in the till, and more than usual somewhere else.
		const int32 All = Robbery.DrawerCents * Robbery.Drawers;
		Robbery.DrawerCents = FMath::Max(100, All / 3 / Robbery.Drawers);
		Robbery.HiddenCents = All * 5 / 4;
	}
	else if (Robbery.Twist->Kind == TEXT("gun"))
	{
		Clerk->bArmed = true;
		Clerk->Courage = FMath::Max(Clerk->Courage, 0.55f);
		Robbery.TwistWho = Clerk->Pawn;
	}
	else if (Robbery.Twist->Kind == TEXT("friend"))
	{
		Robbery.bFriendly = true;
		Clerk->Courage = 0.f;
		Robbery.DrawerCents = Robbery.DrawerCents * 3 / 2;
	}
}

void UBCRobberySubsystem::TickTwist(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCShopTwist* Twist = Robbery.Twist;
	const FBCPlace* Place = PlaceOf(Robbery);
	if (!Twist || !Place)
	{
		return;
	}
	const FName Kind = Twist->Kind;
	Robbery.TwistTime += DeltaTime;
	FBCRobbedPerson* Clerk = ClerkOf(Robbery);
	if (Robbery.TwistStep == 0)
	{
		const float Wait = Kind == TEXT("friend") ? 1.6f : Kind == TEXT("known") ? 2.5f : Kind == TEXT("gun") ? 4.f : 6.f;
		if (Robbery.Outside > 0.f || (Kind == TEXT("box") ? Robbery.DrawersLeft > 0 : Robbery.TwistTime < Wait))
		{
			return;
		}
		if (!Clerk)
		{
			Robbery.TwistStep = 2;
			return;
		}
		if (Kind == TEXT("visitor"))
		{
			Robbery.TwistStep = 2;
			TellCrew(Robbery, Robbery.bDoorShut ? FString(TEXT("Somebody came to the door, saw the Closed sign and went away.")) : Twist->Tell, !Robbery.bDoorShut, TEXT("shop_bell"));
			IBCAIService* People = Robbery.bDoorShut ? nullptr : IBCAIService::Get(this);
			if (People)
			{
				Say(Clerk->Pawn.Get(), *Twist->Say);
				const FVector Door = Place->GetDoorLocation();
				const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
				FBCAISpawn Guest;
				Guest.Transform = FTransform((-Out).Rotation(), Door + Out * 750.0 + FVector(-Out.Y, Out.X, 0.0) * 420.0 + FVector(0.0, 0.0, 95.0));
				Guest.Transform.SetLocation(BCHiddenNear(GetWorld(), Door, Out, Guest.Transform.GetLocation(), 0));
				Guest.Role = EBCAIRole::Civilian;
				Guest.Faction = EBCAIFaction::Civilian;
				Guest.Look = TEXT("woman_town");
				Guest.Name = TEXT("Mrs. Pruitt");
				Guest.bPersistent = false;
				Guest.Seed = Random.RandHelper(1 << 20);
				APawn* Somebody = People->SpawnNPC(Guest);
				Robbery.TwistWho = Somebody;
				if (IBCAIPerson* Walker = Cast<IBCAIPerson>(Somebody))
				{
					Walker->CommandMove(Door - Out * 160.0, false, [](bool) {});
				}
			}
			return;
		}
		Say(Clerk->Pawn.Get(), *Twist->Say);
		TellCrew(Robbery, Twist->Tell, Kind == TEXT("gun") || Kind == TEXT("dog"), Kind == TEXT("ring") ? FName(TEXT("telephone")) : Kind == TEXT("dog") ? FName(TEXT("dog_bark")) : FName());
		Robbery.TwistStep = Twist->Ask.IsEmpty() ? 2 : 1;
		Robbery.TwistTime = 0.f;
		bDirty = true;
		return;
	}
	if (Robbery.TwistStep == 2)
	{
		if (Kind == TEXT("visitor") && !Robbery.bDoorShut)
		{
			// She has come in and seen it. Three seconds in which somebody can point a gun or shout.
			FBCRobbedPerson* Guest = Robbery.People.FindByPredicate([&Robbery](const FBCRobbedPerson& P) { return P.Pawn.IsValid() && P.Pawn == Robbery.TwistWho; });
			if (Guest && Guest->Mood == EBCRobbedMood::Up && Guest->Time > 3.f)
			{
				SayAny(Guest->Pawn.Get(), GuestLines, false);
				Obey(Robbery, *Guest, EBCRobbedMood::Running, Robbery.Leader.Get());
			}
		}
		return;
	}
	// Waiting for an answer
	const bool bRing = Kind == TEXT("ring");
	if (bRing || Kind == TEXT("dog"))
	{
		// Once more every three seconds: the time that is left can be heard.
		if (FMath::FloorToInt32(Robbery.TwistTime / 3.f) != FMath::FloorToInt32((Robbery.TwistTime - DeltaTime) / 3.f))
		{
			TellCrew(Robbery, FString(), false, bRing ? FName(TEXT("telephone")) : FName(TEXT("dog_bark")));
		}
		if (Robbery.TwistTime > (bRing ? 15.f : 24.f))
		{
			Robbery.TwistStep = 2;
			TellCrew(Robbery, bRing ? TEXT("Nobody answered the telephone, so the operator is sending somebody to look.") : TEXT("The neighbors heard the dog and are calling the police."), true);
			Raise(Robbery, bRing ? EBCAlarm::Silent : EBCAlarm::Heard);
			bDirty = true;
		}
	}
	else if (Kind == TEXT("gun") && (!Clerk || Clerk->Pawn != Robbery.TwistWho))
	{
		Robbery.TwistStep = 2;
		bDirty = true;
	}
}

bool UBCRobberySubsystem::AnswerTwist(FBCRobbery& Robbery, FBCRobbedPerson& Clerk, APawn* By)
{
	const FBCShopTwist* Twist = Robbery.Twist;
	if (!Twist || Robbery.TwistStep != 1 || Clerk.Role != EBCAIRole::Clerk || Clerk.Mood == EBCRobbedMood::Fighting || Clerk.Mood == EBCRobbedMood::Running || Clerk.Mood == EBCRobbedMood::Gone)
	{
		return false;
	}
	// Too calm, and they do not obey. On the telephone, too frightened is no better.
	const bool bRing = Twist->Kind == TEXT("ring");
	const bool bPanic = bRing && Clerk.Fear >= 88.f;
	const bool bDoes = Clerk.Fear > 38.f && !bPanic;
	Say(Clerk.Pawn.Get(), bDoes ? *Twist->Good : *Twist->Bad);
	bDirty = true;
	if (bPanic)
	{
		Robbery.TwistStep = 2;
		Raise(Robbery, EBCAlarm::Silent);
		TellCrew(Robbery, TEXT("The clerk was too scared to speak calmly. The operator is calling the police."), true);
		return true;
	}
	if (!bDoes)
	{
		Clerk.Fear = FMath::Min(100.f, Clerk.Fear + 15.f);
		return true;
	}
	Robbery.TwistStep = 2;
	if (Twist->Kind == TEXT("box"))
	{
		const int32 Cents = Robbery.HiddenCents;
		Robbery.HiddenCents = 0;
		Pay(Robbery, By, Cents, {}, 0.8f);
	}
	else if (Twist->Kind == TEXT("gun"))
	{
		Clerk.bArmed = false;
		Clerk.Courage = FMath::Min(Clerk.Courage, 0.2f);
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By))
		{
			Combatant->GiveWeapon(TEXT("shotgun"), 5, false);
		}
	}
	return true;
}

void UBCRobberySubsystem::TickQuiet(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	TArray<APawn*> Crew;
	GetCrewPawns(Crew);
	bool bGun = false;
	for (const APawn* Pawn : Crew)
	{
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		if (!IsInside(*Place, Pawn) || !Person)
		{
			continue;
		}
		// Steps that carry further than nine metres wake the house.
		Robbery.Noise += Person->GetNoiseRadius() > 9.f ? 0.22f * DeltaTime : 0.f;
		bGun |= IsArmed(Pawn) || Person->IsMasked();
	}
	Robbery.Noise = FMath::Max(0.f, Robbery.Noise - 0.04f * DeltaTime);

	if (Robbery.Mode == EBCRobberyMode::Con)
	{
		// Every minute costs trust; a drawn gun ends the play. Then it is an ordinary hold-up.
		Robbery.Trust -= 1.1f * DeltaTime;
		Gather(Robbery);
		for (FBCRobbedPerson& Person : Robbery.People)
		{
			if (Person.Mood != EBCRobbedMood::Working)
			{
				continue;
			}
			Person.Time += DeltaTime;
			if (Person.Time > 9.f && Person.Work == TEXT("safe"))
			{
				if (Robbery.Safe == EBCSafeState::Locked)
				{
					OpenSafe(Robbery, Person.Boss.Get(), 0);
				}
				Person.Mood = EBCRobbedMood::Up;
				if (IBCAIPerson* Other = Cast<IBCAIPerson>(Person.Pawn.Get()))
				{
					Other->ReleaseCommand();
				}
			}
		}
		if (bGun || Robbery.Trust <= 0.f || Robbery.Taken > 0)
		{
			const bool bCaught = Robbery.Trust <= 0.f && !bGun;
			Robbery.Mode = EBCRobberyMode::HoldUp;
			for (FBCRobbedPerson& Person : Robbery.People)
			{
				Person.Fear = bCaught ? 10.f : Random.FRandRange(30.f, 55.f);
				Person.Time = 0.f;
				if (bCaught && Person.bManager)
				{
					Say(Person.Pawn.Get(), TEXT("You aren't from the state at all. Guard!"));
				}
			}
			bDirty = true;
		}
		return;
	}

	// After dark. A watchman who sees or hears somebody makes it a hold-up, with everything that follows.
	Gather(Robbery);
	IBCAIService* Eyes = IBCAIService::Get(this);
	for (FBCRobbedPerson& Person : Robbery.People)
	{
		APawn* Pawn = Person.Pawn.Get();
		const IBCAIPerson* Other = Cast<IBCAIPerson>(Pawn);
		if (!Other || !Other->IsAliveAndUp() || (Person.Role == EBCAIRole::Civilian && BCTestMap::IsTownGame(GetWorld())))
		{
			// A passer-by is no watchman.
			continue;
		}
		bool bSeen = false;
		for (const APawn* Robber : Crew)
		{
			bSeen |= Eyes && Eyes->CanSee(Pawn, Robber, 1100.f * UBCEconomySubsystem::Style(Robber, TEXT("detection")));
		}
		Person.Time = bSeen ? Person.Time + DeltaTime : FMath::Max(0.f, Person.Time - DeltaTime * 0.5f);
		if (Person.Time > 1.1f || Robbery.Noise >= 1.f)
		{
			Robbery.Mode = EBCRobberyMode::HoldUp;
			Say(Pawn, TEXT("Who's there? Stop right there!"));
			Raise(Robbery, EBCAlarm::Bell);
			Fight(Robbery, Person);
			return;
		}
	}
	if (Robbery.Noise >= 1.f)
	{
		Robbery.Noise = 0.f;
		Raise(Robbery, EBCAlarm::Heard); // a neighbour lights a lamp
	}
}

bool UBCRobberySubsystem::IsWayOut(const FBCRobbery& Robbery, const APawn* Who) const
{
	const FBCPlace* Place = PlaceOf(Robbery);
	if (!Place || !Who || Robbery.bDoorShut)
	{
		return false;
	}
	const FVector Door = Place->GetDoorLocation();
	const double Mine = FVector::Dist2D(Who->GetActorLocation(), Door);
	TArray<APawn*> Crew;
	GetCrewPawns(Crew);
	return !Crew.ContainsByPredicate([&Door, Mine](const APawn* Robber)
	{
		const double Theirs = FVector::Dist2D(Robber->GetActorLocation(), Door);
		return Theirs < 300.0 || Theirs < Mine + 100.0;
	});
}

void UBCRobberySubsystem::TellStreet(const FBCRobbery& Robbery, bool bGuns) const
{
	const FBCPlace* Place = PlaceOf(Robbery);
	IBCAIService* People = IBCAIService::Get(this);
	if (!Place || !People)
	{
		return;
	}
	const FVector Door = Place->GetDoorLocation();
	FBCAIStimulus Told;
	Told.Type = bGuns ? EBCAIStimulus::WeaponDrawn : EBCAIStimulus::Noise;
	Told.Position = Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 200.0;
	Told.Radius = bGuns ? 2600.f : 4000.f;
	Told.Severity = 0.7f;
	Told.Source = bGuns ? Robbery.Leader.Get() : nullptr;
	Told.Crime = bGuns ? FName(TEXT("armed_man")) : FName();
	People->ReportStimulus(Told);
}

void UBCRobberySubsystem::Obey(FBCRobbery& Robbery, FBCRobbedPerson& Person, EBCRobbedMood Mood, AActor* Focus)
{
	IBCAIPerson* Other = Cast<IBCAIPerson>(Person.Pawn.Get());
	const FBCPlace* Place = PlaceOf(Robbery);
	Person.Mood = Mood;
	Person.Time = 0.f;
	Person.Walk = 0.f;
	bDirty = true;
	if (!Other || !Place)
	{
		return;
	}
	Other->ShowAct(NAME_None); // what the hands did belonged to the mood before
	switch (Mood)
	{
	case EBCRobbedMood::Quiet:
	{
		Person.Work = NAME_None;
		// On the floor only where there is room: not in a chair, a counter or another person.
		const APawn* Mine = Person.Pawn.Get();
		const FVector Here = Mine->GetActorLocation();
		const bool bCrowded = Robbery.People.ContainsByPredicate([Mine, &Here](const FBCRobbedPerson& One)
		{
			return One.Pawn.IsValid() && One.Pawn.Get() != Mine && FVector::DistSquared2D(One.Pawn->GetActorLocation(), Here) < FMath::Square(120.0);
		}) || GetWorld()->OverlapBlockingTestByChannel(Here - FVector(0.0, 0.0, 30.0), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(48.f), FCollisionQueryParams(SCENE_QUERY_STAT(BCRobbedFloor), false, Mine));
		Other->CommandBehavior(Person.Role == EBCAIRole::Civilian && !bCrowded && Random.FRand() < 0.6f ? EBCAIBehavior::Cower : EBCAIBehavior::Surrender, Focus);
		break;
	}
	case EBCRobbedMood::Reaching:
		Other->CommandBehavior(EBCAIBehavior::Work, Focus);
		Other->ShowAct(TEXT("counter_alarm")); // 3.2 s, as long as it takes them here
		break;
	case EBCRobbedMood::Running:
	{
		// Out of the door first. Fleeing alone only knows "away", and in a room that is the wall.
		const FVector Door = Place->GetDoorLocation();
		const FVector Out = Door + (Door - Place->Transform.GetLocation()).GetSafeNormal2D() * 350.0;
		Other->CommandMove(Out, true, [Body = Person.Pawn, From = TWeakObjectPtr<AActor>(Focus)](bool bThere)
		{
			// False also when the command is taken back: then nobody runs on. Who finds no way out gives up, see TickPeople.
			if (IBCAIPerson* Runner = Cast<IBCAIPerson>(Body.Get()); bThere && Runner && Runner->IsAliveAndUp())
			{
				Runner->CommandBehavior(EBCAIBehavior::Flee, From.Get());
			}
		});
		break;
	}
	case EBCRobbedMood::Working:
	{
		FVector Goal = Robbery.SafeLocation;
		if (Person.Work == TEXT("till"))
		{
			const FBCMark* Till = Place->Marks.FindByPredicate([this, Place](const FBCMark& Mark) { return IsTillMark(Mark, *Place) && !(GetThings()->GetMarkBits(Mark.Id) & BCRobBits::Emptied); });
			Goal = Till ? Till->Location : Person.Pawn->GetActorLocation();
		}
		const bool bTill = Person.Work == TEXT("till");
		Other->CommandMove(Goal, false, [Body = Person.Pawn, Boss = TWeakObjectPtr<AActor>(Focus), bTill](bool bThere)
		{
			IBCAIPerson* Clerk = Cast<IBCAIPerson>(Body.Get());
			if (Clerk && bThere && bTill)
			{
				Clerk->CommandBehavior(EBCAIBehavior::Work, Boss.Get());
				Clerk->ShowAct(TEXT("counter_drawer"));
			}
		});
		break;
	}
	default:
		Other->ReleaseCommand();
		break;
	}
}

void UBCRobberySubsystem::Fight(FBCRobbery& Robbery, FBCRobbedPerson& Person)
{
	if (Person.Mood == EBCRobbedMood::Fighting)
	{
		return;
	}
	Person.Mood = EBCRobbedMood::Fighting;
	Person.Time = 0.f;
	bDirty = true;
	IBCCombatantInterface* Hidden = Robbery.Twist && Robbery.Twist->Kind == TEXT("gun") && Person.Pawn == Robbery.TwistWho ? IBCCombatantInterface::Get(Person.Pawn.Get()) : nullptr;
	if (Hidden)
	{
		// The shotgun from under the counter
		Hidden->GiveWeapon(TEXT("shotgun"), 5, true);
		Robbery.TwistStep = 2;
	}
	if (IBCAIPerson* Other = Cast<IBCAIPerson>(Person.Pawn.Get()))
	{
		// "Drop the gun!" and three seconds: UBCBrainComponent::StartCombat.
		Other->ReleaseCommand();
		APawn* Enemy = Robbery.Leader.Get();
		TArray<APawn*> Crew;
		GetCrewPawns(Crew);
		double Best = 1.e18;
		for (APawn* Robber : Crew)
		{
			const double Distance = FVector::DistSquared(Robber->GetActorLocation(), Person.Pawn->GetActorLocation());
			if (Distance < Best)
			{
				Best = Distance;
				Enemy = Robber;
			}
		}
		Other->SetEnemy(Enemy);
	}
	Raise(Robbery, EBCAlarm::Heard);
}

void UBCRobberySubsystem::Shout(APawn* By)
{
	const FBCPlace* Place = By && GetThings() ? GetThings()->FindPlaceAt(By->GetActorLocation(), 200.f) : nullptr;
	FBCRobbery* Robbery = Place ? Find(Place->Id) : nullptr;
	if (!Robbery || !IsAble(By) || Robbery->Mode != EBCRobberyMode::HoldUp)
	{
		return;
	}
	Join(*Robbery, By);
	const float Force = 34.f * UBCEconomySubsystem::Style(By, TEXT("crowdControl")) * (RoleOf(*Robbery, By) == EBCHeistRole::Crowd ? 1.25f : 1.f);
	const IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
	for (FBCRobbedPerson& Person : Robbery->People)
	{
		const APawn* Pawn = Person.Pawn.Get();
		const double Distance = Pawn ? FVector::Dist(Pawn->GetActorLocation(), By->GetActorLocation()) : 1.e9;
		if (Pawn && Hearing && !Hearing->CanHear(Pawn))
		{
			// Somebody fired beside their head. They see a mouth move, and go on with whatever they were doing.
			continue;
		}
		if (Distance < 1300.0 && Person.Mood != EBCRobbedMood::Fighting && Person.Mood != EBCRobbedMood::Gone)
		{
			Person.Fear = FMath::Clamp(Person.Fear + Force * static_cast<float>(1.0 - Distance / 1600.0), 0.f, 100.f);
			Person.Unwatched = 0.f;
			if (Person.Mood == EBCRobbedMood::Reaching)
			{
				Obey(*Robbery, Person, EBCRobbedMood::Quiet, By);
			}
		}
	}
	Robbery->Noise += 0.2f;
	if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(By))
	{
		Character->PlayClip(TEXT("shout"), true, false, 1.f);
	}
	bDirty = true;
}

// ---------------------------------------------------------------- alarm and law

void UBCRobberySubsystem::Raise(FBCRobbery& Robbery, EBCAlarm Kind)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	UBCEconomySubsystem* Economy = GetEconomy();
	if (!Place || Kind == EBCAlarm::None)
	{
		return;
	}
	const bool bFirst = Robbery.Alarm == EBCAlarm::None;
	const bool bHeard = Kind == EBCAlarm::Bell || Kind == EBCAlarm::Heard;
	if (Robbery.Profile->bOwners)
	{
		Kind = EBCAlarm::Owners;
		if (bFirst)
		{
			Robbery.Alarm = Kind;
			Robbery.LawAt = Now() + 24.0;
			Robbery.bAlarmKnown = true;
			bDirty = true;
		}
		return;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const bool bLine = !Law || Place->LocationId.IsNone() || Law->IsPhoneWorking(Place->LocationId);
	const FBCPlaceNote* Note = GetState()->FindNote(Place->Id);
	const uint8 Ready = GetReadySetups(Place->Id);
	double Seconds = Robbery.Profile->Response * UBCEconomySettings::Get().ResponseScale * (1.f - 0.1f * (Note ? Note->Level : 0));
	Seconds *= bLine ? 1.0 : 1.9;
	Seconds *= (Ready & BCHeistSetup::Bribe) ? 1.5 : 1.0;
	Seconds *= Kind == EBCAlarm::Heard ? 0.8 : 1.0;
	const double Arrive = Now() + Seconds;
	// The wire is quick. Without it somebody has to run.
	const double Tell = Now() + (bLine ? 3.0 : Seconds * 0.45) + ((Ready & BCHeistSetup::Bribe) ? Seconds * 0.3 : 0.0);
	if (bFirst)
	{
		Robbery.Alarm = Kind;
		Robbery.LawAt = Arrive;
		Robbery.ReportAt = Robbery.bReported ? 0.0 : Tell;
		if (bHeard)
		{
			TellStreet(Robbery, false);
		}
		if (Economy)
		{
			Economy->Raise(BCEconomyTags::RobAlarm, nullptr, nullptr, Place->GetDoorLocation(), Place->Id, static_cast<float>(Kind));
		}
	}
	else
	{
		Robbery.Alarm = Robbery.Alarm == EBCAlarm::Silent && bHeard ? Kind : Robbery.Alarm;
		Robbery.LawAt = FMath::Min(Robbery.LawAt, Arrive);
		Robbery.ReportAt = Robbery.ReportAt > 0.0 ? FMath::Min(Robbery.ReportAt, Tell) : Robbery.ReportAt;
	}

	// Who knows: everybody when it can be heard; for a wire only a lookout, somebody who studied the place, or a radio at home.
	bool bKnown = bHeard || (Note && (Note->Facts & BCHeistFact::PhoneLine));
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		bKnown |= Member.Role == EBCHeistRole::Lookout;
	}
	for (const FBCSafehouse& House : GetState()->GetSafehouses())
	{
		bKnown |= (House.Upgrades & BCHideoutBits::Radio) != 0;
	}
	if (bKnown && !Robbery.bAlarmKnown)
	{
		Robbery.bAlarmKnown = true;
		for (const FBCHeistMember& Member : Robbery.Crew)
		{
			if (const APawn* Mate = UBCEconomySubsystem::PersonOf(Member.Player))
			{
				GetThings()->Notify(Mate, FText::FromString(bHeard ? TEXT("The police are coming!") : TEXT("Silent alarm. The police are coming!")), true);
			}
		}
	}
	bDirty = true;
}

void UBCRobberySubsystem::Report(FBCRobbery& Robbery)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	UBCEconomySubsystem* Economy = GetEconomy();
	Robbery.ReportAt = 0.0;
	if (Robbery.bReported || !Place || !Economy || Robbery.Profile->bOwners)
	{
		return;
	}
	Robbery.bReported = true;
	// The law hears of everybody who took part.
	APawn* First = nullptr;
	IBCLawInterface* Law = IBCLawInterface::Get(this);
	// Among friends: whoever was never seen in there with a gun or a mask was a customer, or somebody in the street.
	const bool bSomeSeen = Robbery.Crew.ContainsByPredicate([&Robbery](const FBCHeistMember& M) { const FBCPostWatch* Watch = Robbery.Posts.Find(M.CastId); return M.Player && Watch && Watch->bShown; });
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		APawn* Pawn = UBCEconomySubsystem::PersonOf(Member.Player);
		const FBCPostWatch* Watch = Robbery.Posts.Find(Member.CastId);
		if (!Pawn || (bSomeSeen && !(Watch && Watch->bShown)))
		{
			continue;
		}
		if (!First)
		{
			First = Pawn;
		}
		else if (Law && IsInside(*Place, Pawn))
		{
			Law->ReportHelp(Pawn, First, EBCLawHelp::CarriedLoot);
		}
	}
	Economy->Raise(BCEconomyTags::RobStart, First ? First : Robbery.Leader.Get(), nullptr, Place->GetDoorLocation(), Place->Id, 1.f);
}

// ---------------------------------------------------------------- the money

bool UBCRobberySubsystem::HasRoom(const APawn* By, int32 Job, float Weight) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	TArray<AActor*> Carried;
	Things->GetCarried(By, Carried);
	float Load = Weight;
	bool bFits = false;
	for (AActor* Actor : Carried)
	{
		const IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor);
		Load += Bag ? Bag->GetBagContents().Weight : 0.f;
		bFits |= Bag && Bag->GetBagContents().Job == Job && Bag->GetBagContents().Weight + Weight <= SackWeight;
	}
	const int32 Most = UBCEconomySubsystem::Style(By, TEXT("carry")) >= 1.4f ? 3 : 2;
	return Load <= Things->GetCapacity(By) && (bFits || Carried.Num() < Most);
}

void UBCRobberySubsystem::Pay(FBCRobbery& Robbery, APawn* By, int64 Cents, const TArray<FBCItemStack>& Items, float Weight)
{
	UBCEconomySubsystem* Economy = GetEconomy();
	UBCInteractionServiceBase* Things = GetThings();
	Cents = FMath::RoundToInt64(Cents * static_cast<double>(UBCEconomySubsystem::Style(By, TEXT("lootValue"))));
	Robbery.Taken += Cents;
	bDirty = true;
	if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(By))
	{
		Wallet->SendCue(TEXT("bills"));
	}
	if (!Robbery.Profile->bSacks)
	{
		// A few dollars from a till are divided on the spot.
		const int32 Count = FMath::Max(1, Robbery.Crew.Num());
		int64 Left = Cents;
		for (int32 Index = 0; Index < Robbery.Crew.Num(); ++Index)
		{
			const int64 Part = Index == Count - 1 ? Left : Cents / Count;
			Left -= Part;
			Economy->Pay(Robbery.Crew[Index].CastId, Part, Count > 1 ? TEXT("Your part") : TEXT("In your pocket"));
		}
		for (const FBCItemStack& Stack : Items)
		{
			if (!Economy->Give(UBCEconomySubsystem::PlayerOf(By), Stack.Item, Stack.Count))
			{
				Things->SpawnPickup(NAME_None, Stack.Item, Stack.Count, By->GetActorLocation() - FVector(0.f, 0.f, 75.f), FText::FromString(BCEconomyTables::GetName(this, Stack.Item)));
			}
		}
		return;
	}
	FBCBagContents More;
	More.Cents = Cents;
	More.Items = Items;
	More.Weight = Weight;
	More.Source = Robbery.Place;
	More.Job = Robbery.Job;
	TArray<AActor*> Carried;
	Things->GetCarried(By, Carried);
	for (AActor* Actor : Carried)
	{
		IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor);
		if (Bag && Bag->GetBagContents().Job == Robbery.Job && Bag->GetBagContents().Weight + Weight <= SackWeight)
		{
			Bag->AddToBag(More);
			return;
		}
	}
	// A new sack: on the back if there is room, else at the feet for somebody else.
	Things->SpawnBag(More, By->GetActorLocation(), HasRoom(By, Robbery.Job, Weight) ? By : nullptr);
}

bool UBCRobberySubsystem::TakeDrawer(FBCRobbery& Robbery, APawn* By, uint32 Fixture)
{
	UBCInteractionServiceBase* Things = GetThings();
	if (Robbery.DrawersLeft <= 0 || (Things->GetMarkBits(Fixture) & BCRobBits::Emptied))
	{
		return false;
	}
	GetEconomy()->UseMark(Fixture, BCRobBits::Emptied, Robbery.Profile->CooldownDays);
	--Robbery.DrawersLeft;
	if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(By))
	{
		Wallet->SendCue(TEXT("till"));
	}
	Pay(Robbery, By, Robbery.DrawerCents, {}, 0.6f);
	return true;
}

bool UBCRobberySubsystem::TakeLoad(FBCRobbery& Robbery, APawn* By, FText& OutMessage)
{
	if (Robbery.Safe != EBCSafeState::Open || Robbery.LoadsLeft <= 0)
	{
		return false;
	}
	const FBCTakeProfile& Profile = *Robbery.Profile;
	if (Profile.bSacks && !HasRoom(By, Robbery.Job, LoadWeight))
	{
		OutMessage = FText::FromString(TEXT("You can't carry any more"));
		return false;
	}
	--Robbery.LoadsLeft;
	int64 Extra = 0;
	TArray<FBCItemStack> Items;
	if (!Profile.Loot.IsNone())
	{
		const int32 Draws = FMath::FloorToInt32(Profile.LootPerLoad) + (Random.FRand() < FMath::Frac(Profile.LootPerLoad) ? 1 : 0);
		if (Draws > 0)
		{
			BCEconomyTables::RollLoot(this, Profile.Loot, Draws, Random, Items, &Extra);
		}
	}
	if (!Profile.Guns.IsEmpty())
	{
		const FName Gun = Profile.Guns[Robbery.LoadsLeft % Profile.Guns.Num()];
		GetEconomy()->Give(UBCEconomySubsystem::PlayerOf(By), Gun, Gun == TEXT("tear_gas") ? 3 : 60);
	}
	float Weight = LoadWeight;
	for (const FBCItemStack& Stack : Items)
	{
		Weight += BCEconomyTables::GetWeight(this, Stack.Item) * Stack.Count;
	}
	Pay(Robbery, By, Robbery.LoadCents + Extra, Items, FMath::Min(Weight, SackWeight));
	if (Robbery.LoadsLeft <= 0)
	{
		Robbery.Safe = EBCSafeState::Empty;
	}
	return true;
}

void UBCRobberySubsystem::OpenSafe(FBCRobbery& Robbery, APawn* By, int32 How)
{
	UBCInteractionServiceBase* Things = GetThings();
	Robbery.Safe = Robbery.LoadsLeft > 0 ? EBCSafeState::Open : EBCSafeState::Empty;
	if (How == 2)
	{
		Robbery.LoadCents = FMath::RoundToInt32(Robbery.LoadCents * 0.82f); // some of it burns
	}
	if (Things->FindDoor(Robbery.SafePoint))
	{
		Things->SetDoorOpen(Robbery.SafePoint, true, By);
	}
	else
	{
		GetEconomy()->UseMark(Robbery.SafePoint, BCRobBits::Opened, Robbery.Profile->CooldownDays);
		// A safe that is a door of the building makes its own noise.
		TellCrew(Robbery, FString(), false, TEXT("safe_open"));
	}
	GetEconomy()->Raise(BCEconomyTags::RobSafe, By, nullptr, Robbery.SafeLocation, Robbery.Place, static_cast<float>(How));
	bDirty = true;
}

bool UBCRobberySubsystem::PlantDynamite(FBCRobbery& Robbery, APawn* By, FText& OutMessage)
{
	IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld());
	UBCEconomySubsystem* Economy = GetEconomy();
	ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(By);
	if (!Combat || (Robbery.Safe != EBCSafeState::Locked && Robbery.Safe != EBCSafeState::TimeLocked) || !Economy->TakeFrom(Player, TEXT("dynamite"), 1))
	{
		return false;
	}
	constexpr float Fuse = 7.f;
	const FVector Where = FMath::Lerp(By->GetActorLocation(), Robbery.SafeLocation + FVector(0.f, 0.f, 60.f), 0.6f);
	Robbery.Dynamite = Combat->PlantDynamite(Where, FRotator::ZeroRotator, Fuse, By);
	Robbery.DynamiteBy = By;
	Robbery.Safe = EBCSafeState::Fuse;
	Robbery.SafeAt = Now() + Fuse;
	OutMessage = FText::FromString(TEXT("Fuse lit. Get back!"));
	for (FBCRobbedPerson& Person : Robbery.People)
	{
		Person.Fear = 100.f;
	}
	bDirty = true;
	return true;
}

bool UBCRobberySubsystem::Crack(FBCRobbery& Robbery, APawn* By, FText& OutMessage)
{
	IBCMinigameService* Games = IBCMinigameService::Get(this);
	const FBCPlace* Place = PlaceOf(Robbery);
	if (!Games || !Place || Robbery.Safe != EBCSafeState::Locked)
	{
		return false;
	}
	const UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(By);
	const int32 Easier = (Wallet && !Wallet->FindTool(TEXT("listen")).IsNone() ? 1 : 0) + (RoleOf(Robbery, By) == EBCHeistRole::Vault ? 1 : 0) + (UBCEconomySubsystem::Style(By, TEXT("vaultSpeed")) > 1.3f ? 1 : 0);
	FBCMinigameRequest Request;
	Request.Game = EBCMinigame::SafeCrack;
	Request.Players.Add(By);
	Request.Transform = FTransform((By->GetActorLocation() - Robbery.SafeLocation).GetSafeNormal2D().Rotation(), Robbery.SafeLocation);
	Request.bPlaced = true;
	Request.Difficulty = FMath::Clamp(Robbery.Hardness - Easier, 1, 5);
	Request.Label = Place->Name;
	Request.bOpen = false;
	const TWeakObjectPtr<UBCRobberySubsystem> Weak(this);
	const TWeakObjectPtr<APawn> Cracker(By);
	const FName Id = Place->Id;
	const auto Done = [Weak, Cracker, Id](const FBCMinigameResult& Result)
	{
		if (UBCRobberySubsystem* Self = Weak.Get())
		{
			Self->OnCracked(Result, Id, Cracker);
		}
	};
	if (!Games->StartMinigame(Request, FBCMinigameDone::CreateLambda(Done)))
	{
		OutMessage = FText::FromString(TEXT("Not from here"));
		return false;
	}
	return true;
}

void UBCRobberySubsystem::OnCracked(const FBCMinigameResult& Result, FName Place, TWeakObjectPtr<APawn> By)
{
	// The world may have moved on: look everything up again.
	FBCRobbery* Robbery = Find(Place);
	if (Robbery && Result.bSuccess && Robbery->Safe == EBCSafeState::Locked)
	{
		OpenSafe(*Robbery, By.Get(), 1);
	}
}

// ---------------------------------------------------------------- the end

void UBCRobberySubsystem::Finish(FBCRobbery& Robbery, bool bAway)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	UBCEconomySubsystem* Economy = GetEconomy();
	UBCEconomyStateComponent* State = GetState();
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const bool bPaid = Robbery.Taken > 0;
	if (Robbery.bFriendly && Robbery.Alarm == EBCAlarm::None && Robbery.Dead == 0)
	{
		// The clerk keeps the promise. Nobody has called, and nobody will.
		Robbery.ReportAt = 0.0;
	}
	else if (Robbery.Mode == EBCRobberyMode::HoldUp || bPaid)
	{
		Report(Robbery); // now somebody picks up the telephone, or finds the empty safe
	}
	SetShares(Robbery);
	for (FBCRobbedPerson& Person : Robbery.People)
	{
		IBCAIPerson* Other = Cast<IBCAIPerson>(Person.Pawn.Get());
		if (Other && Other->IsAliveAndUp() && Person.Mood != EBCRobbedMood::Fighting && Other->GetBehavior() != EBCAIBehavior::Held)
		{
			Other->ReleaseCommand();
		}
	}
	APawn* First = nullptr;
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		First = First ? First : UBCEconomySubsystem::PersonOf(Member.Player);
	}
	const FVector Where = Place ? Place->GetDoorLocation() : FVector::ZeroVector;
	if (bPaid && Game)
	{
		FBCPlaceNote& Note = State->EditNote(Robbery.Place);
		const float Hours = static_cast<float>(Game->GetTotalHours());
		Note.Level = static_cast<uint8>(FMath::Min(3, (Note.LastRobbed >= 0.f && Hours - Note.LastRobbed < 24.f * 30.f ? Note.Level : 0) + 1));
		Note.TimesRobbed = static_cast<uint8>(FMath::Min(255, Note.TimesRobbed + 1));
		Note.LastRobbed = Hours;
		if (BCTestMap::IsTownGame(GetWorld()))
		{
			// Closed until six the next morning, and then as if nothing had happened. The drawers fill up at midnight (UBCEconomySubsystem::UseMark).
			const float Midnight = 24.f * FMath::FloorToFloat(Hours / 24.f);
			TArray<APawn*> Crew;
			GetCrewPawns(Crew);
			// Never with one of them still in there: in a closed store a gun would begin a burglary, not a hold-up. The drawers are empty all the same.
			const bool bInside = Place && Crew.ContainsByPredicate([this, Place](const APawn* Pawn) { return IsInside(*Place, Pawn); });
			Note.ClosedUntil = bInside ? 0.f : Midnight + (Hours - Midnight < 6.f ? 6.f : 30.f);
			UBCInteractionServiceBase* Things = GetThings();
			for (int32 Index = 0; Place && Things && Index < Place->Doors.Num(); ++Index)
			{
				const FBCDoorInfo& Door = Place->Doors[Index];
				if (Door.bOutside && Things->IsDoorOpen(Door.Id))
				{
					Things->SetDoorOpen(Door.Id, false, nullptr);
				}
			}
		}
		else
		{
			Note.ClosedUntil = Hours + Robbery.Profile->CooldownDays * 24.f;
		}
		Note.Facts &= ~(BCHeistFact::Guards | BCHeistFact::Manager | BCHeistFact::Wary); // people change after such a day
		State->MarkNotes();
	}
	if (bPaid && bAway)
	{
		Prepared.Remove(Robbery.Place);
		if (IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this))
		{
			const float Sympathy = Robbery.Profile->Sympathy * (Robbery.Dead > 0 ? 2.f : 1.f) - 6.f * Robbery.Dead + (Robbery.bBooksBurnt ? Robbery.Profile->BookSympathy : 0.f);
			Missions->AddSympathy(Sympathy * (Sympathy > 0.f ? UBCEconomySubsystem::Style(First, TEXT("sympathyGain")) : 1.f));
			Missions->AddFame(Robbery.Profile->Fame);
		}
	}
	if (bPaid && bAway && Robbery.Profile->bOwners)
	{
		Economy->AngerOwners(Robbery.Taken);
	}
	Economy->Raise(bPaid && bAway ? BCEconomyTags::RobDone : BCEconomyTags::RobFailed, First, nullptr, Where, Robbery.Place, static_cast<float>(Robbery.Taken));
	if (State->Plan.Place == Robbery.Place)
	{
		SwitchCar = State->Plan.HiddenCar;
		SwitchUntil = Now() + 900.0;
		State->Plan = FBCHeistPlan();
		bBribed = false;
		State->MarkPlan();
	}
	Robbery.Id = -1; // the caller takes it off the list
	bDirty = true;
}

void UBCRobberySubsystem::Publish()
{
	UBCEconomyStateComponent* State = GetState();
	bDirty = false;
	if (!State || (Active.IsEmpty() && State->Robberies.IsEmpty()))
	{
		return;
	}
	const double Shift = ServerNow() - Now();
	TArray<FBCRobberyView> Views;
	for (const TSharedPtr<FBCRobbery>& Entry : Active)
	{
		const FBCRobbery& R = *Entry;
		const FBCPlace* Place = PlaceOf(R);
		if (R.Id < 0 || !Place)
		{
			continue;
		}
		FBCRobberyView& View = Views.AddDefaulted_GetRef();
		View.Id = R.Id;
		View.Place = R.Place;
		View.Name = Place->Name;
		View.Mode = R.Mode;
		View.Phase = R.Outside > 0.5f ? EBCRobberyPhase::Getaway : EBCRobberyPhase::Inside;
		View.Alarm = R.bAlarmKnown ? R.Alarm : EBCAlarm::None;
		View.LawAt = R.bAlarmKnown && R.LawAt > 0.0 ? static_cast<float>(R.LawAt + Shift) : 0.f;
		View.Safe = R.Safe;
		View.SafeAt = R.Safe == EBCSafeState::Fuse || R.Safe == EBCSafeState::TimeLocked ? static_cast<float>(R.SafeAt + Shift) : 0.f;
		// In steps of five, so that it is not sent all the time.
		View.Fear = static_cast<uint8>(FMath::RoundToInt32(R.FearNow / 5.f) * 5);
		View.Drawers = static_cast<uint8>(R.Drawers);
		View.DrawersLeft = static_cast<uint8>(R.DrawersLeft);
		View.Loads = static_cast<uint8>(R.Loads);
		View.LoadsLeft = static_cast<uint8>(R.LoadsLeft);
		for (const FBCRobbedPerson& Person : R.People)
		{
			View.Quiet += Person.Mood == EBCRobbedMood::Quiet || Person.Mood == EBCRobbedMood::Working ? 1 : 0;
			View.Restless += Person.Mood == EBCRobbedMood::Up || Person.Mood == EBCRobbedMood::Reaching ? 1 : 0;
			View.Fighting += Person.Mood == EBCRobbedMood::Fighting ? 1 : 0;
		}
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		View.bLineCut = Law && !Place->LocationId.IsNone() && !Law->IsPhoneWorking(Place->LocationId);
		View.bBooks = R.bBooks;
		View.Taken = R.Taken;
		View.Till = R.Till;
		View.Twist = R.Twist && R.TwistStep == 1 ? R.Twist->Id : FName();
		View.bDoorShut = R.bDoorShut;
		View.Crew = R.Crew;
		View.bCarReady = R.ReadyCar.IsValid();
		for (const FBCRunningTask& Task : R.Tasks)
		{
			FBCRobberyTaskView& Shown = View.Tasks.AddDefaulted_GetRef();
			Shown.Id = Task.Row->Id;
			Shown.Who = Task.Who.Get();
			Shown.Mark = Task.Mark;
		}
	}
	State->Robberies = MoveTemp(Views);
	State->MarkRobberies();
}

// ---------------------------------------------------------------- what others report

void UBCRobberySubsystem::OnThreat(const FBCEvent& Event)
{
	APawn* Robber = Cast<APawn>(Event.Instigator);
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Robber);
	const IBCAIPerson* Victim = Cast<IBCAIPerson>(Event.Target);
	if (!Character || !Character->IsPlayerSide() || !UBCEconomySubsystem::PlayerOf(Robber) || !Victim || !Event.Target || !GetThings())
	{
		return;
	}
	const FBCPlace* Place = GetThings()->FindPlaceAt(Event.Target->GetActorLocation(), 0.f);
	if (!Place || !IsInside(*Place, Robber) || Victim->GetFaction() == EBCAIFaction::Gang || Victim->GetFaction() == EBCAIFaction::Police)
	{
		return;
	}
	if (FBCRobbery* Running = Find(Place->Id))
	{
		Join(*Running, Robber);
		return;
	}
	if (BCTestMap::IsTownGame(GetWorld()) && !Prepared.Contains(Place->Id) && !GetEconomy()->IsPlaceOpen(*Place))
	{
		// A closed store is robbed at its drawer or its safe, not by a gun that points at somebody on its porch.
		return;
	}
	if (BCEconomyTables::FindProfile(this, *Place) && !GetEconomy()->IsHideout(Place->Id))
	{
		FText Unused;
		Start(Place->Id, Robber, GetEconomy()->IsPlaceOpen(*Place) || Prepared.Contains(Place->Id) ? EBCRobberyMode::HoldUp : EBCRobberyMode::Burglary, 0, false, Unused);
	}
}

void UBCRobberySubsystem::OnRespawned(const FBCEvent& Event)
{
	const ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(Event.Target);
	for (const TSharedPtr<FBCRobbery>& One : Active)
	{
		for (FBCHeistMember& Member : One->Crew)
		{
			Member.bFell |= Player && Member.CastId == Player->CastId;
		}
	}
}

void UBCRobberySubsystem::OnBagTaken(const FBCEvent& Event)
{
	// Whoever carries the money out has a share in it, also when they came late and never went in.
	FBCRobbery* Running = Find(Event.Name);
	APawn* By = Cast<APawn>(Event.Instigator);
	if (Running && By)
	{
		Join(*Running, By);
	}
}

void UBCRobberySubsystem::OnShot(const FBCEvent& Event)
{
	APawn* Shooter = Cast<APawn>(Event.Instigator);
	const FBCPlace* Place = Shooter && GetThings() ? GetThings()->FindPlaceAt(Event.Position, 1200.f) : nullptr;
	FBCRobbery* Robbery = Place ? Find(Place->Id) : nullptr;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Shooter);
	if (Place && !Robbery && Body && Body->IsPlayerSide() && UBCEconomySubsystem::PlayerOf(Shooter) && IsInside(*Place, Shooter) && BCEconomyTables::FindProfile(this, *Place) && !GetEconomy()->IsHideout(Place->Id) && GetEconomy()->IsPlaceOpen(*Place))
	{
		// Whoever shoots in a shop robs it, also without having aimed at anybody.
		FText Unused;
		Start(Place->Id, Shooter, EBCRobberyMode::HoldUp, 0, false, Unused);
		Robbery = Find(Place->Id);
	}
	if (!Robbery)
	{
		return;
	}
	const bool bInside = Place->Contains(Event.Position, 50.f);
	if (bInside && Robbery->Mode != EBCRobberyMode::HoldUp)
	{
		Robbery->Mode = EBCRobberyMode::HoldUp;
	}
	for (FBCRobbedPerson& Person : Robbery->People)
	{
		if (bInside && Person.Mood != EBCRobbedMood::Fighting)
		{
			Person.Fear = FMath::Min(100.f, Person.Fear + 42.f);
			Person.Unwatched = 0.f;
		}
	}
	Raise(*Robbery, EBCAlarm::Heard);
}

void UBCRobberySubsystem::OnExplosion(const FBCEvent& Event)
{
	for (const TSharedPtr<FBCRobbery>& Entry : Active)
	{
		FBCRobbery& Robbery = *Entry;
		if ((Robbery.Safe == EBCSafeState::Fuse || Robbery.Safe == EBCSafeState::Locked || Robbery.Safe == EBCSafeState::TimeLocked) && FVector::Dist(Event.Position, Robbery.SafeLocation) < 330.0)
		{
			OpenSafe(Robbery, Robbery.DynamiteBy.Get(), 2);
			Raise(Robbery, EBCAlarm::Heard);
		}
	}
}

void UBCRobberySubsystem::OnDeath(const FBCEvent& Event)
{
	for (const TSharedPtr<FBCRobbery>& Entry : Active)
	{
		FBCRobbery& Robbery = *Entry;
		const FBCRobbedPerson* Victim = Robbery.People.FindByPredicate([&Event](const FBCRobbedPerson& P) { return P.Pawn.Get() == Event.Target; });
		if (!Victim || !Event.Target)
		{
			continue;
		}
		if (UBCEconomySubsystem::PlayerOf(Event.Instigator))
		{
			++Robbery.Dead;
		}
		for (FBCRobbedPerson& Person : Robbery.People)
		{
			Person.Fear = FMath::Min(100.f, Person.Fear + 50.f);
		}
		Raise(Robbery, EBCAlarm::Heard);
	}
}
