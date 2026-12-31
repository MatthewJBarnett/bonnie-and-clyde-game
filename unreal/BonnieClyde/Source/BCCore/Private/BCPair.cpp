#include "BCPair.h"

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
}

bool BCPair::StandUp(APawn* Hurt, APawn* Helper)
{
	static const FName HelpUp(TEXT("help_up"));
	static const FName HelpedUp(TEXT("helped_up"));
	if (!Hurt || !Helper || Hurt == Helper || !Hurt->HasAuthority())
	{
		return false;
	}
	// Made for two who stand 95 cm apart. The step to there is hidden in the getting up; if it were a long one they do without.
	const FVector From = Helper->GetActorLocation();
	const FVector Lies = Hurt->GetActorLocation();
	const FVector Way = (Lies - From).GetSafeNormal2D();
	const FVector Place(From.X + Way.X * 95.0, From.Y + Way.Y * 95.0, Lies.Z);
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
