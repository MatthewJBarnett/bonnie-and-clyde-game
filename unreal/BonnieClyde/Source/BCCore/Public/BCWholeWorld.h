#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerController;
class UStaticMeshComponent;
class UWorld;

/** What is asked of a place before somebody may move there. */
enum class EBCWhole : uint8
{
	/** Somebody comes from far away, or has just come into the game: the whole town round the place, its shaders, its people and cars. */
	Arrive,
	/** A short jump: what stands here is there already, if it is there at all. */
	Near,
	/** In the middle of the game, where somebody walks or drives. Everything that was there must still be there. */
	Here
};

/** What the screen has to do when a town does not get whole by waiting. */
enum class EBCWholeHelp : uint8
{
	None,
	/** From the last save, by itself. Once. */
	LoadAnew,
	/** That did not help either: the first page, with one sentence. */
	FirstPage
};

/**
 * The one place that decides whether the world is whole, for every map: nobody moves in a world that is not, and nobody sees one (docs/unreal/PLAYTEST.md, M23).
 *   ABCCharacter::TickGroundHold asks before it lets go whoever was put somewhere: start, new game, saved game, death, arrest, scene, jump, a guest who joins.
 *   UBCUISubsystem::UpdateCurtain asks in every frame of play (Watch) and shows the picture as long as the answer is no.
 * BCGroundRescue measures the ground for it and puts back whoever falls all the same.
 *
 * What a town is made of is waited for without exception: ground, street, houses with their walls, sky. It is asked for again after eight seconds; after twenty the game loads the town anew
 * from the last save, once, and then goes to the first page (TakeHelp). Never a half town, and never an endless wait. Everything else, such as people, plants, shaders still being made, cars
 * that roll, has its longest time and keeps nobody out. Signs, lamps and bushes are never asked for.
 */
class BCCORE_API FBCWholeWorld
{
public:
	/**
	 * What is missing at this place, in words for the log; empty when nothing is. Waited: seconds since somebody waits for it. Without: whoever stands there.
	 * bPicture: this computer shows the place to its player. Without it only the ground is asked for, as a server does for a guest, who looks at the rest.
	 */
	static FString Ask(const UWorld* World, const FVector& Place, EBCWhole How, double Waited, const AActor* Without, bool bPicture);

	/**
	 * In every frame of play, for the player of this computer. True while the picture has to cover the world: something that was there has gone, or the way ahead is not there yet.
	 * Takes the keys away meanwhile and brakes the car.
	 */
	static bool Watch(APlayerController& Player, bool bPlaying);
	static bool IsCovered();
	/** Whoever plays alone is paused behind the picture. Not for longer than some seconds: should a piece of the map only come while the world moves, it moves again. */
	static bool MayPause();

	/** What is to be done now, given once. */
	static EBCWholeHelp TakeHelp();
	/** How often waiting was not enough since the program was started. For the checks: each of them is a fault. */
	static int32 CountHelp();

	/** Every shell of a house and every sheet of ground and street says that it is there, and that it goes. Only its large, solid parts count. */
	static void AddHouse(AActor& House);
	static void RemoveHouse(AActor& House);
	/** The dome that carries the sky. */
	static void AddSky(UStaticMeshComponent& Dome);
	/** Houses that belong to this town by the data and were never built. Nobody is kept out for them, because loading does not bring them; the log and the check `whole` name them. */
	static void SetNeverBuilt(const UWorld& World, int32 Expected, const TArray<FName>& Names);
	static const TArray<FName>& GetNeverBuilt();

private:
	/** Only what a town is made of. */
	static FString AskHard(const UWorld& World, const FVector& Place, EBCWhole How, const AActor* Without, bool bPicture);
	/** Something is missing. Called at every look as long as it is; counts only the time in which the game really runs. */
	static void Help(const UWorld& World, const FVector& Place);
	static void AskAgain(const UWorld& World, const FVector& Place);
	static bool HasGround(const UWorld& World, const FVector& Place, const AActor* Without);
	/** The name of a house near by that is not drawn or not solid. Empty: all are. */
	static FString FindBrokenHouse(const UWorld& World, const FVector& Place, double Radius);
	/** People without a body and empty cars that still move. */
	static FString FindUnsettled(const UWorld& World, const FVector& Place, double Radius);
	/** The sky or the ground has lost its shaders, which it had: the engine draws grey squares meanwhile. Never in the app, where all shaders are in the package. */
	static bool IsPictureLost();
};
