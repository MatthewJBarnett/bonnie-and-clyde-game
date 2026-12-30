#include "BCNPCController.h"

#include "BCAISettings.h"
#include "BCAITypes.h"
#include "BCBrainComponent.h"
#include "BCNPCCharacter.h"
#include "Components/StateTreeComponent.h"
#include "Misc/PackageName.h"
#include "Navigation/PathFollowingComponent.h"
#include "StateTree.h"
#include "StateTreeEvents.h"
#include "UObject/SoftObjectPath.h"

ABCNPCController::ABCNPCController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bWantsPlayerState = false;
	bSetControlRotationFromPawnOrientation = true;
	Brain = CreateDefaultSubobject<UBCBrainComponent>(TEXT("Brain"));
}

void ABCNPCController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Brain->SetPerson(Cast<ABCNPCCharacter>(InPawn));
}

void ABCNPCController::OnUnPossess()
{
	if (Tree)
	{
		Tree->StopLogic(TEXT("The person is gone"));
	}
	Brain->SetPerson(nullptr);
	Super::OnUnPossess();
}

bool ABCNPCController::StartTree(const FString& TreeName)
{
	const FString Path = UBCAISettings::Get().StateTreeFolder / TreeName + TEXT(".") + TreeName;
	// Looked for once: asking the disk for a file that is not there costs time with every person.
	static TMap<FString, bool> Known;
	bool* Exists = Known.Find(TreeName);
	if (!Exists)
	{
		Exists = &Known.Add(TreeName, FPackageName::DoesPackageExist(UBCAISettings::Get().StateTreeFolder / TreeName));
	}
	if (!*Exists)
	{
		return false;
	}
	UStateTree* Asset = TSoftObjectPtr<UStateTree>(FSoftObjectPath(Path)).LoadSynchronous();
	if (!Asset || !Asset->IsReadyToRun())
	{
		return false;
	}
	Tree = NewObject<UStateTreeComponent>(this, TEXT("Tree"));
	Tree->SetStartLogicAutomatically(false);
	Tree->SetStateTree(Asset);
	// Its tasks do nothing between two events, and nobody notices a tenth of a second.
	Tree->SetComponentTickInterval(0.1f);
	Tree->RegisterComponent();
	Tree->StartLogic();
	return Tree->IsRunning();
}

void ABCNPCController::SendRethink()
{
	if (Tree && Tree->IsRunning())
	{
		Tree->SendStateTreeEvent(FStateTreeEvent(BCAITags::Rethink));
	}
}

void ABCNPCController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);
	Brain->OnMoveDone(Result.IsSuccess());
}
