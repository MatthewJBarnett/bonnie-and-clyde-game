#include "BCPartyComponent.h"

#include "AIController.h"
#include "BCCharacter.h"
#include "BCCharacterSettings.h"
#include "BCCharacterTags.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGroundRescue.h"
#include "BCLog.h"
#include "BCPartnerController.h"
#include "BCPlayerController.h"
#include "BCSight.h"
#include "BCTestMap.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "EngineUtils.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/ConfigCacheIni.h"

UBCPartyComponent::UBCPartyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Nothing of it is replicated state, but clients find it through the game state to read the party.
	SetIsReplicatedByDefault(true);
}

UBCPartyComponent* UBCPartyComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCPartyComponent>() : nullptr;
}

FString UBCPartyComponent::MakeKey(const AController* Player)
{
	const APlayerState* State = Player ? Player->PlayerState : nullptr;
	if (!State)
	{
		return FString();
	}
	if (State->GetUniqueId().IsValid())
	{
		return State->GetUniqueId().ToString();
	}
	// A name alone could be anybody's.
	const APlayerController* Remote = Cast<APlayerController>(Player);
	return Remote ? const_cast<APlayerController*>(Remote)->GetPlayerNetworkAddress() + TEXT("/") + State->GetPlayerName() : FString();
}

int32 UBCPartyComponent::CountPlayers() const
{
	int32 Count = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ABCPlayerController* Player = Cast<ABCPlayerController>(It->Get());
		Count += Player && Player->GetHomeCharacter() ? 1 : 0;
	}
	return Count;
}

ABCPlayerController* UBCPartyComponent::FindOnlyPlayer() const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ABCPlayerController* Player = Cast<ABCPlayerController>(It->Get());
		if (Player && Player->GetHomeCharacter())
		{
			return Player;
		}
	}
	return nullptr;
}

void UBCPartyComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	// Set up outside of OnPossess, because it may possess somebody else.
	if (NewPlayers.Num() > 0)
	{
		TArray<TWeakObjectPtr<ABCPlayerController>> Now = MoveTemp(NewPlayers);
		NewPlayers.Reset();
		for (const TWeakObjectPtr<ABCPlayerController>& Player : Now)
		{
			if (Player.IsValid())
			{
				SetUpNewPlayer(Player.Get());
			}
		}
	}

	CheckTimer += DeltaTime;
	if (CheckTimer < 0.5f)
	{
		return;
	}
	CheckTimer = 0.f;
	const double Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = Held.Num() - 1; Index >= 0; --Index)
	{
		if (Time > Held[Index].Until || !Held[Index].Person.IsValid())
		{
			if (ABCGameMode* Mode = GetWorld()->GetAuthGameMode<ABCGameMode>())
			{
				Mode->ReleaseCast(Held[Index].CastId);
			}
			ABCCharacter* Person = Held[Index].Person.Get();
			Held.RemoveAt(Index);
			const ABCPlayerController* Only = Person && !Partner && Held.Num() == 0 && CountPlayers() == 1 ? FindOnlyPlayer() : nullptr;
			if (Only && Person->GetCondition() == EBCCondition::Able && Only->GetHomeCharacter()->GetLook().CastId != Person->GetLook().CastId)
			{
				// The friend does not come back. The computer has played them for a minute and goes on: nobody vanishes, and nobody else appears.
				if (IBCCombatantInterface* Combatant = Person->GetCombatant())
				{
					Combatant->SetDamageTakenScale(TEXT("away"), 1.f);
				}
				if (IBCPartnerBrain* Brain = Cast<IBCPartnerBrain>(Person->GetController()))
				{
					Brain->SetLeader(Only->GetHomeCharacter());
				}
				Partner = Person;
				continue;
			}
			Dismiss(Person);
		}
	}
	UpdatePartner();
}

// ---------------------------------------------------------------- joining

void UBCPartyComponent::OnPlayerPossessed(ABCPlayerController* Player, ABCCharacter* Person)
{
	if (Player && Person && Person->GetLook().CastId.IsNone())
	{
		NewPlayers.AddUnique(Player);
	}
}

void UBCPartyComponent::SetUpNewPlayer(ABCPlayerController* Player)
{
	ABCCharacter* Fresh = Player->GetHomeCharacter();
	ABCPlayerState* State = Player->GetPlayerState<ABCPlayerState>();
	if (!Fresh || !State)
	{
		return;
	}
	if (Reclaim(Player, MakeKey(Player)))
	{
		return;
	}

	FName CastId = State->CastId;
	if (CastId.IsNone())
	{
		CastId = FreeCast(TEXT("clyde"), Partner && Partner->GetCondition() != EBCCondition::Able ? Partner->GetLook().CastId : NAME_None);
		State->SetCastId(CastId);
	}

	// The computer's partner is exactly who the guest wants to be: step into him where he stands.
	if (Partner && Partner->GetLook().CastId == CastId && Partner->GetCondition() == EBCCondition::Able)
	{
		ABCCharacter* Person = Partner;
		TakeMind(Person);
		Partner = nullptr;
		Player->Possess(Person);
		Fresh->Destroy();
		return;
	}
	Fresh->SetPlayerSide(true);
	Fresh->SetCast(CastId);
	// The ground here may still be loading on the guest's machine.
	Fresh->TeleportCharacter(Fresh->GetActorLocation(), Fresh->GetActorRotation());
}

FName UBCPartyComponent::FreeCast(FName Wish, FName Not) const
{
	const ABCGameMode* Mode = GetWorld()->GetAuthGameMode<ABCGameMode>();
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Mode || !Data)
	{
		return Wish;
	}
	if (Wish != Not && Mode->IsCastFree(Wish))
	{
		return Wish;
	}
	for (const FName Id : Data->GetCastIds())
	{
		if (Id != Not && Mode->IsCastFree(Id))
		{
			return Id;
		}
	}
	return NAME_None;
}

FString UBCPartyComponent::GetSwitchProblem(const APlayerState* Player, bool bStory) const
{
	const IBCLawPlayerInterface* Law = IBCLawPlayerInterface::Get(Player);
	if (!Law)
	{
		return FString();
	}
	// Their file, their stars and their handcuffs belong to the name. Under another name the cuffs would stay for ever and the stars would be gone.
	switch (Law->GetCustodyState())
	{
	case EBCCustody::Held: return TEXT("You're in handcuffs. You can't switch characters now.");
	case EBCCustody::Jailed: return TEXT("You're in a cell. You can't switch characters until you get out.");
	default: break;
	}
	return !bStory && Law->GetStars() >= 1.f ? FString(TEXT("The police are looking for you. Lose them first, and then you can switch characters.")) : FString();
}

bool UBCPartyComponent::MaySwitch(ABCPlayerController* Player, bool bStory) const
{
	const FString Problem = Player ? GetSwitchProblem(Player->PlayerState, bStory) : FString();
	if (!Problem.IsEmpty() && !bStory)
	{
		Player->ClientTell(Problem);
	}
	return Problem.IsEmpty();
}

void UBCPartyComponent::ChangeCast(ABCPlayerController* Player, FName CastId, bool bStory)
{
	ABCGameMode* Mode = GetWorld()->GetAuthGameMode<ABCGameMode>();
	ABCCharacter* Person = Player ? Player->GetHomeCharacter() : nullptr;
	ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	if (!Mode || !Person || !State || State->CastId == CastId || Person->GetCondition() != EBCCondition::Able)
	{
		return;
	}
	if (Partner && Partner->GetLook().CastId == CastId)
	{
		SwitchToPartner(Player, bStory);
		return;
	}
	if (MaySwitch(Player, bStory) && Mode->RequestCast(State, CastId))
	{
		Person->SetCast(CastId);
	}
}

// ---------------------------------------------------------------- the partner

void UBCPartyComponent::UpdatePartner()
{
	ABCPlayerController* Only = CountPlayers() == 1 && Held.Num() == 0 ? FindOnlyPlayer() : nullptr;
	if (!Only)
	{
		if (Partner)
		{
			// Stays, without a mind that follows or shoots, until no player looks. Out of a car as soon as it stands.
			const AActor* Ride = Partner->GetSeat().Vehicle;
			if (Ride ? Ride->GetVelocity().SizeSquared() > FMath::Square(100.0) : BCSight::IsSeen(GetWorld(), Partner->GetActorLocation() - FVector(0.0, 0.0, 92.0)))
			{
				if (Partner->GetController())
				{
					TakeMind(Partner);
				}
				return;
			}
			if (Ride)
			{
				Partner->LeaveVehicleForLaw();
				return;
			}
			ABCCharacter* Leaving = Partner;
			Partner = nullptr;
			Dismiss(Leaving);
		}
		return;
	}
	ABCCharacter* Leader = Only->GetHomeCharacter();
	if (Partner && !Partner->GetController())
	{
		// Alone again before they had gone.
		GiveMind(Partner, Leader);
	}
	if (Partner || Leader->GetLook().CastId.IsNone() || Leader->IsHeldForGround() || Leader->GetCondition() != EBCCondition::Able)
	{
		return;
	}
	const FName Wish = UBCCharacterSettings::Get().SoloPartner;
	const FName Mine = Leader->GetLook().CastId;
	Partner = SpawnPartner(Leader, FreeCast(Wish == Mine ? FName(TEXT("clyde")) : Wish, Mine));
}

ABCCharacter* UBCPartyComponent::SpawnPartner(ABCCharacter* Leader, FName CastId)
{
	if (CastId.IsNone())
	{
		return nullptr;
	}
	// Where they also stand later, see ABCPartnerController::PlaceBeside.
	const FVector Behind = Leader->GetActorLocation() - Leader->GetActorForwardVector() * 90.0 - Leader->GetActorRightVector() * 230.0 + FVector(0.0, 0.0, 10.0);
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ABCCharacter* Person = GetWorld()->SpawnActor<ABCCharacter>(Leader->GetClass(), Behind, FRotator(0.0, Leader->GetActorRotation().Yaw, 0.0), Parameters);
	if (Person)
	{
		Person->SetPlayerSide(true);
		Person->SetCast(CastId);
		GiveMind(Person, Leader);
	}
	return Person;
}

void UBCPartyComponent::GiveMind(ABCCharacter* Person, APawn* Leader)
{
	UClass* Class = UBCCharacterSettings::Get().PartnerControllerClass.TryLoadClass<AAIController>();
	if (!Class || !Class->ImplementsInterface(UBCPartnerBrain::StaticClass()))
	{
		Class = ABCPartnerController::StaticClass();
	}
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.ObjectFlags |= RF_Transient;
	AAIController* Mind = GetWorld()->SpawnActor<AAIController>(Class, Person->GetActorLocation(), Person->GetActorRotation(), Parameters);
	if (!Mind)
	{
		UE_LOG(LogBC, Error, TEXT("Could not make a controller for the partner."));
		return;
	}
	Mind->Possess(Person);
	if (IBCPartnerBrain* Brain = Cast<IBCPartnerBrain>(Mind))
	{
		Brain->SetLeader(Leader);
	}
}

void UBCPartyComponent::TakeMind(ABCCharacter* Person)
{
	AAIController* Mind = Person ? Cast<AAIController>(Person->GetController()) : nullptr;
	if (Mind)
	{
		Mind->UnPossess();
		Mind->Destroy();
	}
	if (IBCCombatantInterface* Combatant = Person ? Person->GetCombatant() : nullptr)
	{
		Combatant->StopAttack();
	}
}

void UBCPartyComponent::Dismiss(ABCCharacter* Person)
{
	if (!Person)
	{
		return;
	}
	TakeMind(Person);
	Person->LeaveVehicleForLaw();
	Person->Destroy();
}

void UBCPartyComponent::SwitchToPartner(ABCPlayerController* Player, bool bStory)
{
	ABCCharacter* Old = Player ? Player->GetHomeCharacter() : nullptr;
	ABCCharacter* New = Partner;
	ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	if (!Old || !New || !State || New->GetCondition() != EBCCondition::Able || Old->IsHeldForGround() || New->IsHeldForGround()
		|| Old->GetCondition() == EBCCondition::Dead || Old->IsDrivingVehicle() || New->IsDrivingVehicle() || !MaySwitch(Player, bStory))
	{
		return;
	}
	TakeMind(New);
	// Taken at once, so that no other place in the code ever sees two people with one name.
	State->SetCastId(New->GetLook().CastId);
	Player->Possess(New);
	Partner = Old;
	GiveMind(Old, New);
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCharacterTags::Switched, Old, New, New->GetActorLocation(), New->GetLook().CastId);
	}
}

void UBCPartyComponent::OrderPartner(ABCCharacter* By, EBCPartnerOrder Order, const FVector& Place)
{
	if (!Partner || !By || Partner == By)
	{
		return;
	}
	if (IBCPartnerBrain* Brain = Cast<IBCPartnerBrain>(Partner->GetController()))
	{
		Brain->GiveOrder(Order, Place);
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			static const FName Names[] = { TEXT("follow"), TEXT("wait"), TEXT("cover"), TEXT("fight"), TEXT("go") };
			Events->Broadcast(BCCharacterTags::Order, By, Partner, Place, Names[FMath::Min<int32>(static_cast<int32>(Order), UE_ARRAY_COUNT(Names) - 1)]);
		}
	}
}

// ---------------------------------------------------------------- leaving and returning

void UBCPartyComponent::HoldForReturn(ABCPlayerController* Player, ABCCharacter* Person)
{
	if (!Person || GetWorld()->bIsTearingDown)
	{
		return;
	}
	FHeld Entry;
	Entry.Key = MakeKey(Player);
	Entry.Person = Person;
	Entry.CastId = Person->GetLook().CastId;
	Entry.Until = GetWorld()->GetTimeSeconds() + UBCCharacterSettings::Get().ReconnectSeconds;
	if (Entry.Key.IsEmpty() || Entry.CastId.IsNone())
	{
		Dismiss(Person);
		return;
	}
	if (ABCGameMode* Mode = GetWorld()->GetAuthGameMode<ABCGameMode>())
	{
		Mode->ReserveCast(Entry.CastId);
	}
	if (IBCCombatantInterface* Combatant = Person->GetCombatant())
	{
		// Nobody dies of a bad connection.
		Combatant->SetDamageTakenScale(TEXT("away"), 0.f);
	}
	Held.Add(Entry);

	// Meanwhile he stays with the nearest friend.
	APawn* Friend = nullptr;
	double Best = MAX_dbl;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ABCPlayerController* Other = Cast<ABCPlayerController>(It->Get());
		ABCCharacter* Theirs = Other && Other != Player ? Other->GetHomeCharacter() : nullptr;
		const double Distance = Theirs ? FVector::DistSquared(Theirs->GetActorLocation(), Person->GetActorLocation()) : MAX_dbl;
		if (Distance < Best)
		{
			Best = Distance;
			Friend = Theirs;
		}
	}
	GiveMind(Person, Friend);
}

bool UBCPartyComponent::Reclaim(AController* Player, const FString& Key)
{
	ABCPlayerController* Ours = Cast<ABCPlayerController>(Player);
	const int32 Index = Key.IsEmpty() ? INDEX_NONE : Held.IndexOfByPredicate([&Key](const FHeld& Entry) { return Entry.Key == Key && Entry.Person.IsValid(); });
	if (!Ours || Index == INDEX_NONE)
	{
		return false;
	}
	ABCCharacter* Person = Held[Index].Person.Get();
	const FName CastId = Held[Index].CastId;
	Held.RemoveAt(Index);

	TakeMind(Person);
	if (IBCCombatantInterface* Combatant = Person->GetCombatant())
	{
		Combatant->SetDamageTakenScale(TEXT("away"), 1.f);
	}
	ABCGameMode* Mode = GetWorld()->GetAuthGameMode<ABCGameMode>();
	if (Mode)
	{
		Mode->ReleaseCast(CastId);
	}
	ABCPlayerState* State = Ours->GetPlayerState<ABCPlayerState>();
	if (State && (!Mode || !Mode->RequestCast(State, CastId)))
	{
		State->SetCastId(CastId);
	}
	ABCCharacter* Fresh = Ours->GetHomeCharacter();
	Ours->Possess(Person);
	if (Fresh && Fresh != Person)
	{
		Fresh->Destroy();
	}
	if (!Person->GetSeat().Vehicle)
	{
		// Their machine has to load this part of the map first.
		Person->TeleportCharacter(Person->GetActorLocation(), Person->GetActorRotation());
	}
	return true;
}

bool UBCPartyComponent::IsHeld(const FString& Key) const
{
	return !Key.IsEmpty() && Held.ContainsByPredicate([&Key](const FHeld& Entry) { return Entry.Key == Key && Entry.Person.IsValid(); });
}

void UBCPartyComponent::ExtendHold(const FString& Key, float Seconds)
{
	for (FHeld& Entry : Held)
	{
		if (!Key.IsEmpty() && Entry.Key == Key)
		{
			Entry.Until = FMath::Max(Entry.Until, GetWorld()->GetTimeSeconds() + static_cast<double>(Seconds));
		}
	}
}

// ---------------------------------------------------------------- death

FVector UBCPartyComponent::FindRoomNear(const FVector& Place, const ABCCharacter& Person) const
{
	const UWorld* World = GetWorld();
	if (!BCGroundRescue::IsLoaded(World, Place))
	{
		// Held there until the ground has come.
		return Place;
	}
	const UCapsuleComponent& Capsule = *Person.GetCapsuleComponent();
	const double Half = Capsule.GetScaledCapsuleHalfHeight();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule.GetScaledCapsuleRadius(), Half - 4.0);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCRespawnRoom), false, &Person);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const bool bOutside = Things && !Things->FindPlaceAt(Place, 0.f);
	for (int32 Try = 0; Try < 33; ++Try)
	{
		const int32 Ring = (Try + 7) / 8;
		const FVector Beside = Place + FRotator(0.0, 45.0 * Try, 0.0).Vector() * (150.0 * Ring);
		FVector Floor;
		if (!BCGroundRescue::IsSolid(World, Beside, 60.0, 250.0, &Person, &Floor))
		{
			continue;
		}
		const FVector Stand = Floor + FVector(0.0, 0.0, Half + 4.0);
		if ((bOutside && Things->FindPlaceAt(Stand, 0.f)) || World->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, Shape, Params))
		{
			continue;
		}
		int32 Ways = 0;
		for (int32 Way = 0; Way < 8; ++Way)
		{
			// A step up is no wall.
			FHitResult Hit;
			const FVector Chest = Stand + FVector(0.0, 0.0, 30.0);
			Ways += World->SweepSingleByChannel(Hit, Chest, Chest + FRotator(0.0, 45.0 * Way, 0.0).Vector() * 200.0, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(30.f), Params) ? 0 : 1;
		}
		if (Ways >= 3)
		{
			return Stand;
		}
	}
	return Place;
}

void UBCPartyComponent::Respawn(APawn* Pawn, bool bCustody)
{
	ABCCharacter* Person = Cast<ABCCharacter>(Pawn);
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Person || !GetOwner()->HasAuthority())
	{
		return;
	}

	FVector Place = Person->GetActorLocation();
	FRotator Facing = Person->GetActorRotation();
	FName LocationId;
	if (Person == Partner)
	{
		// The partner limps back to the player rather than waiting in another town.
		if (const ABCPlayerController* Only = FindOnlyPlayer())
		{
			const ABCCharacter* Leader = Only->GetHomeCharacter();
			Place = Leader->GetActorLocation() - Leader->GetActorForwardVector() * 900.0;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCPartnerBehind), false, Leader);
			Params.AddIgnoredActor(Person);
			FHitResult Hit;
			if (BCTestMap::IsTownGame(GetWorld()) && GetWorld()->LineTraceSingleByChannel(Hit, Leader->GetActorLocation(), Place, ECC_Visibility, Params))
			{
				// The player has just woken up before a house: not inside it, but beside them.
				Place = Leader->GetActorLocation() + Leader->GetActorRightVector() * 160.0;
			}
		}
	}
	else if (Data)
	{
		const FBCLocation* Best = nullptr;
		FString TownHouse;
		if (BCTestMap::IsTownGame(GetWorld()))
		{
			// The small game stays in its town. The next hospital is a walk of twenty minutes away.
			Best = Data->FindLocation(TEXT("grapevine_store"));
			GConfig->GetString(TEXT("TownGame"), bCustody ? TEXT("AfterArrest") : TEXT("AfterDeath"), TownHouse, GGameIni);
		}
		else if (bCustody)
		{
			Best = Data->FindNearestLocation(Place, TEXT("police"));
		}
		else
		{
			const FBCLocation* Hospital = Data->FindNearestLocation(Place, TEXT("hospital"));
			const FBCLocation* Doctor = Data->FindNearestLocation(Place, TEXT("doctor"));
			Best = !Hospital ? Doctor : !Doctor ? Hospital
				: FVector::DistSquaredXY(Hospital->Position, Place) < FVector::DistSquaredXY(Doctor->Position, Place) ? Hospital : Doctor;
		}
		if (Best)
		{
			// In front of the building, everybody a step apart.
			const int32 Number = FMath::Max(0, Data->GetCastIds().IndexOfByKey(Person->GetLook().CastId));
			Place = Best->Position + FRotator(0.0, Number * 36.0, 0.0).Vector() * 1400.0;
			const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
			const FBCBuildingInfo* House = Buildings && !TownHouse.IsEmpty() ? Buildings->FindBuilding(FName(*TownHouse)) : nullptr;
			if (!House && Buildings && bCustody && !TownHouse.IsEmpty() && GConfig->GetString(TEXT("TownGame"), TEXT("AfterArrestElse"), TownHouse, GGameIni))
			{
				House = Buildings->FindBuilding(FName(*TownHouse));
			}
			House = House || !Buildings ? House : Buildings->FindBuilding(Best->Id);
			if (House)
			{
				// The hospital is larger than that circle: before its front door, five in a row. The entrance looks in and stands 1.1 m outside.
				const FVector In = House->Entrance.GetUnitAxis(EAxis::X);
				const FVector Side = House->Entrance.GetUnitAxis(EAxis::Y);
				Place = House->Entrance.GetLocation() - In * (150.0 + 130.0 * (Number / 5)) + Side * (120.0 * (Number % 5 - 2)) + FVector(0.0, 0.0, 100.0);
				// Out of the door, not into it.
				Facing = FRotator(0.0, (-In).Rotation().Yaw, 0.0);
				UBCInteractionServiceBase* Things = bCustody && !TownHouse.IsEmpty() ? UBCInteractionServiceBase::Get(this) : nullptr;
				const FBCPlace* Jail = Things ? Things->FindPlace(FName(*TownHouse)) : nullptr;
				const FBCDoorInfo* Gate = Jail ? Jail->Doors.FindByPredicate([](const FBCDoorInfo& One) { return One.bMain; }) : nullptr;
				if (Gate)
				{
					// The door behind them stands open: that is where they come from.
					const uint32 GateId = Gate->Id;
					Things->SetDoorLocked(GateId, false);
					Things->SetDoorOpen(GateId, true, nullptr);
				}
			}
			LocationId = Best->Id;
		}
	}

	Person->RestoreForRespawn();
	Person->TeleportCharacter(FindRoomNear(Place, *Person), Facing);
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCharacterTags::Respawned, nullptr, Person, Place, LocationId, bCustody ? 1.f : 0.f);
	}
	const ABCPlayerController* Only = Person != Partner && Partner && BCTestMap::IsTownGame(GetWorld()) ? FindOnlyPlayer() : nullptr;
	if (Only && Only->GetHomeCharacter() == Person)
	{
		// Whoever goes through this is not alone afterwards.
		Respawn(Partner, false);
	}
}

// ---------------------------------------------------------------- reading

void UBCPartyComponent::GetParty(TArray<APawn*>& Out) const
{
	Out.Reset();
	for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerSide())
		{
			Out.Add(*It);
		}
	}
}

APawn* UBCPartyComponent::GetPartner() const
{
	if (Partner)
	{
		return Partner;
	}
	// On clients: the one on our side without a player.
	for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerSide() && !It->GetPlayerState() && !It->GetSeat().Vehicle)
		{
			return *It;
		}
	}
	return nullptr;
}
