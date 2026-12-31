#pragma once

#include "Async/Future.h"
#include "BCOnlineTypes.h"
#include "GameFramework/Actor.h"
#include "BCOnlineLink.generated.h"

/**
 * Private line between the server and one guest: the ticket for coming back, the copy of the world, requests, goodbyes.
 * Exists on the server and on the machine of its owner only.
 */
UCLASS(NotPlaceable)
class BCONLINE_API ABCOnlineLink : public AActor
{
	GENERATED_BODY()

public:
	ABCOnlineLink();

	// ---- Server
	/** Sends what changed since the last copy that arrived, unless one is still on its way. */
	void SendSave(const FBCWorldSave& Now, bool bTalk = true);
	bool IsSendingSave() const { return Outgoing.Num() > 0 || Packing.IsValid(); }
	/** At least one whole copy has arrived there. */
	bool HasCopy() const { return GuestHas.Num() > 0; }
	/** For the last copy before the host leaves: as fast as the line allows. */
	void SetHurry(bool bInHurry) { bHurry = bInHurry; }
	bool WantsToTalk() const { return bTalking; }
	bool IsChoosing() const { return bChoosing; }

	UFUNCTION(Client, Reliable) void ClientTicket(const FBCTicket& Ticket);
	UFUNCTION(Client, Reliable) void ClientFarewell(EBCFarewell Kind, const FString& Reason);
	UFUNCTION(Client, Reliable) void ClientNotice(const FString& Text, bool bBad);

	// ---- Guest
	UFUNCTION(Server, Reliable) void ServerChooseCast(FName CastId);
	UFUNCTION(Server, Reliable) void ServerGoToFriend(int32 PlayerId);
	UFUNCTION(Server, Reliable) void ServerSetTalking(bool bNewTalking);
	/** The page of the characters is closed, or was not needed. Said once after joining. */
	UFUNCTION(Server, Reliable) void ServerHasChosen();
	/** The player leaves on purpose: no place is kept. */
	UFUNCTION(Server, Reliable) void ServerGoodbye();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION(Client, Reliable) void ClientSaveStart(int32 Id, int32 TotalBytes);
	UFUNCTION(Client, Reliable) void ClientSaveChunk(int32 Id, int32 Index, const TArray<uint8>& Bytes);
	/** The guest has everything before chunk Next. After the last one Next is the number of chunks, or -1 when the copy could not be read. */
	UFUNCTION(Server, Reliable) void ServerSaveReceived(int32 Id, int32 Next);

	// Server
	/** Compressed on another thread: half a megabyte of text takes some milliseconds. */
	TFuture<TArray<uint8>> Packing;
	TArray<uint8> Outgoing;
	TMap<FName, uint32> GuestHas;
	TMap<FName, uint32> GuestWillHave;
	int32 OutgoingId = 0;
	int32 NextChunk = 0;
	int32 AckedChunk = 0;
	double Allowance = 0.0;
	bool bHurry = false;
	bool bTalking = false;
	bool bChoosing = true;
	double LastCastRequest = -10.0;

	// Guest
	TArray<uint8> Incoming;
	int32 IncomingId = 0;
	int32 IncomingBytes = 0;
	int32 IncomingChunk = 0;
};
