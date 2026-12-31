#include "BCSight.h"

#include "BCLog.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "TimerManager.h"
#include "UObject/WeakObjectPtrTemplates.h"

namespace BCSightParts
{
	TAutoConsoleVariable<int32> CVarSightRule(TEXT("bc.Sight.Rule"), 1, TEXT("Nobody appears or disappears before the eyes of a player nearer than 120 m. 0: as before, breaches are still counted."));

	struct FCounts
	{
		TWeakObjectPtr<const UWorld> World;
		TMap<FString, int32> Appeared;
		TMap<FString, int32> Went;
		int32 Sum = 0;
		int32 Written = 0;
	};
	FCounts Counts;

	FCounts& CountsOf(const UWorld* World)
	{
		const TWeakObjectPtr<const UWorld> Key(World);
		if (Counts.World != Key)
		{
			Counts = FCounts();
			Counts.World = Key;
		}
		return Counts;
	}

	FString Describe(const TMap<FString, int32>& Of)
	{
		FString Out;
		for (const TPair<FString, int32>& Pair : Of)
		{
			Out += FString::Printf(TEXT("%s%d %s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), Pair.Value, *Pair.Key);
		}
		return Out.IsEmpty() ? FString(TEXT("none")) : Out;
	}

	/** Is the straight line free? People, cars and leaves hide nobody, and one looks through glass. */
	bool IsFree(const UWorld& World, const FVector& Eye, const FVector& Point, FCollisionQueryParams& Query)
	{
		const FCollisionObjectQueryParams Walls(ECC_WorldStatic);
		FHitResult Hit;
		// Two panes and what lies behind them: a shop window and the window of the door.
		for (int32 Pane = 0; Pane < 3; ++Pane)
		{
			if (!World.LineTraceSingleByObjectType(Hit, Eye, Point, Walls, Query))
			{
				return true;
			}
			static const FName Glass(TEXT("BCBreak.Window"));
			const UPrimitiveComponent* Component = Hit.GetComponent();
			if (!Component || !Component->ComponentHasTag(Glass))
			{
				return false;
			}
			Query.AddIgnoredComponent(Component);
		}
		return false;
	}

	/** The real question, whatever the switch says. OutMetres: how far from the eye. */
	bool Look(const UWorld* World, const FVector& Feet, const BCSight::FAsk& Ask, double& OutMetres)
	{
		if (!World)
		{
			return false;
		}
		const FVector Middle = Feet + FVector(0.0, 0.0, Ask.Height * 0.55);
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Player = It->Get();
			if (!Player || !Player->GetPawnOrSpectator())
			{
				continue;
			}
			FVector Eye;
			FRotator View;
			Player->GetPlayerViewPoint(Eye, View);
			const FVector To = Middle - Eye;
			const double Distance = To.Size();
			OutMetres = Distance * 0.01;
			if (Distance < Ask.Never)
			{
				return true;
			}
			if (Distance > Ask.Range)
			{
				continue;
			}
			const IBCPlayerInterface* Interface = Cast<IBCPlayerInterface>(Player);
			const AActor* Body = Interface ? Interface->GetPlayerCharacter() : ToRawPtr(Player->GetPawn());
			const IBCAITarget* Target = Cast<IBCAITarget>(Body);
			const AActor* Car = Target ? Target->GetCurrentVehicle() : nullptr;
			// The network keeps the direction of a guest's camera a little behind, so the cone is wider than the picture.
			const double Around = Car ? FMath::Max(Ask.Around, 6000.0) : Ask.Around;
			if (Distance > Around && FVector::DotProduct(To / FMath::Max(Distance, 1.0), View.Vector()) < 0.45)
			{
				continue;
			}
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSight), false, Player->GetPawnOrSpectator());
			for (const AActor* Actor : { Body, Car, Ask.Ignore, Ask.IgnoreToo })
			{
				if (Actor)
				{
					Query.AddIgnoredActor(Actor);
				}
			}
			const FVector Across = FVector(-To.Y, To.X, 0.0).GetSafeNormal() * Ask.Radius;
			// The head, and both sides: whoever stands behind a lamp post is not hidden.
			for (const FVector& Point : { Feet + FVector(0.0, 0.0, Ask.Height), Middle + Across, Middle - Across })
			{
				if (IsFree(*World, Eye, Point, Query))
				{
					return true;
				}
			}
		}
		return false;
	}

	void Watch(const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		const float Seconds = Args.Num() ? FMath::Clamp(FCString::Atof(*Args[0]), 1.f, 7200.f) : 180.f;
		CountsOf(World) = FCounts();
		Counts.World = World;
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak = TWeakObjectPtr<UWorld>(World), Seconds]()
		{
			if (Weak.IsValid())
			{
				const FCounts& Now = CountsOf(Weak.Get());
				UE_LOG(LogBC, Display, TEXT("SIGHT result: %d in %.0f s. Appeared: %s. Went: %s"), Now.Sum, Seconds, *Describe(Now.Appeared), *Describe(Now.Went));
			}
		}), Seconds, false);
		UE_LOG(LogBC, Display, TEXT("SIGHT: counting for %.0f s who appears or disappears before the eyes of a player."), Seconds);
	}

	FAutoConsoleCommandWithWorldAndArgs WatchCommand(TEXT("BC.Sight.Watch"), TEXT("BC.Sight.Watch <seconds, 180>: counts who appears or disappears before the eyes of a player nearer than 120 m, and writes SIGHT result into the log."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Watch));
}

bool BCSight::IsSeen(const UWorld* World, const FVector& Feet, const FAsk& Ask)
{
	double Metres = 0.0;
	return BCSightParts::CVarSightRule.GetValueOnGameThread() != 0 && BCSightParts::Look(World, Feet, Ask, Metres);
}

bool BCSight::IsStarting(const UWorld* World)
{
	if (!World || !World->HasBegunPlay() || World->GetTimeSeconds() < 4.0)
	{
		return true;
	}
	const APlayerController* Local = World->GetFirstPlayerController();
	return Local && Local->IsLocalController() && !Local->GetPawnOrSpectator();
}

void BCSight::Note(const UWorld* World, const TCHAR* What, const FVector& Feet, bool bAppears, const FAsk& Ask)
{
	double Metres = 0.0;
	if (IsStarting(World) || World->bIsTearingDown || !BCSightParts::Look(World, Feet, Ask, Metres))
	{
		return;
	}
	BCSightParts::FCounts& Now = BCSightParts::CountsOf(World);
	++Now.Sum;
	++(bAppears ? Now.Appeared : Now.Went).FindOrAdd(What);
	// A fault in every frame must not fill the log.
	if (++Now.Written <= 200)
	{
		UE_LOG(LogBC, Warning, TEXT("SIGHT %d: a %s %s before the eyes of a player, %.0f m away, at (%.0f, %.0f, %.0f)"), Now.Sum, What, bAppears ? TEXT("appears") : TEXT("disappears"), Metres, Feet.X, Feet.Y, Feet.Z);
	}
}

void BCSight::TakeAway(AActor* Actor, float Seconds)
{
	UWorld* World = Actor ? Actor->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	const TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
	// Bound to the actor: the timer ends with it.
	World->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateWeakLambda(Actor, [Actor, Handle]()
	{
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor);
		for (int32 Seat = 0; Car && Seat < Car->GetNumSeats(); ++Seat)
		{
			if (Car->GetOccupant(Seat))
			{
				Actor->GetWorldTimerManager().ClearTimer(*Handle);
				return;
			}
		}
		FAsk Ask;
		Ask.Ignore = Actor;
		Ask.Radius = Car ? 200.0 : 45.0;
		Ask.Range = Car ? 26000.0 : 12000.0;
		if (!IsSeen(Actor->GetWorld(), Actor->GetActorLocation() - FVector(0.0, 0.0, Car ? 0.0 : 92.0), Ask))
		{
			Actor->Destroy();
		}
	}), 1.f, true, FMath::Max(Seconds, 0.1f));
}

int32 BCSight::GetBreaches(const UWorld* World)
{
	return World ? BCSightParts::CountsOf(World).Sum : 0;
}
