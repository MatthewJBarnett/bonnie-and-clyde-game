#include "BCMarshalSubsystem.h"

#include "BCAITypes.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCSight.h"
#include "BCTestMap.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

bool UBCMarshalSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCMarshalSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCMarshalSubsystem, STATGROUP_Tickables);
}

void UBCMarshalSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// The automatic bank tests were tuned without him.
	bHere = InWorld.GetNetMode() != NM_Client && BCTestMap::IsTownGame(&InWorld) && !GIsAutomationTesting;
	if (!bHere)
	{
		return;
	}
	ReadBeat();
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Alarm = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Robbery.Alarm"), false);
	if (Events && Alarm.IsValid())
	{
		AlarmHandle = Events->Listen(Alarm, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCMarshalSubsystem::OnAlarm));
	}
}

void UBCMarshalSubsystem::Deinitialize()
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && AlarmHandle.IsValid())
	{
		Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Robbery.Alarm"), false), AlarmHandle);
	}
	AlarmHandle.Reset();
	Super::Deinitialize();
}

void UBCMarshalSubsystem::ReadBeat()
{
	const TCHAR* Section = TEXT("TownGame");
	GConfig->GetString(Section, TEXT("MarshalName"), Name, GGameIni);
	GConfig->GetFloat(Section, TEXT("MarshalFrom"), FromHour, GGameIni);
	GConfig->GetFloat(Section, TEXT("MarshalTo"), ToHour, GGameIni);
	float Difficulty = 1.f;
	GConfig->GetFloat(TEXT("/Script/BCLaw.BCLawSettings"), TEXT("Difficulty"), Difficulty, GGameIni);
	const bool bEasy = Difficulty < 0.8f;
	TArray<FString> Written;
	GConfig->GetArray(Section, TEXT("MarshalStops"), Written, GGameIni);
	for (const FString& Line : Written)
	{
		FStop Stop;
		FParse::Value(*Line, TEXT("Building="), Stop.Building);
		FParse::Value(*Line, TEXT("Seconds="), Stop.Seconds);
		FParse::Bool(*Line, TEXT("NearBank="), Stop.bNearBank);
		FParse::Value(*Line, TEXT("Line="), Stop.Line);
		if (bEasy && Stop.bNearBank)
		{
			continue;
		}
		Stop.Seconds *= bEasy ? 1.5f : 1.f;
		Stops.Add(Stop);
	}
}

bool UBCMarshalSubsystem::FindStops()
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	int32 Found = 0;
	for (FStop& Stop : Stops)
	{
		const FBCPlace* Place = Things && !Stop.bFound ? Things->FindPlace(Stop.Building) : nullptr;
		if (Place)
		{
			// On the pavement in front of the door, a step to the side, so that people can go in and out.
			const FVector Door = Place->GetDoorLocation();
			const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
			Stop.Place = Door + Out * 190.0 + FVector(-Out.Y, Out.X, 0.0) * 130.0;
			Stop.bFound = true;
		}
		Found += Stop.bFound ? 1 : 0;
	}
	return Found >= 2;
}

void UBCMarshalSubsystem::Begin()
{
	IBCAIService* People = IBCAIService::Get(this);
	// Where nobody sees him come. Everywhere somebody looks: Tick asks again in half a second.
	const bool bStarting = BCSight::IsStarting(GetWorld());
	At = Stops.IndexOfByPredicate([this, bStarting](const FStop& Stop) { return Stop.bFound && (bStarting || !BCSight::IsSeen(GetWorld(), Stop.Place)); });
	if (!People || !Stops.IsValidIndex(At))
	{
		return;
	}
	FBCAISpawn New;
	New.Transform = FTransform(FRotator::ZeroRotator, Stops[At].Place + FVector(0.0, 0.0, 95.0));
	New.Role = EBCAIRole::Police;
	New.Faction = EBCAIFaction::Police;
	New.Look = TEXT("police");
	New.Id = TEXT("grapevine_marshal");
	New.Name = Name;
	New.Weapon = TEXT("revolver");
	New.Seed = 1933;
	Marshal = People->SpawnNPC(New);
	Stay = Stops[At].Seconds;
	bWalking = false;
}

void UBCMarshalSubsystem::Walk()
{
	IBCAIPerson* Person = Cast<IBCAIPerson>(Marshal.Get());
	if (!Person)
	{
		return;
	}
	for (int32 Step = 0; Step < Stops.Num(); ++Step)
	{
		At = (At + 1) % Stops.Num();
		if (Stops[At].bFound)
		{
			break;
		}
	}
	bWalking = true;
	Stay = 120.f;
	const TWeakObjectPtr<UBCMarshalSubsystem> Weak(this);
	const int32 Goal = At;
	Person->CommandMove(Stops[At].Place, false, [Weak, Goal](bool bArrived)
	{
		UBCMarshalSubsystem* Self = Weak.Get();
		if (!Self || Self->At != Goal || !Self->bWalking)
		{
			return;
		}
		Self->bWalking = false;
		Self->Stay = bArrived ? Self->Stops[Goal].Seconds : 8.f;
		if (IBCAIPerson* Arrived = bArrived ? Cast<IBCAIPerson>(Self->Marshal.Get()) : nullptr; Arrived && !Self->Stops[Goal].Line.IsEmpty())
		{
			// He comes past here every few minutes: one remark at each place, once in an evening.
			Arrived->SayOneOf({ Self->Stops[Goal].Line }, false);
		}
	});
	// A shot, a gun in his face or a wound, and he decides for himself.
	Person->SetCommandSoft();
}

void UBCMarshalSubsystem::Warn()
{
	IBCAIPerson* Person = Cast<IBCAIPerson>(Marshal.Get());
	IBCAIService* Eyes = IBCAIService::Get(this);
	if (!Person || !Eyes || !Person->IsAliveAndUp() || Person->GetEnemyActor() || !GetWorld()->GetGameState())
	{
		return;
	}
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Body = Player ? Player->GetPawn() : nullptr;
		const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Body);
		const IBCAITarget* Seen = Cast<IBCAITarget>(Body);
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		const bool bGun = Arms && !Arms->IsHolstered() && Seen && Seen->IsGunOut();
		const bool bWanted = Law && Law->GetHeat(Player) >= 1.f && Law->GetCustody(Player) == EBCCustody::Free;
		if (!Arms || !Seen || (!bGun && !bWanted) || Seen->IsDowned() || FVector::DistSquared(Body->GetActorLocation(), Marshal->GetActorLocation()) > FMath::Square(1500.0) || !Eyes->CanSee(Marshal.Get(), Body, 1500.f))
		{
			continue;
		}
		// The law module decides what follows. He keeps the friendly greeting for later.
		if (!bGun)
		{
			Person->SayOneOf({ FString(TEXT("Stop! Police!")), FString(TEXT("Put your hands up!")), FString(TEXT("Stay right there!")) }, true);
			WarnedFor = 7.f;
			return;
		}
		Person->SayOneOf({ FString(TEXT("Put that gun away!")), FString(TEXT("Put that gun down, slowly!")), FString(TEXT("No guns in the street!")) }, true);
		WarnedFor = 7.f;
		SaidFor = FMath::Max(SaidFor, 30.f);
		return;
	}
}

void UBCMarshalSubsystem::Greet()
{
	IBCAIPerson* Person = Cast<IBCAIPerson>(Marshal.Get());
	const IBCAIService* Eyes = IBCAIService::Get(this);
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const IBCMissionsInterface* Jobs = IBCMissionsInterface::Get(this);
	if (!Person || SaidFor > 0.f || Person->GetEnemyActor())
	{
		return;
	}
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Body = Player ? Player->GetPawn() : nullptr;
		const IBCAITarget* Seen = Cast<IBCAITarget>(Body);
		// His good morning waits until somebody else has finished talking to them.
		if (!Body || !Seen || (Jobs && Jobs->IsListening(Player)) || Seen->IsGunOut() || Seen->IsMasked() || Seen->IsDowned() || (Law && Law->GetHeat(Player) >= 1.f) || FVector::DistSquared(Body->GetActorLocation(), Marshal->GetActorLocation()) > FMath::Square(420.0)
			|| (Eyes && !const_cast<IBCAIService*>(Eyes)->CanSee(Marshal.Get(), Body, 600.f)))
		{
			continue;
		}
		const ABCGameState* Clock = GetWorld()->GetGameState<ABCGameState>();
		const float Hour = Clock ? Clock->Hour : 12.f;
		const TCHAR* Part = Hour < 12.f ? TEXT("morning") : Hour < 18.f ? TEXT("afternoon") : TEXT("evening");
		static const TCHAR* const Later[] = { TEXT("Hello again. I hope you like Grapevine."), TEXT("If you need help, I'm here on Main Street until nine."), TEXT("Is everything all right?"), TEXT("Hello. Have you had anything to eat? The cafe's good."), TEXT("Watch your wallet. We've had a pickpocket here."), TEXT("Are you staying long in Grapevine?"), TEXT("I walk up and down this street all day, so I know everybody here."), TEXT("Tell me if you see anything strange, please."), TEXT("Hello. I'm only checking the doors."), TEXT("I've been marshal here for eleven years, and I like this town.") };
		Person->Say(Said == 0 ? FString::Printf(TEXT("Good %s. I'm %s. Please don't carry a gun in your hand in my town."), Part, *Name) : FString(Later[(Said - 1) % UE_ARRAY_COUNT(Later)]));
		++Said;
		SaidFor = 480.f;
		return;
	}
}

void UBCMarshalSubsystem::OnAlarm(const FBCEvent& Event)
{
	// 1 is a wire that only the police hear, and there is no telephone in his pocket. A bell and a cry he hears himself.
	IBCAIPerson* Person = Cast<IBCAIPerson>(Marshal.Get());
	const EBCAlarm Kind = static_cast<EBCAlarm>(FMath::RoundToInt32(Event.Amount));
	if (!Person || !Person->IsAliveAndUp() || Person->GetEnemyActor() || (Kind != EBCAlarm::Bell && Kind != EBCAlarm::Heard) || FVector::Dist2D(Event.Position, Marshal->GetActorLocation()) > 15000.0)
	{
		return;
	}
	Person->Say(TEXT("That's the alarm! Everybody get off the street!"));
	bWalking = false;
	Stay = 60.f;
	Person->CommandMove(Event.Position, true, [](bool) {});
	Person->SetCommandSoft();
}

void UBCMarshalSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bHere)
	{
		return;
	}
	Stay -= DeltaTime;
	SaidFor -= DeltaTime;
	WarnedFor -= DeltaTime;
	if ((LookIn -= DeltaTime) <= 0.f)
	{
		LookIn = 0.1f;
		if (WarnedFor <= 0.f)
		{
			Warn();
		}
	}
	if ((Wait -= DeltaTime) > 0.f)
	{
		return;
	}
	Wait = 0.5f;
	const ABCGameState* Clock = GetWorld()->GetGameState<ABCGameState>();
	if (!Clock || Stops.IsEmpty())
	{
		return;
	}
	const bool bOnDuty = Clock->Hour >= FromHour && Clock->Hour < ToHour;
	APawn* Body = Marshal.Get();
	IBCAIPerson* Person = Cast<IBCAIPerson>(Body);
	if (!Person)
	{
		// The town finds another one after three days.
		if (bOnDuty && (LostOn == INDEX_NONE || Clock->Day - LostOn >= 3) && FindStops())
		{
			LostOn = INDEX_NONE;
			Begin();
		}
		return;
	}
	if (!Person->IsAliveAndUp())
	{
		LostOn = Clock->Day;
		return;
	}
	if (Person->GetEnemyActor())
	{
		// He has other things to do. Afterwards he goes on from where he was going.
		bWalking = false;
		Stay = 6.f;
		return;
	}
	if (!bOnDuty)
	{
		// Home for the night, once nobody looks.
		BCSight::FAsk Ask;
		Ask.Ignore = Body;
		Ask.Never = 3000.0;
		if (!BCSight::IsSeen(GetWorld(), Body->GetActorLocation() - FVector(0.0, 0.0, 92.0), Ask))
		{
			Body->Destroy();
			Marshal.Reset();
		}
		return;
	}
	Greet();
	if (Stay <= 0.f)
	{
		Walk();
	}
}
