#include "BCHearingComponent.h"

#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCTestMap.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Peak decibels at the ear below which a short bang leaves nothing behind that anybody would notice. */
	constexpr float Harmless = 148.f;
	constexpr float HandsKeep = 20.f;
	constexpr float CottonKeeps = 9.f;
	const FName CoverClip(TEXT("cover_ears"));

	/** Peak one metre from the muzzle, after measurements of guns of this kind; short barrels are louder. */
	float LoudnessOf(FName Weapon)
	{
		static const TMap<FName, float> Table = {
			{ TEXT("revolver"), 155.f }, { TEXT("colt45"), 156.f }, { TEXT("shotgun"), 157.f }, { TEXT("sawed_off"), 162.f },
			{ TEXT("rifle"), 161.f }, { TEXT("bar"), 162.f }, { TEXT("thompson"), 157.f }, { TEXT("lever_rifle"), 160.f }
		};
		// Knives, fists and bottles make no bang.
		return Table.FindRef(Weapon);
	}

	/** The closed car this person sits in: not on the running board, not in the bed of a truck, not in an open one. */
	const AActor* ClosedCarOf(const AActor* Person)
	{
		const IBCAITarget* Body = Cast<IBCAITarget>(Person);
		const AActor* Car = Body ? Body->GetCurrentVehicle() : nullptr;
		const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
		const int32 Seat = Vehicle ? Vehicle->FindSeatOf(Cast<APawn>(Person)) : INDEX_NONE;
		if (Seat == INDEX_NONE || Vehicle->GetSeatRole(Seat) == EBCSeatRole::RunningBoard || Vehicle->GetSeatRole(Seat) == EBCSeatRole::Cargo)
		{
			return nullptr;
		}
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		const FString Model = Readout.Model.ToString();
		return Model.Contains(TEXT("roadster")) || Model.Contains(TEXT("model_t")) || Model.Contains(TEXT("touring")) || Model.Contains(TEXT("tractor")) || Model.Contains(TEXT("motorcycle")) ? nullptr : Car;
	}
}

UBCHearingComponent::UBCHearingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
	SetIsReplicatedByDefault(true);
}

void UBCHearingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCHearingComponent, Ears, Params);
}

void UBCHearingComponent::BeginPlay()
{
	Super::BeginPlay();
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (!Events || !GetOwner()->HasAuthority())
	{
		return;
	}
	const auto Listen = [this, Events](const TCHAR* Tag, void (UBCHearingComponent::*Handler)(const FBCEvent&))
	{
		const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
		if (Found.IsValid())
		{
			Listeners.Emplace(Found, Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, Handler)));
		}
	};
	Listen(TEXT("BC.Event.Combat.Shot"), &UBCHearingComponent::OnShot);
	Listen(TEXT("BC.Event.Combat.Explosion"), &UBCHearingComponent::OnBlast);
	Listen(TEXT("BC.Event.Train.Whistle"), &UBCHearingComponent::OnWhistle);
}

void UBCHearingComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : Listeners)
		{
			Events->StopListening(Pair.Key, Pair.Value);
		}
	}
	Listeners.Reset();
	if (UBCInteractionServiceBase* Things = bProvides ? UBCInteractionServiceBase::Get(this) : nullptr)
	{
		Things->UnregisterProvider(this);
	}
	Super::EndPlay(Reason);
}

double UBCHearingComponent::Now() const
{
	const AGameStateBase* State = Cast<AGameStateBase>(GetOwner());
	return State ? State->GetServerWorldTimeSeconds() : 0.0;
}

APlayerState* UBCHearingComponent::PlayerOf(const AActor* Person)
{
	const APawn* Pawn = Cast<APawn>(Person);
	if (!Pawn)
	{
		return nullptr;
	}
	if (APlayerState* Player = Pawn->GetPlayerState())
	{
		return Player->IsABot() ? nullptr : Player;
	}
	// At the wheel: the controller possesses the car, and the person is known through the controller only.
	for (FConstPlayerControllerIterator It = Pawn->GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const IBCPlayerInterface* Controller = Cast<IBCPlayerInterface>(It->Get());
		if (Controller && Controller->GetPlayerCharacter() == Pawn)
		{
			return It->Get()->PlayerState;
		}
	}
	return nullptr;
}

const FBCPlayerEars* UBCHearingComponent::FindEars(const APlayerState* Player) const
{
	return Player ? Ears.FindByPredicate([Player](const FBCPlayerEars& One) { return One.Player == Player; }) : nullptr;
}

FBCPlayerEars& UBCHearingComponent::EditEars(APlayerState* Player)
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCHearingComponent, Ears, this);
	if (FBCPlayerEars* Found = Ears.FindByPredicate([Player](const FBCPlayerEars& One) { return One.Player == Player; }))
	{
		return *Found;
	}
	FBCPlayerEars& New = Ears.AddDefaulted_GetRef();
	New.Player = Player;
	return New;
}

// ---------------------------------------------------------------- how well somebody hears

float UBCHearingComponent::GetRinging(const AActor* Person) const
{
	if (const APlayerState* Player = PlayerOf(Person))
	{
		const FBCPlayerEars* Mine = FindEars(Player);
		return Mine ? BCHearing::LevelAt(Mine->ClearAt, Now()) : 0.f;
	}
	const FStrain* Found = Strains.Find(Person);
	return Found ? BCHearing::LevelAt(Found->ClearAt, Now()) : 0.f;
}

float UBCHearingComponent::GetDeafness(const AActor* Person) const
{
	float Level = GetRinging(Person);
	if (const FBCPlayerEars* Mine = FindEars(PlayerOf(Person)))
	{
		Level = FMath::Max(Level, Mine->bHands ? 0.7f : Mine->bCotton ? 0.25f : 0.f);
	}
	return Level;
}

bool UBCHearingComponent::HasCotton(const APlayerState* Player) const
{
	const FBCPlayerEars* Mine = FindEars(Player);
	return Mine && Mine->bCotton;
}

bool UBCHearingComponent::CanHear(const AActor* Person) const
{
	const FStrain* Found = Strains.Find(Person);
	if (!Found || BCTestMap::IsTownGame(GetWorld()))
	{
		// In the small game a shot leaves the player's own ears ringing, and nobody refuses anything because of theirs.
		return true;
	}
	const double Time = Now();
	return BCHearing::LevelAt(Time - Found->BangAt < 0.3 ? Found->Before : Found->ClearAt, Time) < BCHearing::Deaf;
}

// ---------------------------------------------------------------- bangs

void UBCHearingComponent::OnShot(const FBCEvent& Event)
{
	const float Decibels = LoudnessOf(Event.Name);
	if (Decibels > 0.f)
	{
		Bang(Event.Position, Decibels, Event.Instigator, false);
	}
}

void UBCHearingComponent::OnBlast(const FBCEvent& Event)
{
	// Amount is the radius in metres: a stick of dynamite, a bottle of gasoline, a car.
	Bang(Event.Position, 172.f + FMath::Clamp(Event.Amount, 1.f, 12.f) * 1.8f, nullptr, true);
}

void UBCHearingComponent::OnWhistle(const FBCEvent& Event)
{
	// Not a bang but two seconds of it. Counted as the bang that would do the same: a hand's breadth from it in the cab, nothing on the platform.
	Bang(Event.Position + FVector(0.0, 0.0, 330.0), 160.f, Event.Target, false);
}

float UBCHearingComponent::Closeness(const FVector& At, const AActor* By)
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time < ClosenessUntil && FVector::DistSquared(At, ClosenessAt) < FMath::Square(150.0))
	{
		return ClosenessWas;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCHearingRoom), false, By);
	int32 Walls = 0;
	double Near = 0.0;
	const auto Look = [&](const FVector& Way, double Reach)
	{
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, At, At + Way * Reach, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		Near += bHit ? static_cast<double>(Hit.Distance) : Reach;
		return bHit;
	};
	const bool bRoof = Look(FVector::UpVector, 700.0);
	if (bRoof)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			Walls += Look(FRotator(0.f, 45.f + 90.f * Side, 0.f).Vector(), 900.0) ? 1 : 0;
		}
	}
	// A bank lobby gives back less than a cell. Two walls and a roof are a tunnel, a bridge or a porch.
	const float Small = static_cast<float>(FMath::Clamp(1.0 - (Near / 5.0 - 200.0) / 400.0, 0.0, 1.0));
	ClosenessAt = At;
	ClosenessUntil = Time + 1.0;
	ClosenessWas = !bRoof || Walls < 2 ? 0.f : (Walls >= 3 ? 7.f : 5.f) + 4.f * Small;
	return ClosenessWas;
}

float UBCHearingComponent::Shelter(const APawn* Person, const FBCPlayerEars* Mine, bool bBlast) const
{
	if (const IBCAIPerson* Somebody = Cast<IBCAIPerson>(Person))
	{
		// Arms round the head.
		return Somebody->GetBehavior() == EBCAIBehavior::Cower ? 15.f : 0.f;
	}
	if (Mine && Mine->bHands)
	{
		return HandsKeep + (Mine->bCotton ? 5.f : 0.f);
	}
	float Keeps = Mine && Mine->bCotton ? CottonKeeps : 0.f;
	const IBCAITarget* Seen = Cast<IBCAITarget>(Person);
	if (bBlast && Seen && Seen->IsCrouching() && !Seen->IsGunOut())
	{
		// Down low with empty hands beside a fuse: everybody does it without being told. It is also the way for those who have no key left on the gamepad.
		Keeps = FMath::Max(Keeps, 12.f);
	}
	return Keeps;
}

void UBCHearingComponent::Bang(const FVector& At, float Decibels, AActor* By, bool bBlast)
{
	UWorld* World = GetWorld();
	if (!World || !GetOwner()->HasAuthority())
	{
		return;
	}
	const float Fall = bBlast ? 30.f : 20.f;
	// Nobody further away than this can be hurt, whatever is around them.
	const double Reach = 100.0 * FMath::Pow(10.f, FMath::Max(0.f, Decibels + 16.f - Harmless) / Fall);
	const AActor* OtherCar = ClosedCarOf(By);
	float Room = -1.f;
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Person = *It;
		const FVector Head = Person->GetActorLocation() + FVector(0.0, 0.0, 62.0);
		const double Distance = FVector::Dist(Head, At);
		if (Distance > Reach || (!Cast<IBCCharacterInterface>(Person) && !Cast<IBCAIPerson>(Person)))
		{
			continue;
		}
		const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Person);
		if (Body && Body->GetCondition() == EBCCondition::Dead)
		{
			continue;
		}
		const FVector Way = (Head - At).GetSafeNormal();
		float There = Decibels - Fall * FMath::LogX(10.f, static_cast<float>(FMath::Max(Distance, 60.0) / 100.0));
		if (By && By != Person && !bBlast)
		{
			// Before the muzzle it is louder than behind it.
			There += 4.f * FMath::Max(0.f, static_cast<float>(FVector::DotProduct(Way, By->GetActorForwardVector())));
		}
		const AActor* Car = ClosedCarOf(Person);
		if (Car && Car == OtherCar)
		{
			There += 12.f;
		}
		else
		{
			There -= Car ? 12.f : 0.f;
			if (There + 11.f <= Harmless)
			{
				continue;
			}
			FHitResult Wall;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCHearingWall), false, By);
			Params.AddIgnoredActor(Person);
			// A little out of the floor, so that a charge that lies on it is not behind it.
			const bool bWall = World->LineTraceSingleByObjectType(Wall, At + FVector(0.0, 0.0, 15.0), Head, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
			if (bWall)
			{
				There -= 22.f;
			}
			else if (!Car)
			{
				Room = Room < 0.f ? Closeness(At + FVector(0.0, 0.0, 15.0), By) : Room;
				There += Room;
			}
		}
		Strain(Person, There - Shelter(Person, FindEars(PlayerOf(Person)), bBlast));
	}
}

void UBCHearingComponent::Strain(APawn* Person, float Decibels)
{
	if (Decibels <= Harmless)
	{
		return;
	}
	const float Dose = FMath::Pow(FMath::Clamp((Decibels - Harmless) / 30.f, 0.f, 1.f), 1.5f);
	const double Time = Now();
	FStrain& Mine = Strains.FindOrAdd(Person);
	const float Before = BCHearing::LevelAt(Mine.ClearAt, Time);
	// Many small bangs add up, but never to what one great one does: a pistol in the open ends at a few seconds, however often it is fired.
	const float Most = FMath::Min(1.f, 0.08f + 1.7f * Dose);
	const float After = FMath::Max(Before, FMath::Min(Most, FMath::Max(Before, Dose) + 0.35f * FMath::Min(Before, Dose)));
	if (Time - Mine.BangAt > 0.3)
	{
		Mine.Before = Mine.ClearAt;
	}
	Mine.BangAt = Time;
	Mine.ClearAt = FMath::Max(Mine.ClearAt, Time + BCHearing::SecondsFrom(After));
	if (BCTestMap::IsTownGame(GetWorld()))
	{
		// A few seconds, whatever it was.
		Mine.ClearAt = FMath::Min(Mine.ClearAt, Time + 6.0);
	}

	APlayerState* Player = PlayerOf(Person);
	if (Player && After > 0.1f)
	{
		EditEars(Player).ClearAt = static_cast<float>(Mine.ClearAt);
	}
	if (Before < BCHearing::Deaf && After >= BCHearing::Deaf)
	{
		// Seen from outside: a shake of the head, a finger in the ear. Without the clip nothing happens.
		IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
		if (Body && !Body->IsAimingNow() && !Body->GetSeat().Vehicle && (!Fighter || Fighter->GetCondition() == EBCCondition::Able))
		{
			Body->PlayClip(TEXT("ears_ring"), true, false, 1.f);
		}
	}
}

// ---------------------------------------------------------------- hands and cotton

bool UBCHearingComponent::ToggleCotton(APlayerState* Player)
{
	if (!Player || !GetOwner()->HasAuthority())
	{
		return false;
	}
	FBCPlayerEars& Mine = EditEars(Player);
	Mine.bCotton = !Mine.bCotton;
	return Mine.bCotton;
}

void UBCHearingComponent::SetHands(APlayerState* Player, bool bOver)
{
	const FBCPlayerEars* Mine = FindEars(Player);
	if (!Player || (Mine && Mine->bHands) == bOver)
	{
		return;
	}
	const IBCPlayerInterface* Owner = Cast<IBCPlayerInterface>(Player->GetPlayerController());
	APawn* Person = Owner ? Owner->GetPlayerCharacter() : nullptr;
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
	if (bOver)
	{
		const AActor* Seat = Body ? Body->GetSeat().Vehicle.Get() : nullptr;
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Seat);
		if (!Body || !Fighter || Fighter->GetCondition() != EBCCondition::Able || Body->GetHoldStance() == EBCHoldStance::Carry || (Car && Car->GetOccupant(0) == Person))
		{
			return;
		}
		Fighter->SetHolstered(true);
	}
	EditEars(Player).bHands = bOver;
	if (Body)
	{
		if (bOver)
		{
			Body->PlayClip(CoverClip, true, true, 1.f);
		}
		else
		{
			Body->StopClip(CoverClip);
		}
	}
}

void UBCHearingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bProvides)
	{
		// One tick late on purpose: this one changes what the others have offered, so it has to come after them.
		if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
		{
			Things->RegisterProvider(this);
			bProvides = true;
		}
	}
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->PlayerState)
		{
			continue;
		}
		if (!Controller->FindComponentByClass<UBCEarsInputComponent>())
		{
			UBCEarsInputComponent* Keys = NewObject<UBCEarsInputComponent>(Controller, TEXT("EarsInput"));
			Keys->SetIsReplicated(true);
			Controller->AddInstanceComponent(Keys);
			Keys->RegisterComponent();
		}
		const FBCPlayerEars* Mine = FindEars(Controller->PlayerState);
		if (Mine && Mine->bHands)
		{
			// Two hands are two hands: whoever draws, falls or takes the wheel lets go.
			const IBCPlayerInterface* Owner = Cast<IBCPlayerInterface>(Controller);
			const APawn* Person = Owner ? Owner->GetPlayerCharacter() : nullptr;
			const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
			if (!Fighter || !Fighter->IsHolstered() || Fighter->GetCondition() != EBCCondition::Able || Controller->GetPawn() != Person)
			{
				SetHands(Controller->PlayerState, false);
			}
		}
	}
	CleanIn -= DeltaTime;
	if (CleanIn <= 0.f)
	{
		CleanIn = 20.f;
		const double Time = Now();
		for (auto It = Strains.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value().ClearAt < Time)
			{
				It.RemoveCurrent();
			}
		}
		if (Ears.RemoveAll([Time](const FBCPlayerEars& One) { return !One.Player || (One.ClearAt < Time && !One.bCotton && !One.bHands); }) > 0)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCHearingComponent, Ears, this);
		}
	}
}

// ---------------------------------------------------------------- talking to somebody who hears nothing

void UBCHearingComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	// Only the server knows how others hear. A guest is offered the talk, and learns the answer when they try.
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Target.Actor.Get());
	if (!Person || !GetOwner()->HasAuthority() || !Person->IsAliveAndUp() || CanHear(Target.Actor))
	{
		return;
	}
	for (FBCInteractOption& Option : Out)
	{
		// Holding somebody or searching them needs no words. Asking, telling and buying do.
		const bool bWords = Option.Action == TEXT("legend_told") || Option.Action == TEXT("eco_shop")
			// The list of BCInteraction for people: 0 talk, 4 tell them to run, 8 keep quiet.
			|| (Option.Action == TEXT("person") && (Option.Payload == 0 || Option.Payload == 4 || Option.Payload == 8));
		if (bWords && Option.Refusal.IsEmpty())
		{
			Option.Refusal = NSLOCTEXT("BCHearing", "Deafened", "\"WHAT?\" They point at their ears");
		}
	}
}

bool UBCHearingComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	return false;
}

// ---------------------------------------------------------------- the key

UBCEarsInputComponent::UBCEarsInputComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	SetIsReplicatedByDefault(true);
}

void UBCEarsInputComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	if (!Controller || !Controller->IsLocalController() || !Keys)
	{
		return;
	}
	const FKey Key = Keys->GetKey(BCInput::CoverEars, false);
	const bool bDown = Key.IsValid() && Controller->IsInputKeyDown(Key);
	const double Time = GetWorld()->GetTimeSeconds();
	if (bDown != bAsked && Time >= NextAsk)
	{
		bAsked = bDown;
		NextAsk = Time + 0.15;
		ServerHands(bDown);
	}
}

void UBCEarsInputComponent::ServerHands_Implementation(bool bOver)
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const AGameStateBase* State = GetWorld()->GetGameState();
	UBCHearingComponent* Hearing = State ? State->FindComponentByClass<UBCHearingComponent>() : nullptr;
	if (Controller && Hearing)
	{
		Hearing->SetHands(Controller->PlayerState, bOver);
	}
}
