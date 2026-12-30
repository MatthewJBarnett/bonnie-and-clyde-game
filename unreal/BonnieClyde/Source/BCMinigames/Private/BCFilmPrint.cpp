#include "BCFilmPrint.h"

#include "BCCollision.h"
#include "BCFilmComponent.h"
#include "BCFilmPlayerComponent.h"
#include "BCGameFramework.h"
#include "BCMinigamePlayerComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

ABCFilmPrint::ABCFilmPrint()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	SetNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(3000.f));
	NetDormancy = DORM_DormantAll;

	Touch = CreateDefaultSubobject<UBoxComponent>(TEXT("Touch"));
	Touch->SetBoxExtent(FVector(6.f, 12.f, 9.f));
	Touch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Touch->SetCollisionResponseToAllChannels(ECR_Ignore);
	Touch->SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);
	RootComponent = Touch;
	Card = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Card"));
	Card->SetupAttachment(Touch);
	Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Card->SetCastShadow(false);
	// The plane of the engine is a metre wide and looks up. Here it looks along X, away from the wall: 11 by 6.4 cm.
	Card->SetRelativeRotation(FRotationMatrix::MakeFromXY(FVector(0.0, -1.0, 0.0), FVector(0.0, 0.0, -1.0)).Rotator());
	Card->SetRelativeScale3D(FVector(0.11, 0.064, 1.0));
}

void ABCFilmPrint::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCFilmPrint, Item);
}

void ABCFilmPrint::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		Card->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		if (UMaterialInstanceDynamic* Paper = Card->CreateDynamicMaterialInstance(0))
		{
			Paper->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.42f, 0.39f, 0.33f));
		}
	}
}

FText ABCFilmPrint::GetInteractName() const
{
	return FText::FromString(TEXT("Photograph"));
}

void ABCFilmPrint::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	FBCInteractOption& See = Out.AddDefaulted_GetRef();
	See.Action = TEXT("film_look");
	See.Label = FText::FromString(TEXT("Look at the picture"));
	FBCInteractOption& Off = Out.AddDefaulted_GetRef();
	Off.Action = TEXT("film_off");
	Off.Label = FText::FromString(TEXT("Take it down"));
	Off.Hold = 0.5f;
	Off.Order = 1;
}

bool ABCFilmPrint::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	APlayerState* Player = UBCMinigamePlayerComponent::GetPlayerOf(By);
	const APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	if (Action == TEXT("film_look"))
	{
		if (UBCFilmPlayerComponent* Hands = Controller ? Controller->FindComponentByClass<UBCFilmPlayerComponent>() : nullptr)
		{
			Hands->ClientLook(Item);
		}
		return true;
	}
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (Action != TEXT("film_off") || !Player || !Economy || IsActorBeingDestroyed() || !Economy->GiveItem(Player, Item, 1))
	{
		return false;
	}
	// The film component sees that it is gone and forgets the place.
	Destroy();
	return true;
}
