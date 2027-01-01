#include "BCNPCLife.h"

#include "Animation/AnimSequence.h"
#include "BCAITypes.h"
#include "BCGameFramework.h"
#include "BCCarRoofs.h"
#include "BCNPCCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "BCPeopleSubsystem.h"
#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace
{
	enum ELifeFace : int32 { LifeBlink, LifeSmile, LifeFrown, LifeBrowUp, LifeBrowDown, LifeEyesWide, LifeJaw, LifeRound, LifeWide, LifeFaces };
	static_assert(static_cast<int32>(LifeFaces) == static_cast<int32>(FBCMoodFace::Common) && static_cast<int32>(LifeWide) == static_cast<int32>(FBCMoodFace::LipsWide), "The order of FBCMoodFace");
	const TCHAR* const LifeMorphs[] = { TEXT("blink"), TEXT("smile"), TEXT("frown"), TEXT("brow_up"), TEXT("brow_down"), TEXT("eyes_wide"), TEXT("jaw_open"), TEXT("lips_round"), TEXT("lips_wide") };
	const FName LightClip(TEXT("light_cigarette"));
	const FName SmokeClip(TEXT("smoke"));
	/** Moments of that clip, seconds: in the mouth, the match burns, the match is out. */
	constexpr float InMouth = 1.1f;
	constexpr float MatchOn = 2.2f;
	constexpr float MatchOff = 3.7f;
	constexpr float LightSeconds = 4.35f;
	const FName LifeFeet[] = { TEXT("foot_l"), TEXT("foot_r") };

	bool IsAfraid(EBCAIBehavior Behavior)
	{
		return Behavior == EBCAIBehavior::Flee || Behavior == EBCAIBehavior::Cower || Behavior == EBCAIBehavior::Surrender || Behavior == EBCAIBehavior::Held;
	}

	/** The nearest player's body; null when nobody is within Reach. */
	APawn* NearestBody(const ABCNPCCharacter& Me, double Reach)
	{
		const AGameStateBase* State = Me.GetWorld()->GetGameState();
		APawn* Best = nullptr;
		double BestAway = FMath::Square(Reach);
		if (State)
		{
			for (const APlayerState* Player : State->PlayerArray)
			{
				APawn* Body = Player ? Player->GetPawn() : nullptr;
				const double Away = Body ? FVector::DistSquared(Body->GetActorLocation(), Me.GetActorLocation()) : MAX_dbl;
				if (Away < BestAway)
				{
					BestAway = Away;
					Best = Body;
				}
			}
		}
		return Best;
	}
}

static TAutoConsoleVariable<int32> CVarBCAILifeParts(TEXT("bc.AI.LifeParts"), 31, TEXT("What townspeople near the camera do, as a sum, to find out what costs the time: 1 feet on uneven ground and standing still, 2 looks, 4 faces, 8 things in the hands, 16 gestures and silent talks. docs/unreal/animation-cost.md"));

static TAutoConsoleVariable<int32> CVarBCAISaveFaces(TEXT("bc.AI.SaveFaces"), 1, TEXT("Faces of townspeople: every frame only while somebody within 8 m speaks or blinks, else every second to third. 0: always every frame."));
static TAutoConsoleVariable<int32> CVarBCAISaveFeet(TEXT("bc.AI.SaveFeet"), 1, TEXT("Ground under the feet of townspeople: not asked again while a foot stays where it is, half as often beyond 12 m. 0: eight times a second for everybody within 22 m."));

float FBCNPCLife::FacePause() const
{
	if (CVarBCAISaveFaces.GetValueOnGameThread() == 0)
	{
		return 0.f;
	}
	// A lid is down for a fifth of a second and lips move fast: these are seen close by. A mood takes half a second to come.
	const bool bQuick = Mouth.IsSpeaking() || BlinkTime >= 0.f;
	return FromCamera < 800.0 ? (bQuick ? 0.f : 0.028f) : (bQuick ? 0.028f : 0.045f);
}

bool FBCNPCLife::Has(EPart Part)
{
	return (CVarBCAILifeParts.GetValueOnGameThread() & Part) != 0;
}

float FBCNPCLife::Random()
{
	return BCAI::Hash01(Seed, 1000u + static_cast<uint32>(++Draws));
}

void FBCNPCLife::Begin(const ABCNPCCharacter& Me, float Age)
{
	static_assert(UE_ARRAY_COUNT(LifeMorphs) == LifeFaces && UE_ARRAY_COUNT(Told) == LifeFaces, "One name for each");
	Seed = static_cast<uint32>(FMath::Max(1, Me.GetIdentity().Seed));
	// Nobody knows the age of a stranger: most are between twenty-five and fifty-five.
	Years = Age > 0.f ? Age : BCAI::HashRange(Seed, 81, 25.f, 55.f);
	Old = FMath::Clamp((Years - 20.f) / 60.f, 0.f, 1.f);
	const float Frail = FMath::Square(Old);
	Habit.Stoop = -2.f + 15.f * Frail + BCAI::HashRange(Seed, 82, -2.f, 3.f);
	Habit.Tilt = BCAI::HashRange(Seed, 83, -2.6f, 2.6f);
	Habit.Stride = FMath::Clamp(BCAI::HashRange(Seed, 84, 0.93f, 1.06f) - 0.26f * Frail - (Me.IsFemale() ? 0.04f : 0.f), 0.66f, 1.06f);
	Habit.Pace = BCAI::HashRange(Seed, 85, 0.88f, 1.12f) * (1.06f - 0.2f * Frail);
	Habit.Phase = BCAI::Hash01(Seed, 86);
	NextBlink = BCAI::HashRange(Seed, 87, 0.3f, 4.f);
	bSmoker = Years >= 20.f && BCAI::Hash01(Seed, 89) < (Me.IsFemale() ? 0.12f : 0.3f);
}

void FBCNPCLife::Notice(const ABCNPCCharacter& Me, EBCNPCGlance Why, AActor* Whom, const FVector& Where, float Seconds, float Start)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Whom == &Me)
	{
		return;
	}
	if (Start > 0.05f)
	{
		// The third shot in a row frightens less than the first.
		const float Used = FMath::Clamp(1.f - static_cast<float>(Now - LastStart) / 6.f, 0.f, 1.f);
		StartStrength = Start * (1.f - 0.65f * Used);
		StartWaits = Between(0.07f, 0.16f) + 0.1f * Old;
		LastStart = Now;
	}
	if (Now < LookUntil && Why < Glance)
	{
		return;
	}
	Glance = Why;
	LookActor = Whom;
	LookPlace = Where;
	LookFrom = Now + Between(0.12f, 0.4f) + 0.15 * Old;
	LookUntil = LookFrom + Seconds;
}

void FBCNPCLife::FeelWeather(const ABCNPCCharacter& Me)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Now < NextWeather)
	{
		return;
	}
	NextWeather = Now + 30.0;
	const ABCGameState* Game = Me.GetWorld()->GetGameState<ABCGameState>();
	Hour = Game ? Game->Hour : 12.f;
	const int32 Month = Game ? Game->GetDate().GetMonth() : 5;
	bHot = Month >= 5 && Month <= 9 && Hour > 10.5f && Hour < 19.f;
}

void FBCNPCLife::Gesticulate(const ABCNPCCharacter& Me, FName Clip, float Seconds)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Now > GestureUntil)
	{
		Gesture = Clip;
		GestureFrom = Now;
		GestureUntil = Now + Seconds;
	}
}

FName FBCNPCLife::GetGesture(const ABCNPCCharacter& Me) const
{
	return Me.GetWorld()->GetTimeSeconds() < GestureUntil ? Gesture : FName();
}

void FBCNPCLife::Converse(ABCNPCCharacter& Me)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Me.GetBehavior() != EBCAIBehavior::Talk || Now < NextTurn)
	{
		return;
	}
	// Whose turn it is follows from the clock and from who stands there, so everybody in the group comes to the same answer without asking.
	const AGameStateBase* State = Me.GetWorld()->GetGameState();
	const double Clock = State ? State->GetServerWorldTimeSeconds() : Now;
	constexpr double TurnSeconds = 3.8;
	const double Round = FMath::FloorToDouble(Clock / TurnSeconds);
	NextTurn = Now + (Round + 1.0) * TurnSeconds - Clock + 0.05 + 0.25 * Habit.Phase;
	const UBCPeopleSubsystem* People = Me.GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	TArray<ABCNPCCharacter*> Near;
	if (People)
	{
		People->FindNear(Me.GetActorLocation(), 260.f, Near);
	}
	Near.RemoveAll([](const ABCNPCCharacter* Other) { return Other->GetBehavior() != EBCAIBehavior::Talk; });
	if (Near.Num() < 2 || NearestBody(Me, 260.0))
	{
		// Alone, or a player is part of it: then the real lines count.
		return;
	}
	Near.Sort([](const ABCNPCCharacter& A, const ABCNPCCharacter& B) { return A.GetIdentity().Seed < B.GetIdentity().Seed; });
	uint32 Group = 0;
	for (const ABCNPCCharacter* Other : Near)
	{
		Group = BCAI::Hash(Group, static_cast<uint32>(Other->GetIdentity().Seed));
	}
	const uint32 Draw = BCAI::Hash(Group, static_cast<uint32>(static_cast<int64>(Round)));
	ABCNPCCharacter* Speaker = Near[Draw % static_cast<uint32>(Near.Num())];
	if (Speaker == &Me)
	{
		const float Long = static_cast<float>(TurnSeconds) * (0.55f + 0.4f * BCAI::Hash01(Draw, 5));
		// With the hands only: nothing is heard of it, so the mouth stays shut.
		// Talk without words: mostly calm, now and then a story to laugh about or a grief.
		Saying = FBCSaid();
		const float Kind = BCAI::Hash01(Draw, 6);
		Saying.Mood = Kind < 0.6f ? EBCMood::Calm : Kind < 0.8f ? EBCMood::Amused : Kind < 0.9f ? EBCMood::Tense : EBCMood::Sad;
		Saying.Stress = 3 + static_cast<int32>(4.f * BCAI::Hash01(Draw, 7));
		Hands.Say(FString(), Saying, Long, Draw);
		return;
	}
	Notice(Me, EBCNPCGlance::Voice, Speaker, Speaker->GetActorLocation(), static_cast<float>(TurnSeconds), 0.f);
	const float Answer = BCAI::Hash01(Draw, Seed);
	if (Answer < 0.42f)
	{
		Gesticulate(Me, Answer < 0.24f ? TEXT("nod") : Answer < 0.33f ? TEXT("shrug") : TEXT("laugh"), 1.9f);
	}
}

void FBCNPCLife::FindRoof(ABCNPCCharacter& Me, FBCNPCMotion& Motion)
{
	const AActor* Car = Me.GetRide();
	if (Car != RoofOf.Get() || (!Car && Roof > 0.f))
	{
		RoofOf = Car;
		const float Before = Roof;
		Roof = 0.f;
		if (const IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Car))
		{
			FBCVehicleReadout Readout;
			Metal->GetReadout(Readout);
			Roof = BCCarRoofs::GetHeight(Readout.Model);
			// The look of the car may not have arrived yet.
			RoofOf = Readout.Model.IsNone() ? nullptr : Car;
		}
		const UBCPeopleSubsystem* People = (Roof > 0.f) != (Before > 0.f) ? Me.GetWorld()->GetSubsystem<UBCPeopleSubsystem>() : nullptr;
		if (People)
		{
			People->TakeHat(*Me.GetMesh(), Roof > 0.f);
			for (const TObjectPtr<USkeletalMeshComponent>& Piece : Me.GetClothes())
			{
				if (Piece)
				{
					People->TakeHat(*Piece, Roof > 0.f);
				}
			}
		}
	}
	Motion.Sinks = Roof > 0.f ? FMath::Clamp(BCCarRoofs::Crown + 1.f - Roof, 0.f, 9.f) : 0.f;
}

void FBCNPCLife::AfterSeat()
{
	FearSince -= 5.0;
	bToFloor = false;
	bWasAfraid = true;
}

FName FBCNPCLife::ChooseFear(const ABCNPCCharacter& Me, const TMap<FName, TObjectPtr<UAnimSequence>>& Clips, FName Calm, float& Rate, bool& bLoop, float& Blend)
{
	const EBCAIBehavior Doing = Me.GetBehavior();
	const double Now = Me.GetWorld()->GetTimeSeconds();
	const bool bHands = Doing == EBCAIBehavior::Surrender || Doing == EBCAIBehavior::Held;
	const bool bDown = Doing == EBCAIBehavior::Cower;
	const bool bSaw = Doing == EBCAIBehavior::Gawk;
	if (!bHands && !bDown && !bSaw)
	{
		if (bWasAfraid)
		{
			// Hands come down slowly, and nobody jumps up from the floor.
			Blend = FMath::Max(Blend, bToFloor ? 1.1f : 0.65f);
			bWasAfraid = false;
		}
		FearOf = Doing;
		LastCalm = Calm;
		return Calm;
	}
	if (bSaw)
	{
		const FBCActForm* Form = BCNPCActs::Find(Me.GetAct());
		if (Form && Clips.Contains(FName(Form->Stand)) && FName(Form->Stand) == TEXT("fear_hide"))
		{
			Blend = 0.5f;
			return TEXT("fear_hide");
		}
		// Heard or seen a shot, not only a quarrel
		if (Now - LastStart < 14.0 && StartStrength > 0.22f && BCAI::Hash01(Seed, 121) < (Me.IsFemale() ? 0.75f : 0.4f) && Clips.Contains(TEXT("fear_shock")))
		{
			Blend = 0.4f;
			Rate *= BCAI::HashRange(Seed, 122, 0.8f, 1.2f);
			return Now - LastStart < 0.15 + 0.5 * BCAI::Hash01(Seed, 123) ? Calm : FName(TEXT("fear_shock"));
		}
		return Calm;
	}
	if (FearOf != Doing)
	{
		// From raised hands to the floor, or up from it, is another fright.
		FearOf = Doing;
		FearSince = Now;
		const float Draw = BCAI::Hash01(Seed, 124);
		FearHands = Draw > 0.42f && Draw < 0.78f && Clips.Contains(TEXT("fear_low")) ? TEXT("fear_low") : Draw >= 0.78f && Clips.Contains(TEXT("fear_head")) ? TEXT("fear_head") : TEXT("hands_up");
		if (bHands)
		{
			// Behind a counter: hands on it, or, with bars before the face, up beside the head.
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCFearCounter), false, &Me);
			const auto Stops = [&Me, &Query](double Height)
			{
				const FVector From = Me.GetActorLocation() + FVector(0.0, 0.0, Height - 92.0);
				FHitResult Hit;
				return Me.GetWorld()->LineTraceSingleByChannel(Hit, From, From + Me.GetActorForwardVector() * 70.0, ECC_Visibility, Query);
			};
			if (Stops(75.0))
			{
				FearHands = Stops(130.0) || Draw < 0.4f || !Clips.Contains(TEXT("fear_counter")) ? FearHands == TEXT("fear_low") ? FName(TEXT("hands_up")) : FearHands : FName(TEXT("fear_counter"));
			}
		}
		bToFloor = false;
		if (bDown && BCAI::Hash01(Seed, 125) < 0.45f && Clips.Contains(TEXT("fear_down")) && Clips.Contains(TEXT("fear_floor")))
		{
			// A body is long: only where there is room before them.
			const FVector Knee = Me.GetActorLocation() - FVector(0.0, 0.0, 15.0);
			FHitResult Hit;
			bToFloor = !Me.GetWorld()->LineTraceSingleByChannel(Hit, Knee, Knee + Me.GetActorForwardVector() * 125.0, ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(BCFearFloor), false, &Me));
		}
	}
	const float Since = static_cast<float>(Now - FearSince);
	// The quick understand in a tenth of a second, the slow and the old in more than half of one.
	const float Slow = 0.06f + 0.42f * BCAI::Hash01(Seed, 126) + 0.2f * Old;
	const float Haste = BCAI::HashRange(Seed, 127, 0.82f, 1.2f);
	const bool bKnew = bWasAfraid;
	bWasAfraid = true;
	if (Since < Slow && !bKnew && !LastCalm.IsNone())
	{
		bWasAfraid = false;
		bLoop = true;
		return LastCalm;
	}
	if (bDown)
	{
		if (!bToFloor)
		{
			Blend = 0.42f;
			Rate *= Haste;
			return TEXT("cower");
		}
		const bool bFalls = Since < Slow + 1.6f / Haste;
		Blend = bFalls ? 0.2f : 0.15f;
		Rate = bFalls ? Haste : Rate * Haste;
		bLoop = !bFalls;
		return bFalls ? TEXT("fear_down") : TEXT("fear_floor");
	}
	const bool bStarts = Since < Slow + 1.0f / Haste && Clips.Contains(TEXT("fear_start"));
	Blend = bStarts ? 0.12f : 0.4f;
	Rate = bStarts ? Haste : Rate * Haste;
	bLoop = !bStarts;
	return bStarts ? FName(TEXT("fear_start")) : FearHands;
}

FName FBCNPCLife::ChooseRein(const IBCVehicleInterface& Wagon, double Now)
{
	FBCVehicleReadout Readout;
	Wagon.GetReadout(Readout);
	const float Going = FMath::Abs(Readout.Speed);
	const float Passed = static_cast<float>(FMath::Clamp(Now - TeamAsked, 0.001, 0.5));
	if (TeamSpeed < 25.f && Going >= 25.f && Now > FlickUntil + 2.0)
	{
		FlickUntil = Now + 0.85;
	}
	if (Going > 15.f && (Going - TeamSpeed) / Passed < -110.f)
	{
		PullUntil = Now + 0.5;
	}
	TeamSpeed = Going;
	TeamAsked = Now;
	return Now < FlickUntil ? TEXT("wagon_go") : Now < PullUntil ? TEXT("wagon_stop") : TEXT("wagon_drive");
}

FName FBCNPCLife::FitToPlace(const ABCNPCCharacter& Me, FName Word)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Word == FitWord && Now < FitUntil)
	{
		return Fitted;
	}
	FitWord = Fitted = Word;
	FitUntil = Now + 240.0;
	const FVector Ahead = Me.GetActorForwardVector();
	const FVector Side = Me.GetActorRightVector();
	const FVector Chest = Me.GetActorLocation() + FVector(0.0, 0.0, 40.0);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCActPlace), false, &Me);
	const auto Blocked = [&Me, &Query](const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		return Me.GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_WorldStatic, Query);
	};
	if (Word == TEXT("wash"))
	{
		// Under the open sky with three metres to spare the washing goes on the line, every other time.
		const uint32 Turn = static_cast<uint32>(Now / 240.0);
		const FVector Line = Chest + Ahead * 25.0;
		if (((Turn + Seed) & 1) && !Blocked(Chest, Chest + FVector(0.0, 0.0, 900.0)) && !Blocked(Chest, Chest + Ahead * 90.0) && !Blocked(Line, Line + Side * 165.0) && !Blocked(Line, Line - Side * 165.0))
		{
			Fitted = TEXT("hang");
		}
	}
	else if (Word == TEXT("wrench"))
	{
		const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(&Me);
		const APawn* Car = Vehicles ? Vehicles->FindVehicle(Me.GetActorLocation() + Ahead * 60.0, 230.f) : nullptr;
		if (const IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Car))
		{
			FBCVehicleRecord Record;
			Metal->WriteRecord(Record);
			Fitted = Record.FlatTyres != 0 || (Seed & 1) ? TEXT("tyre") : TEXT("wrench");
		}
	}
	else if (Word == TEXT("play"))
	{
		// Dominoes want a table before the knees; at the piano or without one they just sit.
		const FVector Over = Me.GetActorLocation() + Ahead * 55.0;
		FHitResult Top;
		const bool bTable = Me.GetWorld()->LineTraceSingleByChannel(Top, Over + FVector(0.0, 0.0, 15.0), Over - FVector(0.0, 0.0, 30.0), ECC_Visibility, Query);
		Fitted = bTable ? Word : FName(TEXT("sit"));
	}
	return Fitted;
}

FName FBCNPCLife::ChooseAct(const ABCNPCCharacter& Me, bool bSits)
{
	const auto ClipOf = [bSits](const FBCActForm* Form) { return Form ? FName(bSits ? Form->Sit : Form->Stand) : FName(); };
	if (!Me.GetAct().IsNone())
	{
		// A child that plays on its feet has a rope.
		const FName Word = Me.GetAct() == TEXT("play") && Years < 14.f && !bSits ? FName(TEXT("skip")) : Me.GetAct();
		const FName Clip = ClipOf(BCNPCActs::Find(FitToPlace(Me, Word)));
		if (!Clip.IsNone())
		{
			return Clip;
		}
	}
	if (Me.IsOrdered() || !bSits || Me.GetWorld()->GetTimeSeconds() - LastStart < 40.0)
	{
		// Somebody else decides what they do, or a shot is still in their ears.
		return FName();
	}
	// On a bench, for two or three minutes at a time. By the clock of the server, so that two players see the same.
	const AGameStateBase* State = Me.GetWorld()->GetGameState();
	const uint32 Slot = static_cast<uint32>((State ? State->GetServerWorldTimeSeconds() : 0.0) / 150.0 + Habit.Phase);
	const float Roll = BCAI::Hash01(Seed, 500u + Slot);
	if (Years < 14.f)
	{
		return FName();
	}
	const float Doze = Hour > 12.5f && Hour < 17.f ? 0.06f + 0.42f * Old : Hour > 22.f || Hour < 5.f ? 0.5f : 0.03f;
	const float Fan = bHot ? (Me.IsFemale() ? 0.34f : 0.07f) : 0.f;
	const float Read = Hour > 6.f && Hour < 20.f ? (Me.IsFemale() ? 0.12f : 0.3f) : 0.f;
	const float Sew = Me.IsFemale() && Hour > 8.f && Hour < 18.f ? 0.16f : 0.f;
	const TCHAR* Word = Roll < Doze ? TEXT("rest") : Roll < Doze + Fan ? TEXT("fan") : Roll < Doze + Fan + Read ? TEXT("read") : Roll < Doze + Fan + Read + Sew ? TEXT("sew") : nullptr;
	return Word ? ClipOf(BCNPCActs::Find(FName(Word))) : FName();
}

void FBCNPCLife::Look(ABCNPCCharacter& Me, FBCNPCMotion& Motion, float DeltaSeconds)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	const EBCAIBehavior Doing = Me.GetBehavior();
	if (Me.IsAiming() || Doing == EBCAIBehavior::Cower || Me.GetCondition() == EBCCondition::Down)
	{
		// Over the sights, or with the face in the arms.
		Glance = EBCNPCGlance::None;
		return;
	}
	// Whoever is spoken to looks at the player at once and keeps looking, with short glances aside while they speak.
	APawn* Asker = Doing == EBCAIBehavior::Talk || (Doing == EBCAIBehavior::Sit && Mouth.IsSpeaking()) ? NearestBody(Me, 380.0) : nullptr;
	if (Asker && (!bInTalk || Now >= LookUntil))
	{
		LookUntil = 0.0;
		Notice(Me, EBCNPCGlance::Voice, Asker, Asker->GetActorLocation(), Between(2.5f, 5.f), 0.f);
		LookFrom = bInTalk ? Now : Now + 0.08;
		NextThought = LookUntil;
	}
	bInTalk = Asker != nullptr;
	if (Now >= LookUntil && Now >= NextThought)
	{
		// Nothing holds the eyes: somebody who comes near, now and then a neighbour, otherwise the street.
		const float Chance = Random();
		APawn* Player = NearestBody(Me, IsAfraid(Doing) ? 1500.0 : 650.0);
		const bool bMoving = Motion.Speed > 25.f;
		const UBCInteractionServiceBase* Things = IsAfraid(Doing) && Chance > 0.62f ? UBCInteractionServiceBase::Get(Me.GetWorld()) : nullptr;
		const FBCPlace* Room = Things ? Things->FindPlaceAt(Me.GetActorLocation(), 50.f) : nullptr;
		if (Room)
		{
			// How far is it to the door? Quickly, and back to the gun.
			Notice(Me, EBCNPCGlance::Person, nullptr, Room->GetDoorLocation() + FVector(0.0, 0.0, 120.0), Between(0.3f, 0.75f), 0.f);
			NextThought = LookUntil + Between(0.6f, 3.5f);
		}
		else if (Player && Chance < (IsAfraid(Doing) ? 0.9f : bMoving ? 0.4f : 0.6f))
		{
			Notice(Me, EBCNPCGlance::Person, Player, Player->GetActorLocation(), Between(0.9f, 2.8f), 0.f);
			if (!Me.IsFemale() && Years > 17.f && Me.GetBehavior() != EBCAIBehavior::Talk && !IsAfraid(Doing) && Random() < 0.16f + 0.25f * Old && FVector::DistSquared(Player->GetActorLocation(), Me.GetActorLocation()) < FMath::Square(420.0))
			{
				// Good day.
				Gesticulate(Me, TEXT("tip_hat"), 1.6f);
			}
			NextThought = LookUntil + Between(0.8f, 5.f);
		}
		else
		{
			AActor* Neighbour = nullptr;
			const UBCPeopleSubsystem* People = Chance > 0.7f && !bMoving ? Me.GetWorld()->GetSubsystem<UBCPeopleSubsystem>() : nullptr;
			if (People)
			{
				TArray<ABCNPCCharacter*> Near;
				People->FindNear(Me.GetActorLocation(), 420.f, Near);
				Near.Remove(&Me);
				Neighbour = Near.Num() > 0 ? Near[FMath::Min(Near.Num() - 1, FMath::FloorToInt32(Random() * Near.Num()))] : nullptr;
			}
			if (Neighbour)
			{
				Notice(Me, EBCNPCGlance::Person, Neighbour, Neighbour->GetActorLocation(), Between(0.8f, 2.2f), 0.f);
			}
			else
			{
				Notice(Me, EBCNPCGlance::Wander, nullptr, FVector::ZeroVector, Between(0.7f, 3.f), 0.f);
				const float Wide = bMoving || Me.GetRide() ? 14.f : 38.f;
				WanderAt = FVector2D(Between(-Wide, Wide), Between(-9.f, 5.f) - 5.f * Old);
			}
			NextThought = LookUntil + Between(0.2f, 3.5f);
		}
	}
	if (Glance == EBCNPCGlance::None || Now < LookFrom || Now >= LookUntil)
	{
		// While walking the eyes go into the curve before the feet do.
		Motion.bLook = FMath::Abs(Motion.YawRate) > 25.f && Motion.bOnFeet;
		Motion.LookYaw = FMath::Clamp(Motion.YawRate * 0.28f, -40.f, 40.f);
		return;
	}
	if (Glance == EBCNPCGlance::Wander)
	{
		Motion.bLook = true;
		Motion.LookYaw = static_cast<float>(WanderAt.X);
		Motion.LookPitch = static_cast<float>(WanderAt.Y);
		return;
	}
	const AActor* Whom = LookActor.Get();
	const FVector There = Whom ? Whom->GetActorLocation() + FVector(0.0, 0.0, Whom->IsA<APawn>() ? 62.0 : 40.0) : LookPlace;
	const FVector Way = Me.GetActorTransform().InverseTransformVectorNoScale(There - (Me.GetActorLocation() + FVector(0.0, 0.0, 66.0)));
	const float Yaw = static_cast<float>(Way.Rotation().Yaw);
	if (FMath::Abs(Yaw) > (Glance == EBCNPCGlance::Alarm ? 160.f : 115.f) || Way.SizeSquared() < 400.0)
	{
		return;
	}
	Motion.bLook = true;
	Motion.LookYaw = Yaw;
	Motion.LookPitch = static_cast<float>(Way.Rotation().Pitch);
	if (Mouth.IsSpeaking() && FMath::PerlinNoise1D(static_cast<float>(Now) * 0.45f + Habit.Phase * 50.f) > 0.25f)
	{
		// Who speaks looks away now and then, to find the words.
		Motion.LookYaw = Motion.LookYaw * 0.5f + (Habit.Tilt > 0.f ? 14.f : -14.f);
		Motion.LookPitch -= 8.f;
	}
}

void FBCNPCLife::Feel(ABCNPCCharacter& Me, FBCNPCMotion& Motion, float DeltaSeconds, bool bNear)
{
	const float Safe = FMath::Max(DeltaSeconds, 0.001f);
	const FVector Velocity = Me.GetVelocity();
	const float Yaw = static_cast<float>(Me.GetActorRotation().Yaw);
	Motion.Speed = static_cast<float>(Velocity.Size2D());
	if (bKnown)
	{
		const float Turned = FMath::Clamp(FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Safe, -720.f, 720.f);
		YawRate = FMath::FInterpTo(YawRate, Turned, DeltaSeconds, 14.f);
		Push = FMath::FInterpTo(Push, FMath::Clamp((Motion.Speed - LastSpeed) / Safe, -2500.f, 2500.f), DeltaSeconds, 18.f);
	}
	bKnown = true;
	LastYaw = Yaw;
	LastSpeed = Motion.Speed;
	Motion.YawRate = YawRate;
	Motion.Acceleration = Push;
	Motion.Direction = Motion.Speed > 12.f ? FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>(Velocity.Rotation().Yaw)) : 0.f;

	const EBCAIBehavior Doing = Me.GetBehavior();
	const EBCCondition Condition = Me.GetCondition();
	const UCharacterMovementComponent* Legs = Me.GetCharacterMovement();
	const BCNPCActs::FStaged* Staged = BCNPCActs::FindStaged(Me.GetAct());
	const bool bLies = Me.IsFallen() || (Staged && Staged->bSeat) || bToFloor && bWasAfraid && Doing == EBCAIBehavior::Cower;
	Motion.bOnFeet = !bLies && !Me.GetRide() && !Me.GetHeldBy() && !Legs->IsFalling() && (Condition == EBCCondition::Able || Condition == EBCCondition::Surrendered)
		&& (Motion.Speed > 12.f || (Doing != EBCAIBehavior::Sit && Doing != EBCAIBehavior::Down));
	if (Me.IsAiming())
	{
		Motion.AimPitch = static_cast<float>(FRotator::NormalizeAxis(Me.GetBaseAimRotation().Pitch));
	}
	Motion.bFeet = Has(Feet);
	if (!bNear || !Motion.bOnFeet || !Motion.bFeet)
	{
		return;
	}

	const USkeletalMeshComponent* Body = Me.GetMesh();
	NextFeet -= DeltaSeconds;
	if (NextFeet <= 0.f)
	{
		// The ground under each foot, eight times a second. On a slope the plain of the floor would do, but not at a kerb or on stairs.
		TRACE_CPUPROFILER_EVENT_SCOPE(BCNPC_Feet);
		const bool bSaves = CVarBCAISaveFeet.GetValueOnGameThread() != 0;
		NextFeet = bSaves && FromCamera > 1200.0 ? 0.24f : 0.12f;
		const double FloorZ = Body->GetComponentLocation().Z;
		const double Clock = Me.GetWorld()->GetTimeSeconds();
		// Now and then also for those who stand: the ground may be a wagon.
		const bool bOld = !bSaves || Clock > GroundUntil;
		if (bOld)
		{
			GroundUntil = Clock + 1.5 + 0.5 * Habit.Phase;
		}
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector Foot = Body->GetSocketLocation(LifeFeet[Side]);
			// The height of the body counts too: up a step the answer is another one.
			const FVector Spot(Foot.X, Foot.Y, FloorZ);
			if (!bOld && FVector::DistSquared(Spot, GroundAt[Side]) < FMath::Square(2.5))
			{
				continue;
			}
			GroundAt[Side] = Spot;
			FHitResult Hit;
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCNPCFoot), true, &Me);
			const bool bHit = Me.GetWorld()->LineTraceSingleByChannel(Hit, FVector(Foot.X, Foot.Y, FloorZ + 42.0), FVector(Foot.X, Foot.Y, FloorZ - 32.0), ECC_Visibility, Query);
			Ground[Side] = bHit && !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.6 ? static_cast<float>(Hit.ImpactPoint.Z - FloorZ) : 0.f;
		}

		// Somebody who runs past too close.
		const double Now = Me.GetWorld()->GetTimeSeconds();
		if (Now > NextKnock)
		{
			APawn* Runner = NearestBody(Me, 105.0);
			if (Runner && FVector::Dist2D(Runner->GetActorLocation(), Me.GetActorLocation()) < 82.0 && (Runner->GetVelocity() - Velocity).SizeSquared2D() > FMath::Square(170.0))
			{
				NextKnock = Now + 2.5;
				Notice(Me, EBCNPCGlance::Alarm, Runner, Runner->GetActorLocation(), Between(1.2f, 2.4f), 0.5f);
				StartWaits = 0.f;
			}
		}
	}
	Motion.Ground[0] = Ground[0];
	Motion.Ground[1] = Ground[1];
}

EBCMood FBCNPCLife::ChooseMood(const ABCNPCCharacter& Me, float DeltaSeconds)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	const EBCAIBehavior Doing = Me.GetBehavior();
	if (Me.GetCondition() == EBCCondition::Down || Now < HurtUntil)
	{
		return EBCMood::Hurt;
	}
	NextAimCheck -= DeltaSeconds;
	if (NextAimCheck <= 0.f)
	{
		NextAimCheck = 0.35f;
		bAimedAt = BCMood::IsAimedAt(Me);
	}
	if (IsAfraid(Doing))
	{
		return EBCMood::Afraid;
	}
	if (Mouth.IsSpeaking() && Saying.Mood != EBCMood::Calm)
	{
		return Saying.Mood;
	}
	if (Doing == EBCAIBehavior::Combat || Me.IsAiming())
	{
		return EBCMood::Tense;
	}
	if (bAimedAt)
	{
		return EBCMood::Afraid;
	}
	return Now < AmusedUntil ? EBCMood::Amused : EBCMood::Calm;
}

void FBCNPCLife::Face(ABCNPCCharacter& Me, float DeltaSeconds)
{
	USkeletalMeshComponent* Skin = FaceMesh.Get();
	if (!Skin && !bFaceSought)
	{
		bFaceSought = true;
		static const FName Lids(LifeMorphs[LifeBlink]);
		const auto HasFace = [](const USkeletalMeshComponent* Part) { return Part && Part->GetSkeletalMeshAsset() && Part->GetSkeletalMeshAsset()->FindMorphTarget(Lids); };
		Skin = HasFace(Me.GetMesh()) ? Me.GetMesh() : nullptr;
		for (const TObjectPtr<USkeletalMeshComponent>& Part : Me.GetClothes())
		{
			Skin = Skin ? Skin : HasFace(Part.Get()) ? Part.Get() : nullptr;
		}
		FaceMesh = Skin;
	}
	if (!Skin)
	{
		return;
	}
	float Goal[LifeFaces] = {};
	const EBCAIBehavior Doing = Me.GetBehavior();
	const EBCCondition Condition = Me.GetCondition();
	const bool bGone = Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut;
	if (bGone)
	{
		Mood = EBCMood::Calm;
		Goal[LifeBlink] = Condition == EBCCondition::Dead ? 0.45f : 1.f;
		Goal[LifeJaw] = 0.12f;
	}
	else
	{
		const float Clock = static_cast<float>(Me.GetWorld()->GetTimeSeconds());
		Mood = ChooseMood(Me, DeltaSeconds);
		if (Mood != EBCMood::Calm)
		{
			const FBCMoodFace& Worn = BCMood::GetFace(Mood, false);
			const float Much = Mouth.IsSpeaking() && Mood == Saying.Mood ? Saying.GetStrength() : 1.f;
			for (int32 Index = 0; Index < LifeFaces; ++Index)
			{
				Goal[Index] = Worn.Shape[Index] * Much;
			}
			if (IsAfraid(Doing))
			{
				Goal[LifeJaw] += 0.05f + 0.05f * FMath::Sin(Clock * 5.f);
			}
		}
		else
		{
			// Some have a friendly face and some have not; it comes and goes.
			const float Kind = BCAI::HashRange(Seed, 88, -0.45f, 0.45f);
			const float Now = Kind + 0.25f * FMath::PerlinNoise1D(Clock * 0.13f + Habit.Phase * 31.f) + (Glance == EBCNPCGlance::Person ? 0.12f : 0.f);
			Goal[LifeSmile] = FMath::Max(0.f, Now) * 0.7f;
			Goal[LifeFrown] = FMath::Max(0.f, -Now) * 0.55f;
		}
		if (Mouth.IsSpeaking())
		{
			// How loud the recording is now; negative when there is none, and the letters decide alone.
			const UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(Me.GetWorld());
			const float Loud = Audio ? Audio->GetVoiceLevel(&Me) : -1.f;
			if (Loud >= 0.f)
			{
				Mouth.SetLevel(Loud);
			}
		}
		if (Mouth.Tick(DeltaSeconds, Habit.Phase))
		{
			Goal[LifeJaw] += Mouth.Open;
			Goal[LifeRound] += Mouth.Round;
			Goal[LifeWide] += Mouth.Wide;
			Goal[LifeBrowUp] += 0.3f * FMath::Max(0.f, FMath::PerlinNoise1D(Clock * 0.9f + Habit.Phase * 5.f));
			Goal[LifeSmile] *= 1.f - 0.4f * Mouth.Open;
		}
		if (Clock - LastStart < 1.2)
		{
			Goal[LifeBrowUp] = FMath::Max(Goal[LifeBrowUp], StartStrength);
			Goal[LifeEyesWide] = FMath::Max(Goal[LifeEyesWide], StartStrength * 0.8f);
		}

		// Lids: down in 60 ms, up in 130. Old eyes blink more often.
		NextBlink -= DeltaSeconds;
		if (NextBlink <= 0.f)
		{
			NextBlink = Random() < 0.12f ? 0.28f : Between(1.8f, 6.2f - 2.f * Old);
			BlinkTime = 0.f;
		}
		NextDart -= DeltaSeconds;
		if (NextDart <= 0.f)
		{
			NextDart = Between(0.35f, 2.2f);
			const FVector2D To(Between(-5.f, 5.f), Between(-2.5f, 2.f));
			if (FVector2D::Distance(To, Dart) > 5.0 && BlinkTime < 0.f && Random() < 0.5f)
			{
				BlinkTime = 0.f;
			}
			Dart = To;
		}
	}
	for (int32 Index = 0; Index < LifeFaces; ++Index)
	{
		Shown[Index] = FMath::FInterpTo(Shown[Index], FMath::Clamp(Goal[Index], 0.f, 1.f), DeltaSeconds, Index >= LifeJaw ? 22.f : 6.f);
	}
	float Lid = 0.f;
	if (BlinkTime >= 0.f && !bGone)
	{
		BlinkTime += DeltaSeconds;
		Lid = BlinkTime < 0.06f ? BlinkTime / 0.06f : 1.f - (BlinkTime - 0.06f) / 0.13f;
		BlinkTime = BlinkTime > 0.19f ? -1.f : BlinkTime;
	}
	for (int32 Index = 0; Index < LifeFaces; ++Index)
	{
		const float Value = Index == LifeBlink ? FMath::Max(Shown[Index], FMath::Clamp(Lid, 0.f, 1.f)) : Shown[Index];
		if (!FMath::IsNearlyEqual(Value, Told[Index], 0.012f))
		{
			Told[Index] = Value;
			Skin->SetMorphTarget(FName(LifeMorphs[Index]), Value);
		}
	}
}

void FBCNPCLife::RestFace()
{
	USkeletalMeshComponent* Skin = FaceMesh.Get();
	for (int32 Index = 0; Index < LifeFaces; ++Index)
	{
		if (Skin && Told[Index] > 0.f && Index != LifeSmile && Index != LifeFrown)
		{
			Skin->SetMorphTarget(FName(LifeMorphs[Index]), 0.f);
			Told[Index] = Shown[Index] = 0.f;
		}
	}
}

void FBCNPCLife::Tick(ABCNPCCharacter& Me, UBCNPCAnimInstance& Anim, float DeltaSeconds, bool bNear, bool bFace)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(BCNPC_Life);
	const APlayerController* Viewer = bNear ? Me.GetWorld()->GetFirstPlayerController() : nullptr;
	FromCamera = Viewer && Viewer->PlayerCameraManager ? FVector::Dist(Viewer->PlayerCameraManager->GetCameraLocation(), Me.GetActorLocation()) : 0.0;
	FBCNPCMotion Motion;
	Motion.bNear = bNear;
	Feel(Me, Motion, DeltaSeconds, bNear);
	FeelWeather(Me);
	FindRoof(Me, Motion);
	if (bNear)
	{
		const bool bGestures = Has(Gestures);
		if (bGestures)
		{
			Converse(Me);
		}
		const double Now = Me.GetWorld()->GetTimeSeconds();
		if (bGestures && Hands.IsActive())
		{
			float Lasts = 0.f;
			const EBCAIBehavior Doing = Me.GetBehavior();
			const bool bFree = !Me.IsGunOut() && !Me.IsAiming() && !Me.GetRide() && !IsAfraid(Doing) && Doing != EBCAIBehavior::Combat && Doing != EBCAIBehavior::Sit && Doing != EBCAIBehavior::Phone && Me.GetVelocity().SizeSquared2D() < 3600.0;
			if (const FBCGesture* Move = Hands.Tick(Me, DeltaSeconds, bFree, Lasts))
			{
				Gesticulate(Me, Move->Clip, Lasts);
			}
		}
		if (bGestures && bHot && Now > NextGesture)
		{
			// Work and sun: farmers and workers feel it most.
			const FName Dress = Me.GetIdentity().Look;
			const bool bToils = Dress == TEXT("farmer") || Dress == TEXT("worker") || Dress == TEXT("miner") || Me.GetBehavior() == EBCAIBehavior::Work;
			if (NextGesture > 0.0 && Years > 15.f && Me.GetBehavior() != EBCAIBehavior::Talk && !Me.IsAiming() && !IsAfraid(Me.GetBehavior()) && !Me.GetRide())
			{
				Gesticulate(Me, TEXT("wipe_brow"), 3.f);
			}
			NextGesture = Now + Between(bToils ? 35.f : 90.f, bToils ? 110.f : 320.f);
		}
		if (Has(Looks))
		{
			Look(Me, Motion, DeltaSeconds);
		}
		if (StartWaits >= 0.f)
		{
			StartWaits -= DeltaSeconds;
			if (StartWaits < 0.f)
			{
				Anim.Startle(StartStrength);
			}
		}
	}
	else
	{
		// Nobody sees it: no gesture is made up for later.
		Hands.Stop();
	}
	if (bFace && Has(Faces))
	{
		FaceWaits += DeltaSeconds;
		// Begun at different moments, so that not all fall on the same frame.
		if (FaceWaits >= FacePause())
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(BCNPC_Face);
			Face(Me, FMath::Min(FaceWaits, 0.1f));
			FaceWaits = 0.f;
		}
		Motion.DartYaw = static_cast<float>(Dart.X);
		Motion.DartPitch = static_cast<float>(Dart.Y);
		Motion.MoodNod = BCMood::GetFace(Mood, false).Nod;
		Motion.MoodTilt = BCMood::GetFace(Mood, false).Tilt;
	}
	else
	{
		Mouth.Tick(DeltaSeconds, Habit.Phase);
		FaceWaits = 0.045f * Habit.Phase;
		RestFace();
	}
	Smoke(Me, bFace);
	Anim.SetHabit(Habit);
	Anim.SetMotion(Motion);
}

void FBCNPCLife::PutCigarette(ABCNPCCharacter& Me, bool bMouth)
{
	USkeletalMeshComponent* Body = Me.GetMesh();
	UStaticMeshComponent* Stick = Cigarette.Get();
	if (!Stick)
	{
		UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		if (!Shape)
		{
			return;
		}
		Stick = NewObject<UStaticMeshComponent>(&Me);
		Stick->SetStaticMesh(Shape);
		Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stick->SetCastShadow(false);
		Stick->SetCanEverAffectNavigation(false);
		Stick->RegisterComponent();
		Cigarette = Stick;
	}
	// From where the bones are, so that nobody has to know their axes.
	FVector At;
	FVector Way;
	FName Bone;
	if (bMouth)
	{
		const FVector Left = Body->GetSocketLocation(TEXT("eye_l"));
		const FVector Right = Body->GetSocketLocation(TEXT("eye_r"));
		const FVector Up = ((Left + Right) * 0.5 - Body->GetSocketLocation(TEXT("neck"))).GetSafeNormal();
		Way = FVector::CrossProduct(Right - Left, Up).GetSafeNormal();
		Bone = TEXT("head");
		At = (Left + Right) * 0.5 - FVector(0.0, 0.0, 7.0) + Way * 5.5;
		Way = (Way - FVector(0.0, 0.0, 0.25)).GetSafeNormal();
	}
	else
	{
		// Between the first two fingers, across them.
		const FVector First = Body->GetSocketLocation(TEXT("finger1_2_r"));
		const FVector Second = Body->GetSocketLocation(TEXT("finger2_2_r"));
		const FVector Along = First - Body->GetSocketLocation(TEXT("hand_r"));
		Way = FVector::CrossProduct(Second - First, Along).GetSafeNormal();
		Bone = TEXT("finger1_2_r");
		At = (First + Second) * 0.5 + Way * 1.5;
	}
	Stick->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	Stick->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(), At, FVector(0.008, 0.008, 0.07)));
	Stick->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, Bone);
	HeldIn = bMouth ? 1 : 2;
}

void FBCNPCLife::Smoke(ABCNPCCharacter& Me, bool bSeen)
{
	const bool bNow = bSeen && (Wait == LightClip || Wait == SmokeClip) && Me.GetVelocity().SizeSquared2D() < 150.0 && !Me.IsAiming() && !IsAfraid(Me.GetBehavior());
	const float At = static_cast<float>(Me.GetWorld()->GetTimeSeconds() - LitAt) * Habit.Pace;
	if (!bNow)
	{
		if (UStaticMeshComponent* Stick = Cigarette.Get())
		{
			Stick->DestroyComponent();
			Cigarette = nullptr;
		}
		HeldIn = 0;
	}
	else if (Wait == LightClip ? HeldIn != 1 && At > InMouth && At < MatchOff : HeldIn != 2 && At > LightSeconds + 0.8f)
	{
		PutCigarette(Me, Wait == LightClip);
	}

	const bool bBurns = bNow && Wait == LightClip && At > MatchOn && At < MatchOff;
	UPointLightComponent* Flame = Match.Get();
	if (bBurns && !Flame)
	{
		Flame = NewObject<UPointLightComponent>(&Me);
		Flame->SetMobility(EComponentMobility::Movable);
		Flame->SetIntensityUnits(ELightUnits::Candelas);
		Flame->SetAttenuationRadius(150.f);
		Flame->SetSourceRadius(0.6f);
		Flame->SetUseTemperature(true);
		Flame->SetTemperature(1900.f);
		Flame->SetCastShadows(true);
		Flame->SetupAttachment(Me.GetMesh(), TEXT("finger1_2_r"));
		Flame->RegisterComponent();
		Match = Flame;
		if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(Me.GetWorld()))
		{
			Audio->PlayAt(TEXT("match"), Me.GetMesh()->GetSocketLocation(TEXT("hand_r")), 0.6f);
		}
	}
	if (Flame && bBurns)
	{
		// It flares up on the box and then burns small.
		const float Flare = FMath::Exp(-FMath::Square((At - MatchOn - 0.2f) / 0.16f));
		Flame->SetIntensity(1.5f + 2.5f * Flare + 0.25f * FMath::PerlinNoise1D(At * 7.f + Habit.Phase * 20.f));
	}
	else if (Flame)
	{
		Flame->DestroyComponent();
		Match = nullptr;
	}
}

bool FBCNPCLife::Writes(const ABCNPCCharacter& Me) const
{
	const AGameStateBase* State = Me.GetWorld()->GetGameState();
	const double Clock = State ? State->GetServerWorldTimeSeconds() : Me.GetWorld()->GetTimeSeconds();
	const uint32 Slot = static_cast<uint32>(Clock / (24.0 + 17.0 * Habit.Phase) + Habit.Phase * 7.0);
	return BCAI::Hash01(Seed, 900u + Slot) < 0.45f;
}

FName FBCNPCLife::ChooseWait(const ABCNPCCharacter& Me, const TMap<FName, TObjectPtr<UAnimSequence>>& Clips)
{
	const double Now = Me.GetWorld()->GetTimeSeconds();
	if (Years < 15.f)
	{
		// Children wait in the plain way: the others are those of tired feet.
		return FName();
	}
	if (Now < WaitUntil)
	{
		if (Wait == LightClip && (Now - LitAt) * Habit.Pace > LightSeconds)
		{
			Wait = SmokeClip;
		}
		return Wait;
	}
	// The first way is the plain one, so that nobody changes posture in the moment they stop being part of the crowd.
	const bool bFirst = WaitUntil <= 0.0;
	WaitUntil = Now + Between(7.f, 22.f) * (0.8f + 0.7f * Old);
	Wait = NAME_None;
	if (bFirst)
	{
		return Wait;
	}
	struct FWay
	{
		const TCHAR* Clip;
		/** How likely for the young, for the old, and for those who stand guard. */
		float Young, Aged, Guard;
	};
	static const FWay Ways[] = {
		{ TEXT(""), 1.f, 1.6f, 0.5f },
		{ TEXT("idle_2"), 1.2f, 0.9f, 0.3f },
		{ TEXT("idle_3"), 1.2f, 0.9f, 0.3f },
		{ TEXT("look"), 0.6f, 0.25f, 0.7f },
		{ TEXT("guard"), 0.f, 0.f, 2.f },
		{ TEXT("smoke"), 1.8f, 1.8f, 0.6f },
	};
	const bool bGuard = Me.GetAIRole() == EBCAIRole::Guard || Me.GetAIRole() == EBCAIRole::Police;
	float Total = 0.f;
	float Chances[UE_ARRAY_COUNT(Ways)];
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Ways)); ++Index)
	{
		const FWay& Way = Ways[Index];
		const FName Name(Way.Clip);
		const TObjectPtr<UAnimSequence>* Clip = Clips.Find(Name);
		const bool bThere = Index == 0 || (Clip && *Clip && (Name != SmokeClip || (bSmoker && Clips.FindRef(LightClip))));
		Chances[Index] = bThere ? (bGuard ? Way.Guard : FMath::Lerp(Way.Young, Way.Aged, Old)) : 0.f;
		Total += Chances[Index];
	}
	float Pick = Random() * Total;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Ways)); ++Index)
	{
		Pick -= Chances[Index];
		if (Pick <= 0.f)
		{
			Wait = Index == 0 ? FName() : FName(Ways[Index].Clip);
			if (Wait == SmokeClip)
			{
				Wait = LightClip;
				LitAt = Now;
				WaitUntil = Now + LightSeconds + Between(18.f, 40.f);
			}
			break;
		}
	}
	return Wait;
}
