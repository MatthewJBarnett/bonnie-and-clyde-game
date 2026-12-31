#pragma once

#include "BCOnlineTypes.h"
#include "HAL/CriticalSection.h"
#include "HAL/Runnable.h"
#include "HAL/ThreadSafeBool.h"

class FInternetAddr;
class FRunnableThread;
class FSocket;

/**
 * Finds games by code on the local network and at known addresses, and answers such questions.
 * It has its own thread, so that a new host can say "I am taking over, wait for me" while the game thread is busy loading the world.
 */
class FBCLanBeacon : public FRunnable
{
public:
	FBCLanBeacon();
	virtual ~FBCLanBeacon() override;

	/** What to answer. Port 0 while the world is loading. */
	void Host(const FBCFoundGame& Game, int32 GamePort, const FString& Secret);
	void StopHosting();

	/** Asks once: everybody on the network and each of the addresses (IP without port). Empty code: all games that are open to the network. */
	void Ask(const FString& Code, const TArray<FString>& Addresses, const FString& Secret);
	/** The last three questions could not leave this computer: no network, or the system does not allow it. */
	bool IsBlocked();
	/** Addresses of this computer that others at home can type, the most likely one first. */
	static void GetOwnAddresses(TArray<FString>& Out);
	/** Answers since the last call. */
	void Collect(TArray<FBCFoundGame>& Out);

	// FRunnable
	virtual uint32 Run() override;
	virtual void Stop() override;

private:
	bool OpenAnswerSocket();
	void Read(FSocket* Socket);
	void Answer(const FString& Text, const FInternetAddr& From);
	void Learn(const FString& Text, const FInternetAddr& From);

	FRunnableThread* Thread = nullptr;
	FThreadSafeBool bStop = false;

	/** Guards everything below. */
	FCriticalSection Lock;
	FSocket* AskSocket = nullptr;
	FSocket* AnswerSocket = nullptr;
	bool bHosting = false;
	FBCFoundGame Hosted;
	int32 HostedPort = 0;
	FString HostedSecret;
	FString Nonce;
	FString AskSecret;
	TArray<FBCFoundGame> Answers;
	double BudgetTime = 0.0;
	int32 Budget = 0;
	int32 Failures = 0;
};
