#include "BCReadySubsystem.h"

#include "BCEventSubsystem.h"
#include "BCReady.h"
#include "BCTestMap.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCUIInterface.h"

bool UBCReadySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCReadySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCReadySubsystem, STATGROUP_Tickables);
}

void UBCReadySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	bHere = InWorld.GetNetMode() != NM_DedicatedServer && BCTestMap::IsTownGame(&InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	BCReady::Watch(TEXT("settings"), this, [](FString& Words) { return BCReady::CheckSettings(Words); });
	BCReady::Watch(TEXT("nothing missing"), this, [](FString& Words) { return BCReady::CheckSilent(Words); });
	BCReady::Watch(TEXT("ground"), this, [this](FString& Words)
	{
		const APawn* Body = Person.Get();
		if (!Body)
		{
			Words = TEXT("there is nobody to stand on it");
			return BCReady::EAnswer::No;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCReadyGround), false, Body);
		FHitResult Hit;
		const FVector From = Body->GetActorLocation();
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, From, From - FVector(0.0, 0.0, 600.0), ECC_Visibility, Params);
		Words = bHit ? FString::Printf(TEXT("%.0f cm under the middle of the body"), Hit.Distance) : FString(TEXT("nothing solid within six metres under the player"));
		return bHit ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCReady::Watch(TEXT("events"), this, [this](FString& Words)
	{
		struct FEar
		{
			const TCHAR* Tag;
			const TCHAR* Missed;
			bool bServer;
		};
		static const FEar Ears[] = {
			{ TEXT("BC.Event.CombatFX"), TEXT("guns are not heard"), false },
			{ TEXT("BC.Event.CharacterFX"), TEXT("steps are not heard"), false },
			{ TEXT("BC.Event.VehicleFX"), TEXT("horns and crashes are not heard"), false },
			{ TEXT("BC.Event.AI.Speech"), TEXT("what people say is neither heard nor written"), false },
			{ TEXT("BC.Event.MissionFX"), TEXT("scenes have no voices and no music"), false },
			{ TEXT("BC.Event.Combat"), TEXT("nobody in the street notices a fight"), true },
			{ TEXT("BC.Event.Combat.Shot"), TEXT("the police do not hear shots"), true },
			{ TEXT("BC.Event.Combat.Threatened"), TEXT("nobody can be robbed"), true },
			{ TEXT("BC.Event.Robbery"), TEXT("jobs do not notice a robbery"), true } };
		const UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
		TArray<FString> Lost;
		int32 Heard = 0;
		for (const FEar& Ear : Ears)
		{
			if (Ear.bServer && GetWorld()->GetNetMode() == NM_Client)
			{
				continue;
			}
			if (Events && Events->HasListener(FGameplayTag::RequestGameplayTag(Ear.Tag, false)))
			{
				++Heard;
			}
			else
			{
				Lost.Add(FString(Ear.Tag) + TEXT(": ") + Ear.Missed);
			}
		}
		Words = Lost.IsEmpty() ? FString::Printf(TEXT("%d kinds, each has somebody who listens"), Heard) : TEXT("nobody listens to ") + FString::Join(Lost, TEXT("; "));
		return Lost.IsEmpty() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
}

void UBCReadySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const APlayerController* Player = bHere ? GetWorld()->GetFirstPlayerController() : nullptr;
	const UBCUIServiceBase* UI = Player ? UBCUIServiceBase::Get(Player) : nullptr;
	if (!Player || !Player->IsLocalController() || (UI && (UI->IsInTitle() || UI->IsPreparing())))
	{
		return;
	}
	const IBCPlayerInterface* Mine = Cast<IBCPlayerInterface>(Player);
	const APawn* Now = Mine ? Mine->GetPlayerCharacter() : nullptr;
	if (Now != Person.Get())
	{
		Person = Now;
		Since = Free = 0.f;
		bWritten = false;
	}
	if (bWritten)
	{
		return;
	}
	const float Step = FMath::Min(DeltaTime, 0.1f);
	Since += Step;
	Free += Now && !Mine->IsInputBlocked() ? Step : 0.f;
	// A scene or a page may be up at the start. Never later than after a minute and a half: a scene that does not end is a fault as well.
	if (Free > 20.f || Since > 90.f)
	{
		bWritten = true;
		BCReady::Write(FString::Printf(TEXT("%s, %.0f s in the town, %.0f of them free"), Now ? *Now->GetName() : TEXT("nobody"), Since, Free));
	}
}
