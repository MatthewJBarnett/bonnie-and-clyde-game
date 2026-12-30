#include "BCLawProps.h"

#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "BCModelAsset.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace BCLawProps
{
	static FDoRepLifetimeParams Push()
	{
		FDoRepLifetimeParams Params;
		Params.bIsPushBased = true;
		return Params;
	}

	/** Hangs the made model under Parent, or a plain shape of about the right size while there is none. Every machine does this for itself. */
	static void AddModel(AActor* Owner, USceneComponent* Parent, const TSoftObjectPtr<UBCModelAsset>& Asset, const TCHAR* Shape, const FVector& ShapeScale, const FVector& ShapeCentre)
	{
		const UBCModelAsset* Model = Asset.IsNull() ? nullptr : Asset.LoadSynchronous();
		if (Model)
		{
			Model->CreateComponents(Owner, Parent, TEXT("NoCollision"));
			return;
		}
		UStaticMeshComponent* Plain = NewObject<UStaticMeshComponent>(Owner);
		Plain->SetupAttachment(Parent);
		Plain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape));
		Plain->SetRelativeLocation(ShapeCentre);
		Plain->SetRelativeScale3D(ShapeScale);
		Plain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plain->RegisterComponent();
	}

	static const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	static const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
}

// ---- Telephone box

ABCLawPhoneBox::ABCLawPhoneBox()
{
	bReplicates = true;
	SetNetUpdateFrequency(2.f);
	SetNetCullDistanceSquared(FMath::Square(20000.f));
	NetDormancy = DORM_DormantAll;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Reach = CreateDefaultSubobject<UBoxComponent>(TEXT("Reach"));
	Reach->SetupAttachment(Root);
	// Blocks prompts; people brush past it.
	Reach->SetCollisionProfileName(BCCollision::UseVolume);
	LooseWire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LooseWire"));
	LooseWire->SetupAttachment(Root);
	LooseWire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LooseWire->SetVisibility(false);
}

void ABCLawPhoneBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, Key, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, Town, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, bPole, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawPhoneBox, bCut, Params);
}

void ABCLawPhoneBox::Setup(FName InKey, FName InTown, bool bInPole)
{
	Key = InKey;
	Town = InTown;
	bPole = bInPole;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, Key, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, Town, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, bPole, this);
}

void ABCLawPhoneBox::BeginPlay()
{
	Super::BeginPlay();
	bWasCut = bCut;
	ApplyLook();
	OnRep_Cut();
}

void ABCLawPhoneBox::ApplyLook()
{
	if (bLookApplied || Key.IsNone())
	{
		return;
	}
	bLookApplied = true;
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	// The pole stands on its foot; the box hangs with its middle at the origin, front along X.
	if (bPole)
	{
		BCLawProps::AddModel(this, Root, Settings->PhonePoleModel, BCLawProps::Cylinder, FVector(0.25, 0.25, 8.0), FVector(0.0, 0.0, 400.0));
	}
	else
	{
		BCLawProps::AddModel(this, Root, Settings->PhoneBoxModel, BCLawProps::Cube, FVector(0.14, 0.3, 0.42), FVector::ZeroVector);
	}
	Reach->SetRelativeLocation(bPole ? FVector(0.0, 0.0, 130.0) : FVector(10.0, 0.0, 0.0));
	Reach->SetBoxExtent(bPole ? FVector(28.0, 28.0, 90.0) : FVector(16.0, 30.0, 40.0));
	LooseWire->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, BCLawProps::Cylinder));
	LooseWire->SetRelativeScale3D(bPole ? FVector(0.012, 0.012, 6.0) : FVector(0.01, 0.01, 0.9));
	LooseWire->SetRelativeLocation(bPole ? FVector(0.0, 45.0, 350.0) : FVector(12.0, 0.0, -55.0));
}

void ABCLawPhoneBox::SetCut(bool bNewCut)
{
	if (HasAuthority() && bCut != bNewCut)
	{
		FlushNetDormancy();
		bCut = bNewCut;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawPhoneBox, bCut, this);
		OnRep_Cut();
	}
}

void ABCLawPhoneBox::OnRep_Setup()
{
	if (HasActorBegunPlay())
	{
		ApplyLook();
	}
}

void ABCLawPhoneBox::OnRep_Cut()
{
	LooseWire->SetVisibility(bCut);
	// Arriving later must not replay the snap.
	if (bCut && !bWasCut && HasActorBegunPlay())
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.LawFX.WireCut"), false), nullptr, this, GetActorLocation(), Key);
		}
	}
	bWasCut = bCut;
}

#define LOCTEXT_NAMESPACE "BCLaw"

FText ABCLawPhoneBox::GetInteractName() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FBCLocation* Place = Data ? Data->FindLocation(bPole ? Town : Key) : nullptr;
	if (!Place)
	{
		return LOCTEXT("Line", "Telephone line");
	}
	return FText::Format(bPole ? LOCTEXT("Trunk", "Trunk line out of {0}") : LOCTEXT("Box", "Telephone line to {0}"), FText::FromString(Place->Name));
}

bool ABCLawPhoneBox::GetInteractLocation(FVector& Out) const
{
	Out = GetActorLocation() + FVector(0.0, 0.0, bPole ? 140.0 : 0.0);
	return true;
}

void ABCLawPhoneBox::GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (!bCut)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = TEXT("cut_line");
		Option.Label = LOCTEXT("Cut", "Cut the line");
		Option.Hold = bPole ? 3.f : 1.8f;
		Option.Range = 240.f;
		Option.Clip = TEXT("work");
		Option.bCrime = true;
		if (bPole)
		{
			FBCInteractOption& Ear = Out.AddDefaulted_GetRef();
			Ear.Action = TEXT("listen");
			Ear.Label = LOCTEXT("Listen", "Clip on and listen");
			Ear.Hold = 2.f;
			Ear.Range = 240.f;
			Ear.Clip = TEXT("work");
			Ear.bCrime = true;
			Ear.Order = 1;
		}
	}
}

bool ABCLawPhoneBox::OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage)
{
	if (Action == TEXT("listen"))
	{
		IBCWordInterface* Word = IBCWordInterface::Get(this);
		OutMessage = LOCTEXT("Listening", "Stay by the pole. Whatever goes over this wire, you hear");
		return bPole && !bCut && Word && Word->Listen(By, Town);
	}
	UBCLawSubsystem* Law = GetWorld()->GetSubsystem<UBCLawSubsystem>();
	return Action == TEXT("cut_line") && Law && Law->IsReady() && Law->Witnesses().Cut(Law->OutlawOf(By), Key);
}

#undef LOCTEXT_NAMESPACE

// ---- Roadblock

ABCLawRoadblock::ABCLawRoadblock()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(40000.f));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		USceneComponent* Barrier = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Barrier%d"), Index));
		Barrier->SetupAttachment(Root);
		Barriers.Add(Barrier);

		UPointLightComponent* Lantern = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lantern%d"), Index));
		Lantern->SetupAttachment(Barrier);
		Lantern->SetRelativeLocation(FVector(14.0, 130.0, 96.0));
		// A red kerosene lantern: about 12 candela.
		Lantern->SetIntensityUnits(ELightUnits::Candelas);
		Lantern->SetIntensity(12.f);
		Lantern->SetLightColor(FLinearColor(1.f, 0.16f, 0.05f));
		Lantern->SetAttenuationRadius(1200.f);
		Lantern->SetCastShadows(false);
		Lanterns.Add(Lantern);
	}
	NailBoard = CreateDefaultSubobject<USceneComponent>(TEXT("NailBoard"));
	NailBoard->SetupAttachment(Root);
}

void ABCLawRoadblock::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, Width, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, OpenSide, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, bNails, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawRoadblock, Broken, Params);
}

void ABCLawRoadblock::Setup(float InWidth, int32 InOpenSide, bool bInNails)
{
	Width = FMath::Clamp(InWidth, 600.f, 1200.f);
	OpenSide = InOpenSide >= 0 ? 1 : -1;
	bNails = bInNails;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, Width, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, OpenSide, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, bNails, this);
}

void ABCLawRoadblock::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(HasAuthority());
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	for (USceneComponent* Barrier : Barriers)
	{
		BCLawProps::AddModel(this, Barrier, Settings->BarrierModel, BCLawProps::Cube, FVector(0.12, 3.0, 0.9), FVector(0.0, 0.0, 45.0));
	}
	BCLawProps::AddModel(this, NailBoard, Settings->NailBoardModel, BCLawProps::Cube, FVector(0.3, 2.8, 0.04), FVector(0.0, 0.0, 2.0));
	OnRep_Layout();
}

FVector ABCLawRoadblock::BarrierPlace(int32 Index) const
{
	return Index == 0 ? FVector(900.0, -OpenSide * Width * 0.25, 0.0) : FVector(1100.0, OpenSide * Width * 0.12, 0.0);
}

FVector ABCLawRoadblock::NailPlace() const
{
	return FVector(320.0, OpenSide * Width * 0.3, 0.0);
}

void ABCLawRoadblock::OnRep_Layout()
{
	for (int32 Index = 0; Index < Barriers.Num(); ++Index)
	{
		const bool bStanding = (Broken & (1 << Index)) == 0;
		// Knocked flat, pushed on a little.
		Barriers[Index]->SetRelativeLocation(BarrierPlace(Index) + FVector(bStanding ? 0.0 : -160.0, 0.0, bStanding ? 0.0 : 8.0));
		Barriers[Index]->SetRelativeRotation(bStanding ? FRotator::ZeroRotator : FRotator(86.0, 14.0, 0.0));
		Lanterns[Index]->SetVisibility(bStanding);
	}
	NailBoard->SetRelativeLocation(NailPlace());
	NailBoard->SetVisibility(bNails, true);
}

void ABCLawRoadblock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UBCVehicleServiceBase* Garage = UBCVehicleServiceBase::Get(this);
	if (!HasAuthority() || !Garage)
	{
		return;
	}
	TArray<APawn*> Cars;
	Garage->GetVehicles(Cars);
	for (APawn* Car : Cars)
	{
		if (!IsValid(Car) || FVector::DistSquared(Car->GetActorLocation(), GetActorLocation()) > FMath::Square(4000.0))
		{
			continue;
		}
		// The front bumper, now and at the last look.
		const FVector Bumper = Car->GetActorLocation() + Car->GetVelocity().GetSafeNormal2D() * 200.0;
		const FVector Now = GetActorTransform().InverseTransformPositionNoScale(Bumper);
		const FVector Before = LastPlaces.Contains(Car) ? LastPlaces.FindRef(Car) : Now;
		LastPlaces.Add(Car, Now);
		if (Car->GetVelocity().Size2D() < 300.0)
		{
			continue;
		}
		const auto Crossed = [&Now, &Before](const FVector& Place, double HalfAcross)
		{
			const bool bPassed = (Before.X - Place.X) * (Now.X - Place.X) <= 0.0 && Before.X != Now.X;
			const double Share = bPassed ? (Place.X - Before.X) / (Now.X - Before.X) : 0.0;
			// Half the width of a car on either side counts too.
			return bPassed && FMath::Abs(Before.Y + (Now.Y - Before.Y) * Share - Place.Y) < HalfAcross + 80.0;
		};
		for (int32 Index = 0; Index < Barriers.Num(); ++Index)
		{
			if ((Broken & (1 << Index)) == 0 && Crossed(BarrierPlace(Index), 150.0))
			{
				Broken |= static_cast<uint8>(1 << Index);
				MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawRoadblock, Broken, this);
				ForceNetUpdate();
				OnRep_Layout();
			}
		}
		IBCLawVehicleInterface* Tyres = bNails && Crossed(NailPlace(), 135.0) ? BCLaw::Find<IBCLawVehicleInterface>(Car) : nullptr;
		if (Tyres)
		{
			Tyres->BurstTyreNear(GetActorTransform().TransformPosition(NailPlace()));
		}
	}
}
