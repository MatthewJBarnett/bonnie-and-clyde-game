#include "BCLifeSubsystem.h"

#include "BCCsv.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGrowth.h"
#include "BCLegend.h"
#include "BCLegendPlayerComponent.h"
#include "BCLegendStateComponent.h"
#include "BCLifeData.h"
#include "BCLifePlayerComponent.h"
#include "BCLifeScenes.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCRecordComponent.h"
#include "BCWord.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCRecordInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Stats/Stats.h"
#include "UObject/UObjectGlobals.h"

bool UBCLifeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCLifeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCLifeSubsystem, STATGROUP_Tickables);
}

float UBCLifeSubsystem::Now() const
{
	return static_cast<float>(BCLife::TotalHours(this));
}

double UBCLifeSubsystem::Seconds() const
{
	return GetWorld()->GetTimeSeconds();
}

const FBCLifeData& UBCLifeSubsystem::Data() const
{
	// Only used once StartUp has found the component, which lives as long as the game state.
	return StateComponent->GetData();
}

IBCAIService* UBCLifeSubsystem::AI() const
{
	return IBCAIService::Get(this);
}

IBCLawInterface* UBCLifeSubsystem::Law() const
{
	return IBCLawInterface::Get(this);
}

void UBCLifeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	StartUp();
}

void UBCLifeSubsystem::StartUp()
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (bReady || !World || World->GetNetMode() == NM_Client || !GameState)
	{
		return;
	}
	StateComponent = GameState->FindComponentByClass<UBCLifeStateComponent>();
	LegendComponent = GameState->FindComponentByClass<UBCLegendStateComponent>();
	RecordComponent = GameState->FindComponentByClass<UBCRecordComponent>();
	if (!StateComponent.IsValid() || !LegendComponent.IsValid() || !RecordComponent.IsValid())
	{
		return;
	}
	WordDesk = MakeShared<FBCWord>(*this, LegendComponent->GetBook());
	LegendDesk = MakeShared<FBCLegend>(*this, LegendComponent->GetBook());
	bReady = true;
	for (const TSharedPtr<FBCResidentData>& Entry : Data().GetResidents())
	{
		const TSharedPtr<FBCResidentState> Resident = MakeShared<FBCResidentState>();
		Resident->Data = Entry.Get();
		People.Add(Resident);
		ById.Add(Entry->Id, Resident);
		for (const FName Alias : Entry->Aliases)
		{
			ById.FindOrAdd(Alias, Resident);
		}
	}
	Scenes = MakeShared<FBCLifeScenes>(*this);

	GarbageHandle = FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddUObject(this, &UBCLifeSubsystem::ForgetGone);
	Listen(TEXT("BC.Event.Combat"), &UBCLifeSubsystem::OnCombat);
	Listen(TEXT("BC.Event.Combat.Death"), &UBCLifeSubsystem::OnDeath);
	Listen(TEXT("BC.Event.AI"), &UBCLifeSubsystem::OnAI);
	Listen(TEXT("BC.Event.Vehicle"), &UBCLifeSubsystem::OnVehicle);
	Listen(TEXT("BC.Event.Law"), &UBCLifeSubsystem::OnLaw);
	Listen(TEXT("BC.Event.Robbery"), &UBCLifeSubsystem::OnRobbery);
	Listen(TEXT("BC.Event.Mission"), &UBCLifeSubsystem::OnMission);
	Listen(TEXT("BC.Event.Interaction.Used"), &UBCLifeSubsystem::OnPrompt);
	Listen(TEXT("BC.Event.Minigame.Poem"), &UBCLifeSubsystem::OnPoem);
	Listen(TEXT("BC.Event.Ripple.Told"), &UBCLifeSubsystem::OnTold);
	BCGrowth::Watch(TEXT("facts of the gossip"), this, 400, [this] { return static_cast<double>(Facts.Num()); });
	BCGrowth::Watch(TEXT("notes of the police"), this, 110, [this] { return WordDesk.IsValid() ? static_cast<double>(WordDesk->CountNotes()) : 0.0; });
	BCGrowth::Watch(TEXT("deeds"), this, 160, [this]
	{
		const IBCRecordInterface* Book = IBCRecordInterface::Get(this);
		return Book ? static_cast<double>(Book->GetDeeds().Num()) : 0.0;
	});
	UE_LOG(LogBCLife, Log, TEXT("%d residents begin their day."), People.Num());
}

void UBCLifeSubsystem::Listen(const TCHAR* Tag, void (UBCLifeSubsystem::*Function)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (!Events || !Found.IsValid())
	{
		UE_LOG(LogBCLife, Warning, TEXT("No tag %s: its events are not noticed."), Tag);
		return;
	}
	FListener Listener;
	Listener.Tag = Found;
	Listener.Handle = Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
	Handles.Add(Listener);
}

void UBCLifeSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		for (const FListener& Listener : Handles)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Handles.Reset();
	FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(GarbageHandle);
	Scenes.Reset();
	bReady = false;
	LegendDesk.Reset();
	WordDesk.Reset();
	Super::Deinitialize();
}

void UBCLifeSubsystem::Raise(const TCHAR* Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount) const
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Found.IsValid())
	{
		Events->Broadcast(Found, Instigator, Target, Where, Name, Amount);
	}
}

void UBCLifeSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Life);
	Super::Tick(DeltaTime);
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	if (!bReady)
	{
		StartUp();
		return;
	}
	RoutesLeft = 1;
	const float Hours = Now();
	const float Passed = LastHours < 0.f ? 0.f : Hours - LastHours;
	LastHours = Hours;

	if ((FastIn -= DeltaTime) <= 0.f)
	{
		constexpr float Step = 0.25f;
		FastIn = Step;
		RefreshPlayers();
		StepPeople(Step);
		StepTalks();
		StepHidden(Step);
		Listeners(Step);
		Scenes->Tick(Step);
	}
	if ((SlowIn -= DeltaTime) <= 0.f)
	{
		constexpr float Step = 1.f;
		SlowIn = Step;
		Look();
		StepPlaces(Step);
		StepSearchPrompts();
		StepTips();
		StepSingers();
		StepAway();
		WordDesk->Tick();
		LegendDesk->Tick();
		Press(false);
		PublishDealings();
	}
	// Ten minutes of game time, however fast the clock runs; sleeping through a night gives a few rounds, not fifty.
	GossipHours += FMath::Clamp(Passed, 0.f, 1.f);
	if (GossipHours >= 1.f / 6.f)
	{
		GossipHours = FMath::Min(GossipHours - 1.f / 6.f, 0.5f);
		Gossip();
	}
	const int32 Hour = FMath::FloorToInt32(Hours);
	if (Hour != LastHour)
	{
		const bool bFirst = LastHour < 0;
		LastHour = Hour;
		if (!bFirst)
		{
			StepSuccessors();
			Forget();
			ThinkOfBetrayal();
			if (Hour % 24 == 6)
			{
				Press(true);
			}
		}
	}
}

void UBCLifeSubsystem::ForgetGone()
{
	Players.RemoveAll([](const FBCLifePlayer& Player) { return !IsValid(Player.State) || !IsValid(Player.Pawn); });
}

void UBCLifeSubsystem::RefreshPlayers()
{
	Players.Reset();
	const IBCLawInterface* TheLaw = Law();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		ABCPlayerState* PlayerState = Controller ? Controller->GetPlayerState<ABCPlayerState>() : nullptr;
		if (!PlayerState)
		{
			continue;
		}
		if (!PlayerState->FindComponentByClass<UBCLifePlayerComponent>())
		{
			UBCLifePlayerComponent* Component = NewObject<UBCLifePlayerComponent>(PlayerState, TEXT("LifePlayer"));
			Component->SetIsReplicated(true);
			PlayerState->AddInstanceComponent(Component);
			Component->RegisterComponent();
		}
		if (!PlayerState->FindComponentByClass<UBCLegendPlayerComponent>())
		{
			UBCLegendPlayerComponent* Component = NewObject<UBCLegendPlayerComponent>(PlayerState, TEXT("LegendPlayer"));
			Component->SetIsReplicated(true);
			PlayerState->AddInstanceComponent(Component);
			Component->RegisterComponent();
		}
		const IBCPlayerInterface* PlayerInterface = Cast<IBCPlayerInterface>(Controller);
		FBCLifePlayer Player;
		Player.State = PlayerState;
		Player.CastId = PlayerState->CastId;
		Player.Pawn = PlayerInterface ? PlayerInterface->GetPlayerCharacter() : ToRawPtr(Controller->GetPawn());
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
		Player.Heat = TheLaw ? TheLaw->GetHeat(PlayerState) : 0.f;
		Players.Add(Player);
	}
}

const FBCLifePlayer* UBCLifeSubsystem::FindPlayer(const APawn* Pawn) const
{
	return Pawn ? Players.FindByPredicate([Pawn](const FBCLifePlayer& Player) { return Player.Pawn == Pawn; }) : nullptr;
}

const FBCLifePlayer* UBCLifeSubsystem::FindPlayer(const APlayerState* InState) const
{
	return InState ? Players.FindByPredicate([InState](const FBCLifePlayer& Player) { return Player.State == InState; }) : nullptr;
}

const FBCLifePlayer* UBCLifeSubsystem::FindPlayerByCast(FName CastId) const
{
	return Players.FindByPredicate([CastId](const FBCLifePlayer& Player) { return Player.CastId == CastId; });
}

FBCResidentState* UBCLifeSubsystem::Find(FName Id) const
{
	const TSharedPtr<FBCResidentState>* Found = ById.Find(Id);
	return Found ? Found->Get() : nullptr;
}

FBCResidentState* UBCLifeSubsystem::FindByBody(const AActor* Actor) const
{
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor);
	FBCResidentState* Resident = Person ? Find(Person->GetPersonId()) : nullptr;
	return Resident && Resident->Body.Get() == Actor ? Resident : nullptr;
}

FName UBCLifeSubsystem::CastOf(const AActor* Actor) const
{
	AActor* Current = const_cast<AActor*>(Actor);
	for (int32 Hop = 0; Hop < 4 && IsValid(Current); ++Hop)
	{
		if (const ABCPlayerState* PlayerState = Cast<ABCPlayerState>(Current))
		{
			return PlayerState->CastId;
		}
		if (const AController* Controller = Cast<AController>(Current))
		{
			if (const ABCPlayerState* PlayerState = Controller->GetPlayerState<ABCPlayerState>())
			{
				return PlayerState->CastId;
			}
			Current = Controller->GetPawn();
			continue;
		}
		const APawn* Pawn = Cast<APawn>(Current);
		if (Pawn)
		{
			if (const FBCLifePlayer* Player = FindPlayer(Pawn))
			{
				return Player->CastId;
			}
			if (const ABCPlayerState* PlayerState = Pawn->GetPlayerState<ABCPlayerState>())
			{
				return PlayerState->CastId;
			}
		}
		if (const IBCLawSuspectInterface* Suspect = BCLaw::Find<IBCLawSuspectInterface>(Current))
		{
			if (!Suspect->GetOutlawId().IsNone())
			{
				return Suspect->GetOutlawId();
			}
			if (Pawn)
			{
				// An ordinary person: their own deed.
				return NAME_None;
			}
		}
		if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Current))
		{
			APawn* Driver = Vehicle->GetVehicleDriver();
			if (!Driver || Driver == Current)
			{
				return NAME_None;
			}
			Current = Driver;
			continue;
		}
		AActor* Next = Current->GetInstigator();
		Current = Next && Next != Current ? Next : Current->GetOwner();
	}
	return NAME_None;
}

float UBCLifeSubsystem::NearestPlayer(const FVector& Where) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FBCLifePlayer& Player : Players)
	{
		Best = FMath::Min(Best, FVector::DistSquared(Player.Position, Where));
	}
	return Best < TNumericLimits<double>::Max() ? static_cast<float>(FMath::Sqrt(Best)) : MAX_flt;
}

bool UBCLifeSubsystem::IsWatched(const FVector& Where, float MinimumDistance) const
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
		// The network keeps the direction of a guest's camera a little behind, so the cone is wider than the screen.
		if (Distance > 16000.0 || FVector::DotProduct(To / Distance, View.Vector()) < 0.5)
		{
			continue;
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLifeWatched), false, Controller->GetPawn());
		if (!GetWorld()->LineTraceTestByChannel(Eye, Where + FVector(0.0, 0.0, 100.0), ECC_Visibility, Query))
		{
			return true;
		}
	}
	return false;
}

bool UBCLifeSubsystem::Ground(FVector& InOut) const
{
	FHitResult Hit;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLifeGround), false);
	if (GetWorld()->LineTraceSingleByChannel(Hit, InOut + FVector(0.0, 0.0, 130.0), InOut - FVector(0.0, 0.0, 320.0), ECC_WorldStatic, Query) && Hit.ImpactNormal.Z > 0.55)
	{
		InOut = Hit.ImpactPoint;
		return true;
	}
	return false;
}

FVector UBCLifeSubsystem::DoorOf(FName Place) const
{
	if (const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this))
	{
		if (const FBCPlace* Building = Buildings->FindPlace(Place))
		{
			const FVector Outward = Building->Transform.GetUnitAxis(EAxis::X);
			FVector Door = Building->GetDoorLocation();
			// A step outside the doorway.
			Door += (Building->MainDoor() ? 90.0 : Building->HalfSize.X + 90.0) * Outward;
			return Door;
		}
	}
	if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this))
	{
		if (const FBCLot* Lot = Map->IsReady() ? Map->FindLot(Place) : nullptr)
		{
			return Lot->Front;
		}
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Place) : nullptr;
	FVector Point = Location ? Location->Position : FVector::ZeroVector;
	if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this))
	{
		Point.Z = Map->GetGroundHeight(Point.X, Point.Y);
	}
	return Point;
}

namespace
{
	struct FSpotRule
	{
		const TCHAR* Do;
		/** Kinds and roles of marks, best first; "kind/role", "kind/" for a mark without a role. */
		const TCHAR* Marks;
	};

	/** What people do, and where in a building it is done. Anything else is done where there is a chair or room to stand. */
	const FSpotRule InsideRules[] = {
		{ TEXT("sleep"), TEXT("bed/") },
		{ TEXT("rest"), TEXT("bed/ seat/home seat/") },
		{ TEXT("cook"), TEXT("stove/cook work/cook work/home") },
		{ TEXT("stir"), TEXT("work/moonshiner work/cook stove/cook") },
		{ TEXT("serve"), TEXT("work/waitress work/bartender work/clerk work/teller counter/clerk counter/vendor counter/") },
		{ TEXT("sell"), TEXT("counter/vendor work/clerk counter/clerk work/bartender counter/") },
		{ TEXT("write"), TEXT("seat/manager seat/reporter seat/desk_sergeant seat/lawyer seat/judge seat/office work/clerk seat/home seat/") },
		{ TEXT("read"), TEXT("seat/home seat/office seat/") },
		{ TEXT("barber"), TEXT("work/barber") },
		{ TEXT("wrench"), TEXT("work/mechanic work/stock") },
		{ TEXT("weld"), TEXT("work/mechanic work/stock") },
		{ TEXT("drill"), TEXT("work/mechanic work/engineer work/stock") },
		{ TEXT("load"), TEXT("work/loader work/stock") },
		{ TEXT("haul"), TEXT("work/loader work/stock") },
		{ TEXT("heal"), TEXT("work/doctor work/nurse work/clerk") },
		{ TEXT("train"), TEXT("seat/trainer work/boxer") },
		{ TEXT("preach"), TEXT("work/preacher") },
		{ TEXT("pray"), TEXT("seat/worshipper seat/home seat/") },
		{ TEXT("sing"), TEXT("stand/singer stand/musician work/preacher seat/worshipper stand/") },
		{ TEXT("sax"), TEXT("stand/musician stand/singer seat/pianist") },
		{ TEXT("play"), TEXT("seat/gambler seat/pianist poker/ seat/patron seat/") },
		{ TEXT("dance"), TEXT("dance/ stand/customer stand/") },
		{ TEXT("drink"), TEXT("seat/patron seat/gambler seat/") },
		{ TEXT("eat"), TEXT("seat/patron seat/home seat/") },
		{ TEXT("listen"), TEXT("seat/audience seat/patron seat/") },
		{ TEXT("watch"), TEXT("seat/audience stand/customer seat/patron stand/ seat/") },
		{ TEXT("sit"), TEXT("seat/home seat/idle seat/patron seat/") },
		{ TEXT("sew"), TEXT("seat/home seat/") },
		{ TEXT("shop"), TEXT("stand/customer counter/") },
		{ TEXT("talk"), TEXT("seat/visitor stand/customer seat/patron seat/") },
		{ TEXT("sweep"), TEXT("work/stock stand/customer work/clerk work/home") },
		{ TEXT("wash"), TEXT("wash/ work/home") },
		{ TEXT("guard"), TEXT("guard/guard guard/police guard/prison_guard") },
		{ TEXT("hide"), TEXT("hide/") }
	};

	/** Done in front of the house even when it has rooms. */
	bool IsOutdoors(FName Do)
	{
		static const TSet<FName> Outdoors = { TEXT("porch"), TEXT("walk"), TEXT("beg"), TEXT("fish"), TEXT("plow"), TEXT("smoke"), TEXT("dig"), TEXT("rope"), TEXT("drive"), TEXT("pump"), TEXT("skin") };
		return Outdoors.Contains(Do);
	}
}

bool UBCLifeSubsystem::FindSpot(FName Place, FName Do, uint32 Seed, FTransform& Out, bool& bOutInside) const
{
	bOutInside = false;
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	const FBCPlace* Building = Buildings ? Buildings->FindPlace(Place) : nullptr;
	if (Building && Building->bEnter && !IsOutdoors(Do))
	{
		TArray<FString> Wanted;
		for (const FSpotRule& Rule : InsideRules)
		{
			if (Do == Rule.Do)
			{
				FString(Rule.Marks).ParseIntoArray(Wanted, TEXT(" "));
				break;
			}
		}
		Wanted.Add(TEXT("stand/customer"));
		Wanted.Add(TEXT("seat/"));
		TArray<const FBCMark*> Fits;
		for (const FString& Entry : Wanted)
		{
			FString Kind, Role;
			Entry.Split(TEXT("/"), &Kind, &Role);
			const FName KindName(*Kind);
			const FName RoleName = Role.IsEmpty() ? NAME_None : FName(*Role);
			for (const FBCMark& Mark : Building->Marks)
			{
				if (Mark.Kind == KindName && Mark.Role == RoleName)
				{
					Fits.Add(&Mark);
				}
			}
			// Take the first spot nobody else has, starting from one that belongs to this person.
			for (int32 Index = 0; Index < Fits.Num(); ++Index)
			{
				const FBCMark* Mark = Fits[(Seed + static_cast<uint32>(Index)) % static_cast<uint32>(Fits.Num())];
				const bool bTaken = People.ContainsByPredicate([&](const TSharedPtr<FBCResidentState>& Other)
				{
					return Other->IsAlive() && Other->Data->Seed != Seed && Other->bTargetInside && FVector::DistSquared(Other->Target, Mark->Location) < 60.0 * 60.0;
				});
				if (!bTaken)
				{
					Out = FTransform(FRotator(0.0, Mark->Yaw, 0.0), Mark->Location);
					bOutInside = true;
					return true;
				}
			}
			Fits.Reset();
		}
	}
	const TArray<FBCLifeSpot>* Told = !Building && !IsOutdoors(Do) && StateComponent.IsValid() ? StateComponent->GetSpots(Place) : nullptr;
	if (Told)
	{
		TArray<const FBCLifeSpot*> Fits;
		static const TSet<FName> Sitting = { TEXT("eat"), TEXT("read"), TEXT("listen"), TEXT("write"), TEXT("play"), TEXT("sew"), TEXT("rest"), TEXT("watch") };
		for (const FName Wanted : { Do, Sitting.Contains(Do) ? FName(TEXT("sit")) : FName(TEXT("work")), FName(TEXT("talk")) })
		{
			for (const FBCLifeSpot& Spot : *Told)
			{
				if (Spot.Activity == Wanted)
				{
					Fits.Add(&Spot);
				}
			}
			if (Fits.Num() > 0)
			{
				Out = Fits[Seed % static_cast<uint32>(Fits.Num())]->Transform;
				bOutInside = true;
				return true;
			}
		}
	}
	if (Building)
	{
		// Along the front wall, clear of the doorway, looking at the street.
		const float Side = (BCLife::Hash01(Seed, 11) < 0.5f ? -1.f : 1.f) * FMath::Lerp(110.f, FMath::Max(130.f, static_cast<float>(Building->HalfSize.Y) - 60.f), BCLife::Hash01(Seed, 12));
		FVector Point = Building->Transform.TransformPositionNoScale(FVector(Building->HalfSize.X + 70.0, Side, 0.0));
		if (Do == TEXT("plow") || Do == TEXT("dig") || Do == TEXT("fish") || Do == TEXT("rope"))
		{
			// Out on the land.
			Point += Building->Transform.GetUnitAxis(EAxis::Y) * (Side > 0.f ? 1500.0 : -1500.0);
			if (Map && Map->IsReady())
			{
				Point.Z = Map->GetGroundHeight(Point.X, Point.Y);
			}
		}
		Out = FTransform(FRotator(0.0, Building->Transform.Rotator().Yaw + BCLife::Hash01(Seed, 13) * 50.0 - 25.0, 0.0), Point);
		return true;
	}
	if (const FBCLot* Lot = Map && Map->IsReady() ? Map->FindLot(Place) : nullptr)
	{
		const FTransform Frame(FRotator(0.0, Lot->Yaw, 0.0), Lot->Position);
		const FVector Point = Frame.TransformPositionNoScale(FVector(Lot->Depth * (0.1 + 0.35 * BCLife::Hash01(Seed, 14)), Lot->Width * (BCLife::Hash01(Seed, 15) - 0.5) * 0.7, 0.0));
		Out = FTransform(FRotator(0.0, 360.0 * BCLife::Hash01(Seed, 16), 0.0), Point);
		return true;
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Place) : nullptr;
	if (!Location)
	{
		return false;
	}
	FVector Point = Location->Position;
	if (Location->Radius > 0.f && Map && Map->IsReady())
	{
		// A town: the pavement in front of one of its shops.
		TArray<const FBCLot*> Fronts;
		for (const FBCLot& Lot : Map->GetLots())
		{
			if (Lot.Town == Place && (Lot.Zone == TEXT("commercial") || Lot.Zone == TEXT("civic")))
			{
				Fronts.Add(&Lot);
			}
		}
		if (Fronts.Num() > 0)
		{
			const FBCLot* Lot = Fronts[BCLife::Hash(Seed, 17) % static_cast<uint32>(Fronts.Num())];
			const FVector Outward = FRotator(0.0, Lot->Yaw, 0.0).Vector();
			Out = FTransform(FRotator(0.0, Lot->Yaw, 0.0), Lot->Front + Outward * 80.0);
			return true;
		}
	}
	const float Spread = Location->Radius > 0.f ? Location->Radius * 0.4f : 600.f;
	const double Angle = UE_DOUBLE_TWO_PI * BCLife::Hash01(Seed, 18);
	Point += FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Spread * FMath::Sqrt(BCLife::Hash01(Seed, 19));
	if (Map && Map->IsReady())
	{
		Point.Z = Map->GetGroundHeight(Point.X, Point.Y);
	}
	Out = FTransform(FRotator(0.0, 360.0 * BCLife::Hash01(Seed, 20), 0.0), Point);
	return true;
}

void UBCLifeSubsystem::SayAloud(FBCResidentState& Resident, const FString& Text) const
{
	IBCAIPerson* Person = Cast<IBCAIPerson>(Resident.Body.Get());
	if (Person && Person->IsAliveAndUp() && !Text.IsEmpty())
	{
		Person->Say(Text);
	}
}

FBCWeatherSample UBCLifeSubsystem::WeatherAt(const FVector& Where) const
{
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
	return Sky ? Sky->SampleWeather(Where) : FBCWeatherSample();
}
