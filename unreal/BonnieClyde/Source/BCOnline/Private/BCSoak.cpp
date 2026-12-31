#include "BCSoak.h"

#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCOnlineGameMode.h"
#include "BCOnlineSubsystem.h"
#include "BCWorldSave.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UObject/UObjectArray.h"

TSharedPtr<FBCSoak> FBCSoak::Create(UBCOnlineSubsystem& Online)
{
#if UE_BUILD_SHIPPING
	return nullptr;
#else
	const TCHAR* Line = FCommandLine::Get();
	if (GIsEditor || !(FParse::Param(Line, TEXT("BCHost")) || FCString::Stristr(Line, TEXT("-BCHost=")) || FCString::Stristr(Line, TEXT("-BCJoin=")) || FCString::Stristr(Line, TEXT("-BCOrders=")) || FParse::Param(Line, TEXT("BCBot"))))
	{
		return nullptr;
	}
	const TSharedPtr<FBCSoak> Soak = MakeShareable(new FBCSoak(Online));
	Soak->bHost = FParse::Value(Line, TEXT("-BCHost="), Soak->HostSave) || FParse::Param(Line, TEXT("BCHost"));
	Soak->bBot = FParse::Param(Line, TEXT("BCBot"));
	FParse::Value(Line, TEXT("-BCJoin="), Soak->JoinTarget);
	FParse::Value(Line, TEXT("-BCAccess="), Soak->Access);
	FParse::Value(Line, TEXT("-BCDropAt="), Soak->DropAt);
	FParse::Value(Line, TEXT("-BCDropFor="), Soak->DropFor);
	FParse::Value(Line, TEXT("-BCLeaveAt="), Soak->LeaveAt);
	FParse::Value(Line, TEXT("-BCCrashAt="), Soak->CrashAt);
	FParse::Value(Line, TEXT("-BCQuitAt="), Soak->QuitAt);
	FParse::Value(Line, TEXT("-BCOrders="), Soak->Orders, false);
	FString Name;
	if (FParse::Value(Line, TEXT("-BCName="), Name))
	{
		Online.SetPlayerName(Name);
	}
	FString Net;
	if (FParse::Value(Line, TEXT("-BCNet="), Net, false))
	{
		TArray<FString> Parts;
		Net.ParseIntoArray(Parts, TEXT(","));
		Soak->Net.X = Parts.Num() > 0 ? FCString::Atoi(*Parts[0]) : 0;
		Soak->Net.Y = Parts.Num() > 1 ? FCString::Atoi(*Parts[1]) : 0;
		Soak->Net.Z = Parts.Num() > 2 ? FCString::Atoi(*Parts[2]) : 0;
	}
	return Soak;
#endif
}

void FBCSoak::Tick(float DeltaSeconds)
{
	Time += DeltaSeconds;
	WorstFrame = FMath::Max(WorstFrame, DeltaSeconds);
	// The world behind the title needs a moment.
	if (!bStarted && Time > 3.0 && Online.GetWorld() && Online.GetWorld()->HasBegunPlay())
	{
		bStarted = true;
		if (bHost)
		{
			Online.StartGame(HostSave, static_cast<EBCJoinAccess>(FMath::Clamp(Access, 0, 3)));
		}
		else if (JoinTarget == TEXT("LAN"))
		{
			bFinding = true;
		}
		else if (!JoinTarget.IsEmpty())
		{
			Online.Join(JoinTarget);
		}
	}
	if (LeaveAt > 0.f && Time > LeaveAt)
	{
		LeaveAt = -1.f;
		UE_LOG(LogBC, Log, TEXT("BCSOAK leaving"));
		Online.Leave();
	}
	if (CrashAt > 0.f && Time > CrashAt)
	{
		UE_LOG(LogBC, Log, TEXT("BCSOAK crashing"));
		GLog->Flush();
		FPlatformMisc::RequestExit(true);
	}
	if (QuitAt > 0.f && Time > QuitAt)
	{
		QuitAt = -1.f;
		UE_LOG(LogBC, Log, TEXT("BCSOAK finished"));
		FPlatformMisc::RequestExit(false);
	}

	WatchWorld();
	if (bFinding && Time > NextFind)
	{
		// What the page Join a friend does: it keeps asking, and somebody presses the first line of the list.
		NextFind = Time + 0.5;
		TArray<FBCUIGameEntry> Games;
		Online.RunUIAction(nullptr, TEXT("online.find"), NAME_None, 0);
		Online.GetUIGames(Games);
		if (const FBCUIGameEntry* Open = Games.FindByPredicate([](const FBCUIGameEntry& Game) { return !Game.bSave; }))
		{
			bFinding = false;
			Online.Join(Open->Id.ToString());
		}
	}
	if (HornUntil > 0.0 && Time > HornUntil)
	{
		HornUntil = 0.0;
		if (IBCVehicleInterface* Machine = Cast<IBCVehicleInterface>(Car.Get()))
		{
			Machine->SetHorn(false);
		}
	}
	if (!Orders.IsEmpty() && Time > NextOrders)
	{
		NextOrders = Time + 1.0;
		ReadOrders();
	}

	// Every world has a new connection, so say it again and again.
	const bool bDead = DropAt > 0.f && Time > DropAt && Time < DropAt + DropFor;
	if (Time > NextNet || bDead != bDropped)
	{
		NextNet = Time + 1.0;
		bDropped = bDead;
		SpoilLine(Net.X, Net.Y, Net.Z, bDead);
	}
	if (bBot)
	{
		Drive(DeltaSeconds);
	}
	if (Time > NextReport)
	{
		NextReport = Time + 5.0;
		Report();
	}
}

void FBCSoak::ReadOrders()
{
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *Orders))
	{
		return;
	}
	Lines.RemoveAll([](const FString& Order) { return Order.TrimStartAndEnd().IsEmpty(); });
	for (; OrdersDone < Lines.Num(); ++OrdersDone)
	{
		const FString Order = Lines[OrdersDone].TrimStartAndEnd();
		UE_LOG(LogBC, Log, TEXT("BCSOAK order: %s"), *Order);
		if (Order.StartsWith(TEXT("drop")))
		{
			DropAt = static_cast<float>(Time);
			DropFor = FMath::Max(1.f, FCString::Atof(*Order.RightChop(4)));
		}
		else if (!CarryOut(Order) && GEngine)
		{
			GEngine->Exec(Online.GetWorld(), *Order);
		}
	}
}

void FBCSoak::WatchWorld()
{
	const UWorld* World = Online.GetWorld();
	if (!World || !World->HasBegunPlay() || World == LastWorld.Get())
	{
		return;
	}
	LastWorld = World;
	++Worlds;
	const FGameplayTag Horn = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.VehicleFX.Horn"), false);
	if (UBCEventSubsystem* Events = Horn.IsValid() ? UBCEventSubsystem::Get(World) : nullptr)
	{
		Events->Listen(Horn, FBCEventDelegate::FDelegate::CreateLambda([Count = Horns](const FBCEvent&) { ++*Count; }));
	}
}

bool FBCSoak::CarryOut(const FString& Order)
{
	if (Order == TEXT("find"))
	{
		bFinding = true;
		return true;
	}
	UWorld* World = Online.GetWorld();
	APlayerController* Player = World && World->GetNetMode() != NM_Client ? World->GetFirstPlayerController() : nullptr;
	APawn* Person = Player ? BCSave::GetPerson(Player->PlayerState) : nullptr;
	if (Order == TEXT("wheel") || Order == TEXT("steal"))
	{
		UBCVehicleServiceBase* Service = Person ? UBCVehicleServiceBase::Get(World) : nullptr;
		if (Service)
		{
			FBCVehicleSpawn Own;
			Own.Model = TEXT("ford_v8_b400");
			Own.Transform = FTransform(FRotator(0.0, Person->GetActorRotation().Yaw, 0.0), Person->GetActorLocation() + Person->GetActorRightVector() * 350.0);
			// Somebody else's, so that a long test leaves cars behind as players do.
			Own.Owner = Order == TEXT("steal") ? TEXT("civilian") : TEXT("player");
			Own.bKeys = true;
			Own.Fuel = 1.f;
			Car = Service->SpawnVehicle(Own);
			IBCLawVehicleInterface* Seats = Car.IsValid() ? BCLaw::Find<IBCLawVehicleInterface>(Car.Get()) : nullptr;
			UE_LOG(LogBC, Log, TEXT("BCSOAK wheel: %s"), Seats && Seats->SeatLawPawn(Person, 0) ? TEXT("seated") : TEXT("no"));
		}
		return true;
	}
	if (Order == TEXT("horn"))
	{
		if (IBCVehicleInterface* Machine = Cast<IBCVehicleInterface>(Car.Get()))
		{
			Machine->SetHorn(true);
			HornUntil = Time + 1.0;
		}
		return true;
	}
	if (Order == TEXT("leavecar"))
	{
		if (IBCVehicleInterface* Machine = Person ? Cast<IBCVehicleInterface>(Car.Get()) : nullptr)
		{
			Machine->TryExit(Person, true);
		}
		return true;
	}
	if (Order == TEXT("arrest"))
	{
		UBCEventSubsystem* Events = Person ? UBCEventSubsystem::Get(World) : nullptr;
		if (Events)
		{
			// As from an officer of the AI module.
			Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.AI.Arrest"), false), Person, Person, Person->GetActorLocation());
		}
		return true;
	}
	if (Order == TEXT("payfine"))
	{
		ABCPlayerState* Payer = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
		if (IBCLawPlayerInterface* File = Payer ? IBCLawPlayerInterface::Get(Payer) : nullptr)
		{
			Payer->SetMoney(Payer->Money + 100000);
			File->RequestJailChoice(EBCJailChoice::PayFine);
		}
		return true;
	}
	if (Order.StartsWith(TEXT("wanted")))
	{
		if (IBCLawInterface* Law = Player ? IBCLawInterface::Get(World) : nullptr)
		{
			Law->SetHeat(Player->PlayerState, FCString::Atof(*Order.RightChop(6)));
		}
		return true;
	}
	return false;
}

void FBCSoak::SpoilLine(int32 Lag, int32 Loss, int32 Jitter, bool bDead)
{
#if DO_ENABLE_NET_TEST
	const UWorld* World = Online.GetWorld();
	if (UNetDriver* Driver = World ? World->GetNetDriver() : nullptr)
	{
		FPacketSimulationSettings Settings;
		Settings.PktLag = Lag;
		Settings.PktLoss = bDead ? 100 : Loss;
		// A dead line is dead both ways. Otherwise the other machines spoil what they send themselves.
		Settings.PktIncomingLoss = bDead ? 100 : 0;
		Settings.PktLagVariance = Jitter;
		Driver->SetPacketSimulationSettings(Settings);
	}
#endif
}

void FBCSoak::Drive(float DeltaSeconds)
{
	const UWorld* World = Online.GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
	if (!Pawn)
	{
		LastPawn.Reset();
		return;
	}
	if (Time > NextTurn)
	{
		NextTurn = Time + FMath::FRandRange(1.5, 5.0);
		Heading = FRotator(0.0, FMath::FRandRange(-180.0, 180.0), 0.0);
	}
	Pawn->AddMovementInput(Heading.Vector(), 1.f);
	Player->SetControlRotation(FMath::RInterpTo(Player->GetControlRotation(), Heading, DeltaSeconds, 2.f));

	const FVector Location = Pawn->GetActorLocation();
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	const bool bSeated = Person && Person->GetSeat().Vehicle;
	if (LastPawn.Get() == Pawn && !bSeated)
	{
		// Falling is honest movement; look at the ground plane. 12 m/s is twice the fastest runner.
		const double Moved = FVector::Dist2D(Location, LastLocation);
		if (Moved > 60.0 + 1200.0 * DeltaSeconds && Moved < 100000.0)
		{
			++Jumps;
			Longest = FMath::Max(Longest, Moved);
		}
	}
	LastPawn = Pawn;
	LastLocation = Location;
}

void FBCSoak::Report()
{
	const UWorld* World = Online.GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const ABCPlayerState* State = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	const APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
	UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
	int32 In = 0;
	int32 Out = 0;
	if (Driver)
	{
		In = Driver->InBytesPerSecond;
		Out = Driver->OutBytesPerSecond;
	}
	TArray<FBCCrewMember> Crew;
	Online.GetCrew(Crew);
	int32 Away = 0;
	int32 Bodies = 0;
	for (const FBCCrewMember& Member : Crew)
	{
		Away += Member.bAway ? 1 : 0;
		Bodies += BCSave::GetPerson(Member.PlayerState) ? 1 : 0;
	}
	const FVector Location = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
	// What every machine must agree on, and where a newcomer stands: metres to the nearest friend, and how far above them.
	const APawn* Mine = State ? BCSave::GetPerson(State) : nullptr;
	const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Mine);
	double Near = -1.0;
	double Above = 0.0;
	for (const FBCCrewMember& Member : Crew)
	{
		const APawn* Friend = Member.PlayerState && Member.PlayerState.Get() != State ? BCSave::GetPerson(Member.PlayerState) : nullptr;
		const double Metres = Friend && Mine ? FVector::Dist2D(Friend->GetActorLocation(), Mine->GetActorLocation()) / 100.0 : -1.0;
		if (Metres >= 0.0 && (Near < 0.0 || Metres < Near))
		{
			Near = Metres;
			Above = (Mine->GetActorLocation().Z - Friend->GetActorLocation().Z) / 100.0;
		}
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(World);
	const int32 Custody = Law && State ? static_cast<int32>(Law->GetCustody(State)) : 0;
	const ABCGameState* Shared = World ? World->GetGameState<ABCGameState>() : nullptr;
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(World);
	FBCMissionView View;
	const bool bScene = Missions && State && Missions->GetMissionView(State, View) && View.bInCutscene;
	// What grows in a long evening.
	int32 Actors = 0;
	if (World)
	{
		for (TActorIterator<AActor> Each(World); Each; ++Each)
		{
			++Actors;
		}
	}
	TArray<APawn*> Cars;
	if (const UBCVehicleServiceBase* Service = World ? UBCVehicleServiceBase::Get(World) : nullptr)
	{
		Service->GetVehicles(Cars);
	}
	int64 SaveBytes = 0;
	if (const ABCOnlineGameMode* Mode = World ? World->GetAuthGameMode<ABCOnlineGameMode>() : nullptr)
	{
		for (const TPair<FName, FBCSaveSection>& Section : Mode->GetSave().Sections)
		{
			SaveBytes += Section.Value.Text.Len();
		}
	}
	const FString Growing = FString::Printf(TEXT("\"objects\":%d,\"actors\":%d,\"gb\":%.3f,\"cars\":%d,\"save\":%lld,\"slowsave\":%.4f"), GUObjectArray.GetObjectArrayNumMinusAvailable(), Actors,
		static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / 1073741824.0, Cars.Num(), SaveBytes, BCSave::GetSlowestPart());
	const FString Trouble = Online.GetError().Replace(TEXT("\""), TEXT("'"));
	UE_LOG(LogBC, Display, TEXT("BCSOAK2 {\"t\":%.1f,\"worlds\":%d,\"horns\":%d,\"date\":%d,\"hour\":%.2f,\"seated\":%d,\"scene\":%d,\"near\":%.1f,\"above\":%.1f,\"custody\":%d,%s,\"error\":\"%s\",\"doing\":\"%s\"}"),
		Time, Worlds, *Horns, Shared ? Shared->GetDateDay() : -1, Shared ? Shared->Hour : 0.f, Body && Body->GetSeat().Vehicle ? 1 : 0, bScene ? 1 : 0, Near, Above, Custody, *Growing, *Trouble, *Online.GetStatusText().Replace(TEXT("\""), TEXT("'")));
	UE_LOG(LogBC, Display, TEXT("BCSOAK {\"t\":%.1f,\"state\":%d,\"code\":\"%s\",\"generation\":%d,\"crew\":%d,\"away\":%d,\"bodies\":%d,\"ping\":%.0f,\"in\":%d,\"out\":%d,\"silence\":%.2f,\"jumps\":%d,\"longest\":%.0f,\"worstframe\":%.3f,\"copy\":%d,\"cast\":\"%s\",\"money\":%lld,\"x\":%.0f,\"y\":%.0f,\"z\":%.0f}"),
		Time, static_cast<int32>(Online.GetState()), *Online.GetCode(), Online.GetTicket().Generation, Crew.Num(), Away, Bodies, State ? State->GetPingInMilliseconds() : 0.f, In, Out, Online.GetSilence(),
		Jumps, Longest, WorstFrame, Online.GetCopySections(), State ? *State->CastId.ToString() : TEXT(""), State ? State->Money : 0LL, Location.X, Location.Y, Location.Z);
	Jumps = 0;
	Longest = 0.0;
	WorstFrame = 0.f;
}
