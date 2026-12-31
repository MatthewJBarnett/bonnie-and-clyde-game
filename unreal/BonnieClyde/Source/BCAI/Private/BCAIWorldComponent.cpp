#include "BCAIWorldComponent.h"

#include "BCAISettings.h"
#include "BCCrowdSubsystem.h"
#include "BCDataSubsystem.h"
#include "BCGangSubsystem.h"
#include "BCLaneGraph.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "BCTrafficSubsystem.h"
#include "BCSight.h"
#include "Camera/PlayerCameraManager.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCAIWorldComponent::UBCAIWorldComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UBCAIWorldComponent* UBCAIWorldComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCAIWorldComponent>() : nullptr;
}

void UBCAIWorldComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, Streets, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, StreetColumns, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, GraphChecksum, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, StreetsTurn, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, Scares, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, Exceptions, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, TakenParking, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, Companions, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCAIWorldComponent, CrewLine, Params);
}

void UBCAIWorldComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority() && Scares.Num() == 0)
	{
		Scares.SetNum(ScareCount);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Scares, this);
	}
}

// ---- streets

void UBCAIWorldComponent::StartStreets(int32 Towns, uint32 InChecksum)
{
	StreetColumns = static_cast<uint8>(FMath::Clamp(Towns + 1, 1, 255));
	Streets.Init(0, StreetColumns * EpochCount);
	GraphChecksum = InChecksum;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, StreetColumns, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Streets, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, GraphChecksum, this);
}

static int32 EpochRow(float ServerTime)
{
	const int32 Epoch = FMath::FloorToInt32(ServerTime / UBCAIWorldComponent::EpochSeconds);
	return ((Epoch % UBCAIWorldComponent::EpochCount) + UBCAIWorldComponent::EpochCount) % UBCAIWorldComponent::EpochCount;
}

void UBCAIWorldComponent::WriteEpoch(int32 Epoch, const TArray<float>& ActivityByTown, float Hour)
{
	if (!HasStreets())
	{
		return;
	}
	const int32 Row = EpochRow((Epoch + 0.5f) * EpochSeconds) * StreetColumns;
	for (int32 Town = 0; Town < StreetColumns - 1 && ActivityByTown.IsValidIndex(Town); ++Town)
	{
		Streets[Row + Town] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(ActivityByTown[Town] * 255.f), 0, 255));
	}
	Streets[Row + StreetColumns - 1] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Hour * 10.f), 0, 240));
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Streets, this);
}

float UBCAIWorldComponent::GetActivity(float ServerTime, int32 Town) const
{
	return HasStreets() && Town >= 0 && Town < StreetColumns - 1 ? Streets[EpochRow(ServerTime) * StreetColumns + Town] / 255.f : 0.f;
}

float UBCAIWorldComponent::GetHourAt(float ServerTime) const
{
	return HasStreets() ? Streets[(EpochRow(ServerTime) + 1) * StreetColumns - 1] / 10.f : 12.f;
}

void UBCAIWorldComponent::TurnStreets()
{
	++StreetsTurn;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, StreetsTurn, this);
}

void UBCAIWorldComponent::AddScare(const FVector& Position, float Radius, float ServerTime)
{
	if (Scares.Num() != ScareCount)
	{
		Scares.SetNum(ScareCount);
	}
	// One gunfight is one scare: extend only when it moves or grows.
	for (const FBCScare& Scare : Scares)
	{
		if (Scare.Time > 0.f && ServerTime - Scare.Time < 6.f && FVector::DistSquared(Scare.Position, Position) < FMath::Square(2500.0) && Radius <= Scare.Radius * 1.2f)
		{
			return;
		}
	}
	FBCScare& Slot = Scares[NextScare];
	Slot.Position = Position;
	Slot.Radius = Radius;
	Slot.Time = ServerTime;
	NextScare = (NextScare + 1) % ScareCount;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Scares, this);
	OnRep_Scares();
}

void UBCAIWorldComponent::OnRep_Scares()
{
	++ScareRevision;
}

// ---- exceptions

const FBCCrowdException* UBCAIWorldComponent::FindException(int32 Person) const
{
	return Exceptions.Items.FindByPredicate([Person](const FBCCrowdException& Item) { return Item.Person == Person; });
}

void UBCAIWorldComponent::SetException(int32 Person, EBCCrowdState State, float Until)
{
	FBCCrowdException* Item = Exceptions.Items.FindByPredicate([Person](const FBCCrowdException& Other) { return Other.Person == Person; });
	if (!Item)
	{
		Item = &Exceptions.Items.AddDefaulted_GetRef();
		Item->Person = Person;
	}
	Item->State = State;
	Item->Until = Until;
	Exceptions.MarkItemDirty(*Item);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Exceptions, this);
}

void UBCAIWorldComponent::ClearException(int32 Person)
{
	const int32 Index = Exceptions.Items.IndexOfByPredicate([Person](const FBCCrowdException& Item) { return Item.Person == Person; });
	if (Index != INDEX_NONE)
	{
		Exceptions.Items.RemoveAtSwap(Index);
		Exceptions.MarkArrayDirty();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Exceptions, this);
	}
}

void UBCAIWorldComponent::SetParkingTaken(int32 Spot, bool bTaken)
{
	const uint16 Short = static_cast<uint16>(Spot);
	const bool bChanged = bTaken ? !TakenParking.Contains(Short) : TakenParking.Contains(Short);
	if (bChanged)
	{
		if (bTaken)
		{
			TakenParking.Add(Short);
		}
		else
		{
			TakenParking.RemoveSwap(Short);
		}
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, TakenParking, this);
	}
}

void UBCAIWorldComponent::ChangedCompanions()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, Companions, this);
}

// ---- the crew's own lines

void UBCAIWorldComponent::SetCrewLine(APawn* Speaker, FName CastId, const FString& Text)
{
	CrewLine.Speaker = Speaker;
	CrewLine.CastId = CastId;
	CrewLine.Text = Text;
	CrewLine.Time = static_cast<float>(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
	++CrewLine.Serial;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCAIWorldComponent, CrewLine, this);
	OnRep_CrewLine();
}

void UBCAIWorldComponent::OnRep_CrewLine()
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	const APlayerController* Local = GetNetMode() != NM_DedicatedServer ? GetWorld()->GetFirstPlayerController() : nullptr;
	// Somebody who joins does not hear what was said before they came.
	if (!State || !Local || !Local->IsLocalController() || !Local->PlayerCameraManager || !IsValid(CrewLine.Speaker) || State->GetServerWorldTimeSeconds() - CrewLine.Time > 4.0
		|| FVector::DistSquared(Local->PlayerCameraManager->GetCameraLocation(), CrewLine.Speaker->GetActorLocation()) > FMath::Square(3000.0))
	{
		return;
	}
	const float Seconds = FMath::Clamp(CrewLine.Text.Len() * 0.065f, 1.8f, 8.f);
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
	{
		Audio->Speak(CrewLine.Speaker, CrewLine.Text, CrewLine.CastId);
	}
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(Local))
	{
		FString Name = CrewLine.CastId.ToString();
		UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const TSharedPtr<FJsonObject> Entry = Data ? Data->FindEntry(TEXT("cast"), CrewLine.CastId) : nullptr;
		if (Entry.IsValid())
		{
			Entry->TryGetStringField(TEXT("name"), Name);
		}
		UI->ShowSubtitle(Name, CrewLine.Text, Seconds, CrewLine.Speaker);
	}
}

// ---- service

bool UBCAIWorldComponent::OrderGang(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position)
{
	UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
	return Gang && Gang->GiveOrder(Leader, Order, Target, Position);
}

void UBCAIWorldComponent::NoticeVoice(AActor* Speaker, float Seconds)
{
	if (UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>())
	{
		People->NoticeVoice(Speaker, Seconds);
	}
}

FBCBangHeard* UBCAIWorldComponent::GetBangs()
{
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	return People ? &People->Bangs : nullptr;
}

void UBCAIWorldComponent::ReportStimulus(const FBCAIStimulus& Stimulus)
{
	if (UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>())
	{
		Perception->ReportStimulus(Stimulus);
	}
}

void UBCAIWorldComponent::GetWitnesses(const FVector& Position, float Radius, const AActor* Suspect, TArray<AActor*>& OutWitnesses)
{
	if (UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>())
	{
		Perception->GetWitnesses(Position, Radius, 12, Suspect, OutWitnesses);
	}
}

void UBCAIWorldComponent::GatherWitnesses(const FVector& Location, float Radius, int32 Max, TArray<AActor*>& Out)
{
	if (UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>())
	{
		Perception->GatherPeople(Location, Radius, Max, Out);
	}
}

bool UBCAIWorldComponent::CanSee(const AActor* Viewer, const AActor* Target, float Range)
{
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	return Perception && Perception->CanSee(Viewer, Target, Range, 0.35f);
}

void UBCAIWorldComponent::SetPublicMood(float Fame, float Sympathy, int32 Heat)
{
	if (UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>())
	{
		Perception->SetPublicMood(Fame, Sympathy, Heat);
	}
}

void UBCAIWorldComponent::SetWeather(float Rain, float Dust, float Cold)
{
	if (UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>())
	{
		Crowd->SetWeather(Rain, Dust, Cold);
	}
	if (UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>())
	{
		Traffic->SetWeather(Rain, Dust);
	}
	if (UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>())
	{
		Perception->SetVisibility(1.f - 0.25f * FMath::Clamp(Rain, 0.f, 1.f) - 0.7f * FMath::Clamp(Dust, 0.f, 1.f));
	}
}

bool UBCAIWorldComponent::IsStreetFull() const
{
	const UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	const UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>();
	return (!Crowd || Crowd->IsDrawn()) && (!Traffic || Traffic->IsDrawn());
}

APawn* UBCAIWorldComponent::SpawnNPC(const FBCAISpawn& Spawn)
{
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	return People ? People->Spawn(Spawn) : nullptr;
}

APawn* UBCAIWorldComponent::PromoteCrowdOnRay(const FVector& Start, const FVector& End, float Radius)
{
	UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	return Crowd ? Crowd->PromoteOnRay(Start, End, Radius) : nullptr;
}

void UBCAIWorldComponent::PromoteCrowdInRadius(const FVector& Position, float Radius, int32 Max, TArray<APawn*>& OutPeople)
{
	if (UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>())
	{
		Crowd->PromoteInRadius(Position, Radius, Max, OutPeople);
	}
}

bool UBCAIWorldComponent::FindCrowdOnRay(const FVector& Start, const FVector& End, float Radius, FVector& OutPoint) const
{
	const UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	return Crowd && Crowd->FindOnRay(Start, End, Radius, OutPoint) != INDEX_NONE;
}

APawn* UBCAIWorldComponent::PromoteTrafficOnRay(const FVector& Start, const FVector& End)
{
	UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>();
	return Traffic ? Traffic->PromoteOnRay(Start, End) : nullptr;
}

int32 UBCAIWorldComponent::CountCrowd(const FVector& Position, float Radius) const
{
	const UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	return Crowd ? Crowd->Count(Position, Radius) : 0;
}

bool UBCAIWorldComponent::GiveOrder(APawn* Leader, EBCAIOrder Order, AActor* Target, const FVector& Position)
{
	UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
	return Gang && Gang->GiveOrder(Leader, Order, Target, Position);
}

float UBCAIWorldComponent::GetLoyalty(FName CompanionId) const
{
	for (const FBCCompanionState& Companion : Companions)
	{
		if (Companion.Id == CompanionId)
		{
			return Companion.Loyalty;
		}
	}
	const UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
	return Gang ? Gang->GetLoyalty(CompanionId) : 0.f;
}

void UBCAIWorldComponent::AddLoyalty(FName CompanionId, float Delta)
{
	if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
	{
		Gang->AddLoyalty(CompanionId, Delta);
	}
}

bool UBCAIWorldComponent::FindRoadPoint(const FVector& Near, float MaxDistance, FTransform& OutTransform) const
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	float Along = 0.f;
	const int32 Lane = Graph ? Graph->FindNearestLane(Near, MaxDistance, Along) : INDEX_NONE;
	if (Lane == INDEX_NONE)
	{
		return false;
	}
	FVector Position;
	FVector Direction;
	Graph->GetLanes()[Lane].Path.Sample(Along, Position, Direction);
	Graph->SnapToGround(Position);
	OutTransform = FTransform(Direction.Rotation(), Position);
	return true;
}

bool UBCAIWorldComponent::FindRoadRoute(const FVector& From, const FVector& To, TArray<FVector>& OutPoints) const
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	OutPoints.Reset();
	if (!Graph)
	{
		return false;
	}
	float FromAlong = 0.f;
	float ToAlong = 0.f;
	const int32 FromLane = Graph->FindNearestLane(From, 60000.f, FromAlong);
	const int32 ToLane = Graph->FindNearestLane(To, 60000.f, ToAlong);
	TArray<int32> Route;
	if (!Graph->FindDrive(FromLane, ToLane, Route))
	{
		return false;
	}
	for (int32 Index = 0; Index < Route.Num(); ++Index)
	{
		const FBCPath& Path = Graph->GetLanes()[Route[Index]].Path;
		if (Route.Num() == 1)
		{
			OutPoints.Append(Path.Section(FMath::Min(FromAlong, ToAlong), FMath::Max(FromAlong, ToAlong)).Points);
		}
		else
		{
			OutPoints.Append(Path.Section(Index == 0 ? FromAlong : 0.f, Index == Route.Num() - 1 ? ToAlong : Path.Length).Points);
		}
	}
	return OutPoints.Num() > 1;
}

void UBCAIWorldComponent::GetTraffic(const FVector& Position, float Radius, TArray<FBCAITrafficCar>& Out) const
{
	if (const UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>())
	{
		Traffic->GetTraffic(Position, Radius, Out);
	}
}

void UBCAIWorldComponent::KeepParkingFree(const FVector& Position, float Radius, float Seconds, const TArray<TObjectPtr<APlayerState>>& Watching)
{
	if (UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>())
	{
		Traffic->KeepParkingFree(Position, Radius, Seconds, Watching);
	}
}

void UBCAIWorldComponent::KeepPictureFree(const FVector& From, const FVector& To, float Width, float Seconds)
{
	if (UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>())
	{
		Crowd->KeepPictureFree(From, To, Width, Seconds);
	}
}

void UBCAIWorldComponent::CloseRoad(const FVector& Position, float Radius, float Seconds)
{
	if (UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>())
	{
		Traffic->CloseRoad(Position, Radius, Seconds);
	}
}

APawn* UBCAIWorldComponent::SpawnDrivenVehicle(FName Model, const FTransform& Transform, const FBCAISpawn& Driver)
{
	UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>();
	APawn* Car = Traffic ? Traffic->SpawnDrivenVehicle(Model, Transform, Driver) : nullptr;
	if (Car)
	{
		BCSight::FAsk Ask;
		Ask.Radius = 200.0;
		Ask.Height = 160.0;
		Ask.Ignore = Car;
		BCSight::Note(GetWorld(), *FString::Printf(TEXT("car (%s)"), *Model.ToString()), Transform.GetLocation(), true, Ask);
	}
	return Car;
}

bool UBCAIWorldComponent::DriveTo(APawn* Vehicle, const FVector& Destination, AActor* Chase, float Speed, bool bSiren)
{
	UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>();
	return Traffic && Traffic->DriveTo(Vehicle, Destination, Chase, Speed, bSiren);
}

void UBCAIWorldComponent::StopDriving(APawn* Vehicle)
{
	if (UBCTrafficSubsystem* Traffic = GetWorld()->GetSubsystem<UBCTrafficSubsystem>())
	{
		Traffic->StopDriving(Vehicle);
	}
}

// ---- saved games

FString UBCAIWorldComponent::WriteSave() const
{
	const UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>();
	return Gang ? Gang->WriteSave() : FString();
}

void UBCAIWorldComponent::ReadSave(const FString& Text, int32 Version)
{
	if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
	{
		Gang->ReadSave(Text);
	}
}
