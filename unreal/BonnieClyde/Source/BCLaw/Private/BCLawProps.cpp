#include "BCLawProps.h"

#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "BCModelAsset.h"
#include "BCReady.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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
		if (!Asset.IsNull())
		{
			BCReady::Silent(FName(*Asset.ToString()), TEXT("A telephone, a barrier or a board with nails is a plain grey shape."));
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

// ---- The window of a cell

ABCLawBars::ABCLawBars()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(20000.f));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Whole = CreateDefaultSubobject<USceneComponent>(TEXT("Whole"));
	Whole->SetupAttachment(Root);
	Broken = CreateDefaultSubobject<USceneComponent>(TEXT("Broken"));
	Broken->SetupAttachment(Root);
}

void ABCLawBars::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	const FDoRepLifetimeParams Params = BCLawProps::Push();
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawBars, RopeCar, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawBars, bOpen, Params);
}

UStaticMeshComponent* ABCLawBars::AddPart(USceneComponent* Parent, bool bRound, const FVector& Place, const FRotator& Turn, const FVector& Metres, const FLinearColor& Colour)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bRound ? BCLawProps::Cylinder : BCLawProps::Cube));
	Part->SetRelativeLocationAndRotation(Place, Turn);
	Part->SetRelativeScale3D(Metres);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->RegisterComponent();
	if (UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		UMaterialInstanceDynamic* Painted = UMaterialInstanceDynamic::Create(Plain, this);
		Painted->SetVectorParameterValue(TEXT("Color"), Colour);
		Part->SetMaterial(0, Painted);
	}
	return Part;
}

void ABCLawBars::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		// X points out of the wall. The street is about 55 cm below the middle of the window.
		const FLinearColor Dark(0.004f, 0.004f, 0.005f);
		const FLinearColor Iron(0.05f, 0.045f, 0.04f);
		const FLinearColor Stone(0.36f, 0.32f, 0.27f);
		const FLinearColor Hemp(0.42f, 0.31f, 0.17f);
		AddPart(Whole, false, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.02, 1.0, 0.5), Dark);
		AddPart(Whole, false, FVector(2.0, 0.0, 29.0), FRotator::ZeroRotator, FVector(0.10, 1.2, 0.10), Stone);
		AddPart(Whole, false, FVector(2.0, 0.0, -29.0), FRotator::ZeroRotator, FVector(0.14, 1.2, 0.10), Stone);
		for (int32 Index = 0; Index < 6; ++Index)
		{
			AddPart(Whole, true, FVector(3.0, -40.0 + Index * 16.0, 0.0), FRotator::ZeroRotator, FVector(0.028, 0.028, 0.5), Iron);
		}
		AddPart(Broken, false, FVector(-1.0, 0.0, 4.0), FRotator::ZeroRotator, FVector(0.02, 1.25, 0.95), Dark);
		// The same rubble on every machine.
		FRandomStream Dice(77);
		for (int32 Index = 0; Index < 22; ++Index)
		{
			const double Size = Dice.FRandRange(0.06f, 0.22f);
			AddPart(Broken, false, FVector(Dice.FRandRange(20.f, 190.f), Dice.FRandRange(-95.f, 95.f), -55.0 + Size * 40.0), FRotator(Dice.FRandRange(-25.f, 25.f), Dice.FRandRange(0.f, 360.f), Dice.FRandRange(-25.f, 25.f)),
				FVector(Size, Size * 1.6, Size * 0.8), Stone * Dice.FRandRange(0.7f, 1.1f));
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			AddPart(Broken, true, FVector(110.0 + Index * 34.0, -30.0 + Index * 25.0, -52.0), FRotator(90.0, Dice.FRandRange(0.f, 180.f), 0.0), FVector(0.028, 0.028, 0.5), Iron);
		}
		for (int32 Index = 0; Index < 10; ++Index)
		{
			RopeParts.Add(AddPart(Root, true, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.03, 0.03, 0.1), Hemp));
		}
	}
	OnRep_Open();
	OnRep_Rope();
}

void ABCLawBars::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AActor* Old = Rim.Get())
	{
		Old->Destroy();
	}
	Super::EndPlay(Reason);
}

void ABCLawBars::SetRope(AActor* Car)
{
	if (HasAuthority() && RopeCar != Car)
	{
		RopeCar = Car;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawBars, RopeCar, this);
		ForceNetUpdate();
		OnRep_Rope();
	}
}

void ABCLawBars::SetOpen(bool bNewOpen, const FVector& Push)
{
	if (!HasAuthority() || bOpen == bNewOpen)
	{
		return;
	}
	bOpen = bNewOpen;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawBars, bOpen, this);
	ForceNetUpdate();
	OnRep_Open();
	if (AActor* Old = Rim.Get())
	{
		Old->Destroy();
	}
	Rim = nullptr;
	IBCCombatWorldInterface* Combat = bOpen ? IBCCombatWorldInterface::Get(GetWorld()) : nullptr;
	if (Combat)
	{
		Rim = Combat->BreakWall(FTransform(GetActorRotation(), GetActorLocation() + GetActorForwardVector() * 4.0 + FVector(0.0, 0.0, 4.0)), FVector(5.0, 72.0, 56.0), Push);
	}
}

void ABCLawBars::OnRep_Open()
{
	Whole->SetVisibility(!bOpen, true);
	Broken->SetVisibility(bOpen, true);
}

void ABCLawBars::OnRep_Rope()
{
	const bool bShown = IsValid(RopeCar) && RopeParts.Num() > 0;
	for (UStaticMeshComponent* Part : RopeParts)
	{
		Part->SetVisibility(bShown);
	}
	SetActorTickEnabled(bShown);
	if (bShown)
	{
		Tick(0.f);
	}
}

void ABCLawBars::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsValid(RopeCar))
	{
		OnRep_Rope();
		return;
	}
	const FVector From = GetActorLocation() + GetActorForwardVector() * 6.0;
	// The bumper that is nearer to the wall.
	const FVector Along = RopeCar->GetActorForwardVector() * 200.0;
	const FVector Middle = RopeCar->GetActorLocation();
	const bool bFront = FVector::DistSquared(Middle + Along, From) < FVector::DistSquared(Middle - Along, From);
	FVector To = Middle + (bFront ? Along : -Along);
	To.Z = From.Z - 5.0;
	// Fifty feet are never short of that: it hangs through until the car has taken up what is over.
	const double Slack = FMath::Clamp((1300.0 - FVector::Dist(From, To)) / 1300.0, 0.0, 1.0) * 46.0;
	const auto PointAt = [&From, &To, Slack](double Share) { return FMath::Lerp(From, To, Share) - FVector(0.0, 0.0, Slack * 4.0 * Share * (1.0 - Share)); };
	const int32 Count = RopeParts.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector A = PointAt(static_cast<double>(Index) / Count);
		const FVector B = PointAt(static_cast<double>(Index + 1) / Count);
		RopeParts[Index]->SetWorldLocationAndRotation((A + B) * 0.5, FRotationMatrix::MakeFromZ(B - A).Rotator());
		RopeParts[Index]->SetWorldScale3D(FVector(0.03, 0.03, FVector::Dist(A, B) / 100.0 + 0.01));
	}
}
