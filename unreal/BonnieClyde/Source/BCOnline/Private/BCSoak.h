#pragma once

#include "CoreMinimal.h"

class UBCOnlineSubsystem;

/**
 * Hands on the keyboard for automatic tests, driven by the command line; see Scripts/net_soak.py and docs/unreal/online.md.
 *   -BCHost[=saveid] -BCAccess=0..3   host          -BCJoin=KDRMP or address   join
 *   -BCBot                            walk about    -BCNet=lag,loss,jitter     spoil what this machine sends
 *   -BCDropAt=60 -BCDropFor=12        line dead     -BCLeaveAt=90              leave politely
 *   -BCCrashAt=90                     end the program without a word           -BCQuitAt=300
 *   -BCOrders=file                   lines added to this file are carried out: console commands, or one of these
 *      drop 12        the line is dead both ways for 12 seconds      find       joins the first game that is open to the home network
 *      wheel          the host sits down in a new car and drives     horn       the host holds the horn of that car for a second
 *      steal          the same with a car of somebody else
 *      wanted 3       the police want the host                       leavecar   the host gets out
 *      arrest         handcuffs, and after a quarter of a minute the cell; only for somebody who is wanted
 *      payfine        the fine is paid, with money for it
 *   -BCJoin=LAN                      the same as the order "find"
 *   -BCVersion=text                  pretends to be another version (BCOnline::GetVersion)
 * Every five seconds a line "BCSOAK {json}" goes to the log.
 */
class FBCSoak
{
public:
	/** Null when the command line asks for nothing. */
	static TSharedPtr<FBCSoak> Create(UBCOnlineSubsystem& Online);

	void Tick(float DeltaSeconds);

private:
	explicit FBCSoak(UBCOnlineSubsystem& InOnline) : Online(InOnline) {}

	void Drive(float DeltaSeconds);
	void ReadOrders();
	void SpoilLine(int32 Lag, int32 Loss, int32 Jitter, bool bDead);
	/** False when it is no order of ours. */
	bool CarryOut(const FString& Order);
	/** A new world: counts it, and listens for what everybody has to hear. */
	void WatchWorld();
	void Report();

	/** We are owned by it. */
	UBCOnlineSubsystem& Online;
	FString JoinTarget;
	FString HostSave;
	FString Orders;
	int32 OrdersDone = 0;
	double NextOrders = 0.0;
	bool bHost = false;
	bool bBot = false;
	bool bStarted = false;
	int32 Access = 3;
	FIntVector Net = FIntVector::ZeroValue;
	float DropAt = -1.f;
	float DropFor = 12.f;
	float LeaveAt = -1.f;
	float CrashAt = -1.f;
	float QuitAt = -1.f;

	double Time = 0.0;
	double NextReport = 5.0;
	double NextTurn = 0.0;
	double NextNet = 0.0;
	FRotator Heading = FRotator::ZeroRotator;
	bool bDropped = false;
	bool bFinding = false;
	double NextFind = 0.0;
	double HornUntil = 0.0;
	TWeakObjectPtr<class APawn> Car;

	/** How many worlds this program has opened: a short break of the line must not add one. */
	TWeakObjectPtr<const class UWorld> LastWorld;
	int32 Worlds = 0;
	/** Horns heard here. Shared with the listener, which may outlive us. */
	TSharedRef<int32> Horns = MakeShared<int32>(0);

	/** Rubber-banding: jumps of our own character that no walking explains. */
	TWeakObjectPtr<class APawn> LastPawn;
	FVector LastLocation = FVector::ZeroVector;
	int32 Jumps = 0;
	double Longest = 0.0;
	float WorstFrame = 0.f;
};
