#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "InputCoreTypes.h"

class ABCMissionRun;
class APawn;
class APlayerController;
class FBCMoveStrip;
class SWidget;
class UWorld;

namespace BCSoundCheck
{
	struct FTake;
}

/**
 * Goes through the small game of Grapevine as a new player would, for the first hour after a build: Scripts/check_next.sh starts it with
 *   -BCCheck=start,title,newgame,intro,opening,scenes,walk,shoot,drive,runover,fences,moves,shop,rob,fear,job2,arrest,cell,shot,hud,save,load,keys
 * Not an automation test: those leave out the opening and the marshal. Every step can begin from any state, so after a crash the script starts the program again with
 * the steps that are left. It writes to Saved/CheckNext: steps.txt ("begin walk", "yes walk: ...", "NO walk: ...", "finished"), and one picture for each step.
 */
class FBCNextCheck
{
public:
	/** Null when the command line does not ask for it. */
	static TSharedPtr<FBCNextCheck> Create();
	~FBCNextCheck();
	/** The player stands on a floor, the camera is above the ground, and the bank is there and solid. Else says what is wrong. After every scene and every talk. */
	static bool StandsWell(const UWorld& World, const APlayerController& Player, FString& OutWhat);
	/** Every frame. False when it is over. */
	bool Tick();

private:
	enum class EResult : uint8 { Going, Yes, No };

	void Write(const FString& Line) const;
	EResult Run(FName Step);
	EResult Title();
	EResult NewGame();
	EResult Opening();
	/** The first scene of a new game, picture by picture: the dark, the title, the faces, the lines, the nod, and how one plays from there. Then a second new game, skipped at once. BCNextCheckLast.cpp */
	EResult Intro();
	/** "The fake deputies" from Opal Reeves to the pay, with the keys, and once more by somebody who shoots first. */
	EResult JobTwo();
	/** Every scene and talk of the jobs of Grapevine, whole, skipped at the start, skipped in the middle and with somebody in it shot before. The town and the sky must never go. BCNextCheckScenes.cpp */
	EResult Scenes();
	/** Where those stood with whom one talks: a job each. */
	FVector SceneSpot[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	/** A gun in the store with customers in it: who raises the hands when, who speaks when, and is the drawer empty at the end. */
	EResult Fear();
	/** Goes up to one after the other and shoots until all of them have had enough. True when it is so. */
	bool ShootThem(ABCMissionRun& Run, const TArray<FName>& Keys);
	/** One more picture of this step. Faces: places in it, 0 to 1, whose light is measured. */
	void Picture(const FString& Name, const TArray<FVector2D>& Faces);
	void OnLooked(int32 Width, int32 Height, const TArray<FColor>& Colours);
	void StopLooking();
	void JudgeLight();
	/** The head is inside the picture and nothing stands before it. Else one more fault. */
	bool SeesFace(const AActor* Person, const TCHAR* Who, const TArray<const AActor*>& People, FVector2D& OutFace);
	EResult Walk();
	EResult Shoot();
	EResult Drive();
	/** Twelve things a body does, six pictures of each: moves.jpg. For the eye; it passes when the pictures are there. */
	EResult Moves();
	/** A car at 15, 40 and 90 km/h into somebody who stands, sits, is in a scene or is only a picture of the crowd. Nobody may stand in a car, or jump faster than a person. */
	EResult RunOver();
	/** Over barbed wire, split rails and a half buried fence with W and Space; not over an iron fence and not over a single post. Nobody may stand in the wire. */
	EResult Fences();
	TArray<TWeakObjectPtr<AActor>> FenceParts;
	void BeginMove(int32 Move);
	void GoOnMove(int32 Move, double Time);
	EResult Shop();
	/** 24 places around bodies, guns, sacks, cars, people, a door and a counter: what is near can be done, and nothing jumps. BCNextCheckReach.cpp */
	EResult Reaching();
	/** The small game has no cell: a saved game from one, arrested, dead, arrested again, dead in handcuffs. Each time free, in Grapevine, without stars, and walking. BCNextCheckJail.cpp */
	EResult NoJail();
	int32 JailCase = 0;
	void MakeReach();
	/** In every step, not only in its own: whoever has the keys and sees the town stands in a whole one. What is not so makes the step a NO. BCNextCheckWhole.cpp */
	void WatchWhole();
	/** Jumps across the town, the graphics changed three times, a drive right through the town and back, and every car in its first second. */
	EResult WholeTown();
	/** The wheel and the pedals of a hurried driver on his way along WholeRoute. False at its end. */
	bool DriveOn();
	FString WholeFaults;
	double WholeBadSince = 0.0;
	double WholeHeldSince = 0.0;
	/** The frame before. */
	double TickedAt = 0.0;
	double WholeLongest = 0.0;
	double WholeFastest = 0.0;
	double WholeWay = 0.0;
	int32 WholeNext = 0;
	TArray<FVector> WholeRoute;
	/** An empty car that has just come into the world: where it stood, and since when (0: looked at). */
	struct FNewCar
	{
		TWeakObjectPtr<APawn> Car;
		FVector At = FVector::ZeroVector;
		double Since = 0.0;
	};
	TArray<FNewCar> NewCars;
	/** The gun points at the clerk of the store, and nothing else is pressed: money is in the bag. */
	EResult Rob();
	/** Somebody in the street: gun, hands up, E, money. */
	EResult Mug();
	/** A car whose driver sits in it: one press of E. */
	EResult Jack();
	APawn* FindStranger(double Radius) const;
	/** With bWait nobody is sent for and nothing is paid: hands up, the whole sentence, and in the street again within three minutes. */
	EResult Arrest(bool bWait);
	/** What the instruments really paint: on foot, with a gun, in a car, after a scene that forgot to give the screen back, after death. After the cell: see Arrest. */
	EResult Screen();
	/** Everything that must stand on the screen is there. Else says what is missing. bGun: with rounds; bCar: with the dial. */
	bool HudShows(bool bGun, bool bCar, FString& OutMissing) const;
	/** Shot down beside the police: the cell, where one can walk and no page opens by itself; the page fetched by hand, which Esc closes for good; and the street within a minute. Nothing is paid and nothing chosen. */
	EResult Shot();
	/** Before twelve front doors of Main Street, once around at each: a list of everything within three metres with its button. Every calm person and every front door has one. */
	EResult Street();
	/** One conversation of each kind from E to the end: a resident, a passer-by, the marshal, the partner, the first talk and a question of a job. BCNextCheckTalk.cpp */
	EResult Talk();
	APawn* FindSpeaker() const;
	/** Those of the town who stand in its street by day and are not there. Empty when everybody is. */
	FString MissingNamed() const;
	void NextTalk();
	void TalkFault(const FString& What);
	/** One more line in talk.txt. */
	void Tell(const FString& Line) const;
	/** Six recordings of what comes out of the game, measured: a voice, a car from inside and passing by, a shot, the street, a cafe. Needs a program with sound. BCNextCheckSound.cpp */
	EResult Sound();
	void SoundTalk();
	void SoundCar();
	void SoundPass();
	void SoundShot();
	void SoundStreet();
	void SoundCafe();
	void SoundAfter();
	void SoundCrash();
	void Judge(const BCSoundCheck::FTake& Take);
	/** One more line in sound.txt. */
	void Hear(const FString& Line, bool bGood);
	void Record();
	void StopRecord();
	/** Seconds since the recording began. */
	double Tape() const;
	void NextSound();
	/** Ten people in the street and one event after the other: how many voices are really played, of how many people, how soon, and nothing twice. heard.txt. Needs a program with sound. */
	EResult HeardVoices();
	double FindRoad(FVector& OutStart, FVector& OutWay) const;
	EResult Save();
	EResult Load();
	/** twice: a new game, and another. leave: by the menu to the first page and back into the saved game. die: five times in a row. job: saved and loaded in the middle of the job of this map. caught: arrested in it, the whole sentence, and the job goes on. After each the page READY. BCNextCheckReturn.cpp */
	EResult Return(FName Step);
	bool OpenNewest();
	/** A key that does nothing says why, and nothing takes a key away for good. The last step: it ends in handcuffs. */
	EResult Keys();
	/** The newest message on the screen has these words in it. */
	bool WasTold(const TCHAR* Words) const;

	/** Every step begins the same way: whole, in the street before the store, ten in the morning, dry, no stars, no job, and nobody near who is dead, afraid or hostile. True when it is so. */
	bool Clean();
	/** Takes away the dead, the frightened, whoever fights and the wrecks. How many there were. */
	int32 Sweep() const;
	/** The picture of the moment that matters, once in a step. Without one the end of the step is the picture. */
	void Moment();
	/** A way of this length without a wall and with ground at its end. */
	bool FindWay(double Length, FVector& OutWay) const;
	/** Somebody ordinary, so far ahead of the player on a free way. */
	APawn* MakeStranger(double Ahead) const;
	/** Where the body is: the capsule may stay behind when somebody flies. */
	static FVector BodyOf(const APawn& Person);
	/** A running game with a person in it, no page open and no scene. Starts one where there is none. */
	bool IsReady();
	static double LimitOf(FName Step);
	UWorld* World() const;
	APlayerController* Player() const;
	APawn* Me() const;
	bool InScene(FName* OutMission = nullptr) const;
	void Key(const FKey& Which, bool bDown);
	void AllUp();
	void LookAt(const FVector& Target) const;
	void Put(const FVector& Feet, const FVector& Look) const;
	void Next();
	/** Seconds in this part of the step. Real ones: a page stops the clock of the game. */
	double T() const;
	/** The button of the page on top with these words in it, pressed with the focus and Enter. */
	bool PressButton(const TCHAR* Words) const;

	TArray<FName> Steps;
	int32 At = 0;
	int32 Part = 0;
	double StepSince = 0.0;
	double PartSince = 0.0;
	double CloseAt = 0.0;
	double AskedAt = -1000.0;
	double NextSkip = 0.0;
	bool bBegun = false;
	bool bReady = false;
	bool bClean = false;
	bool bPictured = false;
	int32 CleanPart = 0;
	double CleanSince = 0.0;
	/** What could not be cleared away. It goes before the words of the step. */
	FString Dirt;
	FString Note;
	TArray<FKey> Held;
	FVector From = FVector::ZeroVector;
	FTransform RunFrom = FTransform::Identity;
	FVector RunWay = FVector::ForwardVector;
	FVector RunSpot = FVector::ZeroVector;
	FVector RunHitAt = FVector::ZeroVector;
	bool bRunHit = false;
	bool bRunInside = false;
	/** When they were hit, and when they lay still or stood again. Seconds of this part. */
	double RunHitWhen = 0.0;
	double RunStill = -1.0;
	/** From where they were hit to where they lie, cm. */
	double RunRest = 0.0;
	FString RunFaults;
	/** For each speed: how many who stood there were tried, and how many were run over. */
	int32 RunTried[3] = {};
	/** Of the crowd, and who ran away: how many were tried and hit. */
	int32 RunOthers[2] = {};
	int32 RunOthersHit[2] = {};
	int32 RunOverOf[3] = {};
	/** World seconds when the car set off, and how far off the car was when they noticed it, cm. */
	double RunBegan = 0.0;
	double RunNoticedAt = -1.0;
	double RunCame = 0.0;
	int32 Count = 0;
	/** Steps of the wheel on the page that is open, or -1 before it is. */
	int32 Wheeled = -1;
	/** Step reach: what lies there, and what one can do with it. */
	struct FReachThing
	{
		TWeakObjectPtr<AActor> Actor;
		uint32 Fixture = 0;
		FName Action;
		bool bBody = false;
	};
	TArray<FReachThing> Reach;
	int32 ReachKind = 0;
	int32 ReachPlace = 0;
	int32 ReachTried = 0;
	int32 ReachWrong = 0;
	FString ReachFirst;
	FString ReachFaults;
	/** Step street. */
	TArray<uint32> Doors;
	TSet<FString> SeenThings;
	int64 Before = 0;
	TWeakObjectPtr<APawn> Car;
	TSharedPtr<FBCMoveStrip> Strip;
	TWeakObjectPtr<APawn> Clerk;
	/** Who has been held up already in this step. */
	TArray<TWeakObjectPtr<APawn>> Asked;
	/** Steps keys: something to hold E at. */
	TWeakObjectPtr<AActor> Thing;
	TWeakObjectPtr<const UWorld> OldWorld;
	/** Measured on the way, for docs/unreal/tuning.md: seconds, centimetres, degrees. */
	double Measured[4] = { 0.0, 0.0, 0.0, 0.0 };
	FRotator Sight = FRotator::ZeroRotator;
	/** Step runover: falls that had come to rest before this one. */
	int32 RunFalls = 0;
	/** Step intro: when the title was on the screen, and how long skipping took. Seconds. */
	double TitleFrom = -1.0;
	double TitleTo = -1.0;
	double SkipTook = -1.0;
	/** Since when the page of the characters is open; 0 when it is not. */
	double CastSince = 0.0;
	/** The world in which the page of the characters was seen already. */
	TWeakObjectPtr<UWorld> CastWorld;
	/** Step talk. */
	int32 TalkKind = 0;
	int32 TalkTimes = 0;
	int32 TalkSkips = 0;
	double TalkSince = 0.0;
	FString TalkLine;
	FString TalkFaults;
	TWeakObjectPtr<APawn> Talker;
	/** Those who had no talk to offer, like somebody who sells. */
	TArray<TWeakObjectPtr<APawn>> TalkTried;
	/** Step sound. */
	int32 SoundPart = 0;
	int32 SoundLines = 0;
	bool bSoundOn = false;
	bool bSoundVoiced = false;
	double SoundBegan = 0.0;
	double SoundLength = 0.0;
	/** Moments of the recording, in its seconds. */
	double SoundMark[3] = { -1.0, -1.0, -1.0 };
	FName SoundBy;
	/** The kind of voice of the passer-by who calls out before and after a ride. */
	FName SoundVoice;
	TArray<TWeakObjectPtr<APawn>> SoundCars;
	/** When the car met the wall at each speed, what was heard then, and the wall. */
	double CrashMark[4] = { -1.0, -1.0, -1.0, -1.0 };
	int32 CrashHeard[4] = { 0, 0, 0, 0 };
	float CrashTold[4] = { 0.f, 0.f, 0.f, 0.f };
	int32 CrashesBefore = 0;
	TWeakObjectPtr<AActor> CrashWall;
	FString SoundFile;
	FString SoundFaults;
	/** Step heard: which event, and the world time at which it happened. */
	int32 HeardPart = 0;
	double HeardFrom = 0.0;
	FString HeardFaults;
	/** Music and trains that were heard, and how loud at most. */
	TMap<FString, float> SoundNames;
	/** Step intro. */
	FDelegateHandle Looked;
	FString LookedFile;
	TArray<FVector2D> LookedFaces;
	TArray<double> LookedLight;
	/** Step job2. */
	int32 JobStage = INDEX_NONE;
	int32 JobTries = 0;
	double JobSince = 0.0;
	double JobMoved = 0.0;
	bool bJobPassed = false;
	/** Step fear, one for each person of Asked: when they took fright, and what they said last. */
	TArray<double> FearAt;
	TArray<FString> FearLines;
	/** The money in the saved game, to know it again. */
	int64 SavedMoney = 0;
};

#endif
