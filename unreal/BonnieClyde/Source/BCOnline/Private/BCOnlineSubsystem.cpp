#include "BCOnlineSubsystem.h"

#include "BCSaveFolder.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLanBeacon.h"
#include "BCLog.h"
#include "BCOnlineGameMode.h"
#include "BCOnlineLink.h"
#include "BCOnlineSettings.h"
#include "BCOnlineStateComponent.h"
#include "BCSessionService.h"
#include "BCSoak.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "JsonObjectConverter.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SocketSubsystem.h"
#include "UObject/UnrealType.h"

// Voices of friends that get quieter with distance. Off until voice chat itself has been tried (docs/unreal/online.md): then set this to 1.
#ifndef BC_ENGINE_VOICE
#define BC_ENGINE_VOICE 0
#endif
#if BC_ENGINE_VOICE
#include "Net/VoiceConfig.h"
#include "Sound/SoundAttenuation.h"
#endif

namespace
{
	/** A dropped game is offered again for this long. */
	constexpr int64 RejoinSeconds = 6 * 3600;
	constexpr int32 MaxKnownGames = 24;
	constexpr double SearchSeconds = 14.0;
	/** An Epic session search each 3.5 s stays inside the service's limit of 30 a minute. */
	constexpr double SessionSearchSeconds = 3.5;

	bool IsAddress(const FString& Text)
	{
		if (Text.IsEmpty() || Text.Len() > 80)
		{
			return false;
		}
		for (const TCHAR Letter : Text)
		{
			if (!FChar::IsAlnum(Letter) && Letter != TEXT('.') && Letter != TEXT(':') && Letter != TEXT('-') && Letter != TEXT('[') && Letter != TEXT(']'))
			{
				return false;
			}
		}
		return true;
	}

	/** Without the port. */
	FString GetIp(const FString& Address)
	{
		FString Ip;
		FString Port;
		return Address.Split(TEXT(":"), &Ip, &Port) ? Ip : Address;
	}
}

UBCOnlineSubsystem* UBCOnlineSubsystem::Get(const UObject* WorldContext)
{
	return Cast<UBCOnlineSubsystem>(UBCOnlineServiceBase::Get(WorldContext));
}

// ---------------------------------------------------------------- life

void UBCOnlineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Several copies of the game on one computer (tests, Play in the editor) must not share a memory.
	// In a packaged game the saved folder may lie inside the app: gone with the next version, and not always writable.
	FString Base = BCSaveFolder::Root() / TEXT("Online");
	bool bShared = true;
#if WITH_EDITOR
	// "Play Grapevine.command" asks for the saves of the app, so that a game begun there goes on in the app. Tests never do.
	if (!FParse::Param(FCommandLine::Get(), TEXT("BCAppSaves")))
	{
		Base = FPaths::ProjectSavedDir() / TEXT("Online");
		bShared = false;
	}
#endif
	FString User;
	if (FParse::Value(FCommandLine::Get(), TEXT("BCUser="), User) && !User.IsEmpty())
	{
		Base += TEXT("_") + FPaths::MakeValidFileName(User).Left(20);
		bShared = false;
	}
	IPlatformFile& Disk = FPlatformFileManager::Get().GetPlatformFile();
	for (int32 Copy = 1; Copy <= 8 && !FolderLock; ++Copy)
	{
		// The first one that no other copy holds open.
		Folder = Copy == 1 ? Base : FString::Printf(TEXT("%s_%d"), *Base, Copy);
		Disk.CreateDirectoryTree(*Folder);
		FolderLock = Disk.OpenWrite(*(Folder / TEXT("in_use")), false, false);
	}
	if (bShared && FolderLock && Folder == Base)
	{
		// Only the copy that holds the folder: two at the same time would both bring the same games.
		BCSaveFolder::TakeOver(Folder);
	}
	LoadProfile();

	if (!IsRunningCommandlet())
	{
		Beacon = MakeShared<FBCLanBeacon>();
		Sessions = MakeShared<FBCSessionService>();
		Sessions->OnInviteAccepted = [this](const FString& Address, const FString& Code)
		{
			const auto Go = [this, Address, Code]
			{
				SetState(EBCOnlineState::Connecting, TEXT("Joining your friend"));
				ConnectTo(Address, Code, FString(), UBCOnlineSettings::Get().ConnectSeconds);
			};
			PartFromGuests(EBCFarewell::HostLeaves, Go);
		};
		Sessions->ListenForInvites();
	}
	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UBCOnlineSubsystem::OnNetworkFailure);
		TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &UBCOnlineSubsystem::OnTravelFailure);
	}
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBCOnlineSubsystem::Tick), 0.f);
	Soak = FBCSoak::Create(*this);
}

void UBCOnlineSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
		GEngine->OnTravelFailure().Remove(TravelFailureHandle);
	}
	if (Sessions.IsValid())
	{
		Sessions->TakeDown();
	}
	KeepAwake(false);
	Later.Reset();
	Soak.Reset();
	Sessions.Reset();
	Beacon.Reset();
	delete FolderLock;
	FolderLock = nullptr;
	Super::Deinitialize();
}

void UBCOnlineSubsystem::After(double Seconds, TFunction<void()> What)
{
	Later.Emplace(Clock + Seconds, MoveTemp(What));
}

bool UBCOnlineSubsystem::Tick(float DeltaSeconds)
{
	Clock += FMath::Min(DeltaSeconds, 0.25f);

	for (int32 Index = 0; Index < Later.Num();)
	{
		if (Later[Index].Key <= Clock)
		{
			const TFunction<void()> What = MoveTemp(Later[Index].Value);
			Later.RemoveAt(Index);
			What();
		}
		else
		{
			++Index;
		}
	}

	if (Beacon.IsValid())
	{
		TArray<FBCFoundGame> Fresh;
		Beacon->Collect(Fresh);
		Sessions->Collect(Fresh);
		for (FBCFoundGame& Game : Fresh)
		{
			Found.RemoveAll([&Game](const FBCFoundGame& Old)
			{
				return Old.GameId == Game.GameId && Old.Generation == Game.Generation && (Old.SessionIndex == INDEX_NONE) == (Game.SessionIndex == INDEX_NONE);
			});
			Found.Add(MoveTemp(Game));
		}
		const double Time = FPlatformTime::Seconds();
		Found.RemoveAll([Time](const FBCFoundGame& Old) { return Time - Old.SeenAt > 12.0; });
	}

	if (Recovery != ERecovery::None)
	{
		TickRecovery();
	}
	else if (State == EBCOnlineState::Connecting)
	{
		TickSearch();
	}
	else if (State == EBCOnlineState::Joined)
	{
		TickLine();
		TickChoosing();
	}
	else if (Clock < BrowseUntil && Clock >= NextQuestion)
	{
		Ask(FString());
		if (State == EBCOnlineState::Offline && Beacon.IsValid())
		{
			// An empty list says nothing; this says why it is empty. It goes when the network is there.
			const FString Help = BCOnline::ExplainBlocked();
			const bool bBlocked = Beacon->IsBlocked();
			if (bBlocked ? Error.IsEmpty() : Error == Help)
			{
				Error = bBlocked ? Help : FString();
				OnChanged.Broadcast();
			}
		}
	}
	if (State == EBCOnlineState::Hosting || State == EBCOnlineState::Joined)
	{
		TickVoice();
	}
	WatchWaiting();
	LookBack();
	TickAnnouncement();
	// With friends in the game nobody touches the keyboard for minutes, and somebody plays with a gamepad: that does not count as being there. A Mac that falls asleep takes the game with it.
	KeepAwake(State == EBCOnlineState::Hosting || State == EBCOnlineState::Joined || State == EBCOnlineState::Reconnecting || State == EBCOnlineState::Migrating);
	if (Soak.IsValid())
	{
		Soak->Tick(DeltaSeconds);
	}
	return true;
}

void UBCOnlineSubsystem::KeepAwake(bool bAwake)
{
	if (bAwake != bKeptAwake && !IsRunningCommandlet())
	{
		bKeptAwake = bAwake;
		FPlatformApplicationMisc::ControlScreensaver(bAwake ? FPlatformApplicationMisc::EScreenSaverAction::Disable : FPlatformApplicationMisc::EScreenSaverAction::Enable);
	}
}

void UBCOnlineSubsystem::SetState(EBCOnlineState NewState, const FString& NewStatus)
{
	if (State != NewState || Status != NewStatus)
	{
		if (State != NewState)
		{
			UE_LOG(LogBC, Log, TEXT("Online: %s %s"), *StaticEnum<EBCOnlineState>()->GetNameStringByValue(static_cast<int64>(NewState)), *NewStatus);
		}
		State = NewState;
		Status = NewStatus;
		OnChanged.Broadcast();
	}
}

void UBCOnlineSubsystem::Fail(const FString& Reason)
{
	UE_LOG(LogBC, Warning, TEXT("Online: %s"), *Reason);
	Error = Reason;
	Recovery = ERecovery::None;
	bConnecting = false;
	SearchCode.Reset();
	ABCOnlineGameMode* Mode = GetMode();
	if (Mode)
	{
		// We stay after all: saving and joining go on.
		Mode->CancelHandover();
	}
	SetState(Mode && Mode->GetAccess() != EBCJoinAccess::Solo && bOwnGame ? EBCOnlineState::Hosting : EBCOnlineState::Offline);
	OnNotice.Broadcast(Reason, true);
	OnChanged.Broadcast();
}

ABCOnlineGameMode* UBCOnlineSubsystem::GetMode() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetAuthGameMode<ABCOnlineGameMode>() : nullptr;
}

// ---------------------------------------------------------------- profile

void UBCOnlineSubsystem::LoadProfile()
{
	FString Json;
	if (FFileHelper::LoadFileToString(Json, *(Folder / TEXT("profile.json"))))
	{
		FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Profile, 0, 0);
	}
	Profile.Name = BCOnline::CleanName(Profile.Name);
	if (Profile.Name.Len() == 9 && Profile.Name.StartsWith(TEXT("Outlaw ")) && Profile.Name.Right(2).IsNumeric())
	{
		// Made up by an earlier version. Empty means that nobody has typed one: then the character lends its name, never the computer.
		Profile.Name.Reset();
	}
}

FString UBCOnlineSubsystem::GetPlayerName() const
{
	if (!Profile.Name.IsEmpty())
	{
		return Profile.Name;
	}
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const ABCPlayerState* Own = Player ? Player->GetPlayerState<ABCPlayerState>() : nullptr;
	const FName CastId = Own && !Own->CastId.IsNone() ? Own->CastId : Profile.WantedCast;
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Entry = Data && !CastId.IsNone() ? Data->FindEntry(TEXT("cast"), CastId) : nullptr;
	FString Name;
	return Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Name) ? BCOnline::CleanName(Name) : FString();
}

void UBCOnlineSubsystem::SaveProfile() const
{
	FString Json;
	if (!FJsonObjectConverter::UStructToJsonObjectString(Profile, Json) || !FFileHelper::SaveStringToFile(Json, *(Folder / TEXT("profile.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogBC, Warning, TEXT("Online: the profile could not be written."));
	}
}

const FBCKnownGame* UBCOnlineSubsystem::FindKnownGame(const FString& GameId) const
{
	return GameId.IsEmpty() ? nullptr : Profile.Games.FindByPredicate([&GameId](const FBCKnownGame& Game) { return Game.Ticket.GameId == GameId; });
}

void UBCOnlineSubsystem::Remember(const FBCTicket& Known, const FString& Address, bool bUnfinished)
{
	Profile.Games.RemoveAll([&Known](const FBCKnownGame& Game) { return Game.Ticket.GameId == Known.GameId; });
	FBCKnownGame Game;
	Game.Ticket = Known;
	Game.Address = Address;
	Game.LastSeen = FDateTime::UtcNow().ToUnixTimestamp();
	Game.bUnfinished = bUnfinished;
	Profile.Games.Insert(Game, 0);
	if (Profile.Games.Num() > MaxKnownGames)
	{
		Profile.Games.SetNum(MaxKnownGames);
	}
	SaveProfile();
}

void UBCOnlineSubsystem::Forget()
{
	for (FBCKnownGame& Game : Profile.Games)
	{
		if (Game.Ticket.GameId == Ticket.GameId && Game.bUnfinished)
		{
			Game.bUnfinished = false;
			SaveProfile();
		}
	}
}

void UBCOnlineSubsystem::SetPlayerName(const FString& Name)
{
	const FString Clean = BCOnline::CleanName(Name);
	if (!Clean.IsEmpty() && Clean != GetPlayerName())
	{
		// Others see it from the next game on.
		Profile.Name = Clean;
		SaveProfile();
		OnChanged.Broadcast();
	}
}

void UBCOnlineSubsystem::ChooseCast(FName CastId)
{
	if (Profile.WantedCast != CastId)
	{
		Profile.WantedCast = CastId;
		SaveProfile();
	}
	UWorld* World = GetWorld();
	if (ABCOnlineLink* Line = GetLink())
	{
		Line->ServerChooseCast(CastId);
	}
	else if (ABCOnlineGameMode* Mode = GetMode())
	{
		FString Problem;
		if (!Mode->ChangeCast(World->GetFirstPlayerController(), CastId, Problem))
		{
			OnNotice.Broadcast(Problem, true);
		}
	}
	OnChanged.Broadcast();
}

void UBCOnlineSubsystem::GoToFriend(int32 PlayerId)
{
	const UWorld* World = GetWorld();
	if (ABCOnlineLink* Line = GetLink())
	{
		Line->ServerGoToFriend(PlayerId);
	}
	else if (ABCOnlineGameMode* Mode = World ? GetMode() : nullptr)
	{
		FString Problem;
		if (!Mode->GoToFriend(World->GetFirstPlayerController(), PlayerId, Problem))
		{
			OnNotice.Broadcast(Problem, true);
		}
	}
}

bool UBCOnlineSubsystem::IsCastTaken(FName CastId) const
{
	const UWorld* World = GetWorld();
	const APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
	const int32 Me = Local && Local->PlayerState ? Local->PlayerState->GetPlayerId() : INDEX_NONE;
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(World);
	return Crew && Crew->GetCrew().ContainsByPredicate([CastId, Me](const FBCCrewMember& Member) { return Member.CastId == CastId && Member.PlayerId != Me; });
}

void UBCOnlineSubsystem::GetCrew(TArray<FBCCrewMember>& Out) const
{
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(GetWorld());
	Out = Crew ? Crew->GetCrew() : TArray<FBCCrewMember>();
}

EBCJoinAccess UBCOnlineSubsystem::GetAccess() const
{
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(GetWorld());
	return Crew ? Crew->GetAccess() : EBCJoinAccess::Solo;
}

FString UBCOnlineSubsystem::GetCode() const
{
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(GetWorld());
	return Crew ? Crew->GetCode() : FString();
}

FString UBCOnlineSubsystem::GetJoinLine(bool bPrivateNetwork) const
{
	const FString Code = GetCode();
	const UWorld* World = GetWorld();
	if (Code.IsEmpty() || bInternet || !World || World->GetNetMode() != NM_ListenServer || GetAccess() == EBCJoinAccess::Solo)
	{
		return FString();
	}
	TArray<FString> Mine;
	FBCLanBeacon::GetOwnAddresses(Mine);
	const FString* Usable = Mine.FindByPredicate([bPrivateNetwork](const FString& One) { return One.StartsWith(TEXT("100.")) == bPrivateNetwork; });
	if (!Usable)
	{
		return FString();
	}
	// The usual port goes without saying. The engine takes the next one when another program has it.
	UNetDriver* Driver = World->GetNetDriver();
	const TSharedPtr<const FInternetAddr> Local = Driver ? Driver->GetLocalAddr() : nullptr;
	const int32 Port = Local.IsValid() ? Local->GetPort() : 0;
	return Code + TEXT("@") + *Usable + (Port > 0 && Port != UBCOnlineSettings::Get().GamePort ? FString::Printf(TEXT(":%d"), Port) : FString());
}

void UBCOnlineSubsystem::CopyJoinLine(bool bPrivateNetwork)
{
	const FString Line = GetJoinLine(bPrivateNetwork);
	if (!Line.IsEmpty())
	{
		FPlatformApplicationMisc::ClipboardCopy(*Line);
	}
}

void UBCOnlineSubsystem::CopyInvite()
{
	const FString Code = GetCode();
	if (!Code.IsEmpty())
	{
		FPlatformApplicationMisc::ClipboardCopy(*FString::Printf(TEXT("Join my game of Bonnie and Clyde: choose Join and type the code %s"), *Code));
		OnNotice.Broadcast(TEXT("The invitation is on the clipboard. Paste it into a message to your friends."), false);
	}
}

bool UBCOnlineSubsystem::OpenInviteWindow()
{
	return bInternet && Sessions.IsValid() && Sessions->ShowInviteWindow();
}

// ---------------------------------------------------------------- hosting

void UBCOnlineSubsystem::StartGame(const FString& SaveId, EBCJoinAccess Access)
{
	FBCHostPlan Next;
	Next.Access = Access;
	Error.Reset();
	if (!SaveId.IsEmpty())
	{
		const EBCSaveResult Result = BCSave::ReadFile(GetSavePath(SaveId), Next.Save);
		if (Result != EBCSaveResult::Ok)
		{
			Fail(Result == EBCSaveResult::TooNew ? TEXT("This game was saved by a newer version. Update the game to continue it.")
				: Result == EBCSaveResult::Damaged ? TEXT("This saved game is damaged and can't be opened.") : TEXT("This saved game is no longer there."));
			return;
		}
		if (!UBCOnlineSettings::Get().CanOpen(BCSave::GetMap(Next.Save)))
		{
			Fail(BCSave::GetPlace(Next.Save) == TEXT("Grapevine only") ? TEXT("Grapevine is missing in this copy of the game. The saved game is kept.")
				: TEXT("This game was played on the large map, which is closed for now. The saved game is kept."));
			return;
		}
#if !UE_BUILD_SHIPPING
		AsLoaded = MakeShared<FBCWorldSave>(Next.Save);
#endif
		++Next.Save.Generation;
		if (!NextReplay.IsEmpty())
		{
			Next.Save.Sections.FindOrAdd(BCSave::ReplaySection).Text = NextReplay;
			NextReplay.Reset();
		}
	}
	else
	{
		Next.Save.GameId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Next.Save.Code = BCOnline::MakeCode();
		Next.Save.Secret = BCOnline::MakeKey();
	}
	const FBCKnownGame* Known = FindKnownGame(Next.Save.GameId);
	Next.HostKey = Known ? Known->Ticket.Key : BCOnline::MakeKey();

	if (const ABCOnlineGameMode* Mode = GetMode(); Mode && Mode->CountGuests() > 0)
	{
		// The guests come along: they wait for the same code from the same host.
		Next.Save.Code = Mode->GetSave().Code;
		Next.Save.Secret = Mode->GetSave().Secret;
		Next.Save.Generation = FMath::Max(Next.Save.Generation, Mode->GetSave().Generation + 1);
	}
	PartFromGuests(EBCFarewell::HostReloads, [this, Next = MoveTemp(Next)]() mutable
	{
		OpenWorld(MoveTemp(Next));
	});
}

void UBCOnlineSubsystem::PartFromGuests(EBCFarewell Kind, TFunction<void()> Then)
{
	if (bParting)
	{
		return;
	}
	ABCOnlineLink* Line = GetLink();
	if (State == EBCOnlineState::Joined && Line)
	{
		Line->ServerGoodbye();
		Forget();
		bParting = true;
		After(0.4, [this, Then]
		{
			bParting = false;
			Then();
		});
		return;
	}
	ABCOnlineGameMode* Mode = GetMode();
	if (!Mode)
	{
		Then();
		return;
	}
	const bool bGuests = Mode->CountGuests() > 0;
	Mode->BeginHandover();
	Mode->SaveToDisk();
	// The first page asks for the list at once: "Continue" has to be this game.
	SavedCacheAt = -1000.0;
	if (!bGuests)
	{
		Then();
		return;
	}
	bParting = true;
	SetState(State, Kind == EBCFarewell::HostLeaves ? TEXT("Handing the game over") : TEXT("Opening the other game"));

	// Polls, because the last copy takes as long as the slowest line needs, but nobody waits more than three seconds.
	const TSharedRef<int32> Turns = MakeShared<int32>(0);
	const TSharedRef<TFunction<void()>> Poll = MakeShared<TFunction<void()>>();
	const TWeakPtr<TFunction<void()>> Again = Poll;
	*Poll = [this, Kind, Then, Turns, Again]
	{
		ABCOnlineGameMode* Now = GetMode();
		if (Now && !Now->IsHandoverDone() && ++*Turns < 30)
		{
			if (const TSharedPtr<TFunction<void()>> Self = Again.Pin())
			{
				After(0.1, [Self] { (*Self)(); });
			}
			return;
		}
		if (Now)
		{
			Now->SayFarewell(Kind, FString());
		}
		// The message has to leave before the line is cut.
		After(0.5, [this, Then]
		{
			bParting = false;
			Then();
		});
	};
	After(0.1, [Poll] { (*Poll)(); });
}

void UBCOnlineSubsystem::OpenWorld(FBCHostPlan&& NewPlan)
{
	Plan = MoveTemp(NewPlan);
	Plan.bInternet = Sessions.IsValid() && Sessions->IsAvailable() && (Plan.Access == EBCJoinAccess::Invited || Plan.Access == EBCJoinAccess::Friends);
	// A new game waits for friends without a word: no sign-in in the browser for somebody who only wants to play. Choosing it on the page of the friends asks for it.
	bQuietDoor = Plan.Access == EBCJoinAccess::Invited && Plan.Save.Sections.Num() == 0 && !Plan.bTakeover;
	Plan.bInternet &= !bQuietDoor;
	Recovery = ERecovery::None;
	bConnecting = false;
	SearchCode.Reset();
	SetState(Plan.bTakeover ? EBCOnlineState::Migrating : EBCOnlineState::Opening, Plan.bTakeover ? TEXT("You are the new host: the game now runs on your computer. The others will follow.") : TEXT("Opening the world"));

	if (Plan.Access != EBCJoinAccess::Solo && Beacon.IsValid())
	{
		// From now on whoever looks for this game hears that it is coming.
		Beacon->Host(DescribeMyGame(Plan.Save, Plan.Access, 1, false), 0, Plan.Save.Secret);
	}
	const int32 Mine = ++OpenSerial;
	if (!Plan.bInternet)
	{
		TravelAsHost();
		return;
	}
	// The window of Epic may be closed, lie behind another one or never come, and then no answer comes either.
	After(60.0, [this, Mine]
	{
		if (Mine == OpenSerial && Plan.IsValid())
		{
			UE_LOG(LogBC, Warning, TEXT("Online: no answer from Epic Online Services for 60 s. Opening the game without them."));
			++OpenSerial;
			Plan.bInternet = false;
			OnNotice.Broadcast(TEXT("The sign-in for games over the internet didn't answer. The game opens without it. Friends on the same network can still join."), true);
			TravelAsHost();
		}
	});
	Sessions->Login([this, Mine](bool bOk, const FString& Problem)
	{
		if (Mine != OpenSerial)
		{
			return;
		}
		if (!bOk)
		{
			Plan.bInternet = false;
			OnNotice.Broadcast(Problem + TEXT(" Friends on the same network can still join."), true);
			TravelAsHost();
			return;
		}
		Sessions->ListenForInvites();
		Sessions->Announce(DescribeMyGame(Plan.Save, Plan.Access, 1, false), [this, Mine](bool bAnnounced, const FString& Trouble)
		{
			if (Mine != OpenSerial)
			{
				return;
			}
			if (!bAnnounced)
			{
				Plan.bInternet = false;
				OnNotice.Broadcast(Trouble, true);
			}
			TravelAsHost();
		});
	});
}

void UBCOnlineSubsystem::WatchWaiting()
{
	// Opening: the sign-in has a limit of its own, and a map that loads stops this clock. Connecting: neither a search nor a line, and nobody who will begin one.
	const bool bOpening = State == EBCOnlineState::Opening;
	const bool bNothing = State == EBCOnlineState::Connecting && !bConnecting && SearchCode.IsEmpty() && Recovery == ERecovery::None && !bParting;
	if (!bOpening && !bNothing)
	{
		WaitingSince = -1.0;
		return;
	}
	WaitingSince = WaitingSince < 0.0 ? Clock : WaitingSince;
	if (Clock - WaitingSince > (bOpening ? 90.0 : 10.0))
	{
		WaitingSince = -1.0;
		++OpenSerial;
		Plan = FBCHostPlan();
		Fail(bOpening ? TEXT("The game didn't open. Please try again.") : TEXT("The connection was never made. Please try again."));
	}
}

void UBCOnlineSubsystem::TravelAsHost()
{
	// Whoever answers from now on answers too late.
	++OpenSerial;
	WaitingSince = -1.0;
	UWorld* World = GetWorld();
	if (!World || !GEngine || !Plan.IsValid())
	{
		return;
	}
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	// A saved game goes on where it was played: the town by itself and the whole map have different ground under the same places. Older saves do not say, they are of the town.
	const bool bSaved = Plan.Save.Sections.Num() > 0;
	const FString Map = bSaved ? BCSave::GetMap(Plan.Save) : Settings.GetHostMap();
	if (!Settings.CanOpen(Map))
	{
		// Never another map in its place, and never the empty test map: nobody would know where they are.
		UE_LOG(LogBC, Error, TEXT("Online: no game on %s: the map is missing or closed."), *Map);
		Plan = FBCHostPlan();
		Fail(Map == Settings.Map ? TEXT("Grapevine is missing in this copy of the game. Please start \"Update and Play\" once more.") : TEXT("This game was played on the large map, which is closed for now. The saved game is kept."));
		return;
	}
	UE_LOG(LogBC, Display, TEXT("Online: a %s game opens the map %s"), bSaved ? TEXT("saved") : TEXT("new"), *Map);
	UseNetDriver(Plan.bInternet);
	bInternet = Plan.bInternet;
	FBCTicket Mine;
	Mine.GameId = Plan.Save.GameId;
	Mine.Code = Plan.Save.Code;
	Mine.Secret = Plan.Save.Secret;
	Mine.Generation = Plan.Save.Generation;
	Mine.Key = Plan.HostKey;
	Remember(Mine, FString(), false);
	Ticket = Mine;
	Link.Reset();
	// The test map names a game mode of its own, so ours has to be asked for when a test saves and loads there.
	const FString Url = Map + (Map.EndsWith(TEXT("/L_Sandbox")) ? TEXT("?game=/Script/BCOnline.BCOnlineGameMode") : TEXT("")) + TEXT("?listen") + MakeOptions(Plan.HostKey);
	GEngine->SetClientTravel(World, *Url, TRAVEL_Absolute);
}

bool UBCOnlineSubsystem::TakePlan(FBCHostPlan& Out)
{
	bOwnGame = Plan.IsValid();
	if (!bOwnGame)
	{
		return false;
	}
	Out = MoveTemp(Plan);
	Plan = FBCHostPlan();
	return true;
}

void UBCOnlineSubsystem::HostIsReady(ABCOnlineGameMode* Mode)
{
	const UWorld* World = GetWorld();
	const ENetMode Net = World ? World->GetNetMode() : NM_Standalone;
	if (Net == NM_Standalone && Mode->GetAccess() != EBCJoinAccess::Solo && bQuietDoor)
	{
		// Nobody has asked for guests, so nobody has to hear that the port is taken.
		Mode->SetAccess(EBCJoinAccess::Solo);
	}
	else if (Net == NM_Standalone && Mode->GetAccess() != EBCJoinAccess::Solo)
	{
		Mode->SetAccess(EBCJoinAccess::Solo);
		Error = TEXT("This computer couldn't open the game to others. Another program may be using the network port. You can keep playing alone.");
		OnNotice.Broadcast(Error, true);
	}
	bOwnGame |= Net != NM_Standalone;
	if (Net == NM_ListenServer && Mode->GetAccess() != EBCJoinAccess::Solo && !bInternet && Beacon.IsValid() && !bQuietDoor)
	{
		// For a friend whose computer does not find the game by itself.
		TArray<FString> Mine;
		FBCLanBeacon::GetOwnAddresses(Mine);
		const bool bOpen = Mode->GetAccess() == EBCJoinAccess::Local;
		const FString Code = Mode->GetSave().Code;
		const FString Way = Mine.IsEmpty() ? FString() : FString::Printf(TEXT(" If their computer can't find the game, they can type %s"), *(bOpen ? Mine[0] : Code + TEXT("@") + Mine[0]));
		// A program that joins two houses into one private network gives this computer an address of its own.
		const FString* Private = Mine.FindByPredicate([](const FString& One) { return One.StartsWith(TEXT("100.")); });
		if (Private && *Private != Mine[0])
		{
			OnNotice.Broadcast(FString::Printf(TEXT("Over your private network they type %s@%s"), *Code, **Private), false);
		}
		OnNotice.Broadcast((bOpen ? FString(TEXT("Friends on your home network can join now.")) : FString::Printf(TEXT("Friends can join with the code %s."), *Code)) + Way, false);
		// macOS asks the person about the local network when a program first sends something there, and until then answers do not leave either.
		// So this computer calls out once by itself, while somebody sits before it.
		BrowseUntil = Clock + 6.0;
		NextQuestion = 0.0;
		After(6.5, [this]
		{
			if (State == EBCOnlineState::Hosting && !bInternet && Beacon.IsValid() && Beacon->IsBlocked())
			{
				OnNotice.Broadcast(BCOnline::ExplainBlocked(), true);
			}
		});
	}
	AnnouncedSign.Reset();
	NextAnnouncement = 0.0;
	Muted.Reset();
	if (Recovery == ERecovery::None && !bConnecting && State != EBCOnlineState::Connecting)
	{
		SetState(Mode->GetAccess() == EBCJoinAccess::Solo ? EBCOnlineState::Offline : EBCOnlineState::Hosting);
	}
}

FBCFoundGame UBCOnlineSubsystem::DescribeMyGame(const FBCWorldSave& Save, EBCJoinAccess Access, int32 Players, bool bReady) const
{
	FBCFoundGame Game;
	Game.GameId = Save.GameId;
	Game.Code = Save.Code;
	Game.Generation = Save.Generation;
	Game.HostName = GetPlayerName().IsEmpty() ? FString(TEXT("A friend")) : GetPlayerName();
	Game.Version = BCOnline::GetVersion();
	Game.Access = Access;
	Game.Players = Players;
	Game.bReady = bReady;
	return Game;
}

void UBCOnlineSubsystem::TickAnnouncement()
{
	if (Clock < NextAnnouncement || !Beacon.IsValid() || Plan.IsValid())
	{
		return;
	}
	NextAnnouncement = Clock + 1.0;
	const ABCOnlineGameMode* Mode = GetMode();
	const UWorld* World = GetWorld();
	UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
	const FBCKnownGame* Known = Mode && Mode->CountGuests() > 0 ? FindKnownGame(Ticket.GameId) : nullptr;
	if (Known && !Known->bUnfinished && Ticket.GameId == Mode->GetSave().GameId)
	{
		// If this machine crashes now, somebody else becomes the host, and this player can go back as a guest.
		Remember(Ticket, FString(), true);
	}
	const bool bOpen = Mode && Driver && !bParting && Mode->HasActorBegunPlay() && Mode->GetAccess() != EBCJoinAccess::Solo;
	int32 Port = UBCOnlineSettings::Get().GamePort;
	if (bOpen && !bInternet)
	{
		const TSharedPtr<const FInternetAddr> Local = Driver->GetLocalAddr();
		if (Local.IsValid() && Local->GetPort() > 0)
		{
			Port = Local->GetPort();
		}
	}
	const FString Sign = bOpen ? FString::Printf(TEXT("%s %d %d %d %d"), *Mode->GetSave().GameId, Mode->GetSave().Generation, Mode->CountPlaces(), static_cast<int32>(Mode->GetAccess()), Port) : FString();
	if (Sign == AnnouncedSign)
	{
		return;
	}
	AnnouncedSign = Sign;
	const FBCFoundGame Game = bOpen ? DescribeMyGame(Mode->GetSave(), Mode->GetAccess(), Mode->CountPlaces(), true) : FBCFoundGame();
	if (bOpen && !bInternet)
	{
		Beacon->Host(Game, Port, Mode->GetSave().Secret);
	}
	else
	{
		// An internet game is reached through its session; its port is of no use to neighbours.
		Beacon->StopHosting();
	}
	if (bInternet && Mode)
	{
		FBCFoundGame Now = bOpen ? Game : DescribeMyGame(Mode->GetSave(), Mode->GetAccess(), Mode->CountPlaces(), true);
		Sessions->Update(Now);
	}
}

void UBCOnlineSubsystem::SetAccess(EBCJoinAccess Access)
{
	ABCOnlineGameMode* Mode = GetMode();
	const UWorld* World = GetWorld();
	if (!Mode || !World)
	{
		OnNotice.Broadcast(TEXT("Only the host can change who can join."), true);
		return;
	}
	const bool bWantsInternet = Sessions.IsValid() && Sessions->IsAvailable() && (Access == EBCJoinAccess::Invited || Access == EBCJoinAccess::Friends);
	const bool bClosedWorld = World->GetNetMode() == NM_Standalone && Access != EBCJoinAccess::Solo;
	if (bClosedWorld || (bWantsInternet && !bInternet && Mode->CountGuests() == 0))
	{
		// The kind of connection is chosen when the world opens, so save, and open it again in the same place.
		Mode->Capture();
		if (Mode->SaveToDisk())
		{
			StartGame(Mode->GetSave().GameId, Access);
		}
		else
		{
			// Opening it again would be another game, and this one would be lost.
			OnNotice.Broadcast(TEXT("The game couldn't be saved, so it can't be opened to others now. Is the disk full? You can keep playing."), true);
		}
		return;
	}
	Mode->SetAccess(Access);
	NextAnnouncement = 0.0;
	SetState(Access == EBCJoinAccess::Solo && Mode->CountGuests() == 0 ? EBCOnlineState::Offline : EBCOnlineState::Hosting);
	OnChanged.Broadcast();
}

void UBCOnlineSubsystem::Kick(int32 PlayerId, bool bBan)
{
	if (ABCOnlineGameMode* Mode = GetMode())
	{
		Mode->Kick(PlayerId, bBan);
	}
}

// ---------------------------------------------------------------- net driver

void UBCOnlineSubsystem::UseNetDriver(bool bUseInternet)
{
	if (!GEngine)
	{
		return;
	}
	static const TCHAR* const PlainDriver = TEXT("/Script/OnlineSubsystemUtils.IpNetDriver");
	FString Wanted = PlainDriver;
	if (bUseInternet)
	{
		// The class moved between engine versions.
		for (const TCHAR* Path : { TEXT("/Script/SocketSubsystemEOS.NetDriverEOSBase"), TEXT("/Script/SocketSubsystemEOS.NetDriverEOS"), TEXT("/Script/OnlineSubsystemEOS.NetDriverEOS") })
		{
			if (UClass* Class = LoadClass<UNetDriver>(nullptr, Path, nullptr, LOAD_Quiet | LOAD_NoWarn))
			{
				Wanted = Path;
				if (const FBoolProperty* Relay = FindFProperty<FBoolProperty>(Class, TEXT("bIsUsingP2PSockets")))
				{
					Relay->SetPropertyValue_InContainer(Class->GetDefaultObject(), true);
				}
				break;
			}
		}
	}
	for (FNetDriverDefinition& Definition : GEngine->NetDriverDefinitions)
	{
		if (Definition.DefName == NAME_GameNetDriver)
		{
			Definition.DriverClassName = FName(*Wanted);
			Definition.DriverClassNameFallback = FName(PlainDriver);
			return;
		}
	}
	FNetDriverDefinition Definition;
	Definition.DefName = NAME_GameNetDriver;
	Definition.DriverClassName = FName(*Wanted);
	Definition.DriverClassNameFallback = FName(PlainDriver);
	GEngine->NetDriverDefinitions.Add(Definition);
}

FString UBCOnlineSubsystem::MakeOptions(const FString& Key) const
{
	FString Options = FString::Printf(TEXT("?BCVer=%s"), *BCOnline::GetVersion());
	if (!Profile.Name.IsEmpty())
	{
		Options += TEXT("?BCName=") + BCOnline::EncodeName(Profile.Name);
	}
	if (!Key.IsEmpty())
	{
		Options += TEXT("?BCKey=") + Key;
	}
	if (UBCOnlineSettings::Get().IsWholeMapOpen())
	{
		// Tells the host that we can follow onto the whole map.
		Options += TEXT("?BCWorld=1");
	}
	if (!Profile.WantedCast.IsNone())
	{
		Options += TEXT("?Cast=") + Profile.WantedCast.ToString();
	}
	return Options;
}

// ---------------------------------------------------------------- joining

void UBCOnlineSubsystem::Join(const FString& CodeOrAddress)
{
	const FString Text = CodeOrAddress.TrimStartAndEnd();
	Error.Reset();
	BusyTries = 0;
	PartFromGuests(EBCFarewell::HostLeaves, [this, Text] { JoinNow(Text); });
}

void UBCOnlineSubsystem::JoinNow(const FString& Text)
{
	// From the list of open games on this network.
	if (const FBCFoundGame* Listed = FindGame([&Text](const FBCFoundGame& Game) { return Game.GameId.Equals(Text, ESearchCase::IgnoreCase); }))
	{
		const FBCFoundGame Game = *Listed;
		if (Game.Version != BCOnline::GetVersion())
		{
			UE_LOG(LogBC, Log, TEXT("Online: this is version %s, the host has %s."), *BCOnline::GetVersion(), *Game.Version);
			Fail(BCOnline::ExplainVersions(BCOnline::GetVersion(), Game.Version));
			return;
		}
		const FBCKnownGame* Known = FindKnownGame(Game.GameId);
		SetState(EBCOnlineState::Connecting, FString::Printf(TEXT("Joining %s"), *Game.HostName));
		ConnectTo(Game, Known ? Known->Ticket.Key : FString());
		return;
	}

	FString CodePart;
	FString AddressPart;
	FString Code;
	if (Text.Split(TEXT("@"), &CodePart, &AddressPart))
	{
		Code = BCOnline::CleanCode(CodePart);
		AddressPart.TrimStartAndEndInline();
	}
	else
	{
		Code = BCOnline::CleanCode(Text);
		AddressPart = Code.IsEmpty() ? Text : FString();
	}
	if (!AddressPart.IsEmpty())
	{
		if (!IsAddress(AddressPart))
		{
			Fail(TEXT("That isn't a game code or an address. A code has five letters, such as KDRMP."));
			return;
		}
		if (!AddressPart.Contains(TEXT(":")))
		{
			AddressPart += FString::Printf(TEXT(":%d"), UBCOnlineSettings::Get().GamePort);
		}
		SetState(EBCOnlineState::Connecting, TEXT("Joining your friend"));
		ConnectTo(AddressPart, Code, FString(), UBCOnlineSettings::Get().ConnectSeconds);
		return;
	}
	if (Code.IsEmpty())
	{
		Fail(TEXT("That isn't a game code or an address. A code has five letters, such as KDRMP."));
		return;
	}
	Found.Reset();
	SearchCode = Code;
	SearchSince = Clock;
	NextQuestion = NextSessionSearch = 0.0;
	bTriedLogin = false;
	SetState(EBCOnlineState::Connecting, FString::Printf(TEXT("Looking for game %s"), *Code));
}

void UBCOnlineSubsystem::Ask(const FString& Code)
{
	NextQuestion = Clock + 1.0;
	if (!Beacon.IsValid())
	{
		return;
	}
	TArray<FString> Addresses;
	if (Recovery != ERecovery::None)
	{
		Addresses.Add(GetIp(CurrentAddress));
		for (const FBCHeir& Heir : Ticket.Heirs)
		{
			if (!Heir.Address.IsEmpty())
			{
				Addresses.AddUnique(Heir.Address);
			}
		}
	}
	else
	{
		// Where friends were found before, for a router that does not pass on questions to everybody.
		for (const FBCKnownGame& Known : Profile.Games)
		{
			if (!Known.Address.IsEmpty() && !Known.Address.StartsWith(TEXT("EOS")) && Addresses.Num() < 6)
			{
				Addresses.AddUnique(GetIp(Known.Address));
			}
		}
	}
	Beacon->Ask(Code, Addresses, Recovery != ERecovery::None ? Ticket.Secret : FString());
	if (!Code.IsEmpty() && Clock >= NextSessionSearch && Sessions->IsLoggedIn())
	{
		NextSessionSearch = Clock + SessionSearchSeconds;
		Sessions->Search(Code);
	}
}

const FBCFoundGame* UBCOnlineSubsystem::FindGame(TFunctionRef<bool(const FBCFoundGame&)> Filter) const
{
	const FBCFoundGame* Best = nullptr;
	for (const FBCFoundGame& Game : Found)
	{
		if (Filter(Game) && (!Best || Game.Generation > Best->Generation || (Game.Generation == Best->Generation && Game.bReady && !Best->bReady)))
		{
			Best = &Game;
		}
	}
	return Best;
}

bool UBCOnlineSubsystem::IsLoadingIn() const
{
	const UWorld* World = GetWorld();
	const FWorldContext* Context = GEngine && World ? GEngine->GetWorldContextFromWorld(World) : nullptr;
	const UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
	return Context && !Context->PendingNetGame && Driver && Driver->ServerConnection && GetSilence() < 10.0 && Clock - ConnectSince < 120.0;
}

void UBCOnlineSubsystem::TickSearch()
{
	if (bConnecting)
	{
		if (Clock > ConnectUntil && !IsLoadingIn())
		{
			StopConnecting();
			ConnectionFailed(Beacon.IsValid() && Beacon->IsBlocked() ? BCOnline::ExplainBlocked()
				: FString(TEXT("The host isn't answering. Check the address, that your friend's game is still open, and that both computers allow the game in System Settings under Local Network and Firewall.")));
		}
		return;
	}
	if (SearchCode.IsEmpty())
	{
		return;
	}
	if (Clock >= NextQuestion)
	{
		Ask(SearchCode);
	}
	const FString Code = SearchCode;
	if (const FBCFoundGame* Match = FindGame([&Code](const FBCFoundGame& Game) { return Game.Code == Code; }))
	{
		if (Match->Version != BCOnline::GetVersion())
		{
			UE_LOG(LogBC, Log, TEXT("Online: this is version %s, the host has %s."), *BCOnline::GetVersion(), *Match->Version);
			Fail(BCOnline::ExplainVersions(BCOnline::GetVersion(), Match->Version));
			return;
		}
		if (Match->bReady)
		{
			const FBCFoundGame Game = *Match;
			const FBCKnownGame* Known = FindKnownGame(Game.GameId);
			SetState(EBCOnlineState::Connecting, FString::Printf(TEXT("Joining %s"), *Game.HostName));
			ConnectTo(Game, Known ? Known->Ticket.Key : FString());
			return;
		}
		SearchSince = FMath::Max(SearchSince, Clock - SearchSeconds * 0.5);
		SetState(EBCOnlineState::Connecting, FString::Printf(TEXT("%s is still opening the game. You'll join as soon as it's ready."), *Match->HostName));
	}
	// Neighbours answer at once. Only then is it worth asking the player to sign in for the internet.
	if (!bTriedLogin && Clock - SearchSince > 2.0 && Sessions->IsAvailable())
	{
		bTriedLogin = true;
		if (!Sessions->IsLoggedIn())
		{
			Sessions->Login([this](bool bOk, const FString& Problem)
			{
				if (bOk)
				{
					SearchSince = Clock;
					NextSessionSearch = 0.0;
				}
				else if (State == EBCOnlineState::Connecting)
				{
					OnNotice.Broadcast(Problem, true);
				}
			});
		}
	}
	if (Clock - SearchSince > SearchSeconds)
	{
		Fail(Beacon.IsValid() && Beacon->IsBlocked() ? BCOnline::ExplainBlocked() : Sessions->IsAvailable() ? FString::Printf(TEXT("No game has the code %s. Check it with the host, and that the game is open."), *SearchCode)
			: FString::Printf(TEXT("No game on this network has the code %s. Check the code, and that both computers use the same Wi-Fi or cable and allow the game to use the local network (System Settings, Privacy & Security, Local Network). On your friend's Mac the firewall must let the game in, too (Network, Firewall). You can also type the code and your friend's address: %s@192.168.1.20"), *SearchCode, *SearchCode));
	}
}

void UBCOnlineSubsystem::ConnectTo(const FBCFoundGame& Game, const FString& Key)
{
	const float Seconds = UBCOnlineSettings::Get().ConnectSeconds;
	if (Game.SessionIndex == INDEX_NONE)
	{
		ConnectTo(Game.Address, Game.Code, Key, Seconds);
		return;
	}
	bConnecting = true;
	ConnectUntil = Clock + Seconds;
	const FString Code = Game.Code;
	Sessions->Join(Game.SessionIndex, [this, Code, Key, Seconds](bool bOk, const FString& AddressOrProblem)
	{
		if (!bConnecting)
		{
			return;
		}
		if (bOk)
		{
			ConnectTo(AddressOrProblem, Code, Key, Seconds);
		}
		else
		{
			bConnecting = false;
			ConnectionFailed(AddressOrProblem);
		}
	});
}

void UBCOnlineSubsystem::ConnectTo(const FString& Address, const FString& Code, const FString& Key, float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || !GEngine)
	{
		return;
	}
	if (Beacon.IsValid())
	{
		Beacon->StopHosting();
	}
	const bool bRelay = Address.StartsWith(TEXT("EOS"));
	UseNetDriver(bRelay);
	bInternet = bRelay;
	bConnecting = true;
	bSentKey = !Key.IsEmpty();
	ConnectUntil = Clock + Seconds;
	ConnectSince = Clock;
	CurrentAddress = Address;
	CurrentCode = Code;
	SearchCode.Reset();
	FString Url = Address + MakeOptions(Key);
	if (!Code.IsEmpty())
	{
		Url += TEXT("?BCCode=") + Code;
	}
	GEngine->SetClientTravel(World, *Url, TRAVEL_Absolute);
}

void UBCOnlineSubsystem::StopConnecting()
{
	bConnecting = false;
	if (UWorld* World = GetWorld())
	{
		if (FWorldContext* Context = GEngine ? GEngine->GetWorldContextFromWorld(World) : nullptr)
		{
			Context->TravelURL.Empty();
			if (Context->PendingNetGame)
			{
				GEngine->CancelPending(World);
			}
		}
	}
}

void UBCOnlineSubsystem::ConnectionFailed(const FString& Reason)
{
	bConnecting = false;
	if (Recovery == ERecovery::None && Reason.Contains(BCOnline::BusyText) && BusyTries < 15)
	{
		// The world of the host is not open yet, or is just changing. Nobody has to press a button for that.
		++BusyTries;
		const FString Address = CurrentAddress;
		const FString Code = CurrentCode;
		SetState(EBCOnlineState::Connecting, TEXT("The host is busy. Trying again automatically"));
		After(2.0, [this, Address, Code]
		{
			if (State == EBCOnlineState::Connecting && !bConnecting && Recovery == ERecovery::None && SearchCode.IsEmpty() && CurrentAddress == Address)
			{
				const FBCKnownGame* Known = Profile.Games.FindByPredicate([&Code](const FBCKnownGame& Game) { return !Code.IsEmpty() && Game.Ticket.Code == Code; });
				ConnectTo(Address, Code, Known ? Known->Ticket.Key : FString(), UBCOnlineSettings::Get().ConnectSeconds);
			}
		});
		return;
	}
	if (Recovery == ERecovery::None)
	{
		Fail(Reason);
		return;
	}
	UE_LOG(LogBC, Log, TEXT("Online: no luck: %s"), *Reason);
	StopReturnToTitle();
	Found.Reset();
	if (Recovery == ERecovery::Probe)
	{
		Recovery = ERecovery::Search;
		SearchPhaseSince = Clock;
	}
}

bool UBCOnlineSubsystem::CanRejoin() const
{
	return State == EBCOnlineState::Offline && Profile.Games.Num() > 0 && Profile.Games[0].bUnfinished
		&& FDateTime::UtcNow().ToUnixTimestamp() - Profile.Games[0].LastSeen < RejoinSeconds;
}

void UBCOnlineSubsystem::Rejoin()
{
	if (!CanRejoin())
	{
		return;
	}
	const FBCKnownGame Game = Profile.Games[0];
	Ticket = Game.Ticket;
	CurrentAddress = Game.Address;
	CrewCopy = FBCWorldSave();
	Error.Reset();
	if (Sessions.IsValid() && Sessions->IsAvailable() && !Sessions->IsLoggedIn())
	{
		// The search uses it as soon as it is there.
		Sessions->Login([](bool, const FString&) {});
	}
	StartRecovery(!CurrentAddress.IsEmpty() && !CurrentAddress.StartsWith(TEXT("EOS")), true, TEXT("Going back to your game"));
	// Nothing says that the host changed: the old number is as good as a higher one.
	bHostLost = true;
}

// ---------------------------------------------------------------- being a guest

void UBCOnlineSubsystem::SetLink(ABCOnlineLink* NewLink)
{
	Link = NewLink;
	bCopyStartsAnew = true;
	bToldChosen = bSawCastPage = false;
}

void UBCOnlineSubsystem::ClearLink(ABCOnlineLink* OldLink)
{
	if (Link.Get() == OldLink)
	{
		Link.Reset();
	}
}

void UBCOnlineSubsystem::ReceiveTicket(const FBCTicket& NewTicket)
{
	// Without a private line we have left already, and this is a late message.
	if (!NewTicket.IsValid() || !GetLink() || bParting)
	{
		return;
	}
	if (!bConnecting && State != EBCOnlineState::Joined)
	{
		// Joined with an address on the command line or in the console.
		const UWorld* World = GetWorld();
		UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
		if (Driver && Driver->ServerConnection)
		{
			CurrentAddress = Driver->ServerConnection->LowLevelGetRemoteAddress(true);
		}
	}
	const FBCKnownGame* Known = FindKnownGame(NewTicket.GameId);
	if (!bSentKey && Known && Known->Ticket.Key != NewTicket.Key && State != EBCOnlineState::Joined)
	{
		// We typed an address and only now learn that we have a character in this game. Knock again with the right key.
		const FString Key = Known->Ticket.Key;
		const FString Address = CurrentAddress;
		const FString Code = NewTicket.Code;
		if (ABCOnlineLink* Line = GetLink())
		{
			Line->ServerGoodbye();
		}
		bSentKey = true;
		After(0.4, [this, Address, Code, Key]
		{
			ConnectTo(Address, Code, Key, UBCOnlineSettings::Get().ConnectSeconds);
		});
		return;
	}
	Ticket = NewTicket;
	Remember(Ticket, CurrentAddress, true);
	if (State != EBCOnlineState::Joined)
	{
		bConnecting = false;
		Recovery = ERecovery::None;
		bHostLost = false;
		bOwnGame = false;
		JoinedSince = Clock;
		bToldWeak = false;
		Error.Reset();
		Muted.Reset();
		SetState(EBCOnlineState::Joined);
	}
}

void UBCOnlineSubsystem::ReceiveCrewCopy(FBCWorldSave&& Patch)
{
	if (bCopyStartsAnew)
	{
		CrewCopy = FBCWorldSave();
		bCopyStartsAnew = false;
	}
	BCSave::ApplyPatch(CrewCopy, MoveTemp(Patch));
	LastAccess = GetAccess();
}

void UBCOnlineSubsystem::ReceiveFarewell(EBCFarewell Kind, const FString& Reason)
{
	if (State != EBCOnlineState::Joined)
	{
		return;
	}
	if (Kind == EBCFarewell::Kicked)
	{
		Forget();
		Fail(Reason);
		return;
	}
	StartRecovery(false, Kind == EBCFarewell::HostReloads, Kind == EBCFarewell::HostReloads ? TEXT("The host is opening another game") : TEXT("The host left. Another player is taking over"));
}

double UBCOnlineSubsystem::GetSilence() const
{
	const UWorld* World = GetWorld();
	const UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
	return Driver && Driver->ServerConnection ? Driver->GetElapsedTime() - Driver->ServerConnection->LastReceiveTime : 0.0;
}

void UBCOnlineSubsystem::TickLine()
{
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	const double Silence = GetSilence();
	const bool bSettled = Clock - JoinedSince > 30.0;
	if (Silence > Settings.WeakSeconds && !bToldWeak && bSettled)
	{
		bToldWeak = true;
		SetState(EBCOnlineState::Joined, TEXT("Bad connection to the host"));
		OnNotice.Broadcast(TEXT("Bad connection to the host. Hold on."), true);
	}
	else if (Silence < 0.5 && bToldWeak)
	{
		bToldWeak = false;
		SetState(EBCOnlineState::Joined);
	}
	if (Silence > (bSettled ? Settings.LostSeconds : Settings.LostSecondsWhileLoading))
	{
		StartRecovery(true, false, TEXT("The connection was lost. Trying to reconnect"));
	}
}

void UBCOnlineSubsystem::TickChoosing()
{
	ABCOnlineLink* Line = GetLink();
	if (bToldChosen || !Line)
	{
		return;
	}
	const UWorld* World = GetWorld();
	const UBCUIServiceBase* Screen = World ? UBCUIServiceBase::Get(World->GetFirstPlayerController()) : nullptr;
	const bool bOpen = Screen && Screen->GetPage() == EBCUIPage::Cast;
	bSawCastPage |= bOpen;
	// The page opens a moment after the body is there. Whoever comes back, or has no such page, is ready after eight seconds.
	if (!bOpen && (bSawCastPage || Clock - JoinedSince > 8.0))
	{
		bToldChosen = true;
		Line->ServerHasChosen();
	}
}

void UBCOnlineSubsystem::Leave()
{
	Error.Reset();
	if (Recovery != ERecovery::None || State == EBCOnlineState::Connecting)
	{
		StopConnecting();
		Recovery = ERecovery::None;
		SearchCode.Reset();
		Forget();
		GoToTitle();
		return;
	}
	PartFromGuests(EBCFarewell::HostLeaves, [this] { GoToTitle(); });
}

void UBCOnlineSubsystem::GoToTitle()
{
	Forget();
	// A world that was still being asked for must not open behind the first page.
	++OpenSerial;
	Plan = FBCHostPlan();
	bOwnGame = false;
	bInternet = false;
	Link.Reset();
	if (Beacon.IsValid())
	{
		Beacon->StopHosting();
		Sessions->TakeDown();
	}
	UseNetDriver(false);
	SetState(EBCOnlineState::Offline);
	UWorld* World = GetWorld();
	if (World && GEngine)
	{
		GEngine->SetClientTravel(World, TEXT("?closed"), TRAVEL_Absolute);
	}
}

// ---------------------------------------------------------------- repairing the game

void UBCOnlineSubsystem::StartRecovery(bool bProbeOldHost, bool bSameHost, const FString& Why)
{
	if (Recovery != ERecovery::None)
	{
		return;
	}
	if (CrewCopy.IsValid() && CrewCopy.GameId == Ticket.GameId)
	{
		// The old world is still here: use what it shows before it is unloaded.
		TMap<int32, FString> Ids;
		for (const FBCHeir& Heir : Ticket.Heirs)
		{
			Ids.Add(Heir.PlayerId, Heir.Id);
		}
		Ids.Add(Ticket.Host.PlayerId, Ticket.Host.Id);
		BCSave::FreshenFromClientWorld(GetWorld(), Ids, CrewCopy);
	}
	bHostStays = bSameHost;
	bHostLost = bProbeOldHost;
	bConnecting = false;
	RecoverySince = SearchPhaseSince = Clock;
	LastSign = -1000.0;
	NextQuestion = NextSessionSearch = 0.0;
	Found.Reset();
	Recovery = bProbeOldHost && !CurrentAddress.IsEmpty() ? ERecovery::Probe : ERecovery::Search;
	SetState(bProbeOldHost ? EBCOnlineState::Reconnecting : EBCOnlineState::Migrating, Why);
	if (Recovery == ERecovery::Probe)
	{
		ConnectTo(CurrentAddress, Ticket.Code, Ticket.Key, UBCOnlineSettings::Get().ProbeSeconds);
	}
}

void UBCOnlineSubsystem::StopReturnToTitle()
{
	UWorld* World = GetWorld();
	FWorldContext* Context = GEngine && World ? GEngine->GetWorldContextFromWorld(World) : nullptr;
	if (Context && Context->TravelURL.Contains(TEXT("?closed")))
	{
		Context->TravelURL.Empty();
	}
}

void UBCOnlineSubsystem::TickRecovery()
{
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	StopReturnToTitle();
	if (Clock >= NextQuestion)
	{
		Ask(Ticket.Code);
	}
	if (bConnecting)
	{
		if (Clock > ConnectUntil && !IsLoadingIn())
		{
			StopConnecting();
			ConnectionFailed(TEXT("no answer"));
		}
		return;
	}

	// A machine that proves it was in this game, or a session of the same game.
	const FBCTicket& Mine = Ticket;
	const int32 Least = bHostLost ? Mine.Generation : Mine.Generation + 1;
	const FBCFoundGame* Match = FindGame([&Mine, Least](const FBCFoundGame& Game)
	{
		return Game.Code == Mine.Code && Game.Generation >= Least && (Game.bProven || (Game.SessionIndex != INDEX_NONE && Game.GameId == Mine.GameId));
	});
	// A session of the lost host lingers for a minute: after a try it does not count as a sign of life.
	const bool bStale = Match && Match->SessionIndex != INDEX_NONE && Match->Generation == Mine.Generation && !bHostStays;
	if (Match && !bStale)
	{
		// Somebody is there, also when they do not let us in at once.
		LastSign = Clock;
		if (Match->bReady)
		{
			const FBCFoundGame Game = *Match;
			const FBCKnownGame* Known = FindKnownGame(Game.GameId);
			SetState(State, FString::Printf(TEXT("Joining %s"), *Game.HostName));
			ConnectTo(Game, Game.GameId == Mine.GameId ? Mine.Key : Known ? Known->Ticket.Key : FString());
			return;
		}
		SetState(EBCOnlineState::Migrating, FString::Printf(TEXT("%s is opening the game again"), *Match->HostName));
	}

	const FString MyId = BCOnline::HashKey(Mine.Key);
	const int32 Rank = Mine.Heirs.IndexOfByPredicate([&MyId](const FBCHeir& Heir) { return Heir.Id == MyId; });
	const double Waited = Clock - SearchPhaseSince;
	// No goodbye came: it may be our own line. Give it time before there are two games with one code.
	// By now it has been silent for LostSeconds and ProbeSeconds.
	const double Patience = bHostLost ? 6.0 : 1.5;
	if (!bHostStays && Rank != INDEX_NONE && CrewCopy.Sections.Num() > 0 && Waited >= Patience + Rank * Settings.HeirPatience && Clock - LastSign > 45.0)
	{
		TakeOver();
		return;
	}
	if (Clock - RecoverySince > Settings.GiveUpSeconds && Clock - LastSign > 30.0)
	{
		GiveUp(TEXT("The host couldn't be reached, and nobody took over."));
	}
}

void UBCOnlineSubsystem::TakeOver()
{
	FBCHostPlan Next;
	Next.Save = CrewCopy;
	Next.Save.Code = Ticket.Code;
	Next.Save.Secret = Ticket.Secret;
	Next.Save.Generation = Ticket.Generation + 1;
	Next.Save.bFromAnotherHost = true;
	Next.Access = LastAccess == EBCJoinAccess::Solo ? EBCJoinAccess::Invited : LastAccess;
	Next.bTakeover = true;
	Next.HostKey = Ticket.Key;
	const FString MyId = BCOnline::HashKey(Ticket.Key);
	for (const FBCHeir& Heir : Ticket.Heirs)
	{
		if (Heir.Id != MyId)
		{
			Next.Expected.Add(Heir.Id);
		}
	}
	if (bHostLost && !Ticket.Host.Id.IsEmpty())
	{
		// Perhaps only the host's line broke; then they come back as a guest.
		Next.Expected.Add(Ticket.Host.Id);
	}
	BCSave::WriteFile(GetSavePath(Next.Save.GameId), Next.Save);
	SavedCacheAt = -1000.0;
	OnNotice.Broadcast(TEXT("You are the host now. The game runs on your computer."), false);
	OldTicket = Ticket;
	OldAddress = CurrentAddress;
	bBlindTakeover = bHostLost;
	TakeoverSince = Clock;
	NextLookBack = 0.0;
	OpenWorld(MoveTemp(Next));
}

void UBCOnlineSubsystem::LookBack()
{
	const ABCOnlineGameMode* Mode = GetMode();
	if (!bBlindTakeover || State != EBCOnlineState::Hosting || !Mode || !Beacon.IsValid())
	{
		return;
	}
	if (Mode->CountGuests() > 0 || Mode->GetSave().GameId != OldTicket.GameId)
	{
		// Others followed: this is the game now. Or it is another game altogether.
		bBlindTakeover = false;
		return;
	}
	if (Clock >= NextLookBack)
	{
		NextLookBack = Clock + 3.0;
		Beacon->Ask(OldTicket.Code, { GetIp(OldAddress) }, OldTicket.Secret);
	}
	// Exactly the old one: our own copy has the same code and a higher number.
	const FBCTicket& Was = OldTicket;
	const FBCFoundGame* Host = FindGame([&Was](const FBCFoundGame& Game) { return Game.GameId == Was.GameId && Game.Generation == Was.Generation && Game.bProven && Game.bReady; });
	if (Host)
	{
		const FBCFoundGame Game = *Host;
		bBlindTakeover = false;
		if (Clock - TakeoverSince > 240.0)
		{
			// Played on for minutes: nobody is pulled out of that into an older state of things. They decide it between them.
			OnNotice.Broadcast(TEXT("Your friend is back, but now there are two games. To play together again, one of you leaves the game and joins the other."), false);
			return;
		}
		Ticket = OldTicket;
		OnNotice.Broadcast(TEXT("You're back online. Returning to your friends."), false);
		SetState(EBCOnlineState::Connecting, FString::Printf(TEXT("Joining %s"), *Game.HostName));
		ConnectTo(Game, Was.Key);
	}
}

void UBCOnlineSubsystem::GiveUp(const FString& Reason)
{
	StopConnecting();
	FString Text = Reason;
	if (CrewCopy.IsValid() && CrewCopy.Sections.Num() > 0)
	{
		CrewCopy.bFromAnotherHost = true;
		if (BCSave::WriteFile(GetSavePath(CrewCopy.GameId), CrewCopy))
		{
			SavedCacheAt = -1000.0;
			Text += TEXT(" The game is saved on this computer: you can continue as host.");
		}
	}
	GoToTitle();
	// It may come back later: the menu offers to try again.
	Remember(Ticket, CurrentAddress, true);
	Fail(Text);
}

// ---------------------------------------------------------------- failures of the engine

FString UBCOnlineSubsystem::InPlainWords(ENetworkFailure::Type Type, const FString& Message)
{
	switch (Type)
	{
	case ENetworkFailure::OutdatedClient:
	case ENetworkFailure::OutdatedServer:
		return TEXT("Your friend's game was made with another version of Unreal, and those can't play together. Both computers need the same one, or the same app.");
	case ENetworkFailure::NetGuidMismatch:
	case ENetworkFailure::NetChecksumMismatch:
		return BCOnline::ExplainVersions(BCOnline::GetVersion(), BCOnline::GetVersion());
	case ENetworkFailure::NetDriverListenFailure:
	case ENetworkFailure::NetDriverCreateFailure:
	case ENetworkFailure::NetDriverAlreadyExists:
		return TEXT("This computer couldn't open a network connection. Another program may be using the port.");
	case ENetworkFailure::PendingConnectionFailure:
	case ENetworkFailure::FailureReceived:
		// Refusals are written by the game mode, in words for the player.
		return Message.IsEmpty() ? FString(TEXT("The host isn't answering.")) : Message;
	default:
		return TEXT("The connection to the host was lost.");
	}
}

void UBCOnlineSubsystem::OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Message)
{
	// Several games run in one program when playing in the editor.
	if (World && World != GetWorld())
	{
		return;
	}
	const FString Words = InPlainWords(Type, Message);
	UE_LOG(LogBC, Log, TEXT("Online: %s (%s: %s)"), *Words, ENetworkFailure::ToString(Type), *Message);
	if (bConnecting)
	{
		// Deferred: the engine is still in the middle of taking the connection down.
		After(0.0, [this, Words]
		{
			if (bConnecting)
			{
				StopConnecting();
				ConnectionFailed(Words);
			}
		});
	}
	else if (State == EBCOnlineState::Joined && !bParting)
	{
		// The engine is about to order the way back to the title screen; ours has to come after that, but before the next frame obeys.
		After(0.0, [this]
		{
			if (State == EBCOnlineState::Joined)
			{
				StopReturnToTitle();
				StartRecovery(true, false, TEXT("The connection was lost. Trying to reconnect"));
			}
		});
	}
}

void UBCOnlineSubsystem::OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Message)
{
	if (World && World != GetWorld())
	{
		return;
	}
	UE_LOG(LogBC, Warning, TEXT("Online: travel failed (%s: %s)"), ETravelFailure::ToString(Type), *Message);
	if (bConnecting)
	{
		const FString Words = Message.IsEmpty() ? FString(TEXT("The host isn't answering.")) : Message;
		After(0.0, [this, Words]
		{
			if (bConnecting)
			{
				StopConnecting();
				ConnectionFailed(Words);
			}
		});
	}
	else if (State == EBCOnlineState::Opening)
	{
		After(0.0, [this]
		{
			if (State == EBCOnlineState::Opening)
			{
				++OpenSerial;
				Plan = FBCHostPlan();
				Fail(TEXT("The game didn't open. Please try again."));
			}
		});
	}
}

// ---------------------------------------------------------------- voice

void UBCOnlineSubsystem::SetTalking(bool bTalking)
{
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController() || bTalking == bTalkingNow)
	{
		return;
	}
	bTalkingNow = bTalking;
	Player->ToggleSpeaking(bTalking);
	if (ABCOnlineLink* Line = GetLink())
	{
		Line->ServerSetTalking(bTalking);
	}
}

void UBCOnlineSubsystem::SetMuted(int32 PlayerId, bool bMuted)
{
	if (bMuted)
	{
		Muted.Add(PlayerId);
	}
	else
	{
		Muted.Remove(PlayerId);
	}
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(World);
	const FBCCrewMember* Member = Crew ? Crew->FindMember(PlayerId) : nullptr;
	if (Player && Member && Member->PlayerState && Member->PlayerState->GetUniqueId().IsValid())
	{
		if (bMuted)
		{
			Player->ServerMutePlayer(Member->PlayerState->GetUniqueId());
		}
		else
		{
			Player->ServerUnmutePlayer(Member->PlayerState->GetUniqueId());
		}
	}
	OnChanged.Broadcast();
}

void UBCOnlineSubsystem::SetSpeakerMix(const APlayerState* Speaker, float Gain, float Pan, float Muffle)
{
#if BC_ENGINE_VOICE
	// The engine places the voice at the mouth and lets it fade; Gain, Pan and Muffle are for a voice service that mixes by itself.
	APawn* Person = IsValid(Speaker) ? BCSave::GetPerson(Speaker) : nullptr;
	if (!Person)
	{
		return;
	}
	UVOIPTalker* Talker = Cast<UVOIPTalker>(Talkers.FindRef(Speaker).Get());
	if (!Talker)
	{
		Talker = UVOIPTalker::CreateTalkerForPlayer(const_cast<APlayerState*>(Speaker));
		Talkers.Add(Speaker, Talker);
	}
	if (Talker && Talker->Settings.ComponentToAttachTo != Person->GetRootComponent())
	{
		USoundAttenuation* Fade = NewObject<USoundAttenuation>(Talker);
		Fade->Attenuation.AttenuationShapeExtents = FVector(400.0, 0.0, 0.0);
		Fade->Attenuation.FalloffDistance = 4100.f;
		Talker->Settings.AttenuationSettings = Fade;
		Talker->Settings.ComponentToAttachTo = Person->GetRootComponent();
	}
#endif
}

bool UBCOnlineSubsystem::IsSpeaking(const APlayerState* Speaker) const
{
	const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(GetWorld());
	const FBCCrewMember* Member = Crew ? Crew->GetCrew().FindByPredicate([Speaker](const FBCCrewMember& Other) { return Other.PlayerState == Speaker; }) : nullptr;
	return Member && Member->bTalking;
}

void UBCOnlineSubsystem::TickVoice()
{
	const UWorld* World = GetWorld();
	if (Clock < NextLips)
	{
		return;
	}
	NextLips = Clock + 0.3;
	if (const UBCOnlineStateComponent* Crew = UBCOnlineStateComponent::Get(World))
	{
		for (const FBCCrewMember& Member : Crew->GetCrew())
		{
			if (Member.bTalking && Member.PlayerState && !Muted.Contains(Member.PlayerId))
			{
				if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(BCSave::GetPerson(Member.PlayerState)))
				{
					Person->Speak(0.45f);
				}
			}
		}
	}
}

// ---------------------------------------------------------------- saved games

FString UBCOnlineSubsystem::GetSavePath(const FString& SaveId) const
{
	return Folder / TEXT("Games") / FPaths::MakeValidFileName(SaveId.ToUpper()) + TEXT(".bcsave");
}

void UBCOnlineSubsystem::GetSavedGames(TArray<FBCSavedGame>& Out) const
{
	if (Clock - SavedCacheAt > 10.0)
	{
		SavedCacheAt = Clock;
		SavedCache.Reset();
		TArray<FString> Files;
		const FString Games = Folder / TEXT("Games");
		IFileManager::Get().FindFiles(Files, *(Games / TEXT("*.bcsave")), true, false);
		// The power went between the two names: only the one before is there. It is a whole game.
		TArray<FString> Older;
		IFileManager::Get().FindFiles(Older, *(Games / TEXT("*.bcsave.old")), true, false);
		for (const FString& File : Older)
		{
			Files.AddUnique(File.LeftChop(4));
		}
		for (const FString& File : Files)
		{
			FBCWorldSave Save;
			const EBCSaveResult Result = BCSave::ReadFile(Games / File, Save);
			FBCSavedGame& Entry = SavedCache.AddDefaulted_GetRef();
			Entry.Id = FPaths::GetBaseFilename(File);
			Entry.bCanLoad = Result == EBCSaveResult::Ok;
			if (Entry.bCanLoad)
			{
				Entry.Title = Save.Title;
				Entry.Place = BCSave::GetPlace(Save);
				Entry.bHasMap = UBCOnlineSettings::Get().CanOpen(BCSave::GetMap(Save));
				Entry.SavedAt = FDateTime::FromUnixTimestamp(Save.SavedAt);
				Entry.HoursPlayed = static_cast<float>(Save.Seconds / 3600.0);
				Entry.Players = Save.Players;
				Entry.bFromAnotherHost = Save.bFromAnotherHost;
				Entry.bOlderGame = !Save.Sections.Contains(BCSave::EditionSection);
				if (const FBCSaveSection* Door = Save.bFromAnotherHost ? nullptr : Save.Sections.Find(BCSave::AccessSection))
				{
					Entry.Access = static_cast<EBCJoinAccess>(FMath::Clamp(FCString::Atoi(*Door->Text), 0, 3));
				}
			}
			else
			{
				Entry.Title = Result == EBCSaveResult::TooNew ? TEXT("Saved by a newer version of the game") : TEXT("Damaged");
				Entry.SavedAt = IFileManager::Get().GetTimeStamp(*(Games / File));
			}
		}
		SavedCache.Sort([](const FBCSavedGame& A, const FBCSavedGame& B) { return A.SavedAt > B.SavedAt; });
	}
	Out = SavedCache;
}

FString UBCOnlineSubsystem::CompareWithLoaded(int32& OutDifferent)
{
	OutDifferent = -1;
	ABCOnlineGameMode* Mode = GetMode();
	return Mode && AsLoaded.IsValid() && AsLoaded->GameId == Mode->GetSave().GameId ? BCSave::Compare(*AsLoaded, Mode->Capture(), OutDifferent) : FString(TEXT("nothing was loaded"));
}

bool UBCOnlineSubsystem::LoadLastSave()
{
	ABCOnlineGameMode* Mode = GetMode();
	if (!Mode || Mode->CountGuests() > 0)
	{
		// Nobody loads the world away from under the feet of others.
		return false;
	}
	// First as it is now, without a word on the screen: only the picture of the town has a fault, and nothing that was done since the last minute may be lost. A replay is never written.
	Mode->Capture();
	Mode->SaveToDisk();
	SavedCacheAt = -1000.0;
	const FString Id = Mode->GetSave().GameId;
	const bool bSaved = !Id.IsEmpty() && IFileManager::Get().FileExists(*GetSavePath(Id));
	StartGame(bSaved ? Id : FString(), GetAccess());
	// It says so when the world cannot be opened.
	return Error.IsEmpty();
}

bool UBCOnlineSubsystem::SaveGame()
{
	ABCOnlineGameMode* Mode = GetMode();
	if (!Mode)
	{
		OnNotice.Broadcast(TEXT("The host saves the game. It also saves automatically every minute."), false);
		return false;
	}
	if (int32 Crew = 0; !GetReplay(Crew).IsNone())
	{
		OnNotice.Broadcast(TEXT("The game isn't saved while you replay something. Your own game is safe."), false);
		return false;
	}
	Mode->Capture();
	const bool bOk = Mode->SaveToDisk();
	SavedCacheAt = -1000.0;
	OnNotice.Broadcast(bOk ? TEXT("Game saved.") : TEXT("The game couldn't be saved. Is the disk full?"), !bOk);
	return bOk;
}

void UBCOnlineSubsystem::SaveSoon()
{
	if (ABCOnlineGameMode* Mode = GetMode())
	{
		Mode->SaveSoon();
	}
}

bool UBCOnlineSubsystem::DeleteSavedGame(const FString& SaveId)
{
	const FString Path = GetSavePath(SaveId);
	SavedCacheAt = -1000.0;
	IFileManager::Get().Delete(*(Path + TEXT(".old")), false, true, true);
	const bool bOk = IFileManager::Get().Delete(*Path, false, true, true);
	OnChanged.Broadcast();
	return bOk;
}

// ---------------------------------------------------------------- a finished mission played again

bool UBCOnlineSubsystem::StartReplay(FName Mission)
{
	ABCOnlineGameMode* Mode = GetMode();
	int32 Crew = 0;
	if (!Mode || Mission.IsNone() || bParting || !GetReplay(Crew).IsNone())
	{
		return false;
	}
	Mode->Capture();
	if (!Mode->SaveToDisk())
	{
		OnNotice.Broadcast(TEXT("Your game couldn't be saved, so you can't replay anything right now."), true);
		return false;
	}
	SavedCacheAt = -1000.0;
	const FString Id = Mode->GetSave().GameId;
	NextReplay = FString::Printf(TEXT("%s,%d"), *Mission.ToString(), Mode->CountGuests() + 1);
	ReplayHome = Id;
	ReplayDone = NAME_None;
	Error.Reset();
	StartGame(Id, Mode->GetAccess());
	NextReplay.Reset();
	if (!Error.IsEmpty())
	{
		// The file could not be read: everything stays as it is.
		ReplayHome.Reset();
		return false;
	}
	return true;
}

FName UBCOnlineSubsystem::GetReplay(int32& OutCrew) const
{
	OutCrew = 0;
	const ABCOnlineGameMode* Mode = GetMode();
	const FBCSaveSection* Section = Mode ? Mode->GetSave().Sections.Find(BCSave::ReplaySection) : nullptr;
	FString Id;
	FString Count;
	if (!Section || !Section->Text.Split(TEXT(","), &Id, &Count))
	{
		return NAME_None;
	}
	OutCrew = FCString::Atoi(*Count);
	return FName(*Id);
}

void UBCOnlineSubsystem::EndReplay(uint8 Medals, float Seconds)
{
	ABCOnlineGameMode* Mode = GetMode();
	int32 Crew = 0;
	const FName Mission = GetReplay(Crew);
	if (!Mode || Mission.IsNone())
	{
		return;
	}
	if (ReplayHome.IsEmpty() || ReplayHome != Mode->GetSave().GameId)
	{
		// The host has gone, and this machine only took over the copy.
		OnNotice.Broadcast(TEXT("The game itself is on the computer of the friend who started it. Join them again to go on with it."), false);
		Leave();
		return;
	}
	ReplayDone = Seconds > 0.f ? Mission : NAME_None;
	ReplayMedals = Medals;
	ReplaySeconds = Seconds;
	const FString Home = ReplayHome;
	StartGame(Home, Mode->GetAccess());
}

bool UBCOnlineSubsystem::TakeReplayResult(FName& OutMission, uint8& OutMedals, float& OutSeconds)
{
	const ABCOnlineGameMode* Mode = GetMode();
	int32 Crew = 0;
	if (ReplayDone.IsNone() || !Mode || !GetReplay(Crew).IsNone())
	{
		// Also asked while the old world is still running and the copy is only being opened: ReplayHome has to stay.
		return false;
	}
	// Another game than the one the copy was made of: the result belongs to nobody.
	const bool bMine = Mode->GetSave().GameId == ReplayHome;
	OutMission = ReplayDone;
	OutMedals = ReplayMedals;
	OutSeconds = ReplaySeconds;
	ReplayHome.Reset();
	ReplayDone = NAME_None;
	return bMine;
}

// ---------------------------------------------------------------- the interface module

bool UBCOnlineSubsystem::GetUISession(FBCUISession& Out) const
{
	switch (State)
	{
	case EBCOnlineState::Offline: Out.Status = EBCUISessionStatus::Offline; break;
	case EBCOnlineState::Opening: Out.Status = EBCUISessionStatus::Opening; break;
	case EBCOnlineState::Hosting: Out.Status = EBCUISessionStatus::Hosting; break;
	case EBCOnlineState::Connecting: Out.Status = EBCUISessionStatus::Connecting; break;
	case EBCOnlineState::Joined: Out.Status = EBCUISessionStatus::Joined; break;
	case EBCOnlineState::Reconnecting: Out.Status = EBCUISessionStatus::Reconnecting; break;
	case EBCOnlineState::Migrating: Out.Status = EBCUISessionStatus::Migrating; break;
	}
	Out.Code = GetCode();
	Out.Error = Error;
	Out.TimeLeft = Recovery != ERecovery::None ? static_cast<float>(FMath::Max(0.0, UBCOnlineSettings::Get().GiveUpSeconds - (Clock - RecoverySince))) : -1.f;
	Out.bCanInvite = !Out.Code.IsEmpty();
	return true;
}

void UBCOnlineSubsystem::GetUIGames(TArray<FBCUIGameEntry>& Out) const
{
	TArray<FBCSavedGame> Saves;
	GetSavedGames(Saves);
	for (const FBCSavedGame& Save : Saves)
	{
		FBCUIGameEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = FName(*Save.Id);
		Entry.Name = Save.Title;
		Entry.Detail = Save.bCanLoad ? FString::Printf(TEXT("%s. %.1f hours. %s%s"), *Save.Place, Save.HoursPlayed, *FString::Join(Save.Players, TEXT(", ")), Save.bFromAnotherHost ? TEXT(" (taken over)") : TEXT("")) : FString();
		Entry.Players = Save.Players.Num();
		Entry.bSave = true;
	}
	for (const FBCFoundGame& Game : Found)
	{
		if ((Game.Access == EBCJoinAccess::Local || Game.Access == EBCJoinAccess::Invited) && Game.bReady && Game.SessionIndex == INDEX_NONE)
		{
			FBCUIGameEntry& Entry = Out.AddDefaulted_GetRef();
			Entry.Id = FName(*Game.GameId);
			Entry.Name = Game.HostName;
			// Whoever has played in it before is let in without the code.
			Entry.bNeedsCode = Game.Access == EBCJoinAccess::Invited && FindKnownGame(Game.GameId) == nullptr;
			Entry.Detail = Game.Version == BCOnline::GetVersion() ? FString::Printf(TEXT("%d of 6 players"), Game.Players) : FString(TEXT("A different version of the game"));
			Entry.Players = Game.Players;
		}
	}
}

bool UBCOnlineSubsystem::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	const FString Name = Action.ToString();
	const FString Text = Id.IsNone() ? FString() : Id.ToString();
	if (Name == TEXT("online.host"))
	{
		// Amount: -1 alone, 0 invited, 1 friends, 2 local network.
		const EBCJoinAccess Access = static_cast<EBCJoinAccess>(FMath::Clamp(Amount + 1, 0, 3));
		if (Text.IsEmpty() && bOwnGame && GetMode())
		{
			SetAccess(Access);
		}
		else
		{
			StartGame(Text == TEXT("new") ? FString() : Text, Access);
		}
		return true;
	}
	if (Name == TEXT("online.join"))
	{
		if (Text.IsEmpty() && CanRejoin())
		{
			Rejoin();
		}
		else
		{
			Join(Text);
		}
		return true;
	}
	if (Name == TEXT("online.find"))
	{
		// Asked for again and again while the page is open, so the questions keep their pace of one a second.
		NextQuestion = Clock < BrowseUntil ? NextQuestion : 0.0;
		BrowseUntil = Clock + 6.0;
		return true;
	}
	if (Name == TEXT("online.invite"))
	{
		if (!OpenInviteWindow())
		{
			CopyInvite();
		}
		return true;
	}
	if (Name == TEXT("online.leave"))
	{
		Leave();
		return true;
	}
	if (Name == TEXT("online.kick"))
	{
		Kick(Amount, false);
		return true;
	}
	if (Name == TEXT("online.ban"))
	{
		Kick(Amount, true);
		return true;
	}
	if (Name == TEXT("online.mute"))
	{
		SetMuted(Amount, !IsMuted(Amount));
		return true;
	}
	if (Name == TEXT("game.save"))
	{
		SaveGame();
		return true;
	}
	if (Name == TEXT("game.delete"))
	{
		DeleteSavedGame(Text);
		return true;
	}
	return false;
}
