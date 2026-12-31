#pragma once

#include "CoreMinimal.h"
#include "BCMood.h"
#include "Math/RandomStream.h"

class AActor;

/**
 * Hands and body of somebody who speaks or listens, for players, partners and townspeople alike: a few gestures at the beginnings of the sentences,
 * chosen by mood and stress (faces.json), never one that somebody near is making. Each machine does it by itself; nothing is sent. Costs nothing in silence.
 */
class BCCORE_API FBCTalk
{
public:
	/** A new line. The same one again within a second only corrects its length. An empty line is talk without words. */
	void Say(const FString& Line, const FBCSaid& InSaid, float Seconds, uint32 Seed);
	/** Somebody else speaks: now and then a nod. */
	void Listen(float Seconds, uint32 Seed);
	void Stop();
	/**
	 * What begins now, or null. bFree: the hands are empty and have nothing else to do; else nothing begins. Close to a door, a counter or somebody only the head moves.
	 * OutSeconds: how long it goes on.
	 */
	const FBCGesture* Tick(const AActor& Me, float DeltaSeconds, bool bFree, float& OutSeconds);
	bool IsActive() const { return Clock < End; }

private:
	const FBCGesture* Choose(const AActor& Me, bool bHands, bool bFirst);

	FBCSaid Said;
	/** Where sentences begin, seconds. */
	TArray<float> Beats;
	int32 Next = 0;
	float Clock = 0.f;
	float End = 0.f;
	float BusyUntil = 0.f;
	uint32 Words = 0;
	bool bListens = false;
	FName Last;
	FRandomStream Chance;
};
