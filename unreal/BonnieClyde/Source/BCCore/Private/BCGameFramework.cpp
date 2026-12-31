#include "BCGameFramework.h"

#include "BCCoreTags.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "Components/ActorComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"

void UBCGameInstance::Init()
{
	Super::Init();
	const TCHAR* Line = FCommandLine::Get();
	bool bByHand = !GIsEditor && FApp::CanEverRender() && !FApp::IsUnattended();
	for (const TCHAR* Script : { TEXT("bcplay"), TEXT("BCSkipTitle"), TEXT("BCGuest"), TEXT("BCBot"), TEXT("BCHost"), TEXT("BCSecond") })
	{
		bByHand &= !FParse::Param(Line, Script);
	}
	if (!bByHand)
	{
		return;
	}
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("running.txt"));
	FString Text;
	const uint32 Mine = FPlatformProcess::GetCurrentProcessId();
	const uint32 Other = FFileHelper::LoadFileToString(Text, *File, FFileHelper::EHashOptions::None, FILEREAD_Silent) ? static_cast<uint32>(FCString::Atoi(*Text)) : 0u;
	if (Other != 0 && Other != Mine && FPlatformProcess::IsApplicationRunning(Other))
	{
		// The number may have gone to another program since.
		const FString Program = FPlatformProcess::GetApplicationName(Other);
		if (Program.Contains(TEXT("BonnieClyde")) || Program.Contains(TEXT("UnrealEditor")))
		{
			UE_LOG(LogBC, Warning, TEXT("The game runs already as process %u. This one ends."), Other);
			FPlatformMisc::MessageBoxExt(EAppMsgType::Ok, TEXT("The game is already open on this computer. Two at once would both be slow.\n\nPlease go on in the window that is open, or close it first."), TEXT("Bonnie and Clyde"));
			FPlatformMisc::RequestExit(false);
			return;
		}
	}
	FFileHelper::SaveStringToFile(FString::FromInt(static_cast<int32>(Mine)), *File);
}

namespace
{
	TArray<TSoftClassPtr<UActorComponent>>& RegisteredServices()
	{
		static TArray<TSoftClassPtr<UActorComponent>> Services;
		return Services;
	}

	/** Seconds of server time a client may be ahead before its clock is allowed to step back. */
	constexpr double ClockTolerance = 3.0;
}

// ---------------------------------------------------------------- game state

ABCGameState::ABCGameState()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void ABCGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCGameState, Clock);
	DOREPLIFETIME(ABCGameState, DateMarks);
}

void ABCGameState::RegisterService(const TSoftClassPtr<UActorComponent>& ComponentClass)
{
	RegisteredServices().AddUnique(ComponentClass);
}

void ABCGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	const UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !World->IsGameWorld())
	{
		return;
	}

	TArray<TSoftClassPtr<UActorComponent>> Services = ServiceComponents;
	for (const TSoftClassPtr<UActorComponent>& Service : RegisteredServices())
	{
		Services.AddUnique(Service);
	}
	if (BCTestMap::Is(World))
	{
		// A test map without lights of its own carries the environment's rig, tagged BCWeather (bc/sandbox.py, weather=True), and gets clock and weather.
		bool bWeather = false;
		for (TActorIterator<AActor> It(World); It && !bWeather; ++It)
		{
			bWeather = It->ActorHasTag(TEXT("BCWeather"));
		}
		Services.RemoveAll([this, bWeather](const TSoftClassPtr<UActorComponent>& Service) { return ServicesOffOnTestMap.Contains(Service) && !(bWeather && Service.ToString().Contains(TEXT("BCEnvironment"))); });
		UE_LOG(LogBC, Log, TEXT("Test map: %d services left out. BC.TestMap.Everything 1 brings them back."), ServicesOffOnTestMap.Num());
	}
	for (const TSoftClassPtr<UActorComponent>& Service : Services)
	{
		UClass* Class = Service.LoadSynchronous();
		if (!Class || Class->HasAnyClassFlags(CLASS_Abstract))
		{
			UE_LOG(LogBC, Warning, TEXT("Game state service not found: %s"), *Service.ToString());
			continue;
		}
		if (!FindComponentByClass(Class))
		{
			UActorComponent* Component = NewObject<UActorComponent>(this, Class, Class->GetFName());
			Component->RegisterComponent();
		}
	}
}

FDateTime ABCGameState::GetDate() const
{
	return FDateTime(1932, 3, 1) + FTimespan::FromHours(GetDateDay() * 24.0 + Hour);
}

int32 ABCGameState::GetDateOfDay(int32 LivedDay) const
{
	for (int32 Index = DateMarks.Num() - 1; Index >= 0; --Index)
	{
		const FBCDateMark& Mark = DateMarks[Index];
		if (Mark.Day <= LivedDay)
		{
			return FMath::Min(Mark.Date + (LivedDay - Mark.Day), FMath::Max(Mark.Limit, Mark.Date));
		}
	}
	return DateMarks.Num() > 0 ? FMath::Min(LivedDay, DateMarks[0].Date) : LivedDay;
}

int32 ABCGameState::GetWeekday() const
{
	// 1 March 1932 was a Tuesday.
	const int32 Since = (DateMarks.Num() > 0 ? DateMarks.Last().Date + Day - DateMarks.Last().Day : Day) + 2;
	return (Since % 7 + 7) % 7;
}

double ABCGameState::GetDateHours(double LivedHours) const
{
	const int32 Lived = FMath::FloorToInt32(LivedHours / 24.0);
	return LivedHours + (GetDateOfDay(Lived) - Lived) * 24.0;
}

void ABCGameState::SetDate(int32 Date)
{
	if (!HasAuthority() || (DateMarks.Num() > 0 && DateMarks.Last().Date == Date && DateMarks.Last().Limit == Date))
	{
		return;
	}
	if (DateMarks.Num() > 0 && DateMarks.Last().Day == Day)
	{
		DateMarks.Pop();
	}
	FBCDateMark Mark;
	Mark.Day = Day;
	Mark.Date = Date;
	Mark.Limit = Date;
	DateMarks.Add(Mark);
	ForceNetUpdate();
}

bool ABCGameState::IsDateWaiting() const
{
	return DateMarks.Num() > 0 && DateMarks.Last().Date + Day - DateMarks.Last().Day > GetDateDay();
}

void ABCGameState::SetDateLimit(int32 Limit)
{
	if (!HasAuthority() || (DateMarks.Num() > 0 ? DateMarks.Last().Limit : MAX_int32) == Limit)
	{
		return;
	}
	FBCDateMark Mark;
	Mark.Day = Day;
	Mark.Date = GetDateDay();
	Mark.Limit = Limit;
	if (DateMarks.Num() > 0 && DateMarks.Last().Day == Day)
	{
		DateMarks.Pop();
	}
	DateMarks.Add(Mark);
	ForceNetUpdate();
}

void ABCGameState::SetDateMarks(const TArray<FBCDateMark>& Marks)
{
	if (HasAuthority())
	{
		DateMarks = Marks;
		ForceNetUpdate();
	}
}

void ABCGameState::SetClock(int32 NewDay, float NewHour, bool bNewDate)
{
	if (!HasAuthority())
	{
		return;
	}
	if (bNewDate)
	{
		DateMarks.Reset();
	}
	const int32 ExtraDays = FMath::FloorToInt32(NewHour / 24.f);
	Clock.Day = FMath::Max(0, NewDay + ExtraDays);
	Clock.Hour = FMath::Clamp(NewHour - ExtraDays * 24.f, 0.f, 23.9999f);
	Clock.ServerTime = GetServerWorldTimeSeconds();
	UpdateClock(true);
	ForceNetUpdate();
}

void ABCGameState::SetTimeScale(float NewTimeScale)
{
	if (!HasAuthority())
	{
		return;
	}
	// Fix the present first, so that the new speed only counts from now.
	UpdateClock(true);
	Clock.TimeScale = FMath::Clamp(NewTimeScale, 0.f, 36000.f);
	SetClock(Day, Hour);
}

void ABCGameState::OnRep_Clock()
{
	UpdateClock(true);
}

void ABCGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateClock(false);
}

void ABCGameState::UpdateClock(bool bExact)
{
	const double Elapsed = FMath::Max(0.0, GetServerWorldTimeSeconds() - Clock.ServerTime);
	double Total = Clock.Day * 24.0 + Clock.Hour + Elapsed * Clock.TimeScale / 3600.0;
	const double Before = GetTotalHours();
	if (!bExact && Total < Before && (Before - Total) * 3600.0 <= ClockTolerance * Clock.TimeScale)
	{
		// The estimate of server time wobbles a little on clients. Wait for it instead of moving the sun back.
		Total = Before;
	}

	const int32 OldDay = Day;
	const int32 OldHour = FMath::FloorToInt32(Hour);
	Day = FMath::FloorToInt32(Total / 24.0);
	Hour = static_cast<float>(FMath::Clamp(Total - Day * 24.0, 0.0, 23.9999));
	TimeScale = Clock.TimeScale;

	const int32 NewHour = FMath::FloorToInt32(Hour);
	if (!HasActorBegunPlay() || (Day == OldDay && NewHour == OldHour))
	{
		return;
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCoreTags::Event_Time_Hour, this, nullptr, FVector::ZeroVector, NAME_None, static_cast<float>(NewHour));
		if (Day != OldDay)
		{
			Events->Broadcast(BCCoreTags::Event_Time_Day, this, nullptr, FVector::ZeroVector, NAME_None, static_cast<float>(Day));
		}
	}
}

// ---------------------------------------------------------------- player state

void ABCPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Six small actors, updated about once a second: not worth push model, and a forgotten dirty mark would lose money.
	DOREPLIFETIME(ABCPlayerState, CastId);
	DOREPLIFETIME(ABCPlayerState, Money);
}

void ABCPlayerState::SetCastId(FName NewCastId)
{
	if (HasAuthority() && CastId != NewCastId)
	{
		CastId = NewCastId;
		OnRep_CastId();
		ForceNetUpdate();
	}
}

bool ABCPlayerState::AddMoney(int64 Cents)
{
	if (!HasAuthority() || (Cents < 0 && Money + Cents < 0))
	{
		return false;
	}
	SetMoney(Money + Cents);
	return true;
}

void ABCPlayerState::SetMoney(int64 Cents)
{
	// A billion dollars is more than the game will ever pay, and keeps the sums far from overflowing.
	const int64 NewMoney = FMath::Clamp<int64>(Cents, 0, 100000000000LL);
	if (HasAuthority() && NewMoney != Money)
	{
		const int64 OldMoney = Money;
		Money = NewMoney;
		OnRep_Money(OldMoney);
		ForceNetUpdate();
	}
}

void ABCPlayerState::OnRep_CastId()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCoreTags::Event_Player_CastChanged, this, nullptr, FVector::ZeroVector, CastId);
	}
}

void ABCPlayerState::OnRep_Money(int64 OldMoney)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCoreTags::Event_Player_MoneyChanged, this, nullptr, FVector::ZeroVector, NAME_None, static_cast<float>(Money - OldMoney));
	}
}

void ABCPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (ABCPlayerState* Other = Cast<ABCPlayerState>(PlayerState))
	{
		Other->CastId = CastId;
		Other->Money = Money;
	}
}

void ABCPlayerState::OverrideWith(APlayerState* PlayerState)
{
	Super::OverrideWith(PlayerState);
	if (const ABCPlayerState* Other = Cast<ABCPlayerState>(PlayerState))
	{
		CastId = Other->CastId;
		Money = Other->Money;
	}
}

// ---------------------------------------------------------------- game mode

ABCGameMode::ABCGameMode()
{
	GameStateClass = ABCGameState::StaticClass();
	PlayerStateClass = ABCPlayerState::StaticClass();
	bUseSeamlessTravel = true;
}

void ABCGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (!PlayerPawnClass.IsNull())
	{
		if (UClass* Class = PlayerPawnClass.LoadSynchronous())
		{
			DefaultPawnClass = Class;
		}
		else
		{
			UE_LOG(LogBC, Error, TEXT("Player pawn class not found: %s. Has build_all.py run?"), *PlayerPawnClass.ToString());
		}
	}
	if (!PlayerControllerClassPath.IsNull())
	{
		if (UClass* Class = PlayerControllerClassPath.LoadSynchronous())
		{
			PlayerControllerClass = Class;
		}
		else
		{
			UE_LOG(LogBC, Error, TEXT("Player controller class not found: %s"), *PlayerControllerClassPath.ToString());
		}
	}
	if (!HudClassPath.IsNull())
	{
		if (UClass* Class = HudClassPath.LoadSynchronous())
		{
			HUDClass = Class;
		}
		else
		{
			UE_LOG(LogBC, Error, TEXT("HUD class not found: %s"), *HudClassPath.ToString());
		}
	}
}

void ABCGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (ErrorMessage.IsEmpty())
	{
		OnPreLogin.Broadcast(Options, Address, UniqueId, ErrorMessage);
	}
	if (ErrorMessage.IsEmpty() && !IsReturningPlayer(Options, UniqueId) && GetNumPlayers() + ReservedCast.Num() >= MaxPlayers)
	{
		ErrorMessage = TEXT("This game already has six players.");
	}
}

FString ABCGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	if (!Error.IsEmpty() || !NewPlayerController)
	{
		return Error;
	}

	ABCPlayerState* Player = NewPlayerController->GetPlayerState<ABCPlayerState>();
	const FString Wanted = UGameplayStatics::ParseOption(Options, TEXT("Cast"));
	if (Player && (Wanted.Len() == 0 || Wanted.Len() > 32 || !RequestCast(Player, FName(*Wanted, FNAME_Find))))
	{
		if (Wanted.Len() > 0)
		{
			UE_LOG(LogBC, Warning, TEXT("Cast: \"%s\" is not one of the ten, or somebody plays them already. Another one is taken."), *Wanted.Left(32));
		}
		if (const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this))
		{
			for (const FName CastId : Data->GetCastIds())
			{
				if (RequestCast(Player, CastId))
				{
					break;
				}
			}
		}
	}
	return Error;
}

void ABCGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && NewPlayer)
	{
		Events->Broadcast(BCCoreTags::Event_Player_Joined, NewPlayer->PlayerState, NewPlayer);
	}
}

void ABCGameMode::Logout(AController* Exiting)
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && Exiting && Exiting->IsPlayerController())
	{
		Events->Broadcast(BCCoreTags::Event_Player_Left, Exiting->PlayerState, Exiting);
	}
	Super::Logout(Exiting);
}

bool ABCGameMode::IsCastFree(FName CastId, const APlayerState* AskedBy) const
{
	if (CastId.IsNone() || ReservedCast.Contains(CastId))
	{
		return false;
	}
	if (GameState)
	{
		for (const APlayerState* Other : GameState->PlayerArray)
		{
			const ABCPlayerState* Player = Cast<ABCPlayerState>(Other);
			if (Player && Player != AskedBy && !Player->IsInactive() && Player->CastId == CastId)
			{
				return false;
			}
		}
	}
	return true;
}

bool ABCGameMode::RequestCast(ABCPlayerState* Player, FName CastId)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Player || !Data || !Data->GetCastIds().Contains(CastId) || !IsCastFree(CastId, Player))
	{
		return false;
	}
	Player->SetCastId(CastId);
	return true;
}

void ABCGameMode::ReserveCast(FName CastId)
{
	if (!CastId.IsNone())
	{
		ReservedCast.Add(CastId);
	}
}

void ABCGameMode::ReleaseCast(FName CastId)
{
	ReservedCast.Remove(CastId);
}

APawn* ABCGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	return SpawnDefaultPawnAtTransform(NewPlayer, FindSpawnTransform(NewPlayer, StartSpot));
}

FTransform ABCGameMode::FindSpawnTransform(const AController* NewPlayer, const AActor* StartSpot) const
{
	const UWorld* World = GetWorld();
	float HalfHeight = 92.f;
	float Radius = 35.f;
	if (const ACharacter* Default = DefaultPawnClass ? Cast<ACharacter>(DefaultPawnClass->GetDefaultObject()) : nullptr)
	{
		HalfHeight = Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Radius = Default->GetCapsuleComponent()->GetScaledCapsuleRadius();
	}
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);

	// Somebody who joins later starts beside a friend, on ground that has already been streamed in.
	if (GameState)
	{
		for (const APlayerState* Other : GameState->PlayerArray)
		{
			const APawn* Friend = Other ? Other->GetPawn() : nullptr;
			if (!Friend || Other == (NewPlayer ? NewPlayer->PlayerState.Get() : nullptr))
			{
				continue;
			}
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSpawnBesideFriend), false, Friend);
			for (int32 Step = 0; Step < 16; ++Step)
			{
				const double Distance = 200.0 + 150.0 * (Step / 8);
				const FVector Direction = FRotator(0.0, Friend->GetActorRotation().Yaw + 180.0 + 45.0 * Step, 0.0).Vector();
				const FVector Around = Friend->GetActorLocation() + Direction * Distance;
				FHitResult Ground;
				if (World->LineTraceSingleByChannel(Ground, Around + FVector(0.0, 0.0, 150.0), Around - FVector(0.0, 0.0, 400.0), ECC_WorldStatic, Query) && Ground.ImpactNormal.Z > 0.7)
				{
					const FVector Place = Ground.ImpactPoint + FVector(0.0, 0.0, HalfHeight + 4.0);
					if (!World->OverlapBlockingTestByChannel(Place, FQuat::Identity, ECC_Pawn, Shape, Query))
					{
						return FTransform(FRotator(0.0, (-Direction).Rotation().Yaw, 0.0), Place);
					}
				}
			}
		}
	}

	if (const APlayerStart* Start = Cast<APlayerStart>(StartSpot))
	{
		return FTransform(FRotator(0.0, Start->GetActorRotation().Yaw, 0.0), Start->GetActorLocation());
	}

	FVector Place(0.0, 0.0, 200.0);
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (const FBCLocation* Location = Data ? Data->FindLocation(SpawnLocation) : nullptr)
	{
		// The ground here may not be loaded: the host streams only what lies around players. The map data knows its height all the same.
		Place = Location->Position;
		FHitResult Ground;
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
		if (Map && Map->IsReady())
		{
			Place.Z = Map->GetGroundHeight(Place.X, Place.Y) + HalfHeight + 4.0;
		}
		else if (World->LineTraceSingleByChannel(Ground, Place + FVector(0.0, 0.0, 50000.0), Place - FVector(0.0, 0.0, 50000.0), ECC_WorldStatic))
		{
			Place = Ground.ImpactPoint + FVector(0.0, 0.0, HalfHeight + 4.0);
		}
	}
	return FTransform(Place);
}
