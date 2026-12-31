#include "BCCrewVoice.h"

#include "BCAIWorldComponent.h"
#include "BCBarks.h"
#include "BCBrainComponent.h"
#include "BCEventSubsystem.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "BCTestMap.h"
#include "BCVoiceLines.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

bool UBCCrewVoice::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCCrewVoice::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCCrewVoice, STATGROUP_Tickables);
}

void UBCCrewVoice::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(&InWorld);
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false);
	if (InWorld.GetNetMode() != NM_Client && Events && Tag.IsValid())
	{
		EventHandle = Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCCrewVoice::OnEvent));
	}
}

void UBCCrewVoice::Deinitialize()
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && EventHandle.IsValid())
	{
		Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false), EventHandle);
	}
	People.Reset();
	Super::Deinitialize();
}

void UBCCrewVoice::GetCrew(TArray<APawn*>& Out) const
{
	Out.Reset();
	const AGameStateBase* State = GetWorld()->GetGameState();
	const IBCPartyInterface* Party = State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr;
	if (Party)
	{
		Party->GetParty(Out);
	}
}

APawn* UBCCrewVoice::FindCrew(AActor* Actor) const
{
	if (const APlayerState* State = Cast<APlayerState>(Actor))
	{
		const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(State->GetPlayerController());
		return Player ? Player->GetPlayerCharacter() : nullptr;
	}
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Actor);
	return Person && Person->IsPlayerSide() ? Cast<APawn>(Actor) : nullptr;
}

APawn* UBCCrewVoice::FindCast(FName CastId) const
{
	TArray<APawn*> Crew;
	GetCrew(Crew);
	for (APawn* Person : Crew)
	{
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		if (Character && Character->GetCastId() == CastId)
		{
			return Person;
		}
	}
	return nullptr;
}

bool UBCCrewVoice::Say(APawn* Person, FName Event, float Chance)
{
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Character || !Shared || Character->GetCastId().IsNone() || Now - LastLine < 12.0 || FMath::FRand() > Chance)
	{
		return false;
	}
	if (Event == TEXT("down") && Person->IsPlayerControlled() && BCTestMap::IsTownGame(GetWorld()))
	{
		// The friend's screen says it. The computer's partner still calls.
		return false;
	}
	static const TSet<FName> Urgent = { TEXT("down"), TEXT("revived"), TEXT("hurt"), TEXT("combat") };
	const UBCPerceptionSubsystem* Street = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	if (Street && !Urgent.Contains(Event) && Street->IsAnswerNear(Person->GetActorLocation()))
	{
		// Somebody is answering a player: a remark would take the words from them.
		return false;
	}
	FPerson& Known = People.FindOrAdd(Person);
	if (Now - Known.SpokeAt < 40.0)
	{
		return false;
	}
	const bool bShocked = Now < Known.ShockedUntil;
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
	const EBCCondition Condition = Combatant ? Combatant->GetCondition() : EBCCondition::Able;
	if (Condition != EBCCondition::Able && !(Condition == EBCCondition::Down && Event == TEXT("down")))
	{
		return false;
	}
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	FBCMissionView View;
	if (Missions && Missions->GetMissionView(Person->GetPlayerState(), View) && View.bInCutscene)
	{
		return false;
	}
	if (const AGameStateBase* State = Missions ? GetWorld()->GetGameState() : nullptr)
	{
		// Nobody talks into the words of Knuckles.
		for (const APlayerState* Player : State->PlayerArray)
		{
			if (Missions->IsListening(Player))
			{
				return false;
			}
		}
	}
	// Chance words wait while somebody lies dead. What a friend needs to hear is still said.
	static const TSet<FName> Needed = { TEXT("down"), TEXT("revived"), TEXT("hurt"), TEXT("recognised"), TEXT("combat"), TEXT("cover"), TEXT("follow"), TEXT("hold"), TEXT("heat") };
	if (!Needed.Contains(Event) && (bShocked || (Missions && Missions->IsHushed(Person->GetActorLocation()))))
	{
		return false;
	}
	const FString Line = BCBarks::PickCast(Person, Character->GetCastId(), Event);
	if (Line.IsEmpty() || (!Needed.Contains(Event) && BCTestMap::IsTownGame(GetWorld()) && !BCVoiceLines::FindKind(Line, Character->GetCastId())))
	{
		// In the Grapevine game a remark that nobody needs is only made when it can be heard.
		return false;
	}
	LastLine = Known.SpokeAt = Now;
	Shared->SetCrewLine(Person, Character->GetCastId(), Line);
	return true;
}

void UBCCrewVoice::OnEvent(const FBCEvent& Event)
{
	enum class EWho : uint8 { Instigator, Target, Name };
	struct FRule
	{
		const TCHAR* Tag;
		const TCHAR* Line;
		float Chance;
		EWho Who;
	};
	static const FRule Rules[] = {
		{ TEXT("BC.Event.Combat.Down"), TEXT("down"), 1.f, EWho::Target },
		{ TEXT("BC.Event.Character.Revived"), TEXT("revived"), 0.8f, EWho::Target },
		{ TEXT("BC.Event.Character.Special"), TEXT("special"), 1.f, EWho::Instigator },
		{ TEXT("BC.Event.Character.Switched"), TEXT("switch"), 0.6f, EWho::Target },
		{ TEXT("BC.Event.Robbery.Begin"), TEXT("robbery"), 1.f, EWho::Instigator },
		{ TEXT("BC.Event.Robbery.Safe"), TEXT("vault"), 0.8f, EWho::Instigator },
		{ TEXT("BC.Event.Economy.Split"), TEXT("paid"), 0.8f, EWho::Instigator },
		{ TEXT("BC.Event.Law.Spotted"), TEXT("recognised"), 0.5f, EWho::Instigator },
		{ TEXT("BC.Event.AI.Recognised"), TEXT("recognised"), 0.35f, EWho::Instigator },
		{ TEXT("BC.Event.Law.Cleared"), TEXT("escaped"), 0.8f, EWho::Name },
	};
	const FName Tag = Event.Id.GetTagName();
	for (const FRule& Rule : Rules)
	{
		if (Tag == Rule.Tag)
		{
			Say(Rule.Who == EWho::Name ? FindCast(Event.Name) : FindCrew(Rule.Who == EWho::Instigator ? Event.Instigator.Get() : Event.Target.Get()), Rule.Line, Rule.Chance);
			return;
		}
	}
	if (Tag == TEXT("BC.Event.Economy.Bought"))
	{
		// Whoever stands behind the counter answers.
		ABCNPCCharacter* Seller = nullptr;
		TArray<ABCNPCCharacter*> Near;
		const APawn* Buyer = Cast<APawn>(Event.Instigator.Get());
		if (const UBCPeopleSubsystem* Street = Buyer ? GetWorld()->GetSubsystem<UBCPeopleSubsystem>() : nullptr)
		{
			Street->FindNear(Buyer->GetActorLocation(), 600.f, Near);
		}
		for (ABCNPCCharacter* Person : Near)
		{
			if (Person->GetAIRole() == EBCAIRole::Clerk && Person->GetBrain() && (!Seller || FVector::DistSquared(Person->GetActorLocation(), Buyer->GetActorLocation()) < FVector::DistSquared(Seller->GetActorLocation(), Buyer->GetActorLocation())))
			{
				Seller = Person;
			}
		}
		if (Seller)
		{
			Seller->GetBrain()->OnSold();
		}
		return;
	}
	if (Tag == TEXT("BC.Event.Vehicle.Entered") && Event.Amount < 0.5f)
	{
		Say(FindCrew(Event.Instigator.Get()), TEXT("drive"), 0.35f);
	}
	else if (Tag == TEXT("BC.Event.Character.Order"))
	{
		// The partner answers.
		Say(FindCrew(Event.Target.Get()), Event.Name == TEXT("follow") ? TEXT("follow") : Event.Name == TEXT("cover") ? TEXT("cover") : Event.Name == TEXT("fight") ? TEXT("combat") : TEXT("hold"), 0.8f);
	}
	else if (Tag == TEXT("BC.Event.Combat.Death"))
	{
		if (const IBCAIPerson* Victim = Cast<IBCAIPerson>(Event.Target.Get()))
		{
			const EBCAIFaction Side = Victim->GetFaction();
			const bool bFighter = Side == EBCAIFaction::Police || Side == EBCAIFaction::Ranger || Side == EBCAIFaction::Guard || Side == EBCAIFaction::Criminal;
			Say(FindCrew(Event.Instigator.Get()), bFighter ? TEXT("kill") : TEXT("civkilled"), bFighter ? 0.2f : 0.9f);
			// Whoever saw it, and only they, has nothing to chat about for a while. The rest of the town goes on.
			constexpr double Shock = 20.0;
			UBCPerceptionSubsystem* Sight = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
			const UBCPeopleSubsystem* Street = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
			const FVector Where = Event.Target->GetActorLocation() + FVector(0.0, 0.0, 40.0);
			const double Now = GetWorld()->GetTimeSeconds();
			if (Sight && Street)
			{
				TArray<ABCNPCCharacter*> Near;
				Street->FindNear(Where, 3000.f, Near);
				for (ABCNPCCharacter* Person : Near)
				{
					if (Person && Person != Event.Target.Get() && Person->GetBrain() && Sight->CanSeePoint(Person, Where, 3000.f, -0.4f))
					{
						Person->GetBrain()->Shock(Shock);
					}
				}
				TArray<APawn*> Crew;
				GetCrew(Crew);
				for (APawn* Friend : Crew)
				{
					if (Friend && Sight->CanSeePoint(Friend, Where, 3000.f, -0.4f))
					{
						FPerson& Known = People.FindOrAdd(Friend);
						Known.ShockedUntil = FMath::Max(Known.ShockedUntil, Now + Shock);
					}
				}
			}
		}
	}
	else if (Tag == TEXT("BC.Event.Combat.Damage") && Event.Amount > 12.f)
	{
		Say(FindCrew(Event.Target.Get()), TEXT("hurt"), 0.25f);
	}
}

void UBCCrewVoice::Notice(APawn* Person, double Now)
{
	const FBCBarkScene Scene = BCBarks::Look(Person);
	bool bNewTown = false;
	bool bNewWeather = false;
	bool bNightFell = false;
	bool bIdle = false;
	{
		// Say may add to the map, so nothing of it is held beyond this block.
		FPerson& Known = People.FindOrAdd(Person);
		const bool bFirst = !Known.bKnown;
		bNewTown = !bFirst && Scene.Town != Known.Town && !Scene.Town.IsNone();
		bNewWeather = !bFirst && Scene.Weather != Known.Weather && !Scene.Weather.IsNone();
		bNightFell = !bFirst && Scene.bNight && !Known.bNight;
		bIdle = !bFirst && Now > Known.IdleAt;
		if (bFirst || bIdle)
		{
			Known.IdleAt = Now + (bFirst ? FMath::FRandRange(60.0, 150.0) : FMath::FRandRange(240.0, 450.0));
		}
		Known.Town = Scene.Town;
		Known.Weather = Scene.Weather;
		Known.bNight = Scene.bNight;
		Known.bKnown = true;
	}
	if (Scene.Moods.Contains(TEXT("hunted")))
	{
		// Nobody chats about the weather with the law behind them.
		if (bIdle)
		{
			Say(Person, TEXT("heat"));
		}
		return;
	}
	if (bNewTown && Say(Person, TEXT("arrive"), 0.7f))
	{
		return;
	}
	const FName Sky = Scene.Weather == TEXT("duststorm") ? FName(TEXT("dust")) : Scene.Weather == TEXT("storm") ? FName(TEXT("rain")) : Scene.Weather == TEXT("snow") ? FName(TEXT("cold")) : Scene.Weather;
	if ((bNewWeather && Say(Person, Sky, 0.6f)) || (bNightFell && Say(Person, TEXT("night"), 0.6f)))
	{
		return;
	}
	if (bIdle)
	{
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		Say(Person, Character && Character->GetSeat().Vehicle ? TEXT("drive_idle") : TEXT("idle"));
	}
}

void UBCCrewVoice::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Timer -= DeltaTime;
	if (Timer > 0.f || GetWorld()->GetNetMode() == NM_Client || !GetWorld()->HasBegunPlay())
	{
		return;
	}
	Timer = 2.f;
	for (auto It = People.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	TArray<APawn*> Crew;
	GetCrew(Crew);
	const double Now = GetWorld()->GetTimeSeconds();
	for (APawn* Person : Crew)
	{
		if (Person)
		{
			Notice(Person, Now);
		}
	}
}
