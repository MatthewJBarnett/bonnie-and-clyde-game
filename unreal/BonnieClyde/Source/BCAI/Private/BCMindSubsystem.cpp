#include "BCMindSubsystem.h"

#include "BCAITypes.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGangSubsystem.h"
#include "BCMindPlayerComponent.h"
#include "BCMindStateComponent.h"
#include "BCMindUtil.h"
#include "BCNPCCharacter.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRecordInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCWordInterface.h"

namespace
{
	/** Longest time the core may take out of one frame. A turn takes some microseconds; this matters only after sleeping. */
	constexpr double FrameSeconds = 0.00015;
	const FName StrangerPrefix(TEXT("crowd"));
}

bool UBCMindSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCMindSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCMindSubsystem, STATGROUP_Tickables);
}

void UBCMindSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	StartUp();
}

void UBCMindSubsystem::StartUp()
{
	UWorld* World = GetWorld();
	ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	// Test maps leave the residents out: then there is no town to live in.
	if (bReady || !World || World->GetNetMode() == NM_Client || !State || !IBCLifeInterface::Get(this))
	{
		return;
	}
	if (!Content.Methods.Num() && !LoadContent())
	{
		return;
	}
	if (!State->FindComponentByClass<UBCMindStateComponent>())
	{
		UBCMindStateComponent* Door = NewObject<UBCMindStateComponent>(State, TEXT("Minds"));
		State->AddInstanceComponent(Door);
		Door->RegisterComponent();
	}
	if (const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this))
	{
		CastIds.Append(Data->GetCastIds());
	}
	Begin(static_cast<uint32>(FMath::Rand()) + 1u, Hours());
	Listen(TEXT("BC.Event.AI"), &UBCMindSubsystem::OnPeople);
	Listen(TEXT("BC.Event.Combat.Death"), &UBCMindSubsystem::OnDeath);
	Listen(TEXT("BC.Event.Robbery.Done"), &UBCMindSubsystem::OnRobbed);
	Listen(TEXT("BC.Event.Life"), &UBCMindSubsystem::OnLife);
	Listen(TEXT("BC.Event.Economy.Gift"), &UBCMindSubsystem::OnLife);
	if (IBCRecordInterface* Record = IBCRecordInterface::Get(this))
	{
		DeedHandle = Record->OnDeed().AddUObject(this, &UBCMindSubsystem::OnDeed);
		DeedSource = State->FindComponentByInterface(UBCRecordInterface::StaticClass());
	}
	if (IBCRippleInterface* Ripples = IBCRippleInterface::Get(this))
	{
		RippleHandle = Ripples->OnRipplesChanged().AddUObject(this, &UBCMindSubsystem::OnRipples);
		RippleSource = State->FindComponentByInterface(UBCRippleInterface::StaticClass());
	}
	bReady = true;
}

void UBCMindSubsystem::Begin(uint32 Seed, double AtHours)
{
	Core.IsHeld = nullptr;
	Core.MeetPlayer = nullptr;
	Core.OnRobbery = nullptr;
	Core.OnNews = nullptr;
	Core.Init(Seed, &Content, AtHours);
	AddPeople();
	Core.IsHeld = [this](FName Place) { return IsHeld(Place); };
	Core.MeetPlayer = [this](const BCMind::FMind& Mind, FName What, FName CastId) { return MeetPlayer(Mind, What, CastId); };
	Core.OnRobbery = [this](const BCMind::FMind& Mind, const TArray<FName>& With, const BCMind::FPlace& Place, const BCMind::FMethod& How, int32 Cents, bool bSeen, FName Blamed) { OnRobbery(Mind, With, Place, How, Cents, bSeen, Blamed); };
	Core.OnNews = [this](const BCMind::FNews& News) { OnNews(News); };
	StandIns.Reset();
	Generations.Reset();
	RobbedAt.Reset();
	Shares.Reset();
	Talks.Reset();
	Roads.Reset();
	LastHour = LastHalf = -1;
	SavedHour = -1;
}

void UBCMindSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		for (const FListener& Listener : Handles)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Handles.Reset();
	if (IBCRecordInterface* Record = Cast<IBCRecordInterface>(DeedSource.Get()))
	{
		Record->OnDeed().Remove(DeedHandle);
	}
	if (IBCRippleInterface* Ripples = Cast<IBCRippleInterface>(RippleSource.Get()))
	{
		Ripples->OnRipplesChanged().Remove(RippleHandle);
	}
	Bodies.Reset();
	bReady = false;
	Super::Deinitialize();
}

void UBCMindSubsystem::Listen(const TCHAR* Tag, void (UBCMindSubsystem::*Function)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Found.IsValid())
	{
		FListener& Listener = Handles.AddDefaulted_GetRef();
		Listener.Tag = Found;
		Listener.Handle = Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
	}
}

double UBCMindSubsystem::Hours() const
{
	const ABCGameState* State = GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
	return State ? State->GetTotalHours() : 0.0;
}

double UBCMindSubsystem::Seconds() const
{
	return GetWorld()->GetTimeSeconds();
}

// ---- time

void UBCMindSubsystem::Tick(float DeltaTime)
{
	if (!bReady)
	{
		// The game state may arrive after this system.
		if (GetWorld()->GetNetMode() != NM_Client && (BodyTimer -= DeltaTime) <= 0.f)
		{
			BodyTimer = 1.f;
			StartUp();
		}
		return;
	}
	const double Now = Hours();
	if (Now > Core.GetNow())
	{
		const double Stop = FPlatformTime::Seconds() + FrameSeconds;
		bCatchingUp = true;
		do
		{
			if (Core.Run(Now, 4))
			{
				bCatchingUp = false;
				break;
			}
		}
		while (FPlatformTime::Seconds() < Stop);
	}
	if ((PlayerTimer -= DeltaTime) <= 0.f)
	{
		PlayerTimer = 1.f;
		RefreshPlayers();
	}
	if (!bCatchingUp && (BodyTimer -= DeltaTime) <= 0.f)
	{
		BodyTimer = 0.25f;
		RoutesLeft = 1;
		StepBodies();
		const int32 Half = FMath::FloorToInt32(Now * 2.0);
		if (Half != LastHalf)
		{
			LastHalf = Half;
			HourPassed();
		}
	}
}

void UBCMindSubsystem::HourPassed()
{
	// Who has seen the crew: people who are at the place where a member shows an open face.
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	const bool bWhole = LastHalf % 2 == 0;
	for (const FBCMindPlayer& Player : Players)
	{
		const FBCLocation* Near = Data && !Player.bMasked && !Player.bInCar ? Data->FindNearestLocation(Player.Position) : nullptr;
		if (Near && FVector::DistSquared2D(Near->Position, Player.Position) < FMath::Square(4500.0))
		{
			Core.PlayerSeen(Player.CastId, Near->Id, static_cast<int32>(FMath::Min<int64>(Player.State->Money, 100000000)));
		}
		if (bWhole && Word)
		{
			// Word that has reached a town is what its people know. Nothing else tells them a name.
			for (const TCHAR* Town : BCMind::Word::Towns)
			{
				if (Word->TownKnows(Town, Player.CastId))
				{
					Core.PlayerKnown(Player.CastId, Town);
				}
			}
		}
	}
	if (bWhole)
	{
		OnRipples();
	}
	for (int32 Index = Shares.Num() - 1; Index >= 0; --Index)
	{
		if (Core.GetNow() - Shares[Index].Since > 36.0)
		{
			// A day and a half without a word about the money.
			Core.PlayerHarms(Shares[Index].CastId, Shares[Index].Mind, Shares[Index].Cents, .8, true);
			Shares.RemoveAt(Index);
		}
	}
}

// ---- players

void UBCMindSubsystem::RefreshPlayers()
{
	Players.Reset();
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		ABCPlayerState* State = Controller ? Controller->GetPlayerState<ABCPlayerState>() : nullptr;
		if (!State)
		{
			continue;
		}
		if (!State->FindComponentByClass<UBCMindPlayerComponent>())
		{
			UBCMindPlayerComponent* Component = NewObject<UBCMindPlayerComponent>(State, TEXT("MindPlayer"));
			Component->SetIsReplicated(true);
			State->AddInstanceComponent(Component);
			Component->RegisterComponent();
		}
		const IBCPlayerInterface* Asked = Cast<IBCPlayerInterface>(Controller);
		FBCMindPlayer Player;
		Player.State = State;
		Player.CastId = State->CastId;
		Player.Pawn = Asked ? Asked->GetPlayerCharacter() : ToRawPtr(Controller->GetPawn());
		if (!Player.Pawn || Player.CastId.IsNone())
		{
			continue;
		}
		Player.Position = Player.Pawn->GetActorLocation();
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Pawn))
		{
			Player.bMasked = Character->IsMasked();
			Player.bInCar = Character->GetSeat().Vehicle != nullptr;
		}
		FBCMissionView View;
		Player.bBusy = Missions && Missions->GetMissionView(State, View);
		Players.Add(Player);
	}
}

const FBCMindPlayer* UBCMindSubsystem::FindPlayer(FName CastId) const
{
	return Players.FindByPredicate([CastId](const FBCMindPlayer& Player) { return Player.CastId == CastId; });
}

const FBCMindPlayer* UBCMindSubsystem::FindPlayer(const AActor* Pawn) const
{
	return Pawn ? Players.FindByPredicate([Pawn](const FBCMindPlayer& Player) { return Player.Pawn == Pawn; }) : nullptr;
}

double UBCMindSubsystem::NearestPlayer(const FVector& Where) const
{
	double Nearest = 1.0e12;
	for (const FBCMindPlayer& Player : Players)
	{
		Nearest = FMath::Min(Nearest, FVector::Dist2D(Player.Position, Where));
	}
	return Nearest;
}

bool UBCMindSubsystem::IsWatched(const FVector& Where, float MinimumDistance) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (!Controller || !Controller->GetPawnOrSpectator())
		{
			continue;
		}
		FVector Eye;
		FRotator View;
		Controller->GetPlayerViewPoint(Eye, View);
		const FVector To = Where + FVector(0.0, 0.0, 100.0) - Eye;
		const double Distance = To.Size();
		if (Distance < MinimumDistance)
		{
			return true;
		}
		if (Distance > 16000.0 || FVector::DotProduct(To / Distance, View.Vector()) < 0.5)
		{
			continue;
		}
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMindWatched), false, Controller->GetPawn());
		if (!GetWorld()->LineTraceTestByChannel(Eye, Where + FVector(0.0, 0.0, 100.0), ECC_Visibility, Query))
		{
			return true;
		}
	}
	return false;
}

FVector UBCMindSubsystem::PlacePosition(int32 Place) const
{
	const BCMind::FPlace& P = Core.GetPlaces()[Place];
	return FVector(-P.Z * 100.0, P.X * 100.0, 0.0);
}

bool UBCMindSubsystem::IsHeld(FName Place) const
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (Missions && (Missions->HoldsPlace(Place) || Missions->WantsRobbery(Place)))
	{
		return true;
	}
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (Economy && ((Economy->GetPlan().Place == Place && Economy->GetPlan().Done != 0) || Economy->GetRobberies().ContainsByPredicate([Place](const FBCRobberyView& View) { return View.Place == Place && View.Phase != EBCRobberyPhase::Over; })))
	{
		// They have begun to prepare it: it would be a poor joke to empty it now. One that is only looked over is fair game.
		return true;
	}
	FBCPlaceState State;
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	if (Life && Life->GetPlaceState(Place, State) && (State.bBoarded || State.bBurnt || State.bMourning))
	{
		return true;
	}
	// With players in the street, only somebody who is really standing there with a gun.
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Data ? Data->FindLocation(Place) : nullptr;
	if (Location && NearestPlayer(Location->Position) < 12000.0)
	{
		return !Bodies.ContainsByPredicate([this, Place](const FBCMindBody& Body) { return Body.Phase == FBCMindBody::EPhase::Robbing && Core.GetPlaces().IsValidIndex(Body.Place) && Core.GetPlaces()[Body.Place].Id == Place; });
	}
	return false;
}

// ---- who is who

FName UBCMindSubsystem::MindOf(FName Id) const
{
	const FName* Now = StandIns.Find(Id);
	return Now ? *Now : Core.Find(Id) ? Id : FName();
}

FName UBCMindSubsystem::MindOf(const AActor* Person) const
{
	const ABCNPCCharacter* Body = Cast<ABCNPCCharacter>(Person);
	if (!Body)
	{
		return NAME_None;
	}
	if (!Body->GetPersonId().IsNone())
	{
		return MindOf(Body->GetPersonId());
	}
	// FName numbers: crowd_<n>. The same passer-by has the same number in every session of this world.
	return Body->GetCrowdPerson() != INDEX_NONE ? MindOf(FName(StrangerPrefix, Body->GetCrowdPerson() + 1)) : FName();
}

void UBCMindSubsystem::OnRipples()
{
	// Whoever has taken a dead resident's place answers to the resident's id. Their mind is a new one: no memories, wishes of their own.
	const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
	if (!Ripples || !bReady)
	{
		return;
	}
	TArray<FName> Dead;
	for (const TUniquePtr<BCMind::FMind>& Mind : Core.GetMinds())
	{
		if (Mind->bResident && Mind->Made == 0 && (Mind->State == BCMind::EState::Dead || StandIns.Contains(Mind->Id)))
		{
			Dead.Add(Mind->Id);
		}
	}
	for (const FName Id : Dead)
	{
		FBCStandIn Next;
		if (!Ripples->GetStandIn(Id, Next) || !Next.bHere || Next.Generation <= Generations.FindRef(Id))
		{
			continue;
		}
		const FName Before = MindOf(Id);
		if (Before != Id)
		{
			Core.PlayerKills(NAME_None, Before, false);
		}
		const FName New(*FString::Printf(TEXT("after_%s_%d"), *Id.ToString(), Next.Generation));
		Core.StandIn(Id, New, Next.Name, Next.bFemale, 24 + static_cast<int32>(BCMind::HashOf(static_cast<uint32>(Next.Seed), 3) % 34u));
		Generations.Add(Id, Next.Generation);
		StandIns.Add(Id, New);
	}
}

// ---- what happened

void UBCMindSubsystem::OnDeed(int32 Id, bool bNew)
{
	const IBCRecordInterface* Record = IBCRecordInterface::Get(this);
	const FBCDeedRecord* Deed = Record && bReady ? Record->FindDeed(Id) : nullptr;
	if (!Deed || !bNew || Id <= LastDeed || Deed->Doers.IsEmpty() || !IsCast(Deed->Doers[0]))
	{
		return;
	}
	LastDeed = Id;
	// The deed is real, so the till is empty and the dead are dead. Whose work it was, nobody hears from here: that comes with the word (HourPassed).
	const FName Who = Deed->Doers[0];
	switch (Deed->Deed)
	{
	case EBCDeed::Robbery:
	case EBCDeed::BankRobbery:
		if (!Deed->Place.IsNone())
		{
			const bool bNight = Deed->How.Contains(FName(TEXT("dark")));
			Core.PlayerDeed(Deed->Deed == EBCDeed::BankRobbery ? TEXT("bank") : bNight ? TEXT("burglary") : TEXT("robbery"), Who, Deed->Place, Deed->Cents, false);
		}
		break;
	case EBCDeed::Murder:
	case EBCDeed::OfficerKilled:
		if (Deed->Victim.IsNone() && !Deed->Place.IsNone())
		{
			Core.PlayerDeed(TEXT("killing"), Who, Deed->Place, 0, false, Deed->Dead.Num() ? Deed->Dead[0] : FString());
		}
		break;
	default: break;
	}
}

void UBCMindSubsystem::OnPeople(const FBCEvent& Event)
{
	ABCNPCCharacter* Person = Cast<ABCNPCCharacter>(Event.Target);
	const FBCMindPlayer* Player = FindPlayer(Event.Instigator);
	const bool bRobbed = Event.Id == BCAITags::Robbed;
	const bool bGift = Event.Id == BCAITags::Gift;
	const bool bLooted = Event.Id == BCAITags::Looted;
	const bool bHeld = Event.Id == BCAITags::Hostage;
	if (!Person || !Player || !(bRobbed || bGift || bLooted || bHeld))
	{
		return;
	}
	if (bRobbed || bLooted)
	{
		const FString Note = GetBelongings(Person);
		UBCInteractionServiceBase* Service = UBCInteractionServiceBase::Get(this);
		if (Service && !Note.IsEmpty())
		{
			Service->Notify(Player->Pawn, FText::FromString(Note), false);
		}
	}
	FName Mind = MindOf(Person);
	if (Mind.IsNone() && !bLooted && Person->GetCrowdPerson() != INDEX_NONE)
	{
		// From now on this passer-by is a person, and remembers.
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const FBCLocation* Near = Data ? Data->FindNearestLocation(Person->GetActorLocation()) : nullptr;
		const FName Id(StrangerPrefix, Person->GetCrowdPerson() + 1);
		if (Near && Core.MeetStranger(Id, Person->GetPersonName(), Person->IsFemale(), 20 + static_cast<int32>(BCMind::HashOf(static_cast<uint32>(Person->GetIdentity().Seed), 5) % 45u), Person->GetIdentity().Look, Near->Id))
		{
			Mind = Id;
		}
	}
	if (Mind.IsNone())
	{
		return;
	}
	if (bGift)
	{
		Core.PlayerGives(Player->CastId, Mind, FMath::RoundToInt32(Event.Amount));
	}
	else if (!bLooted)
	{
		// They saw who it was, unless there was a cloth over it.
		Core.PlayerHarms(Player->CastId, Mind, bRobbed ? FMath::RoundToInt32(Event.Amount) : 0, bRobbed ? .8 : 1.0, !Player->bMasked);
	}
}

void UBCMindSubsystem::OnDeath(const FBCEvent& Event)
{
	const FName Mind = MindOf(Event.Target);
	const BCMind::FMind* Found = Core.Find(Mind);
	if (!Found || Found->bResident)
	{
		// Residents die in BCLife, which tells everybody.
		return;
	}
	const FBCMindPlayer* Player = FindPlayer(Event.Instigator);
	Core.PlayerKills(Player ? Player->CastId : FName(), Mind, Player && !Player->bMasked);
	Bodies.RemoveAll([Mind](const FBCMindBody& Body) { return Body.Mind == Mind; });
}

void UBCMindSubsystem::OnLife(const FBCEvent& Event)
{
	const FName Tag = Event.Id.GetTagName();
	if (Tag == TEXT("BC.Event.Life.Died"))
	{
		// Who did it, their friends learn from the talk of the town, not from here.
		Core.PlayerKills(NAME_None, MindOf(Event.Name), false);
	}
	else if (Tag == TEXT("BC.Event.Economy.Gift") && Event.Target)
	{
		const FBCMindPlayer* Player = FindPlayer(Event.Instigator);
		const FName Mind = MindOf(Event.Target);
		if (Player && !Mind.IsNone())
		{
			Core.PlayerGives(Player->CastId, Mind, FMath::RoundToInt32(Event.Amount));
		}
	}
}

void UBCMindSubsystem::OnRobbed(const FBCEvent& Event)
{
	// A job done together: whoever stood beside the crew waits for a share.
	for (FBCMindBody& Body : Bodies)
	{
		const BCMind::FMind* Mind = Core.Find(Body.Mind);
		if (Mind && Body.Phase == FBCMindBody::EPhase::Partner && !Mind->Ally.IsNone() && Core.GetPlaces().IsValidIndex(Body.Place) && Core.GetPlaces()[Body.Place].Id == Event.Name)
		{
			FShare& Share = Shares.AddDefaulted_GetRef();
			Share.CastId = Mind->Ally;
			Share.Mind = Body.Mind;
			Share.Cents = FMath::RoundToInt32(Event.Amount / 3.f);
			Share.Since = Core.GetNow();
			// They count on it. If it does not come, that is money taken from them.
			Core.PlayerJob(Share.CastId, Body.Mind, Event.Name, Share.Cents);
			if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
			{
				Gang->Dismiss(Body.Mind);
			}
			Body.Phase = FBCMindBody::EPhase::Fleeing;
			Body.Since = Seconds();
			if (Body.Body.IsValid())
			{
				Body.Body->ReleaseCommand();
			}
		}
	}
}

// ---- what minds did, for everybody else

void UBCMindSubsystem::OnRobbery(const BCMind::FMind& Mind, const TArray<FName>& With, const BCMind::FPlace& Place, const BCMind::FMethod& How, int32 Cents, bool bSeen, FName Blamed)
{
	const FVector Where(-Place.Z * 100.0, Place.X * 100.0, 0.0);
	const bool bGuns = How.Skill == BCMind::Guns;
	const bool bBank = Place.Type == TEXT("bank");
	RobbedAt.Add(Place.Id, Core.GetNow());
	if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
	{
		if (Cents > 0 && bGuns)
		{
			Life->ShutPlace(Place.Id, bBank ? 20.f : 5.f);
		}
		Life->GuardPlace(Place.Id, bBank ? 96.f : 48.f);
	}
	if (IBCWordInterface* Word = IBCWordInterface::Get(this))
	{
		// What the law and the town get is what people there could say: a name when somebody saw a face, the wrong one when they only think so, else nothing.
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Report;
		Note.Crime = bBank ? TEXT("bank_robbery") : bGuns ? TEXT("robbery") : TEXT("burglary");
		Note.Place = Place.Id;
		Note.Position = Where;
		Note.Hours = static_cast<float>(Core.GetNow());
		Note.Who = TEXT("the people who work there");
		Note.Stars = bBank ? 2.5f : bGuns ? 1.5f : 0.8f;
		Note.Weight = bBank ? 1.6f : 0.7f;
		Note.Trust = static_cast<uint8>(bSeen ? 90 : Blamed.IsNone() ? 100 : 45);
		if (IsCast(Blamed))
		{
			// The paper has to put somebody's name on it.
			Note.Names.Add(Blamed);
			Note.bWrong = true;
		}
		else if (!Blamed.IsNone())
		{
			Note.Suspect = Core.NameOf(Blamed.ToString());
			Note.bWrong = Blamed != Mind.Id;
		}
		Word->Learn(Note, Word->OfficeAt(Where), EBCWordChannel::Call);
		Word->Learn(Note, FName(*(TEXT("town_") + Word->TownAt(Where).ToString())), EBCWordChannel::Talk);
	}
	// Somebody hears the shots and sees them run, if the street is there.
	if (FBCMindBody* Body = FindBody(Mind.Id))
	{
		if (ABCNPCCharacter* Person = Body->Body.Get())
		{
			IBCAIService* People = IBCAIService::Get(this);
			FBCAIStimulus Fright;
			Fright.Type = EBCAIStimulus::Crime;
			Fright.Position = Person->GetActorLocation();
			Fright.Radius = 2600.f;
			Fright.Severity = 1.f;
			Fright.Source = Person;
			Fright.Crime = Cents > 0 ? TEXT("armed_robbery") : TEXT("robbery");
			if (People && bGuns)
			{
				People->ReportStimulus(Fright);
			}
			IBCLawInterface* Law = IBCLawInterface::Get(this);
			if (Law && bGuns && Law->IsPhoneWorking(Place.Id))
			{
				Law->SpawnPolice(TEXT("marshal"), Person->GetActorLocation(), bBank ? 2 : 1);
			}
			Person->SetAimingPose(false);
			Person->Say(Line(TEXT("say:run"), Mind.Rolls));
			Body->Phase = FBCMindBody::EPhase::Fleeing;
			Body->Since = Seconds();
		}
	}
}

void UBCMindSubsystem::OnNews(const BCMind::FNews& News)
{
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const BCMind::FMind* Who = Core.Find(News.Who);
	// Deeds of players are printed by BCLife, from what the paper has learned. Small arrests are not news.
	if (!Life || (IsCast(News.Who) && News.Kind != TEXT("bank") && News.Kind != TEXT("robbery") && News.Kind != TEXT("burglary")) || (News.Kind == TEXT("arrest") && News.M < 20) || (News.Kind == TEXT("letter") && Who && Core.Get(*Who, TEXT("ink")) > 2))
	{
		return;
	}
	if (!Who && !RobbedAt.Contains(News.Place))
	{
		return;
	}
	const double* Robbed = RobbedAt.Find(News.Place);
	if (!Who && Core.GetNow() - *Robbed > 1.0)
	{
		return;
	}
	const FString Kind = News.Kind.ToString();
	const FString Text = Line(FName(*(TEXT("paper:") + Kind + (News.Who.IsNone() ? TEXT("_unknown") : TEXT("")))), static_cast<uint32>(News.Id));
	FString Headline;
	FString Body;
	if (!Text.Split(TEXT(" / "), &Headline, &Body))
	{
		return;
	}
	const auto Print = [this, &News](const FString& From)
	{
		const BCMind::FPlace* Place = Core.FindPlace(News.Place);
		const FString Name = Core.NameOf(News.Who.IsNone() ? FString() : News.Who.ToString());
		return From.Replace(TEXT("{d}"), *News.Dead, ESearchCase::CaseSensitive).Replace(TEXT("{m}"), *BCMind::Money(News.M), ESearchCase::CaseSensitive).Replace(TEXT("{a}"), *Name, ESearchCase::CaseSensitive).Replace(TEXT("{A}"), *Name, ESearchCase::CaseSensitive)
			.Replace(TEXT("{P}"), Place ? *Place->Name : TEXT("the County Jail"), ESearchCase::CaseSensitive);
	};
	const BCMind::FPlace* At = Core.FindPlace(News.Place);
	const int32 Weight = News.Kind == TEXT("bank") ? 72 : News.Kind == TEXT("killing") || News.Kind == TEXT("shot") ? 66 : News.Kind == TEXT("arrest") ? 40 : 34;
	// The papers are printed in four towns; West Dallas reads the Dallas one.
	Life->PublishStory(Print(Headline), Print(Body), !At || Weight >= 66 ? FName() : At->Town == TEXT("west_dallas") ? FName(TEXT("dallas")) : At->Town, Weight);
}

int32 UBCMindSubsystem::MeetPlayer(const BCMind::FMind& Mind, FName What, FName CastId)
{
	const FBCMindPlayer* Player = FindPlayer(CastId);
	if (What == TEXT("inform"))
	{
		// They can only tell where they saw them, and only as long as it is worth something.
		const BCMind::FBelief* Seen = Mind.Known.FindByPredicate([CastId](const BCMind::FBelief& B) { return B.K == BCMind::EKnow::Seen && B.About == CastId; });
		const BCMind::FPlace* Place = Seen ? Core.FindPlace(Seen->Who) : nullptr;
		IBCWordInterface* Word = IBCWordInterface::Get(this);
		if (!Place || !Word || Core.GetNow() - Seen->At > 24.0)
		{
			return 0;
		}
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Sighting;
		Note.Crime = TEXT("recognised");
		Note.Names.Add(CastId);
		Note.Truth.Add(CastId);
		Note.Place = Place->Id;
		Note.Position = FVector(-Place->Z * 100.0, Place->X * 100.0, 0.0);
		Note.Hours = static_cast<float>(Seen->At);
		Note.Who = Mind.Name;
		Note.Stars = 1.f;
		Note.Trust = 80;
		Word->Learn(Note, Word->OfficeAt(Note.Position), EBCWordChannel::Tip);
		return 1;
	}
	FBCMindBody* Body = FindBody(Mind.Id);
	if (!Player || Player->bBusy || Player->bInCar || !Body || !Body->Body.IsValid() || FVector::DistSquared(Body->Body->GetActorLocation(), Player->Position) > FMath::Square(3500.0))
	{
		return -1;
	}
	Body->Player = CastId;
	Body->Purpose = What;
	Body->Phase = FBCMindBody::EPhase::Approach;
	Body->Since = Seconds();
	Body->bMoving = false;
	// A proposal is answered in the conversation that follows.
	return What == TEXT("propose") ? 0 : 1;
}

// ---- questions

bool UBCMindSubsystem::GetMind(FName Id, FBCMindView& Out) const
{
	const BCMind::FMind* Mind = Core.Find(MindOf(Id));
	if (!Mind)
	{
		return false;
	}
	static const TCHAR* const States[] = {TEXT("free"), TEXT("jail"), TEXT("dead"), TEXT("gone"), TEXT("waiting")};
	const BCMind::FMethod* Doing = Core.DoingNow(*Mind);
	Out.Id = Mind->Id;
	Out.Name = Mind->Name;
	Out.bCrook = Mind->Side == BCMind::ESide::Crook;
	Out.State = States[static_cast<int32>(Mind->State)];
	Out.Ambition = Core.AmbitionOf(*Mind).Id;
	Out.Doing = Doing ? Doing->Id : FName();
	Out.Place = Mind->At >= 0 ? Core.GetPlaces()[Mind->At].Id : FName();
	Out.Until = static_cast<float>(Mind->Until);
	Out.Cents = Mind->Cash;
	return true;
}

bool UBCMindSubsystem::GetErrand(FName ResidentId, FName& OutPlace, FName& OutDo, float& OutUntil) const
{
	const BCMind::FMind* Mind = Core.Find(MindOf(ResidentId));
	const BCMind::FMethod* Doing = Mind && Mind->State == BCMind::EState::Free ? Core.DoingNow(*Mind) : nullptr;
	// Their work, their evening and their bed are the routine's business.
	if (!Doing || Doing->Gives.T == BCMind::EWant::Cash || Mind->At < 0 || Mind->At == Mind->Job || Core.GetNow() >= Mind->Until)
	{
		return false;
	}
	OutPlace = Core.GetPlaces()[Mind->At].Id;
	OutDo = Doing->Look == TEXT("write") ? FName(TEXT("write")) : Doing->Look == TEXT("carry") ? FName(TEXT("haul")) : Doing->Look == TEXT("watch") || Doing->Look == TEXT("patrol") ? FName(TEXT("watch")) : FName(TEXT("talk"));
	OutUntil = static_cast<float>(Mind->Until);
	return true;
}

int32 UBCMindSubsystem::PurseOf(const AActor* Person, int32 Usual) const
{
	const BCMind::FMind* Mind = Core.Find(MindOf(Person));
	return Mind && Mind->Made != 2 ? FMath::Clamp(Mind->Cash, 5, 60000) : Usual;
}

float UBCMindSubsystem::GetHoursSinceRobbed(FName PlaceId) const
{
	const double* At = RobbedAt.Find(PlaceId);
	return At ? static_cast<float>(Core.GetNow() - *At) : -1.f;
}

FName UBCMindSubsystem::FindHeir(FName PlaceId) const
{
	const BCMind::FPlace* Place = Core.FindPlace(PlaceId);
	const BCMind::FMind* Best = nullptr;
	for (const TUniquePtr<BCMind::FMind>& Mind : Core.GetMinds())
	{
		const FName Wants = Core.AmbitionOf(*Mind).Id;
		if (Place && Mind->State == BCMind::EState::Free && !Mind->bBound && !Mind->bResident && Mind->Town == Place->Town && Mind->Cash >= 9000 && !(Mind->Has & BCMind::Store)
			&& (Wants == TEXT("shopkeeper") || Wants == TEXT("respectable") || Wants == TEXT("quiet_end")) && (!Best || Mind->Cash > Best->Cash))
		{
			Best = Mind.Get();
		}
	}
	return Best ? Best->Id : FName();
}

void UBCMindSubsystem::TakePlace(FName PlaceId, FName MindId)
{
	Core.Take(MindId, PlaceId, 9000);
}

void UBCMindSubsystem::Arrested(const AActor* Person)
{
	const FName Mind = MindOf(Person);
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Near = Data && Person ? Data->FindNearestLocation(Person->GetActorLocation()) : nullptr;
	if (!Mind.IsNone())
	{
		Core.SetLive(Mind, false);
		Core.Jail(Mind, Near ? Near->Id : FName(), 28);
		if (FBCMindBody* Body = FindBody(Mind))
		{
			// The officers have the body now.
			Body->Body.Reset();
		}
	}
}

// ---- saving

FString UBCMindSubsystem::WriteSave() const
{
	if (!bReady)
	{
		return FString();
	}
	const int32 Hour = FMath::FloorToInt32(Core.GetNow());
	if (SavedHour != Hour)
	{
		SavedHour = Hour;
		SavedText = FString::Printf(TEXT("%d;"), LastDeed);
		for (const TPair<FName, int32>& Pair : Generations)
		{
			SavedText += FString::Printf(TEXT("%s:%d,"), *Pair.Key.ToString(), Pair.Value);
		}
		SavedText += TEXT(";");
		for (const FShare& Share : Shares)
		{
			SavedText += FString::Printf(TEXT("%s:%s:%d:%.1f,"), *Share.CastId.ToString(), *Share.Mind.ToString(), Share.Cents, Share.Since);
		}
		SavedText += TEXT("\t") + Core.Save();
	}
	return SavedText;
}

void UBCMindSubsystem::ReadSave(const FString& Text, int32 Version)
{
	StartUp();
	FString Head;
	FString Lives;
	TArray<FString> Fields;
	if (!bReady || !Text.Split(TEXT("\t"), &Head, &Lives) || !Lives.StartsWith(TEXT("minds1|")))
	{
		return;
	}
	for (FBCMindBody& Body : Bodies)
	{
		LetGo(Body);
	}
	Bodies.Reset();
	Lives.Left(60).ParseIntoArray(Fields, TEXT("|"));
	Begin(Fields.Num() > 1 ? static_cast<uint32>(FCString::Strtoui64(*Fields[1], nullptr, 10)) : 1u, Hours());
	Core.Load(Lives);
	Head.ParseIntoArray(Fields, TEXT(";"), false);
	LastDeed = Fields.Num() ? FCString::Atoi(*Fields[0]) : 0;
	TArray<FString> Items;
	if (Fields.Num() > 1)
	{
		Fields[1].ParseIntoArray(Items, TEXT(","));
		for (const FString& Item : Items)
		{
			FString Id;
			FString Number;
			if (Item.Split(TEXT(":"), &Id, &Number))
			{
				Generations.Add(FName(*Id), FCString::Atoi(*Number));
				StandIns.Add(FName(*Id), FName(*FString::Printf(TEXT("after_%s_%d"), *Id, FCString::Atoi(*Number))));
			}
		}
	}
	if (Fields.Num() > 2)
	{
		Fields[2].ParseIntoArray(Items, TEXT(","));
		for (const FString& Item : Items)
		{
			TArray<FString> Parts;
			if (Item.ParseIntoArray(Parts, TEXT(":")) == 4)
			{
				FShare& Share = Shares.AddDefaulted_GetRef();
				Share.CastId = FName(*Parts[0]);
				Share.Mind = FName(*Parts[1]);
				Share.Cents = FCString::Atoi(*Parts[2]);
				Share.Since = FCString::Atod(*Parts[3]);
			}
		}
	}
}
