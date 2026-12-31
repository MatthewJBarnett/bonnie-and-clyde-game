#pragma once

#include "BCLipSync.h"
#include "BCMood.h"
#include "BCTalk.h"
#include "BCNPCActs.h"
#include "BCNPCAnimInstance.h"
#include "Interfaces/BCAIInterface.h"

class ABCNPCCharacter;
class IBCVehicleInterface;
class UPointLightComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** What somebody looks at, and how much it concerns them. */
enum class EBCNPCGlance : uint8
{
	None,
	/** Straight ahead, or somewhere into the street. */
	Wander,
	/** A person who passes or stands near. */
	Person,
	/** Whoever speaks to them or beside them. */
	Voice,
	/** A bang, a horn, somebody who knocked into them. */
	Alarm
};

/**
 * The small things that make a townsperson look alive: where the eyes go, blinking, the mouth, ways to stand and wait, a start at a bang.
 * Every machine works them out by itself from what is known everywhere; nothing of it is sent. Only for people close enough to be seen.
 */
struct FBCNPCLife
{
	void Begin(const ABCNPCCharacter& Me, float Age);
	/** Near: the camera is close enough for bent backs and looks. Face: close enough for lids and lips. */
	/** The parts that are on, for measuring: bc.AI.LifeParts. */
	enum EPart : int32 { Feet = 1, Looks = 2, Faces = 4, Things = 8, Gestures = 16 };
	static bool Has(EPart Part);
	void Tick(ABCNPCCharacter& Me, UBCNPCAnimInstance& Anim, float DeltaSeconds, bool bNear, bool bFace);

	/** Something worth a look. Of two things the greater wins. */
	void Notice(const ABCNPCCharacter& Me, EBCNPCGlance Why, AActor* Whom, const FVector& Where, float Seconds, float Start);
	/** The clip in which this person waits now, best first in the list of BCNPCLife.cpp; none for the plain one. */
	FName ChooseWait(const ABCNPCCharacter& Me, const TMap<FName, TObjectPtr<UAnimSequence>>& Clips);
	/** At the counter: some minutes over the book, and then not. By the clock of the server. */
	bool Writes(const ABCNPCCharacter& Me) const;

	/** The clip of what they do on this spot, sitting or standing: what they have been told to show, or what age, look, hour and season make of them. None: the plain one. */
	FName ChooseAct(const ABCNPCCharacter& Me, bool bSits);
	/** A short movement of the arms over whatever else they do: a finger to the hat, sweat off the brow, a nod while somebody else speaks. */
	FName GetGesture(const ABCNPCCharacter& Me) const;

	/** What the driver of a wagon does with the reins now: off with a flick, slower with a pull. */
	FName ChooseRein(const IBCVehicleInterface& Wagon, double Now);
	float TeamSpeed = 0.f;
	double TeamAsked = 0.0;
	double FlickUntil = 0.0;
	double PullUntil = 0.0;

	/** What fear looks like, none two alike: what to play instead of Base, which is what they did before while they have not understood yet. */
	FName ChooseFear(const ABCNPCCharacter& Me, const TMap<FName, TObjectPtr<UAnimSequence>>& Clips, FName Calm, float& Rate, bool& bLoop, float& Blend);
	/** The hands of somebody who gives up, also while walking. */
	FName GetFearHands() const { return FearHands; }
	/** What lasted before: getting up from the floor takes longer than letting the arms down. */
	bool bWasAfraid = false;
	FName FearHands = TEXT("hands_up");
	FName LastCalm;
	EBCAIBehavior FearOf = EBCAIBehavior::Idle;
	double FearSince = -100.0;
	bool bToFloor = false;
	/** They have just come from a chair with their hands up: that was the start. */
	void AfterSeat();
	/** The roof of the car they sit in. */
	void FindRoof(ABCNPCCharacter& Me, FBCNPCMotion& Motion);
	TWeakObjectPtr<const AActor> RoofOf;
	float Roof = 0.f;

	FBCNPCProp Prop;
	FBCLipSync Mouth;
	/** Of the line they are saying. */
	FBCSaid Saying;
	/** Hands and body beside the words. */
	FBCTalk Hands;
	double AmusedUntil = -1.0;
	double HurtUntil = -1.0;
	FBCNPCHabit Habit;
	/** 0 to 1, from twenty to eighty years. */
	float Old = 0.35f;

private:
	void Look(ABCNPCCharacter& Me, FBCNPCMotion& Motion, float DeltaSeconds);
	void Feel(ABCNPCCharacter& Me, FBCNPCMotion& Motion, float DeltaSeconds, bool bNear);
	void Face(ABCNPCCharacter& Me, float DeltaSeconds);
	/** Of all that moves them now, what shows. */
	EBCMood ChooseMood(const ABCNPCCharacter& Me, float DeltaSeconds);
	EBCMood Mood = EBCMood::Calm;
	float NextAimCheck = 0.f;
	bool bAimedAt = false;
	/** Out of sight of the camera the mouth is shut and the eyes are open. */
	void RestFace();

	uint32 Seed = 1;
	int32 Draws = 0;
	float Random();
	float Between(float Low, float High) { return FMath::Lerp(Low, High, Random()); }

	EBCNPCGlance Glance = EBCNPCGlance::None;
	TWeakObjectPtr<AActor> LookActor;
	FVector LookPlace = FVector::ZeroVector;
	FVector2D WanderAt = FVector2D::ZeroVector;
	double LookUntil = 0.0;
	/** A little later than it happens: nobody turns round at once. */
	double LookFrom = 0.0;
	double NextThought = 0.0;
	bool bInTalk = false;
	double NextKnock = 0.0;

	float StartWaits = -1.f;
	float StartStrength = 0.f;
	double LastStart = -100.0;

	FVector2D Dart = FVector2D::ZeroVector;
	float NextDart = 0.f;
	float NextBlink = 1.f;
	float BlinkTime = -1.f;

	float LastYaw = 0.f;
	float LastSpeed = 0.f;
	float YawRate = 0.f;
	float Push = 0.f;
	bool bKnown = false;
	float NextFeet = 0.f;
	float Ground[2] = { 0.f, 0.f };
	/** Where each foot was when the ground was last asked, and until when the answer counts while it stays there. */
	FVector GroundAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	double GroundUntil = 0.0;
	/** To the camera, cm. */
	double FromCamera = 0.0;
	/** Since the face was last worked out. */
	float FaceWaits = 0.f;
	float FacePause() const;

	/** Cigarette and match, while one is smoked close to the camera. */
	void Smoke(ABCNPCCharacter& Me, bool bSeen);
	void PutCigarette(ABCNPCCharacter& Me, bool bMouth);
	bool bSmoker = false;
	/** What the place makes of a word: a line where there is room, a table to play at, a wheel to kneel at. Looked at anew after some minutes. */
	FName FitToPlace(const ABCNPCCharacter& Me, FName Word);
	FName FitWord;
	FName Fitted;
	double FitUntil = 0.0;
	float Years = 40.f;
	/** Summer and the hot hours. Asked for twice a minute. */
	void FeelWeather(const ABCNPCCharacter& Me);
	bool bHot = false;
	float Hour = 12.f;
	double NextWeather = 0.0;
	FName Gesture;
	double GestureFrom = -100.0;
	double GestureUntil = -100.0;
	double NextGesture = 0.0;
	void Gesticulate(const ABCNPCCharacter& Me, FName Clip, float Seconds);
	/** Turns of a conversation without words that anybody hears. */
	void Converse(ABCNPCCharacter& Me);
	double NextTurn = 0.0;
	double LitAt = -100.0;
	int32 HeldIn = 0;
	TWeakObjectPtr<UStaticMeshComponent> Cigarette;
	TWeakObjectPtr<UPointLightComponent> Match;

	FName Wait;
	double WaitUntil = 0.0;

	/** The mesh with the expressions, and what it was last told. */
	TWeakObjectPtr<USkeletalMeshComponent> FaceMesh;
	bool bFaceSought = false;
	float Told[9] = {};
	float Shown[9] = {};
};
