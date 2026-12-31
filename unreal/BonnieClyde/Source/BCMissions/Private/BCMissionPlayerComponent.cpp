#include "BCMissionPlayerComponent.h"

#include "BCInputSubsystem.h"
#include "BCMissionRun.h"
#include "BCMissionsComponent.h"
#include "BCMissionWorld.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputAction.h"

UBCMissionPlayerComponent::UBCMissionPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
	// The controller itself only exists on the server and with its owner, so nobody else hears of this.
	SetIsReplicatedByDefault(true);
}

UBCMissionPlayerComponent* UBCMissionPlayerComponent::Get(const APlayerController* Player)
{
	return Player ? Player->FindComponentByClass<UBCMissionPlayerComponent>() : nullptr;
}

void UBCMissionPlayerComponent::BeginPlay()
{
	Super::BeginPlay();
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (!Controller || (GetOwner()->HasAuthority() && !Controller->IsLocalController()))
	{
		SetComponentTickEnabled(false);
	}
}

void UBCMissionPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// The input component appears some time after the controller.
	BindKeys();
	if (bBound)
	{
		SetComponentTickEnabled(false);
	}
}

void UBCMissionPlayerComponent::BindKeys()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(this);
	UEnhancedInputComponent* Input = Controller && Controller->IsLocalController() ? Cast<UEnhancedInputComponent>(Controller->InputComponent) : nullptr;
	if (bBound || !Input || !Keys)
	{
		return;
	}
	bBound = true;
	// Whichever of these the current mapping context lets through.
	for (const FName Action : { BCInput::MenuBack, BCInput::Jump })
	{
		if (const UInputAction* Found = Keys->GetAction(Action))
		{
			Input->BindAction(Found, ETriggerEvent::Started, this, &UBCMissionPlayerComponent::OnSkip);
		}
	}
	if (const UInputAction* Click = Keys->GetAction(BCInput::Fire))
	{
		Input->BindAction(Click, ETriggerEvent::Started, this, &UBCMissionPlayerComponent::OnClick);
	}
	if (const UInputAction* Skip = Keys->GetAction(BCInput::SkipScene))
	{
		// Held, so that somebody who only pressed a key once too often does not miss the scene.
		Input->BindAction(Skip, ETriggerEvent::Triggered, this, &UBCMissionPlayerComponent::OnSkipHeld);
	}
}

void UBCMissionPlayerComponent::OnSkipHeld(const FInputActionInstance& Key)
{
	// Once each time that it is held: the next scene is not skipped by the same press.
	const float Now = Key.GetElapsedTime();
	const float Before = Now < SkipHeld ? 0.f : SkipHeld;
	SkipHeld = Now;
	if (Before < 0.5f && Now >= 0.5f)
	{
		OnSkip();
	}
}

void UBCMissionPlayerComponent::OnClick()
{
	// With a gun in the hand a click is a shot.
	const UBCMissionsComponent* Missions = GetMissions();
	const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(BCMissionWorld::PersonOf(GetPlayer()));
	if (Missions && Missions->IsListening(GetPlayer()) && (!Arms || Arms->IsHolstered()))
	{
		OnSkip();
	}
}

void UBCMissionPlayerComponent::OnSkip()
{
	const UBCMissionsComponent* Missions = GetMissions();
	const ABCMissionRun* Run = Missions ? Missions->FindRunOf(GetPlayer()) : nullptr;
	const FBCStageDef* Stage = Run ? Run->GetStage() : nullptr;
	if (!Stage || Run->SkipSerial == 0 || (Stage->Type != EBCStageType::Cutscene && !Run->IsListening()))
	{
		return;
	}
	if (Stage->Type == EBCStageType::Cutscene && !Run->IsViewer(GetPlayer()))
	{
		return;
	}
	ServerSkip(Run->Serial, Run->SkipSerial);
}

APlayerState* UBCMissionPlayerComponent::GetPlayer() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? Controller->PlayerState.Get() : nullptr;
}

UBCMissionsComponent* UBCMissionPlayerComponent::GetMissions() const
{
	return UBCMissionsComponent::Get(this);
}

bool UBCMissionPlayerComponent::Allow()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - Window > 1.0)
	{
		Window = Now;
		Calls = 0;
	}
	return ++Calls <= 12 && GetPlayer() && GetMissions();
}

namespace
{
	ABCMissionRun* FindRun(const UBCMissionsComponent* Missions, int32 Serial)
	{
		for (ABCMissionRun* Run : Missions->GetRuns())
		{
			if (Run && Run->Serial == Serial)
			{
				return Run;
			}
		}
		return nullptr;
	}
}

void UBCMissionPlayerComponent::ServerVote_Implementation(int32 RunSerial, int32 BallotSerial, uint8 Option)
{
	if (ABCMissionRun* Run = Allow() ? FindRun(GetMissions(), RunSerial) : nullptr)
	{
		Run->CastVote(GetPlayer(), BallotSerial, Option);
	}
}

void UBCMissionPlayerComponent::ServerSkip_Implementation(int32 RunSerial, int32 ForSerial)
{
	if (ABCMissionRun* Run = Allow() ? FindRun(GetMissions(), RunSerial) : nullptr)
	{
		Run->VoteSkip(GetPlayer(), ForSerial);
	}
}

void UBCMissionPlayerComponent::ServerStepOut_Implementation(int32 RunSerial, bool bOut)
{
	if (ABCMissionRun* Run = Allow() ? FindRun(GetMissions(), RunSerial) : nullptr)
	{
		Run->StepOut(GetPlayer(), bOut);
	}
}

void UBCMissionPlayerComponent::ServerAccept_Implementation(FName MissionId)
{
	if (Allow())
	{
		GetMissions()->AcceptOffer(GetPlayer(), MissionId);
	}
}

void UBCMissionPlayerComponent::ServerRefuse_Implementation(FName MissionId)
{
	if (Allow())
	{
		GetMissions()->RefuseOffer(MissionId);
	}
}

void UBCMissionPlayerComponent::ServerChapter_Implementation(bool bNow)
{
	if (Allow())
	{
		GetMissions()->AnswerChapter(GetPlayer(), bNow);
	}
}

void UBCMissionPlayerComponent::ServerWait_Implementation(int32 CallSerial, bool bAgree)
{
	if (Allow())
	{
		GetMissions()->AnswerWait(GetPlayer(), CallSerial, bAgree);
	}
}

void UBCMissionPlayerComponent::ServerJoin_Implementation(int32 RunSerial)
{
	if (Allow())
	{
		GetMissions()->JoinRun(GetPlayer(), RunSerial);
	}
}

void UBCMissionPlayerComponent::ServerLeave_Implementation(int32 RunSerial)
{
	ABCMissionRun* Run = Allow() ? FindRun(GetMissions(), RunSerial) : nullptr;
	if (!Run || !Run->IsMember(GetPlayer()))
	{
		return;
	}
	if (Run->Members.Num() <= 1)
	{
		Run->GiveUp();
	}
	else
	{
		Run->RemoveMember(GetPlayer(), true);
	}
}

void UBCMissionPlayerComponent::ServerCollect_Implementation(int32 Index)
{
	if (Allow())
	{
		GetMissions()->Collect(GetPlayer(), Index);
	}
}

void UBCMissionPlayerComponent::ClientTownTitle_Implementation()
{
	if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetOwner()))
	{
		UI->ShowTitleCard(TEXT("GRAPEVINE, TEXAS 1933"), FString(), 4.f);
	}
}

void UBCMissionPlayerComponent::ClientOffer_Implementation(FName MissionId)
{
	if (UBCMissionsComponent* Missions = GetMissions())
	{
		Missions->ShowOffer(MissionId);
	}
}
