#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "InputCoreTypes.h"

class ABCMissionRun;
class ABCPlayerState;
class APawn;
class APlayerController;
class UWorld;

/**
 * Two games on one computer, as two friends: Scripts/check_two.sh starts them with -BCPair=host and -BCPair=guest. Do both see the same?
 * Each writes what it sees ten times a second to Saved/CheckTwo/host.txt and guest.txt ("friend=120.0 44.1 96.0"). The host leads: it gives the guest one order after the
 * other in its own file, compares the two files and writes steps.txt ("begin see", "yes see: ...", "NO see: ...", "finished"). Both take a picture of each step.
 */
class FBCPairCheck
{
public:
	/** Null when the command line does not ask for it. */
	static TSharedPtr<FBCPairCheck> Create();
	/** Every frame. False when it is over. */
	bool Tick();

private:
	enum class EResult : uint8 { Going, Yes, No };

	// ---- both
	UWorld* World() const;
	APlayerController* Player() const;
	APawn* Me() const;
	/** The other one, on this machine. */
	ABCPlayerState* FriendState() const;
	APawn* Friend() const;
	void Key(const FKey& Which, bool bDown);
	void AllUp();
	void LookAt(const FVector& Target) const;
	/** Pages that nobody asked for are closed: a person who plays would do the same. */
	void ClosePages() const;
	/** Names of all meshes this person wears on this machine. */
	static FString ClothesOf(const APawn* Person);
	static FVector HipsOf(const APawn& Person);
	/** Lies on the ground: the hips are low. */
	bool IsLow(const APawn& Person) const;
	APawn* FindPersonAt(const FVector& Where, double Radius) const;
	void Picture(const FString& Name) const;
	/** What this machine sees, for the other one. */
	void Tell();
	void Hear();
	FString Heard(const TCHAR* What) const;
	FVector HeardPlace(const TCHAR* What) const;
	double HeardNumber(const TCHAR* What) const;
	double T() const;

	// ---- guest
	void Obey();
	void DoOrder();

	// ---- host
	void Lead();
	void Write(const FString& Line) const;
	EResult Run();
	EResult Join();
	EResult See();
	EResult Time();
	EResult Shot();
	EResult Ride();
	EResult Bank();
	EResult Arrest();
	EResult Again();
	/** Both whole, on foot, without stars, side by side in the street before the store, and nobody near who is afraid or fights. */
	bool Clean();
	void Order(const FString& Words);
	/** The guest has done the newest order. */
	bool IsDone() const;
	void Next();
	void Put(APawn* Person, const FVector& Feet, const FVector& Look) const;
	void PutBoth(const FVector& Feet, const FVector& Look, double Apart) const;
	static double LimitOf(FName Step);

	bool bGuest = false;
	TMap<FString, FString> Seen;
	TArray<FKey> Held;
	double NextTell = 0.0;
	double HeardAt = 0.0;
	/** The counter of the other file: does the other game still run? */
	FString Pulse;
	int32 Beat = 0;
	TWeakObjectPtr<APawn> Target;
	double PartSince = 0.0;
	int32 Part = 0;

	// ---- guest
	int32 OrderHeard = 0;
	int32 OrderDone = 0;
	TArray<FString> Words;
	double OrderSince = 0.0;
	double JoinAsked = -1000.0;
	int32 JoinTries = 0;
	int32 Shots = 0;
	/** Corrections a second while walking about, and the ping, ms. */
	double Measured = -1.0;

	// ---- host
	TArray<FName> Steps;
	int32 At = 0;
	bool bBegun = false;
	bool bClean = false;
	int32 CleanPart = 0;
	double StepSince = 0.0;
	double CleanSince = 0.0;
	double CloseAt = 0.0;
	double StartAsked = -1000.0;
	int32 OrderGiven = 0;
	FString OrderText;
	FString Note;
	FString Doubt;
	FVector From = FVector::ZeroVector;
	FVector FriendFrom = FVector::ZeroVector;
	double Most = 0.0;
	double Best = 0.0;
	double Took = 0.0;
	int64 MineBefore = 0;
	int64 TheirsBefore = 0;
	int32 Stage = INDEX_NONE;
	double StageSince = 0.0;
	int32 StagesAgreed = 0;
	int32 StagePart = 0;
	TWeakObjectPtr<APawn> Car;
	FName CastBefore;
};

#endif
