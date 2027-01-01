#include "BCOnlineGameMode.h"

#include "Async/Async.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGroundRescue.h"
#include "BCGrowth.h"
#include "BCLog.h"
#include "BCOnlineLink.h"
#include "BCOnlineSettings.h"
#include "BCOnlineStateComponent.h"
#include "BCOnlineSubsystem.h"
#include "BCTestMap.h"
#include "Components/CapsuleComponent.h"
#include "CoreGlobals.h"
#include "Dom/JsonObject.h"
#include "Engine/HitResult.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	constexpr float WatchSeconds = 0.25f;
	/** Beyond the grace, for a character the character module still keeps. */
	constexpr double LongestWait = 180.0;
	constexpr int32 MaxWrongCodes = 10;
	/** After these the crew's copy of the world should not stay old for long. */
	const TCHAR* const CopySoonAfter[] = { TEXT("BC.Event.Player.MoneyChanged"), TEXT("BC.Event.Mission.Passed") };

	IBCPartyInterface* GetParty(const UWorld* World)
	{
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr;
	}

	/** The rule documented at IBCPartyInterface::Reclaim. */
	FString MakePartyKey(const APlayerState* State)
	{
		if (!State)
		{
			return FString();
		}
		return State->GetUniqueId().IsValid() ? State->GetUniqueId().ToString() : State->GetPlayerName();
	}

	void Announce(const UObject* WorldContext, const TCHAR* Tag, const FBCCrewPlace& Place)
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(WorldContext))
		{
			APlayerController* Player = Place.Player.Get();
			Events->Broadcast(FGameplayTag::RequestGameplayTag(Tag, false), Player ? Player->PlayerState.Get() : nullptr, Place.Person.Get(), FVector::ZeroVector, Place.CastId);
		}
	}

	bool IsPrivateAddress(const FString& Address)
	{
		return Address.IsEmpty() || Address.StartsWith(TEXT("127.")) || Address.StartsWith(TEXT("EOS")) || Address.StartsWith(TEXT("::1"));
	}
}

ABCOnlineGameMode::ABCOnlineGameMode()
{
	bUseSeamlessTravel = false;
}

UBCOnlineSubsystem* ABCOnlineGameMode::GetOnline() const
{
	return UBCOnlineSubsystem::Get(this);
}

double ABCOnlineGameMode::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

int32 ABCOnlineGameMode::FindPlace(const AController* Player) const
{
	return Player ? Places.IndexOfByPredicate([Player](const FBCCrewPlace& Place) { return Place.Player.Get() == Player; }) : INDEX_NONE;
}

int32 ABCOnlineGameMode::FindPlaceById(const FString& Id) const
{
	return Id.IsEmpty() ? INDEX_NONE : Places.IndexOfByPredicate([&Id](const FBCCrewPlace& Place) { return Place.Id == Id; });
}

int32 ABCOnlineGameMode::CountGuests() const
{
	int32 Count = 0;
	for (const FBCCrewPlace& Place : Places)
	{
		Count += !Place.bHost && !Place.bAway ? 1 : 0;
	}
	return Count;
}

bool ABCOnlineGameMode::IsBanned(const FString& Id, const FString& Address) const
{
	return (!Id.IsEmpty() && BannedIds.Contains(Id)) || (!IsPrivateAddress(Address) && BannedAddresses.Contains(Address));
}

// ---------------------------------------------------------------- starting

void ABCOnlineGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	// Scripts/check_next.sh and every report of a player begin with this line.
	UE_LOG(LogBC, Display, TEXT("MAP %s, %s"), *UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()), BCTestMap::IsTownGame(GetWorld()) ? TEXT("the small game") : TEXT("NOT the small game"));

	FBCHostPlan Plan;
	UBCOnlineSubsystem* Online = GetOnline();
	if (Online && Online->TakePlan(Plan))
	{
		Game = MoveTemp(Plan.Save);
		Access = Plan.Access;
		HostKey = Plan.HostKey;
		Expected = MoveTemp(Plan.Expected);
		// A copy in which a finished mission is played again leaves the game on the disk alone, also when another machine takes it over.
		bKeepOnDisk = !Game.Sections.Contains(BCSave::ReplaySection);
	}
	else
	{
		// Opened directly: Play in the editor, Scripts/play.sh, a dedicated server, or the title screen.
		Game = FBCWorldSave();
		Game.GameId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Game.Code = BCOnline::MakeCode();
		Game.Secret = BCOnline::MakeKey();
		// Play in the editor does not write "listen" into the address, but the world knows already what it is going to be.
		Access = UGameplayStatics::HasOption(Options, TEXT("listen")) || GetNetMode() != NM_Standalone ? EBCJoinAccess::Local : EBCJoinAccess::Solo;
		// The world behind the title screen is nobody's game, and a test map is no story to go on with.
		bKeepOnDisk = Access != EBCJoinAccess::Solo && !BCTestMap::Is(GetWorld()) && !BCTestMap::IsSlice(GetWorld());
	}
}

void ABCOnlineGameMode::StartPlay()
{
	Super::StartPlay();
	if (Game.Sections.Num() > 0)
	{
		BCSave::ApplyWorld(GetWorld(), Game, WaitingVehicles, WaitingBags);
		KeepOldFile();
	}
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	// After a change of host the crew is on its way: their places and characters are theirs.
	for (const FString& Id : Expected)
	{
		FBCPlayerSave Saved;
		if (Places.Num() < MaxPlayers && FindPlaceById(Id) == INDEX_NONE && BCSave::ReadPlayer(Game, Id, Saved) && IsCastFree(Saved.CastId))
		{
			FBCCrewPlace& Place = Places.AddDefaulted_GetRef();
			Place.Id = Id;
			Place.CastId = Saved.CastId;
			Place.bNamed = Saved.bNamed;
			Place.Name = Saved.bNamed ? MakeUniqueName(Saved.Name, Id) : FString();
			NameByCast(Place);
			Place.Save = Saved;
			Place.PlayerId = GameSession ? GameSession->GetNextPlayerID() : 1000 + Places.Num();
			Place.bFromFile = true;
			MarkAway(Place);
		}
	}
	Expected.Reset();
	bStarted = true;
	LastCapture = Now();
	NextCapture = Now() + 3.0;
	BCGrowth::Watch(TEXT("saved game KB"), this, 0, [this]
	{
		int64 SavedLength = 0;
		for (const TPair<FName, FBCSaveSection>& Section : Game.Sections)
		{
			SavedLength += Section.Value.Text.Len();
		}
		return static_cast<double>(SavedLength) / 1024.0;
	});
	NextSnapshot = Now() + 5.0;
	NextAutosave = Now() + Settings.AutosaveSeconds;
	SetAccess(Access);
	GetWorldTimerManager().SetTimer(WatchTimer, this, &ABCOnlineGameMode::Watch, WatchSeconds, true);
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TCHAR* Name : CopySoonAfter)
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, false);
			if (Tag.IsValid())
			{
				CopyListeners.Emplace(Tag, Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &ABCOnlineGameMode::OnMoneyMoved)));
			}
		}
	}
	if (UBCOnlineSubsystem* Online = GetOnline())
	{
		Online->HostIsReady(this);
	}
	if (BCTestMap::Is(GetWorld()) || BCTestMap::IsSlice(GetWorld()))
	{
		FTimerHandle Once;
		GetWorldTimerManager().SetTimer(Once, this, &ABCOnlineGameMode::ParkTestCars, 1.f, false);
	}
}

void ABCOnlineGameMode::OnMoneyMoved(const FBCEvent& Event)
{
	// Soon, but never more often than every three seconds: a copy costs the host a few milliseconds.
	NextSnapshot = FMath::Min(NextSnapshot, FMath::Max(Now() + 1.0, LastCapture + 3.0));
}

void ABCOnlineGameMode::ParkTestCars()
{
	UWorld* World = GetWorld();
	UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
	TArray<APawn*> Already;
	if (Service)
	{
		Service->GetVehicles(Already);
	}
	TActorIterator<APlayerStart> Start(World);
	if (!Service || !Start)
	{
		return;
	}
	FTransform Begin = Start->GetActorTransform();
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	FBCRoadPoint Street;
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
	// The street of the bank, not the nearest one: the start is at a corner, and the middle of the side street is nearer. The second car stood in the middle of the crossing, and Main Street waited behind it.
	if (Bank && Game.Sections.IsEmpty() && FindTownStart(Begin) && Map->FindNearestRoad(Bank->Position, 6000.f, Street))
	{
		const FVector Ahead = Street.Direction.GetSafeNormal2D();
		// Always from the same point, also when the start itself had to move a step: the first scene (opening_grapevine.js) is written around the Ford.
		Street.Position += Ahead * (FVector::DotProduct(Begin.GetLocation() - Street.Position, Ahead) < 0.0 ? -3000.0 : 3000.0);
		// At the kerb of this street and not in the mouth of another.
		const auto IsHere = [Map, &Street](const FVector& Curb)
		{
			FBCRoadPoint There;
			return Map->FindNearestRoad(Curb, 2000.f, There) && There.Name == Street.Name;
		};
		// Two cars of their own at the curb beside them, the way the traffic goes on that side. The first seats four.
		const FVector Along = Street.Direction.GetSafeNormal2D();
		const FVector Right(-Along.Y, Along.X, 0.0);
		const double Side = FVector::DotProduct(Begin.GetLocation() - Street.Position, Right) >= 0.0 ? 1.0 : -1.0;
		int32 Parked = 0;
		for (const double Way : { 450.0, 1750.0, -1100.0, 1100.0, -1750.0, 2400.0 })
		{
			const FVector Curb = Street.Position + Along * Way + Right * Side * FMath::Max(0.0, Street.HalfWidth - 110.0);
			const FQuat Turn = (Along * Side).ToOrientationQuat();
			FHitResult Floor;
			if (Parked < 2 && IsHere(Curb) && World->LineTraceSingleByChannel(Floor, Curb + FVector(0.0, 0.0, 250.0), Curb - FVector(0.0, 0.0, 400.0), ECC_WorldStatic) && Floor.ImpactNormal.Z > 0.9
				&& !World->OverlapBlockingTestByChannel(Floor.ImpactPoint + FVector(0.0, 0.0, 130.0), Turn, ECC_Vehicle, FCollisionShape::MakeBox(FVector(260.0, 100.0, 90.0))))
			{
				FBCVehicleSpawn Own;
				Own.Model = Parked == 0 ? TEXT("ford_v8_b400") : TEXT("ford_model_a");
				Own.Transform = FTransform(Turn, Floor.ImpactPoint);
				Own.Owner = TEXT("player");
				Own.bKeys = true;
				Own.Fuel = 1.f;
				Parked += Service->SpawnVehicle(Own) ? 1 : 0;
			}
		}
		// One worth stealing, across the street: faster than theirs, and worth money at the scrap yard. Without its key.
		bool bPrize = false;
		for (const double Way : { 1900.0, -1900.0, 2700.0, -2700.0, 3500.0, 1100.0, -1100.0 })
		{
			const FVector Curb = Street.Position + Along * Way - Right * Side * FMath::Max(0.0, Street.HalfWidth - 110.0);
			const FQuat Turn = (-Along * Side).ToOrientationQuat();
			FHitResult Floor;
			if (!bPrize && IsHere(Curb) && World->LineTraceSingleByChannel(Floor, Curb + FVector(0.0, 0.0, 250.0), Curb - FVector(0.0, 0.0, 400.0), ECC_WorldStatic) && Floor.ImpactNormal.Z > 0.9
				&& !World->OverlapBlockingTestByChannel(Floor.ImpactPoint + FVector(0.0, 0.0, 130.0), Turn, ECC_Vehicle, FCollisionShape::MakeBox(FVector(300.0, 105.0, 90.0))))
			{
				FBCVehicleSpawn Prize;
				Prize.Model = TEXT("packard");
				Prize.Transform = FTransform(Turn, Floor.ImpactPoint);
				Prize.Owner = TEXT("civilian");
				Prize.bKeys = false;
				Prize.Dirt = 0.05f;
				bPrize = Service->SpawnVehicle(Prize) != nullptr;
			}
		}
		UE_LOG(LogBC, Log, TEXT("New game: %d cars at the curb, %d worth stealing."), Parked, bPrize ? 1 : 0);
		if (Parked > 0)
		{
			return;
		}
	}
	if (!Already.IsEmpty() || !Game.Sections.IsEmpty())
	{
		// A saved game has its own cars, and they come when somebody is near. Three new ones each time it is opened would fill the street.
		return;
	}
	const FVector Middle = Begin.GetLocation();
	const TCHAR* const Models[] = { TEXT("ford_v8_b400"), TEXT("ford_model_a"), TEXT("ford_v8_roadster") };
	int32 Next = 0;
	// Rings around the start, first where the player looks. The first three places with level ground and nothing in the way.
	for (int32 Step = 0; Step < 36 && Next < UE_ARRAY_COUNT(Models); ++Step)
	{
		const double Side = (Step % 2 == 0 ? 1.0 : -1.0) * 30.0 * ((Step % 12 + 1) / 2);
		const FRotator Way(0.0, Begin.Rotator().Yaw + Side, 0.0);
		const FVector Around = Middle + Way.Vector() * (700.0 + 450.0 * (Step / 12));
		FHitResult Ground;
		if (!World->LineTraceSingleByChannel(Ground, Around + FVector(0.0, 0.0, 300.0), Around - FVector(0.0, 0.0, 600.0), ECC_WorldStatic) || Ground.ImpactNormal.Z < 0.97)
		{
			continue;
		}
		const FRotator Facing(0.0, Way.Yaw + 90.0, 0.0);
		if (World->OverlapBlockingTestByChannel(Ground.ImpactPoint + FVector(0.0, 0.0, 125.0), Facing.Quaternion(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(290.0, 130.0, 100.0))))
		{
			continue;
		}
		FBCVehicleSpawn Car;
		Car.Model = Models[Next];
		Car.Transform = FTransform(Facing, Ground.ImpactPoint);
		Car.Owner = TEXT("player");
		Car.bKeys = true;
		Car.Fuel = 1.f;
		if (Service->SpawnVehicle(Car))
		{
			++Next;
		}
	}
	UE_LOG(LogBC, Log, TEXT("Test map: %d cars parked near the start."), Next);
}

void ABCOnlineGameMode::SetAccess(EBCJoinAccess NewAccess)
{
	Access = NewAccess;
	if (UBCOnlineStateComponent* State = UBCOnlineStateComponent::Get(this))
	{
		State->SetGame(Access == EBCJoinAccess::Solo ? FString() : Game.Code, Access);
	}
}

// ---------------------------------------------------------------- the door

bool ABCOnlineGameMode::IsReturningPlayer(const FString& Options, const FUniqueNetIdRepl& UniqueId) const
{
	return FindPlaceById(BCOnline::HashKey(UGameplayStatics::ParseOption(Options, TEXT("BCKey")))) != INDEX_NONE;
}

void ABCOnlineGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	const FString Id = BCOnline::HashKey(UGameplayStatics::ParseOption(Options, TEXT("BCKey")));
	const FString Version = UGameplayStatics::ParseOption(Options, TEXT("BCVer"));
	if (IsBanned(Id, Address))
	{
		ErrorMessage = TEXT("The host doesn't want you in this game.");
		return;
	}
	if (!Version.IsEmpty() && Version != BCOnline::GetVersion())
	{
		UE_LOG(LogBC, Log, TEXT("Online: a guest with version %s was refused, this is %s."), *Version.Left(64), *BCOnline::GetVersion());
		ErrorMessage = BCOnline::ExplainVersions(Version.Left(64), BCOnline::GetVersion());
		return;
	}
	if (!Version.IsEmpty() && !UGameplayStatics::HasOption(Options, TEXT("BCWorld")) && UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()) == UBCOnlineSettings::Get().WorldMap)
	{
		ErrorMessage = TEXT("The host plays in the whole country, and your copy of the game has only Grapevine. Get the same app as the host.");
		return;
	}
	if (bHandover || !bStarted)
	{
		// The guest's game knows this sentence and tries again by itself.
		ErrorMessage = BCOnline::BusyText;
		return;
	}
	// Somebody who has a character in this saved game does not need the code again.
	const bool bKnown = IsReturningPlayer(Options, UniqueId) || (Access != EBCJoinAccess::Solo && !Id.IsEmpty() && Game.Sections.Contains(BCSave::PlayerSection(Id)));
	if (!bKnown)
	{
		if (Access == EBCJoinAccess::Solo)
		{
			ErrorMessage = TEXT("This game is private right now. Ask the host to open it.");
			return;
		}
		// "Everybody at home" means at home: with a port opened in the router the whole internet stands at the same door. And who finds the game in Epic's list has to know the code too.
		const bool bNeedsCode = Access != EBCJoinAccess::Local || !BCOnline::IsHomeAddress(Address);
		if (bNeedsCode && BCOnline::CleanCode(UGameplayStatics::ParseOption(Options, TEXT("BCCode"))) != Game.Code)
		{
			int32& Wrong = WrongCodes.FindOrAdd(Address);
			ErrorMessage = ++Wrong > MaxWrongCodes ? TEXT("Too many wrong codes. Ask the host for a new game code.") : TEXT("That isn't the code for this game. Ask the host for it.");
			return;
		}
		if (const int32* Wrong = WrongCodes.Find(Address); Wrong && *Wrong > MaxWrongCodes)
		{
			ErrorMessage = TEXT("Too many wrong codes. Ask the host for a new game code.");
			return;
		}
	}
	const int32 Kept = FindPlaceById(Id);
	if (Kept != INDEX_NONE && Places[Kept].bAway)
	{
		// Their line is back, but loading the map takes a while: do not give the place away meanwhile.
		Places[Kept].AwayUntil = FMath::Max(Places[Kept].AwayUntil, Now() + 60.0);
		if (IBCPartyInterface* Party = GetParty(GetWorld()))
		{
			Party->ExtendHold(Places[Kept].PartyKey, 60.f);
		}
	}
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
}

FString ABCOnlineGameMode::MakeUniqueName(const FString& Wanted, const FString& Id) const
{
	const FString Base = Wanted.IsEmpty() ? FString(TEXT("Outlaw")) : Wanted;
	FString Name = Base;
	for (int32 Number = 2; Places.ContainsByPredicate([&](const FBCCrewPlace& Place) { return Place.Id != Id && Place.Name == Name; }); ++Number)
	{
		Name = FString::Printf(TEXT("%s %d"), *Base.Left(13), Number);
	}
	return Name;
}

FString ABCOnlineGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const bool bHost = NewPlayerController && Places.IsEmpty() && GetNetMode() != NM_DedicatedServer;
	FString Key = UGameplayStatics::ParseOption(Options, TEXT("BCKey"));
	if (bHost && Key.IsEmpty())
	{
		Key = HostKey;
	}
	if (Key.Len() < 32 || Key.Len() > 64)
	{
		Key = BCOnline::MakeKey();
	}
	const FString Id = BCOnline::HashKey(Key);

	int32 Index = FindPlaceById(Id);
	if (Index == INDEX_NONE && UniqueId.IsValid())
	{
		// The character module gives a waiting character to whoever shows this id, and without an account service anybody can write any id.
		const FString Account = UniqueId.ToString();
		if (Places.ContainsByPredicate([&Account](const FBCCrewPlace& Place) { return Place.bAway && Place.PartyKey == Account; }))
		{
			return TEXT("Your old spot is still being saved. Try again in a minute.");
		}
	}
	if (Index != INDEX_NONE)
	{
		if (Places[Index].Player.IsValid())
		{
			// The old connection has not noticed yet that it is dead.
			Detach(Places[Index]);
		}
		// Ours again; taken back below before anybody else can ask.
		ReleaseCast(Places[Index].CastId);
	}
	else if (Places.Num() >= MaxPlayers)
	{
		// Two people can pass the check at the door in the same moment.
		return TEXT("This game already has six players.");
	}

	const FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	ABCPlayerState* State = NewPlayerController ? NewPlayerController->GetPlayerState<ABCPlayerState>() : nullptr;
	if (!Error.IsEmpty() || !State)
	{
		if (Index != INDEX_NONE)
		{
			ReserveCast(Places[Index].CastId);
		}
		return Error;
	}

	const bool bReturning = Index != INDEX_NONE;
	if (!bReturning)
	{
		Index = Places.AddDefaulted();
		Places[Index].Id = Id;
		Places[Index].JoinedAt = Now();
		Places[Index].PlayerId = State->GetPlayerId();
	}
	FBCCrewPlace& Place = Places[Index];
	Place.Key = Key;
	Place.Player = NewPlayerController;
	Place.bHost = bHost;
	Place.bLeaves = false;
	Place.CloseAt = 0.0;

	FString Wanted = BCOnline::DecodeName(UGameplayStatics::ParseOption(Options, TEXT("BCName")));
	// Never the name the engine brings along: that is the one of the computer.
	const bool bTyped = !Wanted.IsEmpty();

	bool bHasSave = bReturning;
	if (bReturning)
	{
		// One number for one person, however often the line drops.
		State->SetPlayerId(Place.PlayerId);
		// The character module finds waiting characters by name when there is no account.
		Wanted = Place.Name;
		Place.bNamed |= bTyped && Place.Name == BCOnline::DecodeName(UGameplayStatics::ParseOption(Options, TEXT("BCName")));
	}
	else if (BCSave::ReadPlayer(Game, Id, Place.Save))
	{
		bHasSave = true;
		Place.bFromFile = true;
	}
	Place.bNamed = bReturning ? Place.bNamed : bTyped;
	Place.Name = MakeUniqueName(Wanted, Id);
	Place.Save.Name = Place.Name;
	Place.Save.bNamed = Place.bNamed;
	ChangeName(NewPlayerController, Place.Name, false);

	if (bHasSave)
	{
		const FName Before = bReturning ? Place.CastId : Place.Save.CastId;
		RequestCast(State, Before);
		// A friend may play their old character by now; the body has to be the one they got.
		Place.Save.CastId = State->CastId;
		State->SetMoney(Place.Save.Money);
		Place.bRestore = true;
		Place.RestoreSince = Now();
	}
	Place.CastId = State->CastId;
	NameByCast(Place);
	return Error;
}

void ABCOnlineGameMode::NameByCast(FBCCrewPlace& Place)
{
	const APlayerController* Player = Place.Player.Get();
	const ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	const FName CastId = State && !State->CastId.IsNone() ? State->CastId : Place.CastId;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Entry = Data && !CastId.IsNone() && !Place.bNamed ? Data->FindEntry(TEXT("cast"), CastId) : nullptr;
	FString Words;
	if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("name"), Words))
	{
		return;
	}
	const FString Name = MakeUniqueName(BCOnline::CleanName(Words), Place.Id);
	if (Name != Place.Name)
	{
		Place.Name = Name;
		Place.Save.Name = Name;
		if (APlayerController* Known = Place.Player.Get())
		{
			ChangeName(Known, Name, false);
		}
	}
}

void ABCOnlineGameMode::PostLogin(APlayerController* NewPlayer)
{
	const int32 Index = FindPlace(NewPlayer);
	if (Index != INDEX_NONE)
	{
		Places[Index].bAway = false;
		Places[Index].JoinedAt = Now();
		Places[Index].RideUntil = Places[Index].bRestore ? 0.0 : Now() + 8.0;
		if (UNetConnection* Line = NewPlayer->GetNetConnection())
		{
			Places[Index].Address = Line->LowLevelGetRemoteAddress(false);
			FActorSpawnParameters Parameters;
			Parameters.Owner = NewPlayer;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Parameters.ObjectFlags |= RF_Transient;
			Places[Index].Link = GetWorld()->SpawnActor<ABCOnlineLink>(ABCOnlineLink::StaticClass(), FTransform::Identity, Parameters);
			UE_LOG(LogBC, Log, TEXT("Online: %s joined from %s as %s."), *Places[Index].Name, *BCOnline::HideAddress(Places[Index].Address), *Places[Index].CastId.ToString());
		}
	}
	Super::PostLogin(NewPlayer);
	if (const int32 Mine = FindPlace(NewPlayer); Mine != INDEX_NONE)
	{
		NameByCast(Places[Mine]);
	}
	if (bStarted)
	{
		PublishCrew();
	}
}

// ---------------------------------------------------------------- arriving in the world

FTransform ABCOnlineGameMode::FindSpawnTransform(const AController* NewPlayer, const AActor* StartSpot) const
{
	const int32 Index = FindPlace(NewPlayer);
	if (Index != INDEX_NONE && Places[Index].bRestore && Places[Index].Save.bHasBody)
	{
		const APawn* Waiting = Places[Index].Person.Get();
		const FTransform Before = Waiting ? Waiting->GetActorTransform() : Places[Index].Save.Body.Transform;
		return FTransform(FRotator(0.0, Before.Rotator().Yaw, 0.0), Before.GetLocation() + FVector(0.0, 0.0, 10.0));
	}
	FTransform Safe;
	return FindSafePlace(NewPlayer, Safe) || FindTownStart(Safe) ? Safe : Super::FindSpawnTransform(NewPlayer, StartSpot);
}

bool ABCOnlineGameMode::FindTownStart(FTransform& Out) const
{
	const UWorld* World = GetWorld();
	const UBCDataSubsystem* Data = BCTestMap::IsTownGame(World) && !GIsAutomationTesting ? UBCDataSubsystem::Get(this) : nullptr;
	const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
	const FBCLocation* Store = Data ? Data->FindLocation(TEXT("grapevine_store")) : nullptr;
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	FBCRoadPoint Street;
	if (!Bank || !Store || !Map || !Map->IsReady() || !Map->FindNearestRoad(Bank->Position, 6000.f, Street))
	{
		return false;
	}
	FVector Along = Street.Direction.GetSafeNormal2D();
	Along *= FVector::DotProduct(Along, Store->Position - Street.Position) < 0.0 ? -1.0 : 1.0;
	FVector Across(-Along.Y, Along.X, 0.0);
	Across *= FVector::DotProduct(Across, Bank->Position - Street.Position) > 0.0 ? -1.0 : 1.0;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCTownStart), true);
	for (int32 Step = 0; Step < 24; ++Step)
	{
		// Thirty to fifty metres up the street, on the side from which the front of the bank is seen; then the other side.
		const FVector Side = Step < 12 ? Across : -Across;
		const FVector Around = Street.Position + Along * (3000.0 + 180.0 * (Step % 12)) + Side * (Street.HalfWidth + 90.0);
		FHitResult Ground;
		if (!World->LineTraceSingleByObjectType(Ground, Around + FVector(0.0, 0.0, 250.0), Around - FVector(0.0, 0.0, 400.0), FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Ground.bStartPenetrating || Ground.ImpactNormal.Z < 0.9)
		{
			continue;
		}
		const FVector Place = Ground.ImpactPoint + FVector(0.0, 0.0, 100.0);
		if (!World->OverlapBlockingTestByChannel(Place, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(45.f, 92.f)))
		{
			Out = FTransform(FRotator(0.0, (Bank->Position - Place).Rotation().Yaw, 0.0), Place);
			return true;
		}
	}
	return false;
}

bool ABCOnlineGameMode::FindSafePlace(const AController* NewPlayer, FTransform& Out, const APawn* Only) const
{
	struct FFriend
	{
		const APawn* Person = nullptr;
		float Danger = 0.f;
	};
	const UWorld* World = GetWorld();
	const IBCLawInterface* Law = IBCLawInterface::Get(World);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(World);
	TArray<FFriend, TInlineAllocator<8>> Friends;
	for (const FBCCrewPlace& Place : Places)
	{
		const APlayerController* Player = Place.Player.Get();
		const APawn* Person = Player && Player != NewPlayer ? BCSave::GetPerson(Player->PlayerState) : nullptr;
		if (!Person || (Only && Person != Only))
		{
			continue;
		}
		FFriend& Friend = Friends.AddDefaulted_GetRef();
		Friend.Person = Person;
		Friend.Danger = Law ? Law->GetHeat(Player->PlayerState) : 0.f;
		Friend.Danger += static_cast<float>(Person->GetVelocity().Size()) / 1000.f;
		const EBCCustody Custody = Law ? Law->GetCustody(Player->PlayerState) : EBCCustody::Free;
		if (Custody != EBCCustody::Free)
		{
			// Nobody starts in a cell, or among the officers with the handcuffs.
			Friend.Danger += Custody == EBCCustody::Jailed ? 8.f : 4.f;
		}
		FBCMissionView View;
		if (Missions && Missions->GetMissionView(Player->PlayerState, View) && View.bInCutscene)
		{
			// Nor in the picture of somebody else's scene.
			Friend.Danger += 1.5f;
		}
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Combatant && Combatant->GetCondition() != EBCCondition::Able)
		{
			Friend.Danger += 3.f;
		}
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		if (Character && Character->GetSeat().Vehicle)
		{
			Friend.Danger += 0.5f;
		}
	}
	Friends.Sort([](const FFriend& A, const FFriend& B) { return A.Danger < B.Danger; });

	float HalfHeight = 92.f;
	float Radius = 35.f;
	if (const ACharacter* Default = DefaultPawnClass ? Cast<ACharacter>(DefaultPawnClass->GetDefaultObject()) : nullptr)
	{
		HalfHeight = Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Radius = Default->GetCapsuleComponent()->GetScaledCapsuleRadius();
	}
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);

	for (const FFriend& Friend : Friends)
	{
		const bool bDanger = Friend.Danger >= 1.f;
		const FVector Center = Friend.Person->GetActorLocation();
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSafeSpawn), false, Friend.Person);
		// In a quiet moment right beside the friend and in the same room. In a fight some way off, first where the friend cannot be seen from.
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (int32 Step = 0; Step < 24; ++Step)
			{
				const double Distance = bDanger ? 2200.0 + 900.0 * (Step / 8) : 180.0 + 130.0 * (Step / 8);
				const double Yaw = Friend.Person->GetActorRotation().Yaw + 180.0 + 45.0 * Step;
				FVector Around = Center + FRotator(0.0, Yaw, 0.0).Vector() * Distance;
				double Reach = bDanger ? 1500.0 : 160.0;
				FBCRoadPoint Street;
				if (bDanger && Map && Map->FindNearestRoad(Around, 2500.f, Street))
				{
					// In a town the ground from above is a roof. The edge of the street is not.
					const FVector Along = Street.Direction.GetSafeNormal2D();
					const FVector Right(-Along.Y, Along.X, 0.0);
					Around = Street.Position + Right * (FVector::DotProduct(Around - Street.Position, Right) >= 0.0 ? 1.0 : -1.0) * (Street.HalfWidth + 90.0);
					Reach = 250.0;
					if (FVector::DistSquared2D(Around, Center) < FMath::Square(1500.0))
					{
						continue;
					}
				}
				FHitResult Ground;
				if (!World->LineTraceSingleByChannel(Ground, Around + FVector(0.0, 0.0, Reach), Around - FVector(0.0, 0.0, Reach + 250.0), ECC_WorldStatic, Query) || Ground.ImpactNormal.Z < 0.75)
				{
					continue;
				}
				FBCWaterSample Water;
				if (Map && Map->GetWater(Ground.ImpactPoint, Water) && Water.SurfaceZ > Ground.ImpactPoint.Z + 60.0)
				{
					continue;
				}
				const FVector Spot = Ground.ImpactPoint + FVector(0.0, 0.0, HalfHeight + 4.0);
				if (World->OverlapBlockingTestByChannel(Spot, FQuat::Identity, ECC_Pawn, Shape, Query))
				{
					continue;
				}
				FHitResult Between;
				const bool bHidden = World->LineTraceSingleByChannel(Between, Center + FVector(0.0, 0.0, 50.0), Spot + FVector(0.0, 0.0, 50.0), ECC_Visibility, Query);
				if (Pass == 0 && bHidden != bDanger)
				{
					continue;
				}
				Out = FTransform(FRotator(0.0, (Center - Spot).Rotation().Yaw, 0.0), Spot);
				return true;
			}
		}
	}
	return false;
}

void ABCOnlineGameMode::Restore(FBCCrewPlace& Place, double Time)
{
	APlayerController* Player = Place.Player.Get();
	ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	APawn* Person = BCSave::GetPerson(State);
	if (!Person)
	{
		return;
	}
	const double Waited = Time - Place.RestoreSince;

	// 1. The same body, if it is still standing there.
	if (!Place.PartyKey.IsEmpty())
	{
		APawn* Before = Place.Person.Get();
		IBCPartyInterface* Party = GetParty(GetWorld());
		if (Before && Before != Person && Party)
		{
			// The character module looks by itself in its next tick; ask only when it did not recognise the player.
			if (Waited < 0.4)
			{
				return;
			}
			Party->Reclaim(Player, Place.PartyKey);
			Person = BCSave::GetPerson(State);
		}
		const bool bSame = Before && Before == Person;
		Place.PartyKey.Reset();
		if (bSame)
		{
			Place.bRestore = false;
			Place.CastId = State->CastId;
			BCSave::ApplyExtras(State, Place.Save);
			Announce(this, TEXT("BC.Event.Online.Back"), Place);
			return;
		}
	}

	// 2. A new body, made to look and stand like the old one. Its weapons come from another module within a frame or two.
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	const bool bReady = IBCCombatantInterface::Get(Person) && Character && !Character->GetCastId().IsNone();
	if (!bReady && Waited < 4.0)
	{
		return;
	}
	Place.Person = Person;
	Place.bRestore = false;
	BCSave::ApplyBody(Person, Place.Save, true, Place.bFromFile);
	BCSave::ApplyExtras(State, Place.Save);
	// Nobody is put from the cell back into the car of the police.
	const IBCLawInterface* Law = IBCLawInterface::Get(GetWorld());
	const bool bFree = !Law || Law->GetCustody(State) == EBCCustody::Free;
	// Nor whoever was not put back where they had been saved.
	const bool bMoved = Place.Save.Body.Transform.IsValid() && FVector::Dist2D(Person->GetActorLocation(), Place.Save.Body.Transform.GetLocation()) > 2000.0;
	Place.SeatUntil = Place.Save.Plate.IsEmpty() || !bFree || bMoved ? 0.0 : Time + 30.0;
	Place.bFromFile = false;
	Announce(this, TEXT("BC.Event.Online.Back"), Place);
}

void ABCOnlineGameMode::BringVehicles()
{
	UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
	if (!Service)
	{
		return;
	}
	const UWorld* World = GetWorld();
	for (int32 Index = WaitingVehicles.Num() - 1; Index >= 0; --Index)
	{
		const FVector Location = WaitingVehicles[Index].Transform.GetLocation();
		const bool bNear = Places.ContainsByPredicate([&Location](const FBCCrewPlace& Place)
		{
			const APawn* Person = Place.Person.Get();
			return Person && FVector::DistSquared2D(Person->GetActorLocation(), Location) < FMath::Square(25000.0);
		});
		FHitResult Ground;
		if (bNear && BCGroundRescue::IsLoaded(World, Location) && World->LineTraceSingleByChannel(Ground, Location + FVector(0.0, 0.0, 200.0), Location - FVector(0.0, 0.0, 400.0), ECC_WorldStatic))
		{
			const FBCVehicleRecord Record = WaitingVehicles[Index];
			WaitingVehicles.RemoveAt(Index);
			APawn* Car = Service->RestoreVehicle(Record);
			UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
			for (int32 Bag = WaitingBags.Num() - 1; Bag >= 0 && Things; --Bag)
			{
				if (WaitingBags[Bag].Plate == Record.Plate)
				{
					// Out of the list first: what the new sack sets off must not find it still waiting.
					const FBCLooseBag Loose = WaitingBags[Bag];
					WaitingBags.RemoveAt(Bag);
					Things->SpawnBag(Loose.Contents, Loose.Location + FVector(0.0, 0.0, 20.0), Car);
				}
			}
			// One each time: building a car takes a moment.
			break;
		}
	}

	// Back into the seat, if nobody else has taken it.
	TArray<APawn*> Vehicles;
	for (FBCCrewPlace& Place : Places)
	{
		APawn* Person = Place.Person.Get();
		if (Place.SeatUntil <= 0.0 || Place.bRestore || !Person)
		{
			continue;
		}
		if (Now() > Place.SeatUntil)
		{
			Place.SeatUntil = 0.0;
			continue;
		}
		if (Vehicles.IsEmpty())
		{
			Service->GetVehicles(Vehicles);
		}
		for (APawn* Vehicle : Vehicles)
		{
			const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
			FBCVehicleReadout Readout;
			if (Car)
			{
				Car->GetReadout(Readout);
			}
			if (!Car || Readout.Plate != Place.Save.Plate)
			{
				continue;
			}
			const int32 Seat = Place.Save.Seat;
			IBCLawVehicleInterface* Seats = BCLaw::Find<IBCLawVehicleInterface>(Vehicle);
			if (Seats && Seat >= 0 && Seat < Car->GetNumSeats() && !Car->GetOccupant(Seat) && FVector::DistSquared(Vehicle->GetActorLocation(), Person->GetActorLocation()) < FMath::Square(3000.0))
			{
				Seats->SeatLawPawn(Person, Seat);
			}
			Place.SeatUntil = 0.0;
			break;
		}
	}
}

void ABCOnlineGameMode::OfferRides()
{
	for (FBCCrewPlace& Place : Places)
	{
		if (Place.RideUntil <= 0.0 || Place.bAway)
		{
			continue;
		}
		const APlayerController* Player = Place.Player.Get();
		APawn* Person = Player ? BCSave::GetPerson(Player->PlayerState) : nullptr;
		const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
		if (Now() > Place.RideUntil || (Character && Character->GetSeat().Vehicle))
		{
			Place.RideUntil = 0.0;
			continue;
		}
		if (!Character || Character->GetCastId().IsNone())
		{
			continue;
		}
		for (const FBCCrewPlace& Friend : Places)
		{
			const IBCCharacterInterface* Driver = &Friend != &Place ? Cast<IBCCharacterInterface>(Friend.Person.Get()) : nullptr;
			AActor* Vehicle = Driver ? Driver->GetSeat().Vehicle.Get() : nullptr;
			const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
			IBCLawVehicleInterface* Seats = Vehicle ? BCLaw::Find<IBCLawVehicleInterface>(Vehicle) : nullptr;
			if (!Car || !Seats || Vehicle->GetVelocity().SizeSquared() < FMath::Square(500.0))
			{
				continue;
			}
			// A car that is gone in two seconds: the newcomer sits in it.
			for (int32 Seat = 1; Seat < Car->GetNumSeats(); ++Seat)
			{
				if (!Car->GetOccupant(Seat) && Seats->SeatLawPawn(Person, Seat))
				{
					Place.RideUntil = 0.0;
					break;
				}
			}
			if (Place.RideUntil <= 0.0)
			{
				break;
			}
		}
	}
}

// ---------------------------------------------------------------- leaving

void ABCOnlineGameMode::StoreRecord(FBCCrewPlace& Place)
{
	const APlayerController* Player = Place.Player.Get();
	const ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	if (Place.bRestore)
	{
		// Not back in the world yet: what we have is better than what we see.
		return;
	}
	if (State)
	{
		if (APawn* Person = BCSave::GetPerson(State))
		{
			Place.Person = Person;
		}
		Place.CastId = State->CastId;
	}
	APawn* Person = Place.Person.Get();
	if (!Person && Place.bAway && !Place.bFromFile)
	{
		// The character has been taken out of the world, and its sacks were left there.
		Place.Save.Bags.Reset();
		Place.Save.Plate.Reset();
	}
	const bool bKnown = Place.Save.bHasBody;
	const FTransform Stood = Place.Save.Body.Transform;
	const FString Plate = Place.Save.Plate;
	const int32 Seat = Place.Save.Seat;
	BCSave::CapturePlayer(State, Person, Place.Save);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(GetWorld());
	FBCMissionView View;
	if (bKnown && Person && (Person->IsHidden() || (Missions && State && Missions->GetMissionView(State, View) && View.bInCutscene)))
	{
		// In somebody's cupboard, or on the stage of a scene: neither is there after loading. They wake where they stood before.
		Place.Save.Body.Transform = Stood;
		Place.Save.Plate = Plate;
		Place.Save.Seat = Seat;
	}
	Place.Save.CastId = Place.CastId;
	Place.Save.Name = Place.Name;
	Place.Save.bNamed = Place.bNamed;
}

void ABCOnlineGameMode::StorePartner(FBCCrewPlace& Place, double Time)
{
	const IBCPartyInterface* Party = Place.bHost && !Place.bAway && !Place.bRestore ? GetParty(GetWorld()) : nullptr;
	APawn* Partner = Party ? Party->GetPartner() : nullptr;
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Partner);
	const IBCCombatantInterface* Fighter = Partner ? IBCCombatantInterface::Get(Partner) : nullptr;
	if (!Person || !Fighter || Person->GetCastId().IsNone())
	{
		return;
	}
	if (Place.PartnerSeen.Get() != Partner)
	{
		if (Place.Save.bHasPartner && Place.Save.PartnerBody.CastId == Person->GetCastId())
		{
			// The same person in a new body, after loading or after a friend has left. Their usual guns come from another module within a moment, ours after those.
			if (Place.PartnerNew.Get() != Partner)
			{
				Place.PartnerNew = Partner;
				Place.PartnerSince = Time;
			}
			if (Time - Place.PartnerSince < 1.5)
			{
				return;
			}
			BCSave::ApplyPartner(Partner, Place.Save);
		}
		Place.PartnerSeen = Partner;
		return;
	}
	if (Fighter->GetCondition() == EBCCondition::Dead)
	{
		return;
	}
	Place.Save.bHasPartner = true;
	Person->WriteRecord(Place.Save.PartnerBody);
	Place.Save.PartnerLoadout.Reset();
	Fighter->GetLoadout(Place.Save.PartnerLoadout);
	Place.Save.PartnerEquipped = Fighter->GetEquipped();
}

void ABCOnlineGameMode::KeepOldFile()
{
	const UBCOnlineSubsystem* Online = GetOnline();
	const FBCSaveSection* Written = Game.Sections.Find(BCSave::EditionSection);
	const bool bOlder = !Written || FCString::Atoi(*Written->Text) < FBCWorldSave::Edition;
	const TArray<FString> Lost = BCSave::TakeTrouble();
	if (Online && bKeepOnDisk && (bOlder || Lost.Num() > 0))
	{
		const FString Path = Online->GetSavePath(Game.GameId);
		if (IFileManager::Get().FileExists(*Path) && IFileManager::Get().Copy(*(Path + TEXT(".before")), *Path, true, true) != COPY_OK)
		{
			UE_LOG(LogBC, Warning, TEXT("No copy of the older saved game could be made: %s"), *Path);
		}
	}
	// When the first page has gone, and the weapons have been read too.
	GetWorldTimerManager().SetTimer(TroubleTimer, FTimerDelegate::CreateWeakLambda(this, [this, Lost]()
	{
		TArray<FString> All = Lost;
		All.Append(BCSave::TakeTrouble());
		if (UBCOnlineSubsystem* Told = All.Num() > 0 ? GetOnline() : nullptr)
		{
			Told->OnNotice.Broadcast(FString::Printf(TEXT("Not everything in this saved game could be read: %s. The file as it was is kept, with .before at the end of its name."), *FString::Join(All, TEXT(", "))), true);
		}
	}), 12.f, false);
}

void ABCOnlineGameMode::Detach(FBCCrewPlace& Place)
{
	APlayerController* Player = Place.Player.Get();
	if (!Player)
	{
		return;
	}
	StoreRecord(Place);
	Place.PartyKey = MakePartyKey(Player->PlayerState);
	if (Cast<IBCPlayerInterface>(Player))
	{
		// The character module's controller keeps the character for its return instead of destroying it.
		Player->PawnLeavingGame();
	}
	else if (Player->GetPawn())
	{
		Player->GetPawn()->Destroy();
	}
	if (ABCPlayerState* State = Player->GetPlayerState<ABCPlayerState>())
	{
		State->SetCastId(NAME_None);
	}
	if (ABCOnlineLink* Link = Place.Link.Get())
	{
		Link->Destroy();
	}
	Place.Player.Reset();
	MarkAway(Place);
	if (UNetConnection* Line = Player->GetNetConnection())
	{
		Line->Close();
	}
}

void ABCOnlineGameMode::MarkAway(FBCCrewPlace& Place)
{
	Place.bAway = true;
	Place.bWeakLine = false;
	Place.AwayUntil = Now() + UBCOnlineSettings::Get().GraceSeconds;
	ReserveCast(Place.CastId);
	if (bStarted)
	{
		UE_LOG(LogBC, Log, TEXT("Online: %s lost the connection."), *Place.Name);
		Announce(this, TEXT("BC.Event.Online.Away"), Place);
	}
}

void ABCOnlineGameMode::PlayerLeaves(APlayerController* Player)
{
	const int32 Index = FindPlace(Player);
	if (Index != INDEX_NONE && !Places[Index].bHost)
	{
		StoreRecord(Places[Index]);
		Places[Index].bLeaves = true;
		Places[Index].CloseAt = Now() + 1.0;
	}
}

void ABCOnlineGameMode::Kick(int32 PlayerId, bool bBan)
{
	FBCCrewPlace* Place = Places.FindByPredicate([PlayerId](const FBCCrewPlace& One) { return One.PlayerId == PlayerId; });
	if (!Place || Place->bHost)
	{
		return;
	}
	if (bBan)
	{
		BannedIds.Add(Place->Id);
		if (!IsPrivateAddress(Place->Address))
		{
			BannedAddresses.Add(Place->Address);
		}
	}
	StoreRecord(*Place);
	Place->bLeaves = true;
	// The message needs a moment before the line is cut.
	Place->CloseAt = Now() + 0.5;
	if (Place->Link.IsValid())
	{
		Place->Link->ClientFarewell(EBCFarewell::Kicked, TEXT("The host removed you from the game."));
	}
}

void ABCOnlineGameMode::Logout(AController* Exiting)
{
	const int32 Index = FindPlace(Exiting);
	const UWorld* World = GetWorld();
	if (Index != INDEX_NONE && World && !World->bIsTearingDown && !Places[Index].bHost)
	{
		FBCCrewPlace& Place = Places[Index];
		// The controller has let go of its character already; the last record is at most a second old.
		if (const ABCPlayerState* State = Exiting->GetPlayerState<ABCPlayerState>())
		{
			Place.CastId = State->CastId;
			if (!Place.bRestore)
			{
				// Money and pockets of the same moment, or a thing given away just now would exist twice.
				BCSave::CapturePlayer(State, nullptr, Place.Save);
			}
		}
		Place.PartyKey = MakePartyKey(Exiting->PlayerState);
		if (ABCOnlineLink* Link = Place.Link.Get())
		{
			Link->Destroy();
		}
		Place.Player.Reset();
		if (!Place.bLeaves)
		{
			MarkAway(Place);
		}
	}
	Super::Logout(Exiting);
}

void ABCOnlineGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Listener : CopyListeners)
		{
			Events->StopListening(Listener.Key, Listener.Value);
		}
	}
	CopyListeners.Reset();
	// Actors are already going, so the last capture is what counts; it is at most ten seconds old.
	if (bStarted && !bHandover)
	{
		SaveToDisk();
	}
	Super::EndPlay(EndPlayReason);
}

void ABCOnlineGameMode::RemovePlace(int32 Index)
{
	FBCCrewPlace Place = Places[Index];
	Places.RemoveAt(Index);
	if (APawn* Person = Place.Person.Get())
	{
		if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
		{
			// The loot stays with the crew.
			Things->DropEverything(Person);
		}
		if (AController* Mind = Person->GetController())
		{
			Mind->UnPossess();
			if (!Mind->IsPlayerController())
			{
				Mind->Destroy();
			}
		}
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Character->GetSeat().Vehicle.Get()))
			{
				Car->TryExit(Person, true);
			}
		}
		Person->Destroy();
	}
	if (!Place.bFromFile)
	{
		// Somebody who never came back after a change of host still has the sacks in the record: they were not put into the world.
		Place.Save.Bags.Reset();
	}
	Place.Save.Plate.Reset();
	Place.Save.Seat = INDEX_NONE;
	BCSave::WritePlayer(Game, Place.Id, Place.Save);
	ReleaseCast(Place.CastId);
	UE_LOG(LogBC, Log, TEXT("Online: the place of %s is free again."), *Place.Name);
	Announce(this, TEXT("BC.Event.Online.Gone"), Place);
}

// ---------------------------------------------------------------- four times a second

void ABCOnlineGameMode::WatchLine(FBCCrewPlace& Place, double Time)
{
	APlayerController* Player = Place.Player.Get();
	UNetConnection* Line = Player ? Player->GetNetConnection() : nullptr;
	const UNetDriver* Driver = Line ? Line->GetDriver() : nullptr;
	if (!Driver)
	{
		Place.bWeakLine = false;
		return;
	}
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	const double Silence = Driver->GetElapsedTime() - Line->LastReceiveTime;
	Place.bWeakLine = Silence > Settings.WeakSeconds || (Player->PlayerState && Player->PlayerState->GetPingInMilliseconds() > 350.f);
	if (Silence > (Time - Place.JoinedAt < 30.0 ? Settings.LostSecondsWhileLoading : Settings.LostSeconds))
	{
		Detach(Place);
	}
}

void ABCOnlineGameMode::Watch()
{
	const double Time = Now();
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	if (Time >= NextCapture)
	{
		NextCapture = Time + 1.0;
		for (FBCCrewPlace& Place : Places)
		{
			StoreRecord(Place);
			StorePartner(Place, Time);
		}
	}
	for (FBCCrewPlace& Place : Places)
	{
		if (!Place.bAway)
		{
			NameByCast(Place);
		}
		if (Place.bRestore && !Place.bAway)
		{
			Restore(Place, Time);
		}
		if (!Place.bHost && !Place.bAway)
		{
			WatchLine(Place, Time);
		}
	}
	for (int32 Index = Places.Num() - 1; Index >= 0; --Index)
	{
		FBCCrewPlace& Place = Places[Index];
		if (Place.bLeaves)
		{
			APlayerController* Player = Place.Player.Get();
			if (Player && Time >= Place.CloseAt)
			{
				Place.CloseAt = Time + 5.0;
				if (UNetConnection* Line = Player->GetNetConnection())
				{
					Line->Close();
				}
			}
			else if (!Player)
			{
				RemovePlace(Index);
			}
			continue;
		}
		if (Place.bAway)
		{
			// The character module may give the reservation back before we do.
			ReserveCast(Place.CastId);
			if (Time > Place.AwayUntil && (!Place.Person.IsValid() || Time > Place.AwayUntil + LongestWait))
			{
				RemovePlace(Index);
			}
		}
	}
	BringVehicles();
	OfferRides();
	PublishCrew();

	if (Time >= NextSnapshot && !bHandover)
	{
		// The whole world in one frame is felt by the host: about a millisecond each time, until all of it is read.
		if (bStarted && !BCSave::CaptureModules(GetWorld(), Game, NextModule, 0.001))
		{
			return;
		}
		NextModule = 0;
		NextSnapshot = Time + Settings.SnapshotSeconds;
		CaptureAll(false);
		CopiesDue.Reset();
		// The first two in line for taking over get every copy, the others one a minute: they are only asked when three machines have gone.
		const bool bForAll = Snapshots % 6 == 0;
		// Every third copy also has what people know and tell each other.
		bTalkDue = Snapshots++ % 3 == 0;
		int32 Heirs = 0;
		for (const FBCCrewPlace& Place : Places)
		{
			if (Place.Link.IsValid())
			{
				if (Heirs < 2 || bForAll || !Place.Link->HasCopy())
				{
					CopiesDue.Add(Place.Link);
				}
				Heirs += Place.bAway || Place.bLeaves ? 0 : 1;
			}
		}
		if (Time >= NextAutosave)
		{
			NextAutosave = Time + Settings.AutosaveSeconds;
			SaveBehind();
			if (bTellSave)
			{
				// The one before is still being written: with the next copy, then.
				NextAutosave = Time;
			}
		}
	}
	else if (!CopiesDue.IsEmpty() && !bHandover)
	{
		// One guest each time: comparing and packing takes a few milliseconds.
		const TWeakObjectPtr<ABCOnlineLink> Due = CopiesDue.Pop();
		if (Due.IsValid())
		{
			Due->SendSave(Game, bTalkDue);
		}
	}
}

void ABCOnlineGameMode::PublishCrew()
{
	const UBCOnlineSubsystem* Online = GetOnline();
	TArray<FBCCrewMember> Crew;
	for (FBCCrewPlace& Place : Places)
	{
		FBCCrewMember& Member = Crew.AddDefaulted_GetRef();
		const APlayerController* Player = Place.Player.Get();
		const ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
		if (State && !Place.bRestore)
		{
			Place.CastId = State->CastId;
		}
		Member.PlayerId = Place.PlayerId;
		Member.Name = Place.Name;
		Member.CastId = Place.CastId;
		Member.PlayerState = Player ? Player->PlayerState.Get() : nullptr;
		Member.bHost = Place.bHost;
		Member.bAway = Place.bAway;
		Member.AwayUntil = Place.bAway ? static_cast<float>(Place.AwayUntil) : 0.f;
		Member.bWeakLine = Place.bWeakLine;
		Member.bTalking = Place.bHost ? Online && Online->IsTalking() : Place.Link.IsValid() && Place.Link->WantsToTalk();
		Member.bChoosing = !Place.bHost && !Place.bAway && !Place.bLeaves && Place.Link.IsValid() && Place.Link->IsChoosing();
	}
	if (UBCOnlineStateComponent* State = UBCOnlineStateComponent::Get(this))
	{
		State->SetCrew(Crew);
	}
	SendTickets();
}

void ABCOnlineGameMode::SendTickets()
{
	FBCTicket Ticket;
	Ticket.GameId = Game.GameId;
	Ticket.Code = Game.Code;
	Ticket.Secret = Game.Secret;
	Ticket.Generation = Game.Generation;
	FString Sign = Game.GameId;
	for (const FBCCrewPlace& Place : Places)
	{
		if (Place.bHost)
		{
			Ticket.Host.Id = Place.Id;
			Ticket.Host.PlayerId = Place.PlayerId;
		}
		if (!Place.bHost && !Place.bAway && !Place.bLeaves && Place.Link.IsValid())
		{
			FBCHeir& Heir = Ticket.Heirs.AddDefaulted_GetRef();
			Heir.Id = Place.Id;
			Heir.PlayerId = Place.PlayerId;
			// The others need it to find the next host. Nobody can host behind a stranger's router anyway, so the address of a home is not passed on.
			Heir.Address = !Place.Address.StartsWith(TEXT("EOS")) && BCOnline::IsHomeAddress(Place.Address) ? Place.Address : FString();
			Sign += FString::Printf(TEXT("|%d:%u"), Place.PlayerId, Place.Link->GetUniqueID());
		}
	}
	if (Sign == TicketsSent)
	{
		return;
	}
	TicketsSent = Sign;
	for (const FBCCrewPlace& Place : Places)
	{
		if (Place.Link.IsValid() && !Place.bLeaves && !Place.bAway)
		{
			Ticket.Key = Place.Key;
			Place.Link->ClientTicket(Ticket);
		}
	}
}

bool ABCOnlineGameMode::ChangeCast(APlayerController* Player, FName CastId, FString& OutProblem)
{
	ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!State || !Data || !Data->GetCastIds().Contains(CastId))
	{
		OutProblem = TEXT("That character doesn't exist.");
		return false;
	}
	if (State->CastId == CastId)
	{
		return true;
	}
	if (!IsCastFree(CastId, State))
	{
		OutProblem = TEXT("Somebody else is already playing that character.");
		return false;
	}
	const IBCPartyInterface* Party = GetParty(GetWorld());
	OutProblem = Party ? Party->GetSwitchProblem(State) : FString();
	if (!OutProblem.IsEmpty())
	{
		return false;
	}
	if (IBCPlayerInterface* Human = Cast<IBCPlayerInterface>(Player))
	{
		// Changes the body as well.
		Human->RequestCast(CastId);
	}
	else
	{
		RequestCast(State, CastId);
	}
	if (State->CastId != CastId)
	{
		OutProblem = TEXT("Not now. Try again when you're back on your feet.");
		return false;
	}
	PublishCrew();
	return true;
}

bool ABCOnlineGameMode::GoToFriend(APlayerController* Player, int32 PlayerId, FString& OutProblem)
{
	const int32 Mine = FindPlace(Player);
	const FBCCrewPlace* Theirs = Places.FindByPredicate([PlayerId](const FBCCrewPlace& Place) { return Place.PlayerId == PlayerId && !Place.bAway; });
	APawn* Person = Mine != INDEX_NONE ? BCSave::GetPerson(Player->PlayerState) : nullptr;
	const APlayerController* Other = Theirs ? Theirs->Player.Get() : nullptr;
	const APawn* Friend = Other && Other != Player ? BCSave::GetPerson(Other->PlayerState) : nullptr;
	IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
	if (!Body || !Friend)
	{
		OutProblem = TEXT("Your friend isn't here right now.");
		return false;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(GetWorld());
	const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Person);
	if (Law && (Law->GetHeat(Player->PlayerState) >= 1.f || Law->GetCustody(Player->PlayerState) != EBCCustody::Free))
	{
		OutProblem = TEXT("You can't do that while the police are looking for you.");
		return false;
	}
	if (Law && Law->GetCustody(Other->PlayerState) != EBCCustody::Free)
	{
		OutProblem = TEXT("The police have your friend. Go to the police station to free them.");
		return false;
	}
	if (!Fighter || Fighter->GetCondition() != EBCCondition::Able || Body->GetSeat().Vehicle)
	{
		OutProblem = Body->GetSeat().Vehicle ? TEXT("Get out of the car first.") : TEXT("You can't do that now.");
		return false;
	}
	if (Now() < Places[Mine].NextVisit)
	{
		OutProblem = TEXT("You can only do that once a minute.");
		return false;
	}
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	TArray<AActor*> Carried;
	if (Things)
	{
		Things->GetCarried(Person, Carried);
	}
	if (Carried.Num() > 0)
	{
		OutProblem = TEXT("Put down what you're carrying first.");
		return false;
	}
	FTransform Spot;
	if (!FindSafePlace(Player, Spot, Friend))
	{
		OutProblem = TEXT("There's no room next to your friend. Try again in a moment.");
		return false;
	}
	Places[Mine].NextVisit = Now() + 60.0;
	// Into the car, if the friend is driving by.
	Places[Mine].RideUntil = Now() + 8.0;
	Body->TeleportCharacter(Spot.GetLocation(), Spot.Rotator());
	return true;
}

// ---------------------------------------------------------------- saving and handing over

const FBCWorldSave& ABCOnlineGameMode::CaptureAll(bool bModules)
{
	if (!bStarted)
	{
		return Game;
	}
	for (FBCCrewPlace& Place : Places)
	{
		StoreRecord(Place);
		BCSave::WritePlayer(Game, Place.Id, Place.Save);
		Game.Players.AddUnique(Place.Name);
	}
	if (bModules)
	{
		BCSave::CaptureWorld(GetWorld(), WaitingVehicles, WaitingBags, Game);
	}
	else
	{
		BCSave::CaptureThings(GetWorld(), WaitingVehicles, WaitingBags, Game);
	}
	Game.Sections.FindOrAdd(BCSave::MapSection).Text = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	Game.Sections.FindOrAdd(BCSave::KindSection).Text = BCTestMap::IsTownGame(GetWorld()) ? TEXT("town") : TEXT("full");
	Game.Sections.FindOrAdd(BCSave::AccessSection).Text = FString::FromInt(static_cast<int32>(Access));
	Game.Title = BCSave::Describe(GetWorld());
	Game.SavedAt = FDateTime::UtcNow().ToUnixTimestamp();
	Game.Seconds += FMath::Max(0.0, Now() - LastCapture);
	LastCapture = Now();
	return Game;
}

void ABCOnlineGameMode::SaveSoon()
{
	if (bKeepOnDisk)
	{
		bTellSave = true;
		NextAutosave = Now();
		NextSnapshot = FMath::Min(NextSnapshot, FMath::Max(Now() + 1.0, LastCapture + 3.0));
	}
}

void ABCOnlineGameMode::SaveBehind()
{
	const UBCOnlineSubsystem* Online = GetOnline();
	if (!Online || !bKeepOnDisk || Game.Sections.Num() == 0 || (Writing.IsValid() && !Writing.IsReady()))
	{
		return;
	}
	const bool bFailed = Writing.IsValid() && !Writing.Get();
	if (bFailed && !bWriteFailed)
	{
		// Once, not every minute.
		GetOnline()->OnNotice.Broadcast(TEXT("The game couldn't be saved. Is the disk full?"), true);
	}
	bWriteFailed = bFailed;
	const FString Path = Online->GetSavePath(Game.GameId);
	Writing = Async(EAsyncExecution::ThreadPool, [Path, Copy = Game]() { return BCSave::WriteFile(Path, Copy); });
	if (bTellSave)
	{
		bTellSave = false;
		GetOnline()->ShowSaving();
	}
}

bool ABCOnlineGameMode::SaveToDisk()
{
	if (Writing.IsValid())
	{
		// The same file.
		Writing.Wait();
	}
	const UBCOnlineSubsystem* Online = GetOnline();
	return Online && bKeepOnDisk && Game.Sections.Num() > 0 && BCSave::WriteFile(Online->GetSavePath(Game.GameId), Game);
}

void ABCOnlineGameMode::BeginHandover()
{
	Capture();
	bHandover = true;
	for (const FBCCrewPlace& Place : Places)
	{
		if (Place.Link.IsValid())
		{
			Place.Link->SetHurry(true);
			Place.Link->SendSave(Game);
		}
	}
}

bool ABCOnlineGameMode::IsHandoverDone()
{
	for (const FBCCrewPlace& Place : Places)
	{
		if (Place.Link.IsValid() && !Place.Link->IsSendingSave())
		{
			// An ordinary copy may have been on its way when the handover began. Sends nothing when the guest has it all.
			Place.Link->SendSave(Game);
		}
	}
	return !Places.ContainsByPredicate([](const FBCCrewPlace& Place) { return !Place.bAway && Place.Link.IsValid() && Place.Link->IsSendingSave(); });
}

void ABCOnlineGameMode::SayFarewell(EBCFarewell Kind, const FString& Reason)
{
	for (const FBCCrewPlace& Place : Places)
	{
		if (Place.Link.IsValid())
		{
			Place.Link->ClientFarewell(Kind, Reason);
		}
	}
}

void ABCOnlineGameMode::Describe(TArray<FString>& Out) const
{
	Out.Add(FString::Printf(TEXT("Game %s, code %s, host number %d, access %d, %d cars waiting"), *Game.GameId, *Game.Code, Game.Generation, static_cast<int32>(Access), WaitingVehicles.Num()));
	for (const FBCCrewPlace& Place : Places)
	{
		const APlayerController* Player = Place.Player.Get();
		const UNetConnection* Line = Player ? Player->GetNetConnection() : nullptr;
		Out.Add(FString::Printf(TEXT("  %d %-16s %-10s %s%s ping %.0f ms, out %d B/s, in %d B/s"), Place.PlayerId, *Place.Name, *Place.CastId.ToString(),
			Place.bHost ? TEXT("host") : *BCOnline::HideAddress(Place.Address), Place.bAway ? TEXT(" AWAY") : Place.bWeakLine ? TEXT(" weak") : TEXT(""),
			Player && Player->PlayerState ? Player->PlayerState->GetPingInMilliseconds() : 0.f, Line ? Line->OutBytesPerSecond : 0, Line ? Line->InBytesPerSecond : 0));
	}
}
