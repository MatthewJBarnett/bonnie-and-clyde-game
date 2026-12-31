#include "BCPair.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"

namespace
{
	/** Without bPlay it only asks. */
	bool PairClip(APawn& Person, FName Clip, float Yaw, bool bPlay)
	{
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(&Person))
		{
			return Character->PlayPairClip(Clip, Yaw, bPlay);
		}
		IBCAIPerson* Someone = Cast<IBCAIPerson>(&Person);
		return Someone && Someone->PlayPairClip(Clip, Yaw, bPlay);
	}

	/** Their size against the body that the clips are made for, whose hips are 102 cm high. */
	double PairSize(const APawn& Person)
	{
		const ACharacter* Character = Cast<ACharacter>(&Person);
		const USkeletalMesh* Body = Character && Character->GetMesh() ? Character->GetMesh()->GetSkeletalMeshAsset() : nullptr;
		const int32 Hips = Body ? Body->GetRefSkeleton().FindBoneIndex(TEXT("hips")) : INDEX_NONE;
		return Hips == INDEX_NONE ? 1.0 : FMath::Clamp(FAnimationRuntime::GetComponentSpaceTransformRefPose(Body->GetRefSkeleton(), Hips).GetLocation().Z / 102.0, 0.7, 1.1);
	}
}

bool BCPair::Arrest(APawn* Suspect, APawn* Officer)
{
	static const FName Arresting(TEXT("arrest"));
	static const FName Arrested(TEXT("arrested"));
	if (!Suspect || !Officer || Suspect == Officer || !Suspect->HasAuthority())
	{
		return false;
	}
	// Face to face, 75 cm apart. The suspect stays where they are; the last step of the officer is hidden in the grip.
	const FVector Stands = Suspect->GetActorLocation();
	const FVector From = Officer->GetActorLocation();
	const FVector Way = (From - Stands).GetSafeNormal2D();
	const double Apart = 75.0 * (PairSize(*Suspect) + PairSize(*Officer)) * 0.5;
	const FVector Place(Stands.X + Way.X * Apart, Stands.Y + Way.Y * Apart, From.Z);
	if (Way.IsNearlyZero() || FVector::DistSquared2D(Place, From) > FMath::Square(110.0) || FMath::Abs(Stands.Z - From.Z) > 30.0)
	{
		return false;
	}
	const float Yaw = static_cast<float>(Way.Rotation().Yaw);
	const float Back = FRotator::NormalizeAxis(Yaw + 180.f);
	if (!PairClip(*Officer, Arresting, Back, false) || !PairClip(*Suspect, Arrested, Yaw, false))
	{
		return false;
	}
	Officer->SetActorLocation(Place, true);
	PairClip(*Officer, Arresting, Back, true);
	PairClip(*Suspect, Arrested, Yaw, true);
	return true;
}

bool BCPair::StandUp(APawn* Hurt, APawn* Helper)
{
	static const FName HelpUp(TEXT("help_up"));
	static const FName HelpedUp(TEXT("helped_up"));
	if (!Hurt || !Helper || Hurt == Helper || !Hurt->HasAuthority())
	{
		return false;
	}
	// Made for two who stand 95 cm apart; short arms need less, or the hands do not meet. The step to there is hidden in the getting up; if it were a long one they do without.
	const FVector From = Helper->GetActorLocation();
	const FVector Lies = Hurt->GetActorLocation();
	const FVector Way = (Lies - From).GetSafeNormal2D();
	const double Apart = 95.0 * (PairSize(*Hurt) + PairSize(*Helper)) * 0.5;
	const FVector Place(From.X + Way.X * Apart, From.Y + Way.Y * Apart, Lies.Z);
	if (Way.IsNearlyZero() || FVector::DistSquared2D(Place, Lies) > FMath::Square(75.0) || FMath::Abs(Lies.Z - From.Z) > 30.0)
	{
		return false;
	}
	const float Yaw = static_cast<float>(Way.Rotation().Yaw);
	const float Back = FRotator::NormalizeAxis(Yaw + 180.f);
	if (!PairClip(*Helper, HelpUp, Yaw, false) || !PairClip(*Hurt, HelpedUp, Back, false))
	{
		return false;
	}
	Hurt->SetActorLocation(Place, true);
	PairClip(*Helper, HelpUp, Yaw, true);
	PairClip(*Hurt, HelpedUp, Back, true);
	return true;
}
