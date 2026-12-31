#include "BCGangSubsystem.h"

#include "BCAIWorldComponent.h"
#include "BCBrainComponent.h"
#include "BCEventSubsystem.h"
#include "BCLaneGraph.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "BCSight.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"

bool UBCGangSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCGangSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCGangSubsystem, STATGROUP_Tickables);
}

void UBCGangSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(&InWorld);
	if (InWorld.GetNetMode() != NM_Client && Events && Tag.IsValid())
	{
		EventHandle = Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCGangSubsystem::OnGameEvent));
	}
}

void UBCGangSubsystem::Deinitialize()
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && EventHandle.IsValid())
	{
		Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false), EventHandle);
	}
	Super::Deinitialize();
}

float UBCGangSubsystem::GetLoyalty(FName CompanionId) const
{
	const float* Found = Loyalty.Find(CompanionId);
	return Found ? *Found : 60.f;
}

void UBCGangSubsystem::AddLoyalty(FName CompanionId, float Delta)
{
	if (GetWorld()->GetNetMode() == NM_Client || CompanionId.IsNone())
	{
		return;
	}
	Loyalty.FindOrAdd(CompanionId, 60.f) = FMath::Clamp(GetLoyalty(CompanionId) + Delta, 0.f, 100.f);
	Publish();
}

bool UBCGangSubsystem::Join(ABCNPCCharacter* Person, APawn* Leader)
{
	if (GetWorld()->GetNetMode() == NM_Client || !Person || Person->GetPersonId().IsNone())
	{
		return false;
	}
	Members.RemoveAll([Person](const FMember& Member) { return !Member.Person.IsValid() || Member.Person.Get() == Person; });
	if (Members.Num() >= MaxCompanions)
	{
		return false;
	}
	FMember& Member = Members.AddDefaulted_GetRef();
	Member.Person = Person;
	Member.Leader = Leader ? Leader : FindNewLeader(Person->GetActorLocation());
	if (const IBCCharacterInterface* Boss = Cast<IBCCharacterInterface>(Member.Leader.Get()))
	{
		Member.LeaderCast = Boss->GetCastId();
	}
	Loyalty.FindOrAdd(Person->GetPersonId(), 60.f);
	if (UBCBrainComponent* Brain = Person->GetBrain())
	{
		Brain->SetLeader(Member.Leader.Get(), Members.Num() - 1);
		Brain->Say(TEXT("join"));
	}
	Publish();
	return true;
}

void UBCGangSubsystem::Dismiss(FName CompanionId)
{
	const int32 Index = Members.IndexOfByPredicate([CompanionId](const FMember& Member) { return Member.Person.IsValid() && Member.Person->GetPersonId() == CompanionId; });
	if (Index != INDEX_NONE)
	{
		if (UBCBrainComponent* Brain = Members[Index].Person->GetBrain())
		{
			Brain->SetLeader(nullptr, 0);
			Brain->SetOrder(EBCAIOrder::Hold, nullptr, Members[Index].Person->GetActorLocation());
		}
		Members.RemoveAt(Index);
		Publish();
	}
}

APawn* UBCGangSubsystem::FindNewLeader(const FVector& Near) const
{
	FBCAIPlayer Player;
	return GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Near, Player) ? Player.Character : nullptr;
}

bool UBCGangSubsystem::GiveOrder(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position)
{
	if (GetWorld()->GetNetMode() == NM_Client || !Leader)
	{
		return false;
	}
	bool bAny = false;
	for (FMember& Member : Members)
	{
		ABCNPCCharacter* Person = Member.Person.Get();
		UBCBrainComponent* Brain = Person ? Person->GetBrain() : nullptr;
		if (!Brain || Member.Leader.Get() != Leader || (Target && Target != Person && Cast<ABCNPCCharacter>(Target) && Cast<ABCNPCCharacter>(Target)->IsGang()))
		{
			continue;
		}
		// The unwilling pretend not to hear the dangerous ones.
		const float Faith = GetLoyalty(Person->GetPersonId());
		if (Faith < 20.f && (Order == EBCAIOrder::Attack || Order == EBCAIOrder::CoverMe) && FMath::FRand() < 0.6f)
		{
			Brain->Say(TEXT("lowloyalty"));
			continue;
		}
		Member.Order = Order == EBCAIOrder::Attack ? EBCAIOrder::Follow : Order;
		// Several people holding one spot stand beside each other.
		const FVector Spread = Position.IsNearlyZero() ? FVector::ZeroVector : FRotator(0.0, 80.0 * (&Member - Members.GetData()), 0.0).Vector() * 130.0;
		Brain->SetOrder(Order, Target == Person ? nullptr : Target, Position.IsNearlyZero() ? FVector::ZeroVector : Position + Spread);
		bAny = true;
	}
	if (bAny)
	{
		Publish();
	}
	return bAny;
}

void UBCGangSubsystem::OnPersonDied(ABCNPCCharacter* Person, AActor* By)
{
	const int32 Index = Members.IndexOfByPredicate([Person](const FMember& Member) { return Member.Person.Get() == Person; });
	if (Index != INDEX_NONE)
	{
		Members.RemoveAt(Index);
		// The others remember who did not come.
		for (const FMember& Member : Members)
		{
			if (Member.Person.IsValid())
			{
				AddLoyalty(Member.Person->GetPersonId(), -8.f);
			}
		}
		Publish();
	}
	else if (Person->GetFaction() == EBCAIFaction::Civilian && By && UBCPeopleSubsystem::IsCrew(By))
	{
		// Killing ordinary people costs the gang its good conscience.
		for (const FMember& Member : Members)
		{
			if (Member.Person.IsValid() && FVector::Dist(Member.Person->GetActorLocation(), Person->GetActorLocation()) < 6000.0)
			{
				AddLoyalty(Member.Person->GetPersonId(), -6.f);
				if (UBCBrainComponent* Brain = Member.Person->GetBrain())
				{
					Brain->Say(TEXT("civkilled"), 0.7f);
				}
			}
		}
	}
}

void UBCGangSubsystem::OnGameEvent(const FBCEvent& Event)
{
	// Money shared out after a job is raised by the economy: BC.Event.Economy.Split, Name = companion or none for all, Amount = cents each.
	if (Event.Id.GetTagName() == TEXT("BC.Event.Economy.Split"))
	{
		for (const FMember& Member : Members)
		{
			if (Member.Person.IsValid() && (Event.Name.IsNone() || Event.Name == Member.Person->GetPersonId()))
			{
				AddLoyalty(Member.Person->GetPersonId(), FMath::Clamp(Event.Amount / 2500.f, -10.f, 12.f));
				if (UBCBrainComponent* Brain = Member.Person->GetBrain())
				{
					Brain->Say(Event.Amount > 0.f ? TEXT("paid") : TEXT("lowloyalty"));
				}
			}
		}
	}
}

void UBCGangSubsystem::Leave(int32 Index, bool bBetrays)
{
	ABCNPCCharacter* Person = Members[Index].Person.Get();
	Members.RemoveAt(Index);
	if (Person)
	{
		if (UBCBrainComponent* Brain = Person->GetBrain())
		{
			Brain->Say(TEXT("desert"));
			Brain->SetLeader(nullptr, 0);
			Person->SetVehicle(nullptr, INDEX_NONE);
			const FVector Away = Person->GetActorLocation() - Person->GetActorForwardVector() * 9000.0;
			TWeakObjectPtr<ABCNPCCharacter> Weak = Person;
			Brain->CommandMove(Away, false, [Weak](bool)
			{
				if (Weak.IsValid())
				{
					BCSight::TakeAway(Weak.Get(), 20.f);
				}
			});
			// Even when no way is found, nobody stands in the road for ever.
			BCSight::TakeAway(Person, 180.f);
		}
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(bBetrays ? BCAITags::GangBetrayed : BCAITags::GangLeft, nullptr, Person, Person->GetActorLocation(), Person->GetPersonId(), GetLoyalty(Person->GetPersonId()));
		}
	}
	Publish();
}

void UBCGangSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Timer -= DeltaTime;
	if (Timer > 0.f || GetWorld()->GetNetMode() == NM_Client || !GetWorld()->HasBegunPlay())
	{
		return;
	}
	Timer = 1.f;
	if (Waiting.Num() > 0)
	{
		Return();
	}
	bool bChanged = false;
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	for (int32 Index = Members.Num() - 1; Index >= 0; --Index)
	{
		FMember& Member = Members[Index];
		ABCNPCCharacter* Person = Member.Person.Get();
		if (!Person)
		{
			Members.RemoveAt(Index);
			bChanged = true;
			continue;
		}
		const IBCCharacterInterface* Boss = Cast<IBCCharacterInterface>(Member.Leader.Get());
		if (!Member.LeaderCast.IsNone() && (!Boss || Boss->GetCastId() != Member.LeaderCast))
		{
			// Their own leader may be back from a lost line.
			for (const FBCAIPlayer& Player : Players)
			{
				const IBCCharacterInterface* Back = Cast<IBCCharacterInterface>(Player.Character);
				if (Back && Back->GetCastId() == Member.LeaderCast)
				{
					Member.Leader = Player.Character;
					if (UBCBrainComponent* Brain = Person->GetBrain())
					{
						Brain->SetLeader(Player.Character, Index);
					}
					bChanged = true;
					break;
				}
			}
		}
		if (!Member.Leader.IsValid())
		{
			// The leader's player has gone: ride with the nearest friend.
			Member.Leader = FindNewLeader(Person->GetActorLocation());
			if (UBCBrainComponent* Brain = Person->GetBrain())
			{
				Brain->SetLeader(Member.Leader.Get(), Index);
			}
			bChanged = true;
		}
		const FName Id = Person->GetPersonId();
		// Lying in the dirt while the leader drives off is not forgotten.
		const bool bAbandoned = Person->GetCondition() == EBCCondition::Down && Member.Leader.IsValid() && FVector::Dist(Member.Leader->GetActorLocation(), Person->GetActorLocation()) > 8000.0;
		Member.LeftBehind = bAbandoned ? Member.LeftBehind + 1.f : 0.f;
		if (Member.LeftBehind > 0.f && FMath::Fmod(Member.LeftBehind, 10.f) == 0.f)
		{
			AddLoyalty(Id, -6.f);
		}
		const float Faith = GetLoyalty(Id);
		if (Faith < 22.f && !Member.bWarned)
		{
			Member.bWarned = true;
			if (UBCBrainComponent* Brain = Person->GetBrain())
			{
				Brain->Say(TEXT("lowloyalty"));
			}
		}
		else if (Faith > 35.f)
		{
			Member.bWarned = false;
		}
		// They go in a quiet moment, not in the middle of a fight. Missions keep essential companions.
		const UBCBrainComponent* Brain = Person->GetBrain();
		if (Faith < 8.f && !Person->GetSpawn().bEssential && Brain && Brain->IsCalm() && GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->GetHeat(nullptr) < 1.f)
		{
			Leave(Index, Faith < 2.f);
			continue;
		}
	}
	if (bChanged)
	{
		Publish();
	}
	else
	{
		// Condition changes show in the panel within a second.
		if (UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this))
		{
			for (const FBCCompanionState& State : Shared->Companions)
			{
				const IBCAIPerson* Person = Cast<IBCAIPerson>(State.Pawn.Get());
				if (Person && State.bDown == Person->IsAliveAndUp())
				{
					Publish();
					break;
				}
			}
		}
	}
}

// ---- saved games

FString UBCGangSubsystem::WriteSave() const
{
	TArray<FName> Ids;
	Loyalty.GetKeys(Ids);
	Ids.Sort(FNameLexicalLess());
	FString Text;
	for (const FName Id : Ids)
	{
		Text += FString::Printf(TEXT("%s|%d"), *Id.ToString(), FMath::RoundToInt32(GetLoyalty(Id)));
		bool bWritten = false;
		for (const FMember& Member : Members)
		{
			const ABCNPCCharacter* Person = Member.Person.Get();
			// Whoever rides along for one job has a life of their own, see BCMindBody.cpp.
			if (Person && Person->GetPersonId() == Id && Person->GetAIRole() == EBCAIRole::Companion)
			{
				Text += FString::Printf(TEXT("|%s|%s|%d|%s|%s"), *Person->GetIdentity().Look.ToString(), *Person->GetSpawn().Weapon.ToString(), Person->GetIdentity().Seed,
					*Member.LeaderCast.ToString(), *Person->GetPersonName());
				bWritten = true;
			}
		}
		// Loaded and not back yet: they are still of the gang.
		const FSaved* Late = bWritten ? nullptr : Waiting.FindByPredicate([Id](const FSaved& Saved) { return Saved.Id == Id; });
		if (Late)
		{
			Text += FString::Printf(TEXT("|%s|%s|%d|%s|%s"), *Late->Look.ToString(), *Late->Weapon.ToString(), Late->Seed, *Late->LeaderCast.ToString(), *Late->Name);
		}
		Text += TEXT("\n");
	}
	return Text;
}

void UBCGangSubsystem::ReadSave(const FString& Text)
{
	Loyalty.Reset();
	Waiting.Reset();
	TArray<FString> Rows;
	Text.ParseIntoArrayLines(Rows);
	for (const FString& Row : Rows)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT("|"), false);
		if (Parts.Num() < 2)
		{
			continue;
		}
		const FName Id(*Parts[0]);
		Loyalty.Add(Id, FMath::Clamp(static_cast<float>(FCString::Atoi(*Parts[1])), 0.f, 100.f));
		if (Parts.Num() >= 7)
		{
			FSaved& Saved = Waiting.AddDefaulted_GetRef();
			Saved.Id = Id;
			Saved.Look = FName(*Parts[2]);
			Saved.Weapon = Parts[3] == TEXT("None") ? NAME_None : FName(*Parts[3]);
			Saved.Seed = FCString::Atoi(*Parts[4]);
			Saved.LeaderCast = FName(*Parts[5]);
			Saved.Name = Parts[6];
		}
	}
	WaitingSince = static_cast<float>(GetWorld()->GetTimeSeconds());
	Publish();
}

void UBCGangSubsystem::Return()
{
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	TArray<FBCAIPlayer> Players;
	People->GetPlayers(Players);
	const bool bAnybody = GetWorld()->GetTimeSeconds() - WaitingSince > 25.0;
	for (int32 Index = Waiting.Num() - 1; Index >= 0; --Index)
	{
		const FSaved Saved = Waiting[Index];
		if (People->FindById(Saved.Id))
		{
			Waiting.RemoveAt(Index);	// a mission has already brought them
			continue;
		}
		for (const FBCAIPlayer& Player : Players)
		{
			const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Character);
			// The one they rode with, or after a while whoever is here.
			if (!Character || (!bAnybody && Character->GetCastId() != Saved.LeaderCast) || Player.Vehicle)
			{
				continue;
			}
			FVector Ground = Player.Character->GetActorLocation() - Player.Character->GetActorForwardVector() * 220.0;
			if (!GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->SnapToGround(Ground))
			{
				continue;	// The place has not loaded yet.
			}
			FBCAISpawn Spawn;
			Spawn.Transform = FTransform(Player.Character->GetActorRotation(), Ground);
			Spawn.Role = EBCAIRole::Companion;
			Spawn.Faction = EBCAIFaction::Gang;
			Spawn.Id = Saved.Id;
			Spawn.Name = Saved.Name;
			Spawn.Look = Saved.Look;
			Spawn.Weapon = Saved.Weapon;
			Spawn.Seed = Saved.Seed;
			Spawn.Leader = Player.Character;
			People->Spawn(Spawn);
			Waiting.RemoveAt(Index);
			break;
		}
	}
}

void UBCGangSubsystem::Publish()
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	if (!Shared || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	Shared->Companions.Reset();
	for (const FMember& Member : Members)
	{
		ABCNPCCharacter* Person = Member.Person.Get();
		if (!Person)
		{
			continue;
		}
		FBCCompanionState& State = Shared->Companions.AddDefaulted_GetRef();
		State.Id = Person->GetPersonId();
		State.Name = Person->GetPersonName();
		State.Pawn = Person;
		State.Order = Member.Order;
		State.Loyalty = static_cast<uint8>(FMath::RoundToInt32(GetLoyalty(State.Id)));
		State.bDown = !Person->IsAliveAndUp();
		for (const FBCAIPlayer& Player : Players)
		{
			if (Player.Character && Player.Character == Member.Leader.Get())
			{
				State.Leader = Player.State;
			}
		}
	}
	Shared->ChangedCompanions();
}
