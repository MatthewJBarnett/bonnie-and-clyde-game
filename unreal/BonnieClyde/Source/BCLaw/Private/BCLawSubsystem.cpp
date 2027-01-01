#include "BCLawSubsystem.h"

#include "BCReady.h"

#include "BCCsv.h"
#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLawCourts.h"
#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawHunter.h"
#include "BCLawMan.h"
#include "BCLawPlayerComponent.h"
#include "BCLawRoadNet.h"
#include "BCLawSettings.h"
#include "BCLawStateComponent.h"
#include "BCLawWitnesses.h"
#include "BCSight.h"
#include "BCTestMap.h"
#include "CollisionQueryParams.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Stats/Stats.h"

// ---- Life of the system

bool UBCLawSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCLawSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCLawSubsystem, STATGROUP_Tickables);
}

bool UBCLawSubsystem::IsAuthority() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client;
}

double UBCLawSubsystem::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

double UBCLawSubsystem::Day() const
{
	const ABCGameState* GameState = GetWorld()->GetGameState<ABCGameState>();
	return GameState ? GameState->Day + GameState->Hour / 24.0 : 0.0;
}

bool UBCLawSubsystem::IsNight() const
{
	if (const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this))
	{
		return Sky->IsNight();
	}
	const ABCGameState* GameState = GetWorld()->GetGameState<ABCGameState>();
	return GameState && (GameState->Hour < 6.f || GameState->Hour > 19.5f);
}

float UBCLawSubsystem::Difficulty() const
{
	return FMath::Clamp(GetDefault<UBCLawSettings>()->Difficulty, 0.3f, 2.f);
}

void UBCLawSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	BCReady::Watch(TEXT("law"), this, [this](FString& Words)
	{
		if (!IsAuthority())
		{
			Words = TEXT("works on the computer of the host");
			return BCReady::EAnswer::NotNow;
		}
		Words = bReady ? FString::Printf(TEXT("at work, listens to %d kinds of events"), Listeners.Num()) : FString(TEXT("has not started: no crime has a consequence"));
		return bReady && !Listeners.IsEmpty() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	StartUp();
}

void UBCLawSubsystem::StartUp()
{
	AGameStateBase* GameState = GetWorld()->GetGameState();
	UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	if (bReady || !IsAuthority() || !GameState || !Data)
	{
		return;
	}
	// Made by the game state from the list of services, before anything else begins.
	StateComponent = GameState->FindComponentByClass<UBCLawStateComponent>();
	if (!StateComponent.IsValid())
	{
		return;
	}
	bReady = true;
	RoadNet = MakeShared<FBCLawRoadNet>(GetWorld());
	WitnessDesk = MakeShared<FBCLawWitnesses>(*this);
	Dispatch = MakeShared<FBCLawDirector>(*this);
	Jail = MakeShared<FBCLawCustody>(*this);
	Rumours = MakeShared<FBCLawCourts>(*this);
	Hamer = MakeShared<FBCLawHunter>(*this);

	WitnessDesk->StartUp(*Data);
	Rumours->StartUp(*Data);
	Hamer->StartUp(*Data);
	ListenToEvents();
	RefreshRoster();
}

void UBCLawSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		for (const FListener& Listener : Listeners)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Listeners.Reset();
	bReady = false;
	Super::Deinitialize();
}

void UBCLawSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Law);
	Super::Tick(DeltaTime);
	if (!IsAuthority())
	{
		return;
	}
	if (!bReady)
	{
		StartUp();
		return;
	}
	if ((RosterIn -= DeltaTime) <= 0.f)
	{
		RosterIn = 1.f;
		RefreshRoster();
		Hamer->Tick(1.f);
	}
	if (!IsSuppressed())
	{
		TickSight(DeltaTime);
	}
	if ((FastIn -= DeltaTime) <= 0.f)
	{
		const float Step = 0.2f;
		FastIn = Step;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
		{
			if (!IsSuppressed())
			{
				TickSearch(*Pair.Value, Step);
				TickRegions(*Pair.Value, Step);
			}
		}
		TickHelp(Step);
		RefreshHeat();
	}
	if ((SlowIn -= DeltaTime) <= 0.f)
	{
		SlowIn = 6.f;
		TickMemory();
		Rumours->Tick();
		ShareMood();
	}
	WitnessDesk->Tick(DeltaTime);
	Jail->Tick(DeltaTime);
	Hamer->Run(DeltaTime);
	Dispatch->Tick(DeltaTime);
	if ((PublishIn -= DeltaTime) <= 0.f)
	{
		PublishIn = 0.2f;
		PublishPlayers();
	}
}

// ---- People

void UBCLawSubsystem::RefreshRoster()
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}
	TSet<FName> Present;
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(PlayerState);
		if (!Player || Player->IsOnlyASpectator())
		{
			continue;
		}
		const FName Temporary(*FString::Printf(TEXT("player_%d"), Player->GetPlayerId()));
		const FName Id = Player->CastId.IsNone() ? Temporary : Player->CastId;
		if (Id != Temporary && !Outlaws.Contains(Id))
		{
			// They have picked a character now: what they did before comes along.
			TSharedPtr<FBCOutlaw> Early;
			if (Outlaws.RemoveAndCopyValue(Temporary, Early) && Early.IsValid())
			{
				LeaveCrew(*Early);
				Early->Id = Id;
				Outlaws.Add(Id, Early);
			}
		}
		else if (Id != Temporary && Outlaws.Contains(Temporary))
		{
			// Back in an old skin: whatever happened in the moments before is added to it.
			TSharedPtr<FBCOutlaw> Early;
			if (Outlaws.RemoveAndCopyValue(Temporary, Early) && Early.IsValid())
			{
				LeaveCrew(*Early);
				FBCOutlaw* Old = FindOutlaw(Id);
				Old->Personal = FMath::Max(Old->Personal, Early->Personal);
				Old->Bounty += Early->Bounty;
			}
		}
		TSharedPtr<FBCOutlaw>& Slot = Outlaws.FindOrAdd(Id);
		if (!Slot.IsValid())
		{
			Slot = MakeShared<FBCOutlaw>();
			Slot->Id = Id;
			Slot->Region = NAME_None;
		}
		FBCOutlaw& Outlaw = *Slot;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
		{
			if (Pair.Value.IsValid() && Pair.Key != Id && Pair.Value->PlayerState.Get() == PlayerState)
			{
				Pair.Value->PlayerState = nullptr;
				Pair.Value->bPlayer = false;
			}
		}
		Outlaw.bPlayer = true;
		if (Outlaw.PlayerState.Get() != PlayerState)
		{
			// Whoever dropped out in a scene, or on the way through the back door, is no longer there. Nobody else could take this back.
			Outlaw.SuppressedBy.Reset();
		}
		Outlaw.PlayerState = PlayerState;
		// The person, also while the controller possesses a car.
		APawn* Pawn = Player->GetPawn();
		if (const IBCPlayerInterface* Controls = Cast<IBCPlayerInterface>(Player->GetOwner()))
		{
			if (APawn* Person = Controls->GetPlayerCharacter())
			{
				Pawn = Person;
			}
		}
		const bool bNewPawn = Pawn && Outlaw.Pawn.Get() != Pawn;
		Outlaw.Pawn = Pawn;
		Present.Add(Id);
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
		{
			// One body, one name.
			if (Pawn && Pair.Key != Id && Pair.Value->Pawn.Get() == Pawn)
			{
				Pair.Value->Pawn = nullptr;
			}
		}

		if (!PlayerState->FindComponentByClass<UBCLawPlayerComponent>())
		{
			UBCLawPlayerComponent* Component = NewObject<UBCLawPlayerComponent>(PlayerState, TEXT("LawPlayer"));
			Component->SetIsReplicated(true);
			PlayerState->AddInstanceComponent(Component);
			Component->RegisterComponent();
		}
		if (bNewPawn && Outlaw.Custody == EBCCustody::Jailed)
		{
			Jail->Reattach(Outlaw);
		}
	}

	Observers.Reset();
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* Pawn = *It;
		if (Pawn->GetPlayerState())
		{
			continue;
		}
		if (const FBCLawMan* Officer = Dispatch->FindMan(Pawn))
		{
			if (Officer->IsActive() && !Officer->bLurking)
			{
				Observers.Add(Pawn);
			}
			continue;
		}
		if (const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Pawn))
		{
			const FName Id = Suspect->GetOutlawId();
			if (!Id.IsNone() && !Present.Contains(Id))
			{
				TSharedPtr<FBCOutlaw>& Slot = Outlaws.FindOrAdd(Id);
				if (!Slot.IsValid())
				{
					Slot = MakeShared<FBCOutlaw>();
					Slot->Id = Id;
				}
				Slot->bPlayer = false;
				Slot->PlayerState = nullptr;
				Slot->Pawn = Pawn;
				Present.Add(Id);
			}
			if (!Id.IsNone())
			{
				continue;
			}
		}
		if (IsLaw(Pawn) && NearestPlayer(Pawn->GetActorLocation()) < 120.f)
		{
			Observers.Add(Pawn);
		}
	}
}

FBCOutlaw* UBCLawSubsystem::FindOutlaw(FName Id) const
{
	const TSharedPtr<FBCOutlaw>* Found = Outlaws.Find(Id);
	return Found ? Found->Get() : nullptr;
}

FBCOutlaw* UBCLawSubsystem::OutlawOfPlayer(const APlayerState* Player)
{
	if (!Player || !bReady)
	{
		return nullptr;
	}
	// Somebody who joined within the last second is not known yet; the roster never changes while it is being read.
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		if (Pair.Value->PlayerState.Get() == Player)
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}

FBCOutlaw* UBCLawSubsystem::OutlawOf(const AActor* Actor)
{
	AActor* Current = const_cast<AActor*>(Actor);
	for (int32 Hop = 0; Hop < 4 && IsValid(Current); ++Hop)
	{
		if (const APawn* Pawn = Cast<APawn>(Current))
		{
			if (const APlayerState* Player = Pawn->GetPlayerState())
			{
				return OutlawOfPlayer(Player);
			}
			for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
			{
				if (Pair.Value->Pawn.Get() == Pawn)
				{
					return Pair.Value.Get();
				}
			}
		}
		if (const AController* Controller = Cast<AController>(Current))
		{
			Current = Controller->GetPawn();
			continue;
		}
		if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Current))
		{
			APawn* Driver = Vehicle->GetVehicleDriver();
			if (!Driver || Driver == Current)
			{
				return nullptr;
			}
			Current = Driver;
			continue;
		}
		AActor* Next = Current->GetInstigator();
		if (!Next || Next == Current)
		{
			Next = Current->GetOwner();
		}
		Current = Next;
	}
	return nullptr;
}

AActor* UBCLawSubsystem::CarOf(const FBCOutlaw& Outlaw)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn)
	{
		return nullptr;
	}
	if (BCLaw::Find<IBCLawVehicleInterface>(Pawn))
	{
		return Pawn;
	}
	const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Pawn);
	return Suspect ? Suspect->GetLawVehicle() : nullptr;
}

FBCLawLook UBCLawSubsystem::LookOf(const FBCOutlaw& Outlaw)
{
	FBCLawLook Look;
	if (const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Outlaw.Pawn.Get()))
	{
		Look = Suspect->GetLawLook();
	}
	if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(CarOf(Outlaw)))
	{
		Vehicle->GetVehicleLook(Look);
	}
	return Look;
}

FBCLawBody UBCLawSubsystem::BodyOf(const FBCOutlaw& Outlaw)
{
	if (const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Outlaw.Pawn.Get()))
	{
		return Suspect->GetLawBody();
	}
	FBCLawBody Body;
	Body.bAlive = Outlaw.Pawn.IsValid();
	return Body;
}

void UBCLawSubsystem::PutOutOfCar(const FBCOutlaw& Outlaw)
{
	APawn* Pawn = Outlaw.Pawn.Get();
	if (IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Pawn))
	{
		Suspect->LeaveVehicleForLaw();
	}
	else if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Pawn))
	{
		// The car itself is possessed while driving.
		if (IBCLawSuspectInterface* Driver = BCLaw::Find<IBCLawSuspectInterface>(Vehicle->GetVehicleDriver()))
		{
			Driver->LeaveVehicleForLaw();
		}
	}
}

bool UBCLawSubsystem::IsLaw(const AActor* Actor)
{
	AActor* Mutable = const_cast<AActor*>(Actor);
	if (!IsValid(Mutable))
	{
		return false;
	}
	if (const IBCLawWitnessInterface* Witness = BCLaw::Find<IBCLawWitnessInterface>(Mutable))
	{
		return Witness->IsLawman();
	}
	if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Mutable))
	{
		const APawn* Driver = Vehicle->GetVehicleDriver();
		return Driver && Driver != Mutable && IsLaw(Driver);
	}
	return false;
}

void UBCLawSubsystem::LetSpeak(AActor* Person, const TCHAR* Line)
{
	if (IBCAIPerson* Speaker = Cast<IBCAIPerson>(Person))
	{
		Speaker->Say(FString(Line));
	}
}

bool UBCLawSubsystem::IsCitizen(AActor* Actor)
{
	// Nobody rings the sheriff over a dead gangster.
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor);
	return Cast<APawn>(Actor) && !BCLaw::Find<IBCLawVehicleInterface>(Actor) && (!Person || (Person->GetFaction() != EBCAIFaction::Criminal && Person->GetFaction() != EBCAIFaction::Gang));
}

float UBCLawSubsystem::Mod(const FBCOutlaw& Outlaw, const TCHAR* Key)
{
	return BCLawTables::CastMod(this, Outlaw.Id, Key);
}

// ---- Heat

float UBCLawSubsystem::HeatOf(const FBCOutlaw& Outlaw) const
{
	float Heat = Outlaw.Personal;
	if (const FBCCrewFile* Crew = Crews.Find(Outlaw.CrewId))
	{
		Heat = FMath::Max(Heat, Crew->Heat * Outlaw.Involvement);
	}
	return FMath::Clamp(Heat, 0.f, 5.f);
}

FBCCrewFile* UBCLawSubsystem::CrewOf(const FBCOutlaw& Outlaw)
{
	return Outlaw.CrewId != 0 ? Crews.Find(Outlaw.CrewId) : nullptr;
}

void UBCLawSubsystem::SetPersonal(FBCOutlaw& Outlaw, float Heat)
{
	Outlaw.Personal = FMath::Clamp(Heat, 0.f, 5.f);
	if (Outlaw.Personal > 0.f && Outlaw.Personal < 1.f)
	{
		Outlaw.Personal = 0.f;
	}
	// A member's own trouble rubs off on the crew, but less than their own.
	if (FBCCrewFile* Crew = CrewOf(Outlaw))
	{
		Crew->Heat = FMath::Max(Crew->Heat, Outlaw.Personal * 0.6f);
	}
}

void UBCLawSubsystem::Associate(FBCOutlaw& Principal, FBCOutlaw& Other, float Involvement)
{
	if (&Principal == &Other)
	{
		return;
	}
	if (Principal.CrewId == 0)
	{
		FBCCrewFile Crew;
		Crew.Id = NextCrewId++;
		Crew.Heat = Principal.Personal;
		Crew.Members.Add(Principal.Id);
		Principal.CrewId = Crew.Id;
		Principal.Involvement = 1.f;
		Crews.Add(Crew.Id, Crew);
	}
	const int32 KeepId = Principal.CrewId;
	if (Other.CrewId != 0 && Other.CrewId != KeepId)
	{
		// Two files turn out to be one gang.
		const FBCCrewFile Old = Crews.FindAndRemoveChecked(Other.CrewId);
		FBCCrewFile& Keep = Crews.FindChecked(KeepId);
		Keep.Heat = FMath::Max(Keep.Heat, Old.Heat);
		for (const FName Member : Old.Members)
		{
			Keep.Members.AddUnique(Member);
			if (FBCOutlaw* Joined = FindOutlaw(Member))
			{
				Joined->CrewId = KeepId;
			}
		}
	}
	FBCCrewFile& File = Crews.FindChecked(KeepId);
	File.Members.AddUnique(Other.Id);
	if (Other.CrewId == 0)
	{
		Other.Involvement = 0.f;
	}
	Other.CrewId = KeepId;
	Other.Involvement = FMath::Clamp(FMath::Max(Other.Involvement, Involvement), 0.f, 1.f);
}

void UBCLawSubsystem::LeaveCrew(FBCOutlaw& Outlaw)
{
	if (FBCCrewFile* Crew = CrewOf(Outlaw))
	{
		Crew->Members.Remove(Outlaw.Id);
		if (Crew->Members.Num() < 2)
		{
			for (const FName Member : Crew->Members)
			{
				if (FBCOutlaw* Last = FindOutlaw(Member))
				{
					// The one left keeps the heat they shared.
					Last->Personal = HeatOf(*Last);
					Last->CrewId = 0;
					Last->Involvement = 0.f;
				}
			}
			Crews.Remove(Outlaw.CrewId);
		}
	}
	Outlaw.CrewId = 0;
	Outlaw.Involvement = 0.f;
}

void UBCLawSubsystem::ClearOutlaw(FBCOutlaw& Outlaw, bool bEvaded, bool bForgetRegions)
{
	Outlaw.bEvaded = bEvaded;
	LeaveCrew(Outlaw);
	Outlaw.Personal = 0.f;
	if (!bEvaded)
	{
		Outlaw.Bulletin = FBCLawBulletin();
	}
	if (bForgetRegions)
	{
		Outlaw.Memory.Reset();
	}
	RefreshHeat();
}

void UBCLawSubsystem::RefreshHeat()
{
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		const float Before = Outlaw.Shown;
		float Heat = HeatOf(Outlaw);
		if (Heat < 1.f)
		{
			Heat = 0.f;
		}
		if (FMath::IsNearlyEqual(Heat, Before, 0.001f))
		{
			continue;
		}
		Outlaw.Shown = Heat;
		Outlaw.Peak = FMath::Max(Outlaw.Peak, Heat);
		Raise(TEXT("BC.Event.Law.Heat"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, Outlaw.Id, Heat);

		if (Before < 1.f && Heat >= 1.f)
		{
			Outlaw.PursuitStart = Now();
			Outlaw.SettledUntilDay = -1.0;
			if (Outlaw.DispatchAt < Now())
			{
				Outlaw.DispatchAt = Now() + 4.0;
			}
			Outlaw.NextBlockAt = Now() + 25.0;
			Outlaw.bEvaded = false;
			++Stats.Pursuits;
			if (!Outlaw.bSeen)
			{
				if (Outlaw.LastSeen.IsNearlyZero() && Outlaw.Pawn.IsValid())
				{
					Outlaw.LastSeen = Outlaw.Pawn->GetActorLocation();
				}
				BeginSearch(Outlaw, Outlaw.LastSeen);
			}
		}
		if (FMath::FloorToInt32(Heat) > FMath::FloorToInt32(Before))
		{
			static const TCHAR* Who[] = { TEXT(""), TEXT("Two officers"), TEXT("County deputies"), TEXT("State police"), TEXT("Texas Rangers"), TEXT("Armed citizens and the National Guard") };
			const TCHAR* const Sent = Who[FMath::Clamp(FMath::FloorToInt32(Heat), 1, 5)];
			static int32 Turn = 0;
			switch (Turn++ % 4)
			{
			case 0: Say(TEXT("Dispatcher"), FString::Printf(TEXT("Calling all cars. %s are on the way."), Sent), Outlaw.Id); break;
			case 1: Say(TEXT("Dispatcher"), FString::Printf(TEXT("%s are coming to help."), Sent), Outlaw.Id); break;
			case 2: Say(TEXT("Dispatcher"), FString::Printf(TEXT("Keep looking. %s are on the road."), Sent), Outlaw.Id); break;
			default: Say(TEXT("Dispatcher"), FString::Printf(TEXT("%s will be there soon."), Sent), Outlaw.Id); break;
			}
		}
		if (Heat < 1.f && Before >= 1.f)
		{
			if (!Outlaw.Region.IsNone() && Outlaw.bEvaded)
			{
				Outlaw.Memory.Add(Outlaw.Region, FVector2D(FMath::Max(Before, Outlaw.Peak * 0.7f), Day()));
			}
			if (Outlaw.bEvaded)
			{
				++Outlaw.Escapes;
				++Stats.Escapes;
				Say(FString(), TEXT("You got away"), Outlaw.Id);
				if (IBCWordInterface* Word = IBCWordInterface::Get(this))
				{
					// The men come home, and write down what they saw last.
					FBCWordNote Note;
					Note.Kind = EBCWordKind::Sighting;
					Note.Crime = TEXT("escape");
					Note.Truth = { Outlaw.Id };
					const FName Office = Word->OfficeAt(Outlaw.LastSeen);
					Note.Names = Word->OfficeNames(Office, Outlaw.Id) ? Note.Truth : TArray<FName>();
					Note.Look = Outlaw.Bulletin.Cars.Num() > 0 ? Outlaw.Bulletin.Cars[0] : FBCLawLook();
					Note.Look.Outfit = Outlaw.Bulletin.Outfit;
					Note.bFace = Outlaw.Bulletin.bFace;
					Note.Position = Outlaw.LastSeen;
					Note.Place = PlaceId(Outlaw.LastSeen);
					Note.Who = TEXT("an officer");
					Note.Stars = FMath::Max(1.f, Outlaw.Peak * 0.7f);
					Word->Learn(Note, Office, EBCWordChannel::Seen);
				}
				Hamer->NoteEscape(Outlaw);
			}
			Raise(TEXT("BC.Event.Law.Cleared"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, Outlaw.Id, Outlaw.Peak);
			Outlaw.bSearching = false;
			Outlaw.bSeen = false;
			Outlaw.bLethal = false;
			Outlaw.bGaveUp = false;
			Outlaw.Recognition = 0.f;
			Outlaw.SeenTime = -1.0e9;
			// The next chase begins anew: no pause left over from this one, and no search in the direction of this car.
			Outlaw.NextUnitAt = 0.0;
			Outlaw.LastVelocity = FVector::ZeroVector;
			Outlaw.Peak = 0.f;
			Outlaw.DispatchAt = 0.0;
			Outlaw.WaveSize = Outlaw.WaveLeft = 0;
			Outlaw.bWaveCame = false;
			Outlaw.Tally.Reset();
			WitnessDesk->Forget(Outlaw.Id);
			Dispatch->StandDown(Outlaw.Id);
		}
	}
}

int32 UBCLawSubsystem::FederalStars(const FBCOutlaw& Outlaw)
{
	return Outlaw.Federal >= 85.f ? 3 : Outlaw.Federal >= 55.f ? 2 : Outlaw.Federal >= 30.f ? 1 : 0;
}

void UBCLawSubsystem::AddFederal(FBCOutlaw& Outlaw, float Amount)
{
	const int32 Before = FederalStars(Outlaw);
	Outlaw.Federal = FMath::Clamp(Outlaw.Federal + Amount, 0.f, 100.f);
	if (FederalStars(Outlaw) > Before)
	{
		Say(FString(), TEXT("Federal agents are looking for you now"), Outlaw.Id);
	}
}

void UBCLawSubsystem::ApplyReport(FBCLawIncident& Incident, const TMap<FName, FBCLawLook>& Named, AActor* DirectWitness, const FString& Via)
{
	TArray<FBCOutlaw*> Principals;
	const FBCCrimeSpec* WorstCrime = nullptr;
	// The office that looks after this place has it now, and nobody else.
	IBCWordInterface* Word = IBCWordInterface::Get(this);
	const IBCLegendInterface* Legend = IBCLegendInterface::Get(this);
	const FName Office = Word ? Word->OfficeAt(Incident.Location) : NAME_None;
	FBCWordNote Note;
	for (const TPair<FName, FBCLawLook>& Pair : Named)
	{
		FBCOutlaw* Outlaw = FindOutlaw(Pair.Key);
		FBCOffence* Offence = Incident.Offenders.Find(Pair.Key);
		if (!Outlaw || !Offence || Outlaw->Custody != EBCCustody::Free)
		{
			continue;
		}
		if (Offence->Heat > 0.f)
		{
			const float Current = HeatOf(*Outlaw);
			const float Slower = Current >= 3.f ? 0.55f : Current >= 2.f ? 0.75f : 1.f;
			const float Raised = FMath::Min(FMath::Max(Offence->Cap, Current + 0.04f), Current + Offence->Heat * Slower);
			SetPersonal(*Outlaw, FMath::Max(FMath::Max(1.f, Offence->Floor), FMath::Max(Current, Raised)));
			Outlaw->bLethal |= Offence->bViolent;
			// A description is not a name. Somebody has to know the face, or the drawer has it already.
			const bool bNamed = !Pair.Value.bMasked && (!Word || Word->OfficeNames(Office, Outlaw->Id) || FMath::FRand() < 0.12f + (Legend ? Legend->GetFaceKnown(Outlaw->Id) : 1.f));
			Note.Truth.AddUnique(Outlaw->Id);
			if (bNamed)
			{
				Note.Names.AddUnique(Outlaw->Id);
			}
			if (Note.Look.Outfit.IsNone() || Pair.Value.HasCar())
			{
				Note.Look = Pair.Value;
			}
			Note.bFace |= !Pair.Value.bMasked;
			Note.Stars = FMath::Max3(Note.Stars, Offence->Floor, FMath::Min(Outlaw->Personal, 5.f));
			const float Bounty = bNamed ? Offence->Bounty : 0.f;
			if (Bounty > 0.f)
			{
				Outlaw->Bounty += Bounty;
				Raise(TEXT("BC.Event.Law.Bounty"), Outlaw->GetPawn(), nullptr, Incident.Location, Outlaw->Id, Outlaw->Bounty);
			}
			if (Offence->Federal > 0.f)
			{
				AddFederal(*Outlaw, Offence->Federal);
			}
			Principals.Add(Outlaw);
			const FBCCrimeSpec& Crime = BCLawTables::GetCrime(Offence->Worst);
			if (!WorstCrime || Crime.Add > WorstCrime->Add)
			{
				WorstCrime = &Crime;
			}
			const float Delay = DirectWitness ? 2.f : 5.f;
			Outlaw->DispatchAt = Outlaw->Shown >= 1.f ? FMath::Min(Outlaw->DispatchAt, Now() + Delay) : Now() + Delay;
		}
		if (!Offence->Helped.IsNone())
		{
			FBCOutlaw* Helped = FindOutlaw(Offence->Helped);
			if (Helped && HeatOf(*Helped) >= 1.f)
			{
				Associate(*Helped, *Outlaw, Offence->Involvement);
			}
			Offence->Helped = NAME_None;
		}
		Describe(*Outlaw, Pair.Value, !Pair.Value.bMasked);
		if (!Outlaw->bSeen)
		{
			Outlaw->LastSeen = Incident.Location;
			if (Outlaw->bSearching)
			{
				MoveSearch(*Outlaw, Incident.Location, 60.f);
			}
		}
		// Told once. Anything they do after this needs telling again.
		Offence->Heat = Offence->Floor = Offence->Bounty = Offence->Federal = Offence->WorstAdd = 0.f;
		Offence->bViolent = false;
		Offence->Worst = NAME_None;
	}

	for (int32 Index = 1; Index < Principals.Num(); ++Index)
	{
		bool bTogether = Incident.bJoint;
		if (!bTogether)
		{
			for (const TPair<FName, int32>& Done : Incident.Offenders.FindChecked(Principals[0]->Id).Counts)
			{
				bTogether |= Incident.Offenders.FindChecked(Principals[Index]->Id).Counts.Contains(Done.Key);
			}
		}
		if (bTogether)
		{
			Associate(*Principals[0], *Principals[Index], 1.f);
			if (FBCCrewFile* Crew = CrewOf(*Principals[0]))
			{
				Crew->Heat = FMath::Max3(Crew->Heat, Principals[0]->Personal, Principals[Index]->Personal);
			}
		}
	}

	if (WorstCrime && Word)
	{
		Note.Crime = WorstCrime->Id;
		Note.Position = Incident.Location;
		Note.Who = DirectWitness ? FString(TEXT("an officer")) : Incident.Caller.IsEmpty() ? FString(TEXT("a caller")) : Incident.Caller;
		Note.Sympathy = WorstCrime->Sympathy;
		Note.Weight = FMath::Clamp(WorstCrime->Add * 0.7f, 0.1f, 2.f);
		Note.Place = PlaceId(Incident.Location);
		Word->Learn(Note, Office, DirectWitness ? EBCWordChannel::Seen : EBCWordChannel::Call);
	}
	if (WorstCrime)
	{
		if (!DirectWitness)
		{
			Say(TEXT("Operator"), FString::Printf(TEXT("Somebody has reported a crime. %s, near %s, %s."), WorstCrime->Title, *PlaceName(Incident.Location), *Via));
		}
		Raise(TEXT("BC.Event.Law.Report"), Principals.Num() > 0 ? Principals[0]->GetPawn() : nullptr, DirectWitness, Incident.Location, WorstCrime->Id, static_cast<float>(Principals.Num()));
	}
	TArray<FBCOutlaw*> New;
	for (FBCOutlaw* Outlaw : Principals)
	{
		if (Outlaw->bPlayer && Outlaw->Shown < 1.f)
		{
			New.Add(Outlaw);
		}
	}
	RefreshHeat();
	for (const FBCOutlaw* Outlaw : New)
	{
		if (Outlaw->Shown >= 1.f && WorstCrime)
		{
			// On foot nobody hears the dispatcher, and the stars alone do not say why.
			Say(FString(), FString::Printf(TEXT("Wanted: you %s"), WorstCrime->Did), Outlaw->Id);
		}
	}
	if (DirectWitness)
	{
		for (FBCOutlaw* Outlaw : Principals)
		{
			Spot(*Outlaw, DirectWitness);
		}
	}
}

// ---- Being seen

void UBCLawSubsystem::Describe(FBCOutlaw& Outlaw, const FBCLawLook& Look, bool bFace)
{
	FBCLawBulletin& Bulletin = Outlaw.Bulletin;
	Outlaw.BulletinDay = Day();
	Bulletin.bFace |= bFace;
	if (Look.HasCar())
	{
		const int32 Known = Bulletin.Cars.IndexOfByPredicate([&Look](const FBCLawLook& Car) { return Car.Plate == Look.Plate && Car.CarModel == Look.CarModel; });
		if (Known == INDEX_NONE)
		{
			if (Bulletin.Cars.Num() > 0)
			{
				Say(TEXT("Dispatcher"), FString::Printf(TEXT("They're now in a %s. The license plate is %s."), *Look.CarModel.ToString().Replace(TEXT("_"), TEXT(" ")), *Look.Plate.ToString()), Outlaw.Id);
			}
			Bulletin.Cars.Insert(Look, 0);
			Bulletin.Cars.SetNum(FMath::Min(Bulletin.Cars.Num(), 3));
		}
		else
		{
			Bulletin.Cars[Known] = Look;
		}
	}
	else
	{
		Bulletin.Outfit = Look.Outfit;
		Bulletin.bMasked = Look.bMasked;
	}
}

float UBCLawSubsystem::Match(const FBCOutlaw& Outlaw) const
{
	const FBCLawLook Look = LookOf(Outlaw);
	const FBCLawBulletin& Bulletin = Outlaw.Bulletin;
	if (Look.HasCar())
	{
		float Best = 0.12f;
		for (const FBCLawLook& Car : Bulletin.Cars)
		{
			float Fit = 0.f;
			Fit += Car.CarModel == Look.CarModel ? 0.4f : 0.f;
			Fit += Car.CarColour == Look.CarColour ? 0.3f : 0.f;
			Fit += Car.Plate == Look.Plate ? 0.45f : 0.f;
			// Another colour is another car: nobody reads the plate from across the street.
			Fit = Car.CarColour == Look.CarColour ? Fit : FMath::Min(Fit, 0.44f);
			Best = FMath::Max(Best, Fit);
		}
		return FMath::Min(1.f, Best);
	}
	float Fit = Bulletin.Outfit.IsNone() ? 0.4f : Bulletin.Outfit == Look.Outfit ? 1.f : 0.28f;
	if (Look.bMasked)
	{
		// Nobody wears a mask to buy bread.
		Fit = FMath::Max(Fit, 0.85f);
	}
	else if (!Bulletin.bFace)
	{
		Fit *= 0.7f;
	}
	return Fit;
}

bool UBCLawSubsystem::CanSee(const AActor* Observer, const FBCOutlaw& Outlaw) const
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	// Hidden: under a bed, in a wardrobe, or taken out of a scene by a mission.
	if (!IsValid(Observer) || !Pawn || Pawn->IsHidden())
	{
		return false;
	}
	const AActor* Car = CarOf(Outlaw);
	const FBCLawBody Body = BodyOf(Outlaw);
	const double Metres = FVector::Dist(Observer->GetActorLocation(), Pawn->GetActorLocation()) / 100.0;
	const float Heat = HeatOf(Outlaw);
	const bool bHot = Now() - Outlaw.SeenTime < 4.0;
	// Posture and cover come from the character; darkness, corn and reeds from here.
	float Visible = FMath::Clamp(Body.Visibility, 0.05f, 1.f) * (IsNight() ? (Car ? 0.75f : 0.5f) : 1.f);
	if (const UBCWorldMapBase* Map = !Car && Body.bCrouching ? UBCWorldMapBase::Get(this) : nullptr)
	{
		Visible *= 1.f - 0.8f * FMath::Clamp(Map->GetConcealment(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y), 0.f, 1.f);
	}
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
	const float Air = Sky ? FMath::Clamp(Sky->SampleWeather(Pawn->GetActorLocation()).Visibility, 0.08f, 1.f) : 1.f;
	const float Range = (Car ? 150.f : 92.f) * (0.28f + 0.72f * Visible) * (bHot ? 1.35f : 1.f) * Air;
	if (Metres > Range)
	{
		return false;
	}
	const IBCAITarget* Eyes = Cast<IBCAITarget>(Observer);
	const AActor* OwnCar = Eyes ? Eyes->GetCurrentVehicle() : nullptr;
	if (Metres > 5.0 && !bHot)
	{
		const FVector Facing = OwnCar ? OwnCar->GetActorForwardVector() : Observer->GetActorForwardVector();
		const FVector To = (Pawn->GetActorLocation() - Observer->GetActorLocation()).GetSafeNormal2D();
		if (FVector::DotProduct(Facing, To) < (Heat >= 1.f ? -0.15 : 0.25))
		{
			return false;
		}
	}
	if (Metres < 1.5)
	{
		return true;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawSight), false);
	Query.AddIgnoredActor(Observer);
	Query.AddIgnoredActor(Pawn);
	if (Car)
	{
		Query.AddIgnoredActor(Car);
	}
	if (OwnCar)
	{
		Query.AddIgnoredActor(OwnCar);
	}
	const FVector Eye = Observer->GetActorLocation() + FVector(0.0, 0.0, OwnCar ? 40.0 : 65.0);
	const FVector Aim = Pawn->GetActorLocation() + FVector(0.0, 0.0, Body.bCrouching ? 10.0 : 55.0);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Aim, BCCollision::Sight, Query))
	{
		return true;
	}
	// People do not hide each other well enough to matter.
	return Cast<APawn>(Hit.GetActor()) != nullptr && !BCLaw::Find<IBCLawVehicleInterface>(Hit.GetActor());
}

void UBCLawSubsystem::TickSight(float DeltaTime)
{
	const int32 Count = Observers.Num();
	if (Count == 0)
	{
		return;
	}
	SightBudget = FMath::Min(SightBudget + DeltaTime * GetDefault<UBCLawSettings>()->SightTracesPerSecond, 48.f);
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	const int32 Turn = FMath::Min(Count, 8);
	const float Step = FMath::Min(0.5f, DeltaTime * Count / Turn);
	const double Time = Now();
	for (int32 Index = 0; Index < Turn && SightBudget >= 1.f; ++Index)
	{
		APawn* Observer = Observers[ObserverCursor++ % Count].Get();
		const FBCLawMan* Officer = Dispatch->FindMan(Observer);
		if (!Observer || (Officer && (!Officer->IsActive() || Officer->bLurking)))
		{
			continue;
		}
		// A copy of the keys: reporting a crime may add people.
		TArray<FName> Ids;
		Outlaws.GetKeys(Ids);
		for (const FName Id : Ids)
		{
			FBCOutlaw* Outlaw = FindOutlaw(Id);
			if (!Outlaw || !Outlaw->Pawn.IsValid() || Outlaw->IsAway() || Outlaw->Custody != EBCCustody::Free || Time < Outlaw->SafeUntil)
			{
				continue;
			}
			const float Heat = Outlaw->Shown;
			const double Metres = FVector::Dist(Observer->GetActorLocation(), Outlaw->Pawn->GetActorLocation()) / 100.0;
			if (Metres > 205.0 || !BodyOf(*Outlaw).bAlive)
			{
				continue;
			}
			// An officer knows what lies in the drawer of his own office, what he sees, and what he is told by those he rides with.
			const FName Office = Word ? Word->OfficeAt(Observer->GetActorLocation()) : NAME_None;
			const FVector2D* Remembered = Word ? nullptr : Outlaw->Memory.Find(Outlaw->Region);
			const bool bHunting = Officer && Officer->bHunterMan && (Word ? Word->OfficeStars(TEXT("hamer"), Outlaw->Id) > 0.f : Outlaw->Bounty > 0.f || Outlaw->Federal > 0.f);
			const bool bArmed = BodyOf(*Outlaw).bWeaponOut;
			const FBCLawUnit* Riding = Officer ? Dispatch->FindUnit(Officer->UnitId) : nullptr;
			const bool bSent = Riding && !Riding->TargetId.IsNone();
			const bool bAround = Time - Outlaw->SeenTime < 8.0 && FVector::DistSquared(Outlaw->LastSeen, Observer->GetActorLocation()) < FMath::Square(15000.0);
			if (Word && Heat >= 1.f && !bSent && !bHunting && !bArmed && !bAround && Word->OfficeStars(Office, Outlaw->Id) <= 0.f)
			{
				// Wanted in the next county, and nobody has rung this one.
				continue;
			}
			const float Filed = !Word ? 0.f : Word->OfficeFit(bHunting ? FName(TEXT("hamer")) : Office, Outlaw->Id, LookOf(*Outlaw));
			if (Heat < 1.f && !bHunting && !bArmed && (Word ? Filed <= 0.f : !Remembered && Outlaw->Bounty <= 0.f))
			{
				// Nothing against them: nobody looks twice.
				continue;
			}
			if (Heat < 1.f && !bHunting && !bArmed && Day() < Outlaw->SettledUntilDay)
			{
				continue;
			}
			SightBudget -= 1.f;
			if (!CanSee(Observer, *Outlaw))
			{
				continue;
			}
			// Raised hands say who it is.
			bool bKnown = Heat >= 1.f && (Time - Outlaw->SeenTime < 5.0 || Outlaw->bGaveUp);
			if (!bKnown)
			{
				float Interest = 1.f;
				if (Heat < 1.f && !bHunting)
				{
					Interest = Word ? FMath::Min(1.f, Filed + (bArmed ? 0.25f : 0.f)) : FMath::Min(1.f, (Remembered ? static_cast<float>(Remembered->X) * 0.22f : 0.f) + (Outlaw->Bounty > 0.f ? Rumours->BestFame(Outlaw->Id) * 0.35f : 0.f) + (bArmed ? 0.25f : 0.f));
				}
				const float Near = FMath::Clamp(1.9f - static_cast<float>(Metres) / 42.f, 0.12f, 1.9f);
				const float Alert = (0.45f + 0.16f * Heat) * (Heat >= 1.f && Metres < 14.0 ? 1.7f : 1.f) * (Time - Outlaw->LastShot < 4.0 ? 3.f : 1.f);
				Outlaw->Recognition = FMath::Min(1.2f, Outlaw->Recognition + Step * (Word && Heat < 1.f ? 1.f : Match(*Outlaw)) * Interest * Near * Alert * Difficulty());
				bKnown = Outlaw->Recognition >= 1.f;
			}
			if (!bKnown)
			{
				continue;
			}
			if (Outlaw->Shown < 1.f)
			{
				if (bHunting)
				{
					Hamer->Tripped(*Outlaw, *Observer, Officer->UnitId);
				}
				else
				{
					const bool bOnlyArmed = bArmed && (Word ? Filed < 0.3f : !Remembered && Outlaw->Bounty <= 0.f);
					if (IBCWordInterface* Desk = bOnlyArmed ? nullptr : IBCWordInterface::Get(this))
					{
						Desk->Remember(Outlaw->Id, Observer->GetActorLocation());
					}
					WitnessDesk->Record(BCLawTables::GetCrime(bOnlyArmed ? FName(TEXT("brandish")) : FName(TEXT("suspicion"))), *Outlaw, nullptr, Outlaw->Pawn->GetActorLocation(), 1.6f, NAME_None);
					static const TArray<FString> Armed = { TEXT("Put that gun down, slowly!"), TEXT("Put that gun away!"), TEXT("No guns in the street!"), TEXT("Drop the gun!") };
					static const TArray<FString> Known = { TEXT("I know your face. Stay where you are!"), TEXT("I know you! Stop!"), TEXT("Wait. I've seen you before."), TEXT("You there! Wait!") };
					if (IBCAIPerson* Speaker = Cast<IBCAIPerson>(Observer))
					{
						Speaker->SayOneOf(bOnlyArmed ? Armed : Known, true);
					}
				}
				Outlaw->Recognition = 0.6f;
				if (Outlaw->Shown < 1.f)
				{
					continue;
				}
			}
			Spot(*Outlaw, Observer);
		}
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		if (Time - Pair.Value->SeenTime > 1.0 && Pair.Value->Recognition > 0.f)
		{
			Pair.Value->Recognition = FMath::Max(0.f, Pair.Value->Recognition - DeltaTime * 0.06f);
		}
	}
}

void UBCLawSubsystem::Spot(FBCOutlaw& Outlaw, AActor* By)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (Outlaw.Shown < 1.f || !Pawn)
	{
		return;
	}
	const double Time = Now();
	if (Time - Outlaw.SeenTime > 6.0)
	{
		Outlaw.FirstSeen = Time;
	}
	if (!Outlaw.bSeen && Outlaw.bSearching)
	{
		Raise(TEXT("BC.Event.Law.Spotted"), Outlaw.GetPawn(), By, Pawn->GetActorLocation(), Outlaw.Id, Outlaw.Shown);
		if (By)
		{
			static const TArray<FString> Calls = { TEXT("There they go!"), TEXT("I can see them! Over there!"), TEXT("That's them! Follow me!"), TEXT("They're getting away!"), TEXT("Look! There they are!"), TEXT("I've found them! Come here, quickly!"), TEXT("Stop them!"), TEXT("They're in front of us!"), TEXT("There!"), TEXT("That's them!"), TEXT("Over here!"), TEXT("I see them!"), TEXT("After them!"), TEXT("They're here!") };
			if (IBCAIPerson* Speaker = Cast<IBCAIPerson>(By))
			{
				Speaker->SayOneOf(Calls, true);
			}
		}
	}
	Outlaw.bSearching = false;
	Outlaw.SeenTime = Time;
	Outlaw.bSeen = true;
	Outlaw.Recognition = 1.f;
	Outlaw.LastSeen = Pawn->GetActorLocation();
	const AActor* Car = CarOf(Outlaw);
	Outlaw.LastVelocity = Car ? Car->GetVelocity() : Pawn->GetVelocity();
	const FBCLawLook Look = LookOf(Outlaw);
	Describe(Outlaw, Look, !Look.bMasked);
	const FBCLawMan* Man = Dispatch->FindMan(By);
	if (Man && Man->bHunterMan)
	{
		Hamer->NoteSighting();
	}
}

void UBCLawSubsystem::BeginSearch(FBCOutlaw& Outlaw, const FVector& Where)
{
	const bool bCar = CarOf(Outlaw) != nullptr || Outlaw.LastVelocity.Size2D() > 800.0;
	Outlaw.bSearching = true;
	Outlaw.ZoneCentre = Where;
	Outlaw.ZoneRadius = 55.f + Outlaw.Shown * 16.f;
	Outlaw.ZoneMax = bCar ? 210.f + Outlaw.Shown * 62.f : 105.f + Outlaw.Shown * 34.f;
	Outlaw.ZoneDrift = bCar ? Outlaw.LastVelocity.GetClampedToMaxSize2D(1800.0) : FVector::ZeroVector;
	Outlaw.ZoneDriftTime = 0.f;
	Outlaw.SearchTime = 0.f;
	Outlaw.SearchNeed = 13.f + Outlaw.Shown * 11.f;
	Outlaw.NextSighting = Now() + 7.0;
}

void UBCLawSubsystem::MoveSearch(FBCOutlaw& Outlaw, const FVector& Where, float RadiusMetres)
{
	if (!Outlaw.bSearching)
	{
		BeginSearch(Outlaw, Where);
	}
	Outlaw.ZoneCentre = Where;
	Outlaw.ZoneRadius = RadiusMetres;
	Outlaw.ZoneDrift = FVector::ZeroVector;
	Outlaw.SearchTime *= 0.55f;
	Outlaw.LastSeen = Where;
}

void UBCLawSubsystem::TickSearch(FBCOutlaw& Outlaw, float DeltaTime)
{
	if (Outlaw.Shown < 1.f || Outlaw.Custody != EBCCustody::Free)
	{
		return;
	}
	const double Time = Now();
	if (Time - Outlaw.SeenTime > 1.6)
	{
		Outlaw.bSeen = false;
	}
	if (Outlaw.bSeen)
	{
		// Long, bloody chases bring more men.
		const float Rate = Outlaw.bLethal ? 0.0085f : 0.003f;
		const float Next = FMath::Min(5.f, Outlaw.Shown + Rate * DeltaTime);
		if (FMath::FloorToInt32(Next) == FMath::FloorToInt32(Outlaw.Shown) || Time - Outlaw.PursuitStart > 50.0)
		{
			Outlaw.Personal = FMath::Max(Outlaw.Personal, Next);
		}
		return;
	}
	if (!Outlaw.bSearching)
	{
		BeginSearch(Outlaw, Outlaw.LastSeen);
	}
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn || Outlaw.IsAway())
	{
		// Connection lost: the search waits with them.
		return;
	}
	if (Outlaw.bGaveUp)
	{
		// Whoever stands there with the hands up is not getting away: the search does not run out before somebody has come.
		Outlaw.ZoneCentre = Outlaw.LastSeen = Pawn->GetActorLocation();
		Outlaw.ZoneRadius = 20.f;
		return;
	}
	if (Outlaw.ZoneDriftTime < 7.f)
	{
		Outlaw.ZoneCentre += Outlaw.ZoneDrift * DeltaTime * 0.5;
		Outlaw.ZoneDriftTime += DeltaTime;
	}
	Outlaw.ZoneRadius = FMath::Min(Outlaw.ZoneMax, Outlaw.ZoneRadius + (Outlaw.ZoneMax > 200.f ? 9.f : 4.f) * DeltaTime);
	Outlaw.bInsideZone = FVector::Dist2D(Outlaw.ZoneCentre, Pawn->GetActorLocation()) < Outlaw.ZoneRadius * BCMetre;
	float Rate = 1.f;
	if (Outlaw.bInsideZone)
	{
		// In the middle of the search it takes long, unless one sits still under a roof where nobody sees them.
		const IBCEnvironmentInterface* Roofs = CarOf(Outlaw) ? nullptr : IBCEnvironmentInterface::Get(this);
		Rate = Roofs && Roofs->IsSheltered(Pawn->GetActorLocation(), Pawn) ? 0.7f : 0.32f;
	}
	if (Match(Outlaw) < 0.45f)
	{
		// Other clothes, another car, new paint: they are looking for somebody else.
		Rate *= 1.7f;
		const bool bChanged = CarOf(Outlaw) ? Outlaw.Bulletin.Cars.Num() > 0 : !Outlaw.Bulletin.Outfit.IsNone();
		if (bChanged && BCTestMap::IsTownGame(GetWorld()) && Time - FMath::Max(Outlaw.SeenTime, Outlaw.PursuitStart) > 4.0 && !Dispatch->OfficersNear(Pawn->GetActorLocation(), 38.f))
		{
			// In Grapevine that is the end of it, as soon as nobody has seen them for a moment.
			ClearOutlaw(Outlaw, true, false);
			return;
		}
	}
	if (IsNight())
	{
		Rate *= 1.2f;
	}
	if (Dispatch->OfficersNear(Pawn->GetActorLocation(), 38.f))
	{
		Rate *= 0.2f;
	}
	if (BCTestMap::IsTownGame(GetWorld()) && Outlaw.SeenTime < Outlaw.PursuitStart && !Outlaw.bWaveCame && Time - Outlaw.PursuitStart < 35.0)
	{
		// Nobody gets away from police who have not come yet.
		Rate = 0.f;
	}
	Outlaw.SearchTime += DeltaTime * Rate;
	// Two minutes without being seen are enough in Grapevine, wherever one hides.
	if (Outlaw.SearchTime >= Outlaw.SearchNeed || (BCTestMap::IsTownGame(GetWorld()) && Time - FMath::Max(Outlaw.SeenTime, Outlaw.PursuitStart) > 110.0))
	{
		ClearOutlaw(Outlaw, true, false);
		return;
	}
	if (Time > Outlaw.NextSighting)
	{
		Outlaw.NextSighting = Time + 7.0;
		WitnessDesk->Sighting(Outlaw);
	}
}

void UBCLawSubsystem::TickRegions(FBCOutlaw& Outlaw, float DeltaTime)
{
	const APawn* Pawn = Outlaw.Pawn.Get();
	if (!Pawn || Outlaw.Custody != EBCCustody::Free)
	{
		return;
	}
	const FName Here = BCLawTables::GetRegion(Pawn->GetActorLocation());
	if (Outlaw.Region.IsNone())
	{
		Outlaw.Region = Here;
		return;
	}
	if (Here == Outlaw.Region)
	{
		Outlaw.RegionTimer = 0.f;
		return;
	}
	// A second over the line, so that a road along the border does not flicker.
	Outlaw.RegionTimer += DeltaTime;
	if (Outlaw.RegionTimer < 1.1f)
	{
		return;
	}
	Outlaw.RegionTimer = 0.f;
	const FName From = Outlaw.Region;
	const float Heat = Outlaw.Shown;
	Outlaw.Region = Here;
	Raise(TEXT("BC.Event.Law.StateLine"), Outlaw.GetPawn(), nullptr, Pawn->GetActorLocation(), Here, Heat);
	if (Heat < 1.f)
	{
		const FVector2D* Remembered = Outlaw.Memory.Find(Here);
		if (Remembered && Remembered->X >= 1.5 && !IBCWordInterface::Get(this))
		{
			Say(FString(), FString::Printf(TEXT("The police in %s know you"), *BCLawTables::GetRegionName(Here)), Outlaw.Id);
		}
		return;
	}
	++Stats.Crossings;
	Outlaw.Memory.Add(From, FVector2D(Heat, Day()));
	if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(CarOf(Outlaw)))
	{
		if (Vehicle->IsVehicleStolen())
		{
			// The Dyer Act: a stolen car over a state line is Washington's business.
			AddFederal(Outlaw, 4.f);
		}
	}
	Hamer->NoteCrossing(Outlaw);
	Dispatch->StateLine(Outlaw, From);
	const float Federal = FMath::Min(Heat, static_cast<float>(FederalStars(Outlaw)));
	const FString Name = BCLawTables::GetRegionName(From);
	if (Federal >= 1.f)
	{
		LeaveCrew(Outlaw);
		Outlaw.Personal = Federal;
		Say(FString(), FString::Printf(TEXT("State line: %s police turn back, agents don't"), *Name), Outlaw.Id);
	}
	else
	{
		Say(FString(), FString::Printf(TEXT("State line: the %s police turn back"), *Name), Outlaw.Id);
		ClearOutlaw(Outlaw, false, false);
	}
}

void UBCLawSubsystem::TickMemory()
{
	const double Today = Day();
	if (LastMemoryDay < 0.0)
	{
		LastMemoryDay = Today;
	}
	const double Passed = FMath::Clamp(Today - LastMemoryDay, 0.0, 30.0);
	LastMemoryDay = Today;
	if (Passed <= 0.0)
	{
		return;
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		for (auto It = Outlaw.Memory.CreateIterator(); It; ++It)
		{
			It.Value().X -= Passed * 0.55;
			if (It.Value().X <= 0.0)
			{
				It.RemoveCurrent();
			}
		}
		Outlaw.Federal = FMath::Max(0.f, Outlaw.Federal - static_cast<float>(Passed) * 0.35f);
		if (Outlaw.Shown < 1.f && Today - Outlaw.BulletinDay > 4.0)
		{
			Outlaw.Bulletin = FBCLawBulletin();
		}
	}
}

void UBCLawSubsystem::TickHelp(float DeltaTime)
{
	// Driving a hunted man away under the eyes of the police is help. Sitting beside him is not.
	TSet<FBCOutlaw*> Driving;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		FBCOutlaw& Wanted = *Pair.Value;
		AActor* Car = Wanted.Shown >= 1.f && Wanted.bSeen ? CarOf(Wanted) : nullptr;
		if (!Car || Car->GetVelocity().Size2D() < 800.0)
		{
			continue;
		}
		const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
		FBCOutlaw* Driver = Vehicle ? OutlawOf(Vehicle->GetVehicleDriver()) : nullptr;
		if (!Driver || Driver == &Wanted || HeatOf(*Driver) >= HeatOf(Wanted) * 0.85f || Driving.Contains(Driver))
		{
			continue;
		}
		Driving.Add(Driver);
		Driver->SharedCarTime += DeltaTime;
		if (Driver->SharedCarTime >= 5.f)
		{
			Driver->SharedCarTime = 0.f;
			Driver->LastSeen = Wanted.LastSeen;
			Associate(Wanted, *Driver, 0.85f);
			Describe(*Driver, LookOf(*Driver), !LookOf(*Driver).bMasked);
			Say(TEXT("Dispatcher"), TEXT("The driver's helping them. Arrest everybody in the car."), Driver->Id);
		}
	}
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		if (Pair.Value->SharedCarTime > 0.f && !Driving.Contains(Pair.Value.Get()))
		{
			Pair.Value->SharedCarTime = FMath::Max(0.f, Pair.Value->SharedCarTime - DeltaTime * 0.5f);
		}
	}
}

FBCOutlaw* UBCLawSubsystem::TargetFor(const FVector& From, FName Region, bool bCrossesLines, bool bWithDown) const
{
	FBCOutlaw* Best = nullptr;
	double BestScore = TNumericLimits<double>::Max();
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		const APawn* Pawn = Outlaw.Pawn.Get();
		if (!Pawn || Outlaw.IsAway() || Outlaw.Shown < 1.f || Outlaw.Custody != EBCCustody::Free || (!bCrossesLines && Outlaw.Region != Region))
		{
			continue;
		}
		const FBCLawBody Body = BodyOf(Outlaw);
		if (!Body.bAlive || (Body.bDown && !bWithDown))
		{
			continue;
		}
		const double Score = FVector::Dist(From, Pawn->GetActorLocation()) / 100.0 + (Outlaw.bSeen ? 0.0 : 180.0) + (Outlaw.bPlayer ? 0.0 : 14.0) + (Body.bDown ? 45.0 : 0.0) - (Now() < Outlaw.LuredUntil ? 110.0 : 0.0);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = &Outlaw;
		}
	}
	return Best;
}

float UBCLawSubsystem::NearestPlayer(const FVector& Where) const
{
	double Best = 1.0e9;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		if (Pair.Value->bPlayer && Pair.Value->Pawn.IsValid())
		{
			Best = FMath::Min(Best, FVector::Dist(Where, Pair.Value->Pawn->GetActorLocation()) / 100.0);
		}
	}
	return static_cast<float>(Best);
}

bool UBCLawSubsystem::IsUnseen(const FVector& Where, float MinimumMetres) const
{
	BCSight::FAsk Ask;
	Ask.Range = 30000.0;
	Ask.Never = MinimumMetres * 100.0;
	return !BCSight::IsSeen(GetWorld(), Where, Ask);
}

bool UBCLawSubsystem::FindGround(FVector& InOutPoint) const
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	InOutPoint.Z = Map->GetGroundHeight(InOutPoint.X, InOutPoint.Y);
	FBCWaterSample Water;
	return !Map->GetWater(InOutPoint, Water) || Water.Depth < 40.f;
}

// ---- Voices

void UBCLawSubsystem::Say(const FString& Speaker, const FString& Text, FName About)
{
	const FBCOutlaw* Whom = About.IsNone() ? nullptr : FindOutlaw(About);
	const bool bOnTheAir = Speaker == TEXT("Dispatcher") || Speaker == TEXT("Operator");
	if (bOnTheAir && !Whom)
	{
		// About nobody in particular. The same rule for each of them: only who has a set, or a policeman near.
		TArray<FName> InEarshot;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
		{
			if (Pair.Value.IsValid() && Pair.Value->bPlayer && Pair.Value->Pawn.IsValid())
			{
				InEarshot.Add(Pair.Key);
			}
		}
		for (const FName Ear : InEarshot)
		{
			Say(Speaker, Text, Ear);
		}
		return;
	}
	if (bOnTheAir && Whom && Whom->Pawn.IsValid() && !CarOf(*Whom) && !Dispatch->OfficersNear(Whom->Pawn->GetActorLocation(), 45.f))
	{
		// The police talk to their cars. One needs a set in a car of one's own, or theirs close by, to hear it.
		return;
	}
	if (UBCLawStateComponent* Component = StateComponent.Get())
	{
		Component->AddNotice(Speaker, Text, About);
	}
}

void UBCLawSubsystem::Raise(const TCHAR* Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount)
{
	UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>();
	FBCEvent Event;
	Event.Id = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (!Events || !Event.Id.IsValid())
	{
		return;
	}
	Event.Instigator = Instigator;
	Event.Target = Target;
	Event.Position = Where;
	Event.Name = Name;
	Event.Amount = Amount;
	Events->Broadcast(Event);
}

bool UBCLawSubsystem::TakeMoney(FBCOutlaw& Outlaw, int64 Cents, const TCHAR* Reason)
{
	// The player state announces the change itself; the reason is for whoever keeps the books.
	ABCPlayerState* Player = Cast<ABCPlayerState>(Outlaw.PlayerState.Get());
	if (!Player || Cents < 0 || !Player->AddMoney(-Cents))
	{
		return false;
	}
	Raise(TEXT("BC.Event.Law.Paid"), Outlaw.GetPawn(), nullptr, Outlaw.LastSeen, FName(Reason), static_cast<float>(Cents));
	return true;
}

FName UBCLawSubsystem::PlaceId(const FVector& Where) const
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Files = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	if (!Files)
	{
		return NAME_None;
	}
	const FBCLocation* Best = nullptr;
	double BestDistance = 9000.0;
	// Not "Files ? GetLocations() : TMap()": that copies the whole map, and Best then points into the copy, which is gone after the loop.
	for (const TPair<FName, FBCLocation>& Pair : Files->GetLocations())
	{
		const double Distance = FVector::Dist2D(Pair.Value.Position, Where);
		if (Pair.Value.Radius <= 0.f && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = &Pair.Value;
		}
	}
	return Best ? Best->Id : NAME_None;
}

void UBCLawSubsystem::Misdirect(FName OutlawId, const FVector& Where, float Trust)
{
	FBCOutlaw* Outlaw = FindOutlaw(OutlawId);
	if (Outlaw && Outlaw->Shown >= 1.f && !Outlaw->bSeen && FMath::FRand() < Trust)
	{
		MoveSearch(*Outlaw, Where, 60.f);
		// They have further to go than they think.
		Outlaw->SearchTime = FMath::Max(Outlaw->SearchTime, Outlaw->SearchNeed * 0.6f);
	}
}

FString UBCLawSubsystem::PlaceName(const FVector& Where) const
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FBCLocation* Best = nullptr;
	double BestDistance = 9000.0;
	if (Data)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Distance = FVector::Dist2D(Pair.Value.Position, Where);
			if (Pair.Value.Radius > 0.f)
			{
				if (!Best && Distance < Pair.Value.Radius)
				{
					Best = &Pair.Value;
				}
			}
			else if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = &Pair.Value;
			}
		}
	}
	return Best ? Data->GetPlaceText(Best->Id) : FString::Printf(TEXT("the %s back roads"), *BCLawTables::GetRegionName(BCLawTables::GetRegion(Where)));
}

// ---- Entry points

void UBCLawSubsystem::ReportCrime(const FBCCrimeReport& Report)
{
	if (!IsAuthority() || !bReady || IsSuppressed())
	{
		return;
	}
	FBCOutlaw* Offender = OutlawOf(Report.Offender);
	if (!Offender || Offender->IsAway() || Offender->Custody == EBCCustody::Jailed)
	{
		return;
	}
	const FBCCrimeSpec* Crime = &BCLawTables::GetCrime(Report.Crime);
	if (Report.Victim && IsLaw(Report.Victim))
	{
		if (Crime->Id == TEXT("murder"))
		{
			Crime = &BCLawTables::GetCrime(TEXT("murder_cop"));
		}
		else if (Crime->Id == TEXT("assault"))
		{
			Crime = &BCLawTables::GetCrime(TEXT("assault_cop"));
		}
	}
	const FVector Where = !Report.Location.IsNearlyZero() ? Report.Location : Report.Offender ? Report.Offender->GetActorLocation() : FVector::ZeroVector;
	const double Time = Now();
	Recent.RemoveAll([Time](const FRecentCrime& Old) { return Time - Old.Time > (BCLawTables::GetCrime(Old.Crime).Floor > 0.f ? 20.0 : 2.5); });
	for (const FRecentCrime& Old : Recent)
	{
		if (Old.Crime == Crime->Id && Old.Outlaw == Offender->Id && FVector::Dist2D(Old.Location, Where) < 2500.0 && (!Report.Victim || Old.Victim.Get() == Report.Victim))
		{
			return;
		}
	}
	FRecentCrime& New = Recent.AddDefaulted_GetRef();
	New.Crime = Crime->Id;
	New.Outlaw = Offender->Id;
	New.Victim = Report.Victim.Get();
	New.Location = Where;
	New.Time = Time;

	if (Crime->Id == TEXT("murder"))
	{
		++Offender->CiviliansKilled;
	}
	Hamer->NoteCrime(*Offender, *Crime);
	WitnessDesk->Record(*Crime, *Offender, Report.Victim, Where, FMath::Clamp(Report.Severity, 0.2f, 3.f), Report.LocationId);
}

void UBCLawSubsystem::ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help)
{
	if (!IsAuthority() || !bReady || IsSuppressed())
	{
		return;
	}
	FBCOutlaw* HelperOutlaw = OutlawOf(Helper);
	FBCOutlaw* HelpedOutlaw = OutlawOf(Helped);
	if (!HelperOutlaw || !HelpedOutlaw || HelperOutlaw == HelpedOutlaw || (HelpedOutlaw->Shown < 1.f && HelpedOutlaw->Custody == EBCCustody::Free))
	{
		return;
	}
	float Involvement = 0.6f;
	switch (Help)
	{
	case EBCLawHelp::DroveCar:
		Involvement = 0.85f;
		break;
	case EBCLawHelp::FiredAtLaw:
		Involvement = 1.f;
		break;
	case EBCLawHelp::FreedPrisoner:
		Involvement = 0.9f;
		break;
	case EBCLawHelp::Revived:
		// Mercy is not much of a crime.
		Involvement = 0.45f;
		break;
	default:
		break;
	}
	WitnessDesk->RecordHelp(*HelperOutlaw, *HelpedOutlaw, Involvement, Helper->GetActorLocation());
}

void UBCLawSubsystem::SetHeat(const APlayerState* Player, float Stars)
{
	FBCOutlaw* Outlaw = OutlawOfPlayer(Player);
	if (!Outlaw)
	{
		return;
	}
	if (Stars < 1.f)
	{
		ClearOutlaw(*Outlaw, false, false);
		return;
	}
	if (Outlaw->Pawn.IsValid() && Outlaw->Shown < 1.f)
	{
		Outlaw->LastSeen = Outlaw->Pawn->GetActorLocation();
	}
	if (Stars < Outlaw->Shown)
	{
		LeaveCrew(*Outlaw);
	}
	if (IBCWordInterface* Word = Stars > Outlaw->Shown + 0.5f ? IBCWordInterface::Get(this) : nullptr)
	{
		// A mission, or somebody else, says that they are wanted here: then the office here has a paper that says so.
		FBCWordNote Note;
		Note.Kind = EBCWordKind::Sighting;
		Note.Crime = TEXT("warrant");
		Note.Names = { Outlaw->Id };
		Note.Truth = Note.Names;
		Note.Look = LookOf(*Outlaw);
		Note.bFace = !Note.Look.bMasked;
		Note.Position = Outlaw->LastSeen;
		Note.Place = PlaceId(Outlaw->LastSeen);
		Note.Who = TEXT("the sheriff");
		Note.Stars = Stars;
		Word->Learn(Note, Word->OfficeAt(Outlaw->LastSeen), EBCWordChannel::Seen);
	}
	SetPersonal(*Outlaw, Stars);
	RefreshHeat();
}

void UBCLawSubsystem::ClearHeat(const APlayerState* Player)
{
	if (FBCOutlaw* Outlaw = OutlawOfPlayer(Player))
	{
		ClearOutlaw(*Outlaw, false, false);
	}
}

void UBCLawSubsystem::SetSuppressed(FName Reason, bool bSuppressed, const APlayerState* Who)
{
	FBCOutlaw* Outlaw = Who ? OutlawOfPlayer(Who) : nullptr;
	if (Who && !Outlaw)
	{
		return;
	}
	TSet<FName>& Reasons = Outlaw ? Outlaw->SuppressedBy : SuppressedBy;
	if (bSuppressed)
	{
		Reasons.Add(Reason);
	}
	else
	{
		Reasons.Remove(Reason);
	}
}

void UBCLawSubsystem::OnOfficerHurt(FBCLawMan& Officer, AActor* Source, bool bDied)
{
	if (!bReady)
	{
		return;
	}
	if (Officer.bEssential && (bDied || Officer.GetHealthShare() < 0.3f))
	{
		Hamer->NoteHurt();
	}
	FBCOutlaw* Outlaw = OutlawOf(Source);
	if (!Outlaw)
	{
		return;
	}
	Outlaw->LastSeen = Outlaw->Pawn.IsValid() ? Outlaw->Pawn->GetActorLocation() : Outlaw->LastSeen;
	if (bDied)
	{
		++Outlaw->OfficersKilled;
	}
	// Shooting at the men who chase a friend.
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		const FBCOutlaw& Friend = *Pair.Value;
		const bool bAlreadyTogether = Friend.CrewId != 0 && Friend.CrewId == Outlaw->CrewId;
		if (&Friend != Outlaw && !bAlreadyTogether && Friend.Shown >= 1.f && Friend.Pawn.IsValid() && FVector::Dist(Friend.Pawn->GetActorLocation(), Officer.GetActorLocation()) < 8000.0)
		{
			ReportHelp(Source, Friend.Pawn.Get(), EBCLawHelp::FiredAtLaw);
			break;
		}
	}
	FBCCrimeReport Report;
	Report.Crime = bDied ? FName(TEXT("murder_cop")) : FName(TEXT("assault_cop"));
	Report.Offender = Source;
	Report.Victim = Officer.Pawn.Get();
	Report.Location = Officer.GetActorLocation();
	ReportCrime(Report);
	// Whoever is shot at knows where it came from.
	if (Outlaw->Shown >= 1.f)
	{
		Spot(*Outlaw, bDied ? nullptr : Officer.Pawn.Get());
	}
}

void UBCLawSubsystem::NotifySleep(const APlayerState* Player, FName LocationId)
{
	if (FBCOutlaw* Outlaw = OutlawOfPlayer(Player))
	{
		Hamer->NoteSleep(*Outlaw, LocationId);
	}
}

void UBCLawSubsystem::PublishPlayers()
{
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		APlayerState* Player = Pair.Value->PlayerState.Get();
		UBCLawPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
		if (Component)
		{
			Component->Publish(*this, *Pair.Value);
		}
	}
	if (UBCLawStateComponent* Component = StateComponent.Get())
	{
		// That he has been hired was in the papers. How near he is, players know while they remember what stood in his notebook.
		const IBCWordInterface* Word = IBCWordInterface::Get(this);
		const bool bRead = !Word || (Word->GetDesk().Node == TEXT("hamer") && Day() * 24.0 - Word->GetDesk().Hours <= 72.0);
		Component->SetHunter(bRead ? Hamer->GetStage() : FMath::Min(Hamer->GetStage(), 1), Hamer->GetExpectedPlace());
	}
}

// ---- What other systems announce

void UBCLawSubsystem::ListenToEvents()
{
	UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>();
	if (!Events)
	{
		return;
	}
	const auto Listen = [this, Events](const TCHAR* Name, void (UBCLawSubsystem::*Function)(const FBCEvent&))
	{
		FListener Listener;
		Listener.Tag = FGameplayTag::RequestGameplayTag(FName(Name), false);
		if (Listener.Tag.IsValid())
		{
			Listener.Handle = Events->Listen(Listener.Tag, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
			Listeners.Add(Listener);
		}
	};
	Listen(TEXT("BC.Event.Crime"), &UBCLawSubsystem::OnCrimeEvent);
	Listen(TEXT("BC.Event.Combat.Shot"), &UBCLawSubsystem::OnShotEvent);
	Listen(TEXT("BC.Event.Combat.Death"), &UBCLawSubsystem::OnDeathEvent);
	Listen(TEXT("BC.Event.Combat.Damage"), &UBCLawSubsystem::OnDamageEvent);
	Listen(TEXT("BC.Event.Combat.Explosion"), &UBCLawSubsystem::OnExplosionEvent);
	Listen(TEXT("BC.Event.Combat.Surrendered"), &UBCLawSubsystem::OnSurrenderEvent);
	Listen(TEXT("BC.Event.Combat.Revived"), &UBCLawSubsystem::OnRevivedEvent);
	Listen(TEXT("BC.Event.Character.Revived"), &UBCLawSubsystem::OnRevivedEvent);
	Listen(TEXT("BC.Event.Character.Respawned"), &UBCLawSubsystem::OnRespawnedEvent);
	Listen(TEXT("BC.Event.AI.Arrest"), &UBCLawSubsystem::OnArrestEvent);
	Listen(TEXT("BC.Event.Vehicle.HitPerson"), &UBCLawSubsystem::OnRunOverEvent);
	Listen(TEXT("BC.Event.Interaction.BagTaken"), &UBCLawSubsystem::OnBagEvent);
	Listen(TEXT("BC.Event.Vehicle.Horn"), &UBCLawSubsystem::OnHornEvent);
	Listen(TEXT("BC.Event.Robbery.Start"), &UBCLawSubsystem::OnRobberyEvent);
	Listen(TEXT("BC.Event.Robbery.Books"), &UBCLawSubsystem::OnBooksEvent);
}

void UBCLawSubsystem::OnCrimeEvent(const FBCEvent& Event)
{
	FBCCrimeReport Report;
	Report.Crime = Event.Name;
	Report.Offender = Event.Instigator;
	Report.Victim = Event.Target;
	Report.Location = Event.Position;
	Report.Severity = Event.Amount > 0.f ? Event.Amount : 1.f;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnShotEvent(const FBCEvent& Event)
{
	FBCOutlaw* Outlaw = OutlawOf(Event.Instigator);
	if (!Outlaw)
	{
		return;
	}
	Outlaw->LastShot = Now();
	if (Outlaw->Shown >= 1.f && Dispatch->OfficersNear(Event.Position, 70.f))
	{
		Outlaw->bLethal = true;
		Outlaw->FiredAtLaw = Now();
	}
	if (const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this); Missions && Missions->IsFightingCrooks(Event.Instigator))
	{
		return;
	}
	FBCCrimeReport Report;
	Report.Crime = TEXT("gunfire");
	Report.Offender = Event.Instigator;
	Report.Location = Event.Position;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnDamageEvent(const FBCEvent& Event)
{
	if (FBCLawMan* Officer = Dispatch->FindMan(Event.Target))
	{
		OnOfficerHurt(*Officer, Event.Instigator, false);
		return;
	}
	if (Event.Name == TEXT("vehicle") || Event.Name == TEXT("crash"))
	{
		// OnRunOverEvent tells it. Not a second crime for the same bump, and none for whoever sat in the car.
		return;
	}
	// Outlaws hurting each other is their business.
	if (!IsCitizen(Event.Target) || OutlawOf(Event.Target))
	{
		return;
	}
	FBCCrimeReport Report;
	const bool bByCar = BCLaw::Find<IBCLawVehicleInterface>(Event.Instigator) != nullptr;
	Report.Crime = bByCar ? FName(TEXT("hit_and_run")) : FName(TEXT("assault"));
	Report.Offender = Event.Instigator;
	Report.Victim = Event.Target;
	Report.Location = Event.Position;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnDeathEvent(const FBCEvent& Event)
{
	if (FBCLawMan* Officer = Dispatch->FindMan(Event.Target))
	{
		OnOfficerHurt(*Officer, Event.Instigator, true);
		return;
	}
	if (!IsCitizen(Event.Target) || OutlawOf(Event.Target))
	{
		return;
	}
	FBCCrimeReport Report;
	Report.Crime = TEXT("murder");
	Report.Offender = Event.Instigator;
	Report.Victim = Event.Target;
	Report.Location = Event.Position;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnRespawnedEvent(const FBCEvent& Event)
{
	// Above 0: after an arrest, and SendHome has done all this.
	FBCOutlaw* Outlaw = Event.Amount <= 0.f && BCTestMap::IsTownGame(GetWorld()) ? OutlawOf(Event.Target) : nullptr;
	if (!Outlaw)
	{
		return;
	}
	// Died in handcuffs: those are off as well. The partner who comes along is as free as the player.
	if (Outlaw->Custody != EBCCustody::Free)
	{
		Jail->Release(*Outlaw);
	}
	ClearOutlaw(*Outlaw, false, false);
	WitnessDesk->Settle(Outlaw->Id);
	Outlaw->Memory.Remove(Outlaw->Region);
	Outlaw->Peak = 0.f;
	Outlaw->bGaveUp = false;
	Outlaw->SafeUntil = Now() + 20.0;
	Outlaw->SettledUntilDay = Day() + 1.0;
}

void UBCLawSubsystem::OnExplosionEvent(const FBCEvent& Event)
{
	Jail->OnBlast(Event.Position, 6.f);
	FBCCrimeReport Report;
	Report.Crime = TEXT("explosion");
	Report.Offender = Event.Instigator;
	Report.Location = Event.Position;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnRobberyEvent(const FBCEvent& Event)
{
	const FBCLawPhone* Place = WitnessDesk->FindPhone(Event.Name);
	FBCCrimeReport Report;
	Report.Crime = Place && Place->Type == TEXT("bank") ? FName(TEXT("bank_robbery")) : Place && Place->Type == TEXT("armory") ? FName(TEXT("armory")) : FName(TEXT("robbery"));
	Report.Offender = Event.Instigator;
	Report.Location = Event.Position;
	Report.LocationId = Event.Name;
	ReportCrime(Report);
	WitnessDesk->HurryAlarm(Event.Position);
}

void UBCLawSubsystem::OnBooksEvent(const FBCEvent& Event)
{
	// The mortgages of half the county, up the chimney. Nothing makes more friends. BCLife sends the word round; this is for a world without it.
	const FBCOutlaw* Outlaw = OutlawOf(Event.Instigator);
	if (Outlaw && !IBCWordInterface::Get(this))
	{
		Rumours->Spread(Outlaw->Id, TEXT("mortgages_burned"), 1.f, 2.f, Event.Position);
	}
}

void UBCLawSubsystem::OnHornEvent(const FBCEvent& Event)
{
	// One friend draws them away from the others: with a car of their own, and while the police see them.
	FBCOutlaw* Driver = Event.Instigator ? OutlawOf(Event.Instigator) : nullptr;
	if (Driver && Driver->bPlayer && Driver->Shown >= 1.f && Driver->bSeen)
	{
		Driver->LuredUntil = Now() + 14.0;
	}
}

void UBCLawSubsystem::OnRunOverEvent(const FBCEvent& Event)
{
	if (Event.Amount < 3.f)
	{
		return;
	}
	if (FBCLawMan* Officer = Dispatch->FindMan(Event.Target))
	{
		OnOfficerHurt(*Officer, Event.Instigator, false);
		return;
	}
	FBCCrimeReport Report;
	Report.Crime = TEXT("hit_and_run");
	Report.Offender = Event.Instigator;
	Report.Victim = Event.Target;
	Report.Location = Event.Position;
	ReportCrime(Report);
}

void UBCLawSubsystem::OnSurrenderEvent(const FBCEvent& Event)
{
	if (FBCOutlaw* Outlaw = OutlawOf(Event.Target))
	{
		Jail->Surrender(*Outlaw);
	}
}

void UBCLawSubsystem::OnRevivedEvent(const FBCEvent& Event)
{
	if (Event.Instigator && Event.Target)
	{
		ReportHelp(Event.Instigator, Event.Target, EBCLawHelp::Revived);
	}
}

void UBCLawSubsystem::OnArrestEvent(const FBCEvent& Event)
{
	if (FBCOutlaw* Outlaw = OutlawOf(Event.Instigator))
	{
		Jail->Take(*Outlaw, Cast<APawn>(Event.Target));
		return;
	}
	// Criminals of this world who are no players: handcuffs. Who they are and what they get is known to IBCMindInterface, which also has them led away.
	IBCAIPerson* Person = Cast<IBCAIPerson>(Event.Instigator);
	const IBCCombatantInterface* Body = Person ? IBCCombatantInterface::Get(Event.Instigator) : nullptr;
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	IBCMindInterface* Minds = IBCMindInterface::Get(this);
	if (!Minds || !Body || Person->GetFaction() != EBCAIFaction::Criminal || Body->GetCondition() == EBCCondition::Able || Body->GetCondition() == EBCCondition::Dead || (Missions && Missions->IsMissionActor(Event.Instigator)))
	{
		return;
	}
	Minds->Arrested(Event.Instigator);
	if (IBCAIPerson* Officer = Cast<IBCAIPerson>(Event.Target))
	{
		Officer->Say(TEXT("Put your hands behind your back, and get in the car."));
	}
}

void UBCLawSubsystem::OnBagEvent(const FBCEvent& Event)
{
	// Carrying out the money of a robbery that is still being talked about.
	FBCOutlaw* Carrier = OutlawOf(Event.Instigator);
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		const FBCOutlaw& Robber = *Pair.Value;
		if (Carrier && &Robber != Carrier && Robber.Shown >= 1.f && Robber.Pawn.IsValid() && (Robber.CrewId == 0 || Robber.CrewId != Carrier->CrewId) && FVector::Dist(Robber.Pawn->GetActorLocation(), Event.Position) < 8000.0)
		{
			ReportHelp(Event.Instigator, Robber.Pawn.Get(), EBCLawHelp::CarriedLoot);
			return;
		}
	}
}

void UBCLawSubsystem::ShareMood() const
{
	IBCAIService* People = IBCAIService::Get(this);
	if (!People)
	{
		return;
	}
	float Fame = 0.f;
	float Sympathy = 0.5f;
	float Heat = 0.f;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		if (Pair.Value->bPlayer)
		{
			Fame = FMath::Max(Fame, Rumours->BestFame(Pair.Key));
			Heat = FMath::Max(Heat, Pair.Value->Shown);
		}
	}
	// Sympathy is asked for town by town through GetOpinion; the legend is the middle it starts from.
	if (const IBCLegendInterface* Legend = IBCLegendInterface::Get(this))
	{
		Legend->GetPublicMood(Fame, Sympathy);
	}
	People->SetPublicMood(Fame, Sympathy, FMath::FloorToInt32(Heat));
}

// ---- Save

FString UBCLawSubsystem::ExportSave() const
{
	if (!bReady)
	{
		return FString();
	}
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("version"), 1);
	TArray<TSharedPtr<FJsonValue>> People;
	// What fades all the time would make the whole section new for every guest every ten seconds.
	const auto Fine = [](double Value) { return FMath::RoundToDouble(Value * 100.0) / 100.0; };
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Outlaws)
	{
		const FBCOutlaw& Outlaw = *Pair.Value;
		if (Outlaw.Id.ToString().StartsWith(TEXT("player_")))
		{
			continue;
		}
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("id"), Outlaw.Id.ToString());
		Entry->SetNumberField(TEXT("bounty"), Outlaw.Bounty);
		Entry->SetNumberField(TEXT("federal"), Fine(Outlaw.Federal));
		// Quitting is no way out of handcuffs: whoever wears them now is in the cell after loading.
		FName HeldJail;
		float HeldSentence = 0.f;
		int32 HeldFine = 0;
		const bool bHeld = Outlaw.Custody == EBCCustody::Held && Jail->Judge(Outlaw, HeldJail, HeldSentence, HeldFine);
		Entry->SetNumberField(TEXT("arrests"), Outlaw.Arrests + (bHeld ? 1 : 0));
		Entry->SetNumberField(TEXT("bribes"), Outlaw.Bribes);
		Entry->SetNumberField(TEXT("escapes"), Outlaw.Escapes);
		Entry->SetNumberField(TEXT("officers"), Outlaw.OfficersKilled);
		Entry->SetNumberField(TEXT("civilians"), Outlaw.CiviliansKilled);
		if (bHeld)
		{
			Entry->SetStringField(TEXT("jail"), HeldJail.ToString());
			Entry->SetNumberField(TEXT("sentence"), Fine(HeldSentence));
			Entry->SetNumberField(TEXT("fine"), HeldFine);
		}
		if (Outlaw.bPlayer && (bHeld || (Outlaw.Custody == EBCCustody::Jailed && Outlaw.Booking.bSearchDue)))
		{
			// Nobody has emptied their pockets yet.
			Entry->SetNumberField(TEXT("search"), Fine(FMath::Clamp(bHeld ? FMath::Max(Outlaw.Peak, Outlaw.Shown) : Outlaw.Booking.Stars, 1.f, 5.f)));
		}
		if (Outlaw.Custody == EBCCustody::Jailed)
		{
			Entry->SetStringField(TEXT("jail"), Outlaw.JailId.ToString());
			Entry->SetNumberField(TEXT("sentence"), Fine(Outlaw.SentenceLeft));
			Entry->SetNumberField(TEXT("fine"), Outlaw.Fine);
			// The questions are over after loading. What lies at the desk is still theirs.
			TArray<TSharedPtr<FJsonValue>> Property;
			for (const FBCItemStack& Thing : Outlaw.Booking.Property)
			{
				const TSharedRef<FJsonObject> Kept = MakeShared<FJsonObject>();
				Kept->SetStringField(TEXT("i"), Thing.Item.ToString());
				Kept->SetNumberField(TEXT("n"), Thing.Count);
				Property.Add(MakeShared<FJsonValueObject>(Kept));
			}
			Entry->SetArrayField(TEXT("property"), Property);
		}
		const FVector SackAt = Outlaw.Evidence.IsValid() ? Outlaw.Evidence->GetActorLocation() : Outlaw.EvidenceAt;
		if (!SackAt.IsZero())
		{
			Entry->SetNumberField(TEXT("sackX"), Fine(SackAt.X));
			Entry->SetNumberField(TEXT("sackY"), Fine(SackAt.Y));
		}
		const TSharedRef<FJsonObject> Memory = MakeShared<FJsonObject>();
		for (const TPair<FName, FVector2D>& Region : Outlaw.Memory)
		{
			if (!bHeld || Region.Key != Outlaw.Region)
			{
				Memory->SetNumberField(Region.Key.ToString(), Fine(Region.Value.X));
			}
		}
		if (!bHeld && Outlaw.Shown >= 1.f && !Outlaw.Region.IsNone())
		{
			// Saved in the middle of a chase: the state remembers it, the chase itself is not resumed.
			Memory->SetNumberField(Outlaw.Region.ToString(), Fine(Outlaw.Shown));
		}
		Entry->SetObjectField(TEXT("memory"), Memory);
		People.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root->SetArrayField(TEXT("people"), People);
	const TSharedRef<FJsonObject> Lines = MakeShared<FJsonObject>();
	for (const TPair<FName, double>& Line : WitnessDesk->GetCuts())
	{
		Lines->SetNumberField(Line.Key.ToString(), Line.Value);
	}
	Root->SetObjectField(TEXT("lines"), Lines);
	Rumours->Save(*Root);
	Hamer->Save(*Root);
	FString Out;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
	FJsonSerializer::Serialize(Root, Writer);
	return Out;
}

bool UBCLawSubsystem::ImportSave(const FString& Json)
{
	if (!IsAuthority() || Json.IsEmpty())
	{
		return false;
	}
	StartUp();
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!bReady || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>* People = nullptr;
	if (Root->TryGetArrayField(TEXT("people"), People) && People)
	{
		for (const TSharedPtr<FJsonValue>& Value : *People)
		{
			const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
			FString Id;
			if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("id"), Id) || Id.IsEmpty())
			{
				continue;
			}
			TSharedPtr<FBCOutlaw>& Slot = Outlaws.FindOrAdd(FName(*Id));
			if (!Slot.IsValid())
			{
				Slot = MakeShared<FBCOutlaw>();
				Slot->Id = FName(*Id);
			}
			FBCOutlaw& Outlaw = *Slot;
			double Number = 0.0;
			Outlaw.Bounty = Entry->TryGetNumberField(TEXT("bounty"), Number) ? static_cast<float>(Number) : 0.f;
			Outlaw.Federal = Entry->TryGetNumberField(TEXT("federal"), Number) ? static_cast<float>(Number) : 0.f;
			Outlaw.Arrests = Entry->TryGetNumberField(TEXT("arrests"), Number) ? static_cast<int32>(Number) : 0;
			Outlaw.Bribes = Entry->TryGetNumberField(TEXT("bribes"), Number) ? static_cast<int32>(Number) : 0;
			Outlaw.Escapes = Entry->TryGetNumberField(TEXT("escapes"), Number) ? static_cast<int32>(Number) : 0;
			Outlaw.OfficersKilled = Entry->TryGetNumberField(TEXT("officers"), Number) ? static_cast<int32>(Number) : 0;
			Outlaw.CiviliansKilled = Entry->TryGetNumberField(TEXT("civilians"), Number) ? static_cast<int32>(Number) : 0;
			const TSharedPtr<FJsonObject>* Memory = nullptr;
			Outlaw.Memory.Reset();
			if (Entry->TryGetObjectField(TEXT("memory"), Memory) && Memory)
			{
				for (const auto& Pair : (*Memory)->Values)
				{
					Outlaw.Memory.Add(FName(*Pair.Key), FVector2D(Pair.Value->AsNumber(), Day()));
				}
			}
			double SackY = 0.0;
			Outlaw.Evidence = nullptr;
			Outlaw.EvidenceAt = Entry->TryGetNumberField(TEXT("sackX"), Number) && Entry->TryGetNumberField(TEXT("sackY"), SackY) ? FVector(Number, SackY, 0.0) : FVector::ZeroVector;
			FString JailId;
			const bool bJailed = Entry->TryGetStringField(TEXT("jail"), JailId);
			if (Jail->IsShort())
			{
				// Also from an older version, which had cells here: free, without stars, in the street. And nobody is hunted right after loading.
				Outlaw.bHomeDue = bJailed;
				Outlaw.Custody = EBCCustody::Free;
				Outlaw.Memory.Reset();
				Outlaw.EvidenceAt = FVector::ZeroVector;
			}
			else if (bJailed)
			{
				Outlaw.JailId = FName(*JailId);
				Outlaw.SentenceLeft = Entry->TryGetNumberField(TEXT("sentence"), Number) ? FMath::Min(static_cast<float>(Number), GetDefault<UBCLawSettings>()->MaxSentence) : 30.f;
				Outlaw.Fine = Entry->TryGetNumberField(TEXT("fine"), Number) ? static_cast<int32>(Number) : 2500;
				Outlaw.Booking = FBCLawBooking();
				const TArray<TSharedPtr<FJsonValue>>* Property = nullptr;
				if (Entry->TryGetArrayField(TEXT("property"), Property))
				{
					for (const TSharedPtr<FJsonValue>& Thing : *Property)
					{
						const TSharedPtr<FJsonObject> Kept = Thing.IsValid() ? Thing->AsObject() : nullptr;
						FString Item;
						if (Kept.IsValid() && Kept->TryGetStringField(TEXT("i"), Item) && Kept->TryGetNumberField(TEXT("n"), Number))
						{
							FBCItemStack& Stack = Outlaw.Booking.Property.AddDefaulted_GetRef();
							Stack.Item = FName(*Item);
							Stack.Count = FMath::Clamp(static_cast<int32>(Number), 1, 1000);
						}
					}
				}
				if (Entry->TryGetNumberField(TEXT("search"), Number))
				{
					Jail->BookLater(Outlaw, static_cast<float>(Number));
				}
				Outlaw.Custody = EBCCustody::Jailed;
				Jail->Reattach(Outlaw);
			}
		}
	}
	const TSharedPtr<FJsonObject>* Lines = nullptr;
	if (Root->TryGetObjectField(TEXT("lines"), Lines) && Lines)
	{
		TMap<FName, double> Saved;
		for (const auto& Pair : (*Lines)->Values)
		{
			Saved.Add(FName(*Pair.Key), Pair.Value->AsNumber());
		}
		WitnessDesk->RestoreCuts(Saved);
	}
	Rumours->Load(*Root);
	Hamer->Load(*Root);
	return true;
}
