#include "BCOnlineLink.h"

#include "Async/Async.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCOnlineGameMode.h"
#include "BCOnlineSettings.h"
#include "BCOnlineSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Fits into one packet, so that a lost packet costs one chunk. */
	constexpr int32 ChunkBytes = 800;
	/** Unconfirmed chunks. Far below the engine's limit of unconfirmed reliable messages. */
	constexpr int32 Window = 12;
}

ABCOnlineLink::ABCOnlineLink()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(1.f);
	NetPriority = 1.f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABCOnlineLink::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(HasAuthority());
	if (!HasAuthority())
	{
		if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
		{
			Online->SetLink(this);
		}
	}
}

void ABCOnlineLink::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (!HasAuthority())
	{
		if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
		{
			Online->ClearLink(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- the copy of the world

void ABCOnlineLink::SendSave(const FBCWorldSave& Now, bool bTalk)
{
	if (!HasAuthority() || IsSendingSave())
	{
		return;
	}
	FBCWorldSave Patch;
	if (!BCSave::MakePatch(Now, GuestHas, Patch, GuestWillHave, bTalk))
	{
		return;
	}
	Packing = Async(EAsyncExecution::ThreadPool, [Patch = MoveTemp(Patch)]()
	{
		TArray<uint8> Packed;
		if (!BCSave::Pack(Patch, Packed))
		{
			Packed.Reset();
		}
		return Packed;
	});
}

void ABCOnlineLink::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Packing.IsValid() && Packing.IsReady())
	{
		Outgoing = Packing.Get();
		Packing.Reset();
		if (Outgoing.Num() > 0)
		{
			++OutgoingId;
			NextChunk = 0;
			AckedChunk = 0;
			Allowance = 0.0;
			ClientSaveStart(OutgoingId, Outgoing.Num());
		}
	}
	if (Outgoing.IsEmpty())
	{
		return;
	}
	const int32 Rate = FMath::Max(1000, UBCOnlineSettings::Get().SnapshotBytesPerSecond) * (bHurry ? 10 : 1);
	Allowance = FMath::Min(Allowance + Rate * static_cast<double>(DeltaSeconds), static_cast<double>(ChunkBytes * Window));
	const int32 NumChunks = FMath::DivideAndRoundUp(Outgoing.Num(), ChunkBytes);
	while (NextChunk < NumChunks && NextChunk - AckedChunk < Window && Allowance >= ChunkBytes)
	{
		const int32 Start = NextChunk * ChunkBytes;
		const TArray<uint8> Bytes(Outgoing.GetData() + Start, FMath::Min(ChunkBytes, Outgoing.Num() - Start));
		ClientSaveChunk(OutgoingId, NextChunk, Bytes);
		++NextChunk;
		Allowance -= ChunkBytes;
	}
}

void ABCOnlineLink::ClientSaveStart_Implementation(int32 Id, int32 TotalBytes)
{
	Incoming.Reset();
	IncomingId = Id;
	IncomingChunk = 0;
	IncomingBytes = TotalBytes > 0 && TotalBytes <= BCSave::MaxBytes ? TotalBytes : 0;
}

void ABCOnlineLink::ClientSaveChunk_Implementation(int32 Id, int32 Index, const TArray<uint8>& Bytes)
{
	if (Id != IncomingId || Index != IncomingChunk || IncomingBytes == 0 || Incoming.Num() + Bytes.Num() > IncomingBytes)
	{
		return;
	}
	Incoming.Append(Bytes);
	++IncomingChunk;
	if (Incoming.Num() < IncomingBytes)
	{
		if (IncomingChunk % 4 == 0)
		{
			ServerSaveReceived(Id, IncomingChunk);
		}
		return;
	}
	FBCWorldSave Patch;
	UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this);
	const bool bOk = Online && BCSave::Unpack(Incoming, Patch) == EBCSaveResult::Ok;
	if (bOk)
	{
		Online->ReceiveCrewCopy(MoveTemp(Patch));
	}
	Incoming.Empty();
	IncomingBytes = 0;
	ServerSaveReceived(Id, bOk ? IncomingChunk : INDEX_NONE);
}

void ABCOnlineLink::ServerSaveReceived_Implementation(int32 Id, int32 Next)
{
	if (Id != OutgoingId || Outgoing.IsEmpty())
	{
		return;
	}
	if (Next == INDEX_NONE)
	{
		// Something is wrong with what the guest has: start again from nothing, at the next turn.
		GuestHas.Reset();
		Outgoing.Empty();
		return;
	}
	AckedChunk = FMath::Clamp(Next, AckedChunk, NextChunk);
	if (AckedChunk >= FMath::DivideAndRoundUp(Outgoing.Num(), ChunkBytes))
	{
		GuestHas = GuestWillHave;
		Outgoing.Empty();
	}
}

// ---------------------------------------------------------------- messages

void ABCOnlineLink::ClientTicket_Implementation(const FBCTicket& Ticket)
{
	if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
	{
		Online->ReceiveTicket(Ticket);
	}
}

void ABCOnlineLink::ClientFarewell_Implementation(EBCFarewell Kind, const FString& Reason)
{
	if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
	{
		Online->ReceiveFarewell(Kind, Reason.Left(200));
	}
}

void ABCOnlineLink::ClientNotice_Implementation(const FString& Text, bool bBad)
{
	if (UBCOnlineSubsystem* Online = UBCOnlineSubsystem::Get(this))
	{
		Online->OnNotice.Broadcast(Text.Left(200), bBad);
	}
}

void ABCOnlineLink::ServerChooseCast_Implementation(FName CastId)
{
	const UWorld* World = GetWorld();
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (!World || !Player || World->GetTimeSeconds() - LastCastRequest < 0.5)
	{
		return;
	}
	LastCastRequest = World->GetTimeSeconds();
	if (ABCOnlineGameMode* Mode = World->GetAuthGameMode<ABCOnlineGameMode>())
	{
		FString Problem;
		if (!Mode->ChangeCast(Player, CastId, Problem))
		{
			ClientNotice(Problem, true);
		}
	}
}

void ABCOnlineLink::ServerGoToFriend_Implementation(int32 PlayerId)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() - LastCastRequest < 0.5)
	{
		return;
	}
	LastCastRequest = World->GetTimeSeconds();
	ABCOnlineGameMode* Mode = World->GetAuthGameMode<ABCOnlineGameMode>();
	FString Problem;
	if (Mode && !Mode->GoToFriend(Cast<APlayerController>(GetOwner()), PlayerId, Problem))
	{
		ClientNotice(Problem, true);
	}
}

void ABCOnlineLink::ServerSetTalking_Implementation(bool bNewTalking)
{
	bTalking = bNewTalking;
}

void ABCOnlineLink::ServerHasChosen_Implementation()
{
	bChoosing = false;
}

void ABCOnlineLink::ServerGoodbye_Implementation()
{
	const UWorld* World = GetWorld();
	if (ABCOnlineGameMode* Mode = World ? World->GetAuthGameMode<ABCOnlineGameMode>() : nullptr)
	{
		Mode->PlayerLeaves(Cast<APlayerController>(GetOwner()));
	}
}
