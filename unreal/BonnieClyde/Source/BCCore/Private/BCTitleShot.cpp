#include "BCTitleShot.h"

#include "BCGameFramework.h"
#include "BCLog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace BCTitle
{
	TAutoConsoleVariable<int32> CVarShot(TEXT("bc.Title.Shot"), 1, TEXT("1: the slow morning shot behind the title page. 0: what the player's own camera sees."), ECVF_Default);

	bool Pair(const FJsonObject& Object, const TCHAR* Field, FVector2D& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object.TryGetArrayField(Field, Values) || Values->Num() < 2)
		{
			return false;
		}
		Out = FVector2D((*Values)[0]->AsNumber(), (*Values)[1]->AsNumber());
		return true;
	}

	double Ground(const UObject* Context, const FVector2D& Spot)
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(Context);
		return Map && Map->IsReady() ? Map->GetGroundHeight(Spot.X, Spot.Y) : 0.0;
	}
}

bool UBCTitleShot::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCTitleShot::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCTitleShot, STATGROUP_Tickables);
}

bool UBCTitleShot::Read()
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	const FString File = FPaths::ProjectContentDir() / TEXT("Data/Look/title.json");
	if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		UE_LOG(LogBC, Warning, TEXT("Title: %s is missing or damaged, the player's camera stays"), *File);
		return false;
	}
	const FJsonObject& Json = *Root;
	if (!BCTitle::Pair(Json, TEXT("from"), Plan.From) || !BCTitle::Pair(Json, TEXT("to"), Plan.To))
	{
		return false;
	}
	if (!BCTitle::Pair(Json, TEXT("body"), Plan.Body))
	{
		Plan.Body = Plan.From;
	}
	BCTitle::Pair(Json, TEXT("keeperFrom"), Plan.KeeperFrom);
	BCTitle::Pair(Json, TEXT("carFrom"), Plan.CarFrom);
	BCTitle::Pair(Json, TEXT("carTo"), Plan.CarTo);
	Json.TryGetNumberField(TEXT("up"), Plan.Up);
	Json.TryGetNumberField(TEXT("upTo"), Plan.UpTo);
	Json.TryGetNumberField(TEXT("yaw"), Plan.Yaw);
	Json.TryGetNumberField(TEXT("pitch"), Plan.Pitch);
	Json.TryGetNumberField(TEXT("fov"), Plan.Fov);
	Json.TryGetNumberField(TEXT("seconds"), Plan.Seconds);
	Json.TryGetNumberField(TEXT("afterSunrise"), Plan.AfterSunrise);
	Json.TryGetNumberField(TEXT("clock"), Plan.Clock);
	Json.TryGetNumberField(TEXT("fstop"), Plan.Stop);
	Json.TryGetNumberField(TEXT("focus"), Plan.Focus);
	Json.TryGetNumberField(TEXT("keeperAfter"), Plan.KeeperAfter);
	Json.TryGetNumberField(TEXT("carSpeed"), Plan.CarSpeed);
	Json.TryGetNumberField(TEXT("carAfter"), Plan.CarAfter);
	Json.TryGetNumberField(TEXT("carEvery"), Plan.CarEvery);
	Json.TryGetNumberField(TEXT("day"), Plan.Day);
	FString Name;
	if (Json.TryGetStringField(TEXT("opens"), Name))
	{
		Plan.Opens = FName(*Name);
	}
	Plan.Keeper = Json.TryGetStringField(TEXT("keeper"), Name) ? FName(*Name) : FName(TEXT("man_town"));
	TArray<FString> Models;
	Json.TryGetStringArrayField(TEXT("cars"), Models);
	Plan.Cars.Reset();
	for (const FString& Model : Models)
	{
		Plan.Cars.Add(FName(*Model));
	}
	return true;
}

void UBCTitleShot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(this);
	APlayerController* Player = World->GetFirstPlayerController();
	// Only alone and only on this computer: a town that friends walk about in keeps its own hour.
	const bool bWant = Screen && Screen->IsInTitle() && !Screen->IsPreparing() && Player && World->GetNetMode() == NM_Standalone && BCTitle::CVarShot.GetValueOnGameThread() != 0;
	if (!bWant)
	{
		if (bRunning)
		{
			End();
		}
		return;
	}
	if (!bRunning)
	{
		if (bRefused || !Begin(*Player))
		{
			return;
		}
	}
	Age += DeltaTime;
	MoveCamera();
	TickKeeper();
	TickCar();
}

bool UBCTitleShot::Begin(APlayerController& Player)
{
	UWorld* World = GetWorld();
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	ABCGameState* State = World->GetGameState<ABCGameState>();
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
	APawn* Pawn = Player.GetPawn();
	if (!Map)
	{
		// A test map has no Main Street.
		bRefused = true;
		return false;
	}
	if (!Map->IsReady() || !State || !Sky || !Pawn)
	{
		return false;
	}
	if (!Read())
	{
		bRefused = true;
		return false;
	}
	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Always.ObjectFlags |= RF_Transient;
	Camera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Always);
	if (!Camera)
	{
		bRefused = true;
		return false;
	}
	UCameraComponent* Lens = Camera->GetCameraComponent();
	Lens->bConstrainAspectRatio = false;
	Lens->SetFieldOfView(static_cast<float>(Plan.Fov));
	if (Plan.Stop > 0.0)
	{
		Lens->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
		Lens->PostProcessSettings.DepthOfFieldFstop = static_cast<float>(Plan.Stop);
		Lens->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
		Lens->PostProcessSettings.DepthOfFieldFocalDistance = static_cast<float>(Plan.Focus);
	}

	DayWas = State->Day;
	HourWas = State->Hour;
	DatesWere = State->GetDateMarks();
	ScaleWas = State->TimeScale;
	// The sun rises at another hour on another day, so the day comes first.
	State->SetClock(Plan.Day, 6.f, true);
	float Rise = 5.6f;
	float Set = 19.3f;
	Sky->GetSunTimes(Rise, Set);
	State->SetClock(Plan.Day, Rise + static_cast<float>(Plan.AfterSunrise), true);
	State->SetTimeScale(static_cast<float>(Plan.Clock));
	if (IBCEnvironmentInterface* Weather = IBCEnvironmentInterface::Get(this))
	{
		Weather->SetWeather(EBCWeather::Clear, 0.f, FVector(Plan.From, 0.0), true);
	}

	// People and traffic live around the body, so it waits behind the camera, unseen.
	Hidden = Pawn;
	HiddenAt = Pawn->GetActorLocation();
	Pawn->SetActorHiddenInGame(true);
	Pawn->SetActorLocation(FVector(Plan.Body, BCTitle::Ground(this, Plan.Body) + 110.0), false, nullptr, ETeleportType::TeleportPhysics);

	if (IBCAIService* Street = IBCAIService::Get(this))
	{
		// No parked truck before the lens.
		Street->KeepParkingFree(FVector(Plan.From, BCTitle::Ground(this, Plan.From)), 1400.f, 600.f, { Player.PlayerState });
	}

	Viewer = &Player;
	Age = 0.0;
	KeeperSince = 0.0;
	NextCar = Plan.CarAfter;
	CarsMade = 0;
	Keeper = EKeeper::NotYet;
	bRunning = true;
	MoveCamera();
	Player.SetViewTarget(Camera);
	return true;
}

void UBCTitleShot::End()
{
	bRunning = false;
	if (APawn* Person = Shopkeeper.Get())
	{
		Person->Destroy();
	}
	Shopkeeper.Reset();
	RemoveCar();
	if (APawn* Pawn = Hidden.Get())
	{
		Pawn->SetActorHiddenInGame(false);
		Pawn->SetActorLocation(HiddenAt, false, nullptr, ETeleportType::TeleportPhysics);
	}
	Hidden.Reset();
	if (ABCGameState* State = GetWorld()->GetGameState<ABCGameState>())
	{
		State->SetClock(DayWas, HourWas, true);
		State->SetDateMarks(DatesWere);
		State->SetTimeScale(ScaleWas);
	}
	if (IBCEnvironmentInterface* Weather = IBCEnvironmentInterface::Get(this))
	{
		Weather->ClearWeather();
	}
	if (APlayerController* Player = Viewer.Get())
	{
		if (Player->GetViewTarget() == Camera && Player->GetPawn())
		{
			Player->SetViewTarget(Player->GetPawn());
		}
	}
	if (Camera)
	{
		Camera->Destroy();
		Camera = nullptr;
	}
}

void UBCTitleShot::MoveCamera()
{
	if (!Camera)
	{
		return;
	}
	// There and back without a cut: it is slowest where it turns, so nobody sees it turn.
	const double Along = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_PI * Age / FMath::Max(10.0, Plan.Seconds));
	const FVector2D Spot = FMath::Lerp(Plan.From, Plan.To, Along);
	const double Low = FMath::Lerp(BCTitle::Ground(this, Plan.From), BCTitle::Ground(this, Plan.To), Along);
	// The breath of whoever holds it: two millimetres and a twentieth of a degree.
	const double Breath = FMath::Sin(Age * 0.9) * 0.2;
	Camera->SetActorLocationAndRotation(FVector(Spot, Low + FMath::Lerp(Plan.Up, Plan.UpTo, Along) + Breath), FRotator(Plan.Pitch + 0.05 * FMath::Sin(Age * 0.53), Plan.Yaw + 0.05 * FMath::Sin(Age * 0.37), 0.0));
	APlayerController* Player = Viewer.Get();
	if (Player && Player->GetViewTarget() != Camera)
	{
		// A new body takes the view with it.
		Player->SetViewTarget(Camera);
	}
}

void UBCTitleShot::TickKeeper()
{
	IBCAIService* People = IBCAIService::Get(this);
	const UBCBuildingService* Houses = UBCBuildingService::Get(this);
	const FBCBuildingInfo* House = Houses && !Plan.Opens.IsNone() ? Houses->FindBuilding(Plan.Opens) : nullptr;
	if (Keeper == EKeeper::Done || !People || !House)
	{
		return;
	}
	// Entrance: on the pavement before the main door, looking in.
	const FVector Step = House->Entrance.GetLocation();
	const FVector In = House->Entrance.GetUnitAxis(EAxis::X);
	const FVector Side = House->Entrance.GetUnitAxis(EAxis::Y);
	IBCAIPerson* Person = Cast<IBCAIPerson>(Shopkeeper.Get());
	const double Waited = Age - KeeperSince;
	const auto Next = [this](EKeeper To) { Keeper = To; KeeperSince = Age; };
	switch (Keeper)
	{
	case EKeeper::NotYet:
		if (Age > Plan.KeeperAfter)
		{
			FBCAISpawn Order;
			// keeperFrom: so far back from the wall, and so far along the pavement towards the sun.
			const double East = Side.Y >= 0.0 ? 1.0 : -1.0;
			const FVector Start = Step - In * Plan.KeeperFrom.X + Side * (East * Plan.KeeperFrom.Y);
			Order.Transform = FTransform((Step - Start).GetSafeNormal2D().Rotation(), FVector(Start.X, Start.Y, BCTitle::Ground(this, FVector2D(Start)) + 100.0));
			Order.Role = EBCAIRole::Clerk;
			Order.Look = Plan.Keeper;
			Order.Id = TEXT("title_shopkeeper");
			Order.Weapon = TEXT("none");
			Order.bEssential = true;
			Shopkeeper = People->SpawnNPC(Order);
			if (IBCAIPerson* Made = Cast<IBCAIPerson>(Shopkeeper.Get()))
			{
				Made->CommandMove(Step - In * 45.0, false, nullptr);
				Next(EKeeper::Coming);
			}
			else
			{
				Next(EKeeper::Done);
			}
		}
		break;
	case EKeeper::Coming:
		if (!Person)
		{
			Next(EKeeper::Done);
		}
		else if (FVector::Dist2D(Shopkeeper->GetActorLocation(), Step) < 110.0)
		{
			// The clip takes the key out, turns it at two seconds and pushes the door.
			Shopkeeper->SetActorRotation(In.Rotation());
			Person->ShowAct(TEXT("unlock"));
			Next(EKeeper::AtDoor);
		}
		else if (Waited > 60.0)
		{
			// Something is in the way: let them stand where they are, that looks like a morning too.
			Person->ReleaseCommand();
			Next(EKeeper::Done);
		}
		break;
	case EKeeper::AtDoor:
		// The key takes a moment.
		if (Waited > 2.6 && Person)
		{
			for (int32 Index = 0; Index < House->NumDoors; ++Index)
			{
				AActor* Leaf = Houses->GetDoor(Plan.Opens, Index);
				IBCDoorInterface* Door = Cast<IBCDoorInterface>(Leaf);
				if (Door && FVector::Dist2D(Leaf->GetActorLocation(), Step) < 260.0 && !Door->IsDoorOpen())
				{
					Door->UnlockDoor(Shopkeeper.Get(), true);
				}
			}
			Person->CommandMove(Step + In * 330.0, false, nullptr);
			Next(EKeeper::Inside);
		}
		break;
	case EKeeper::Inside:
		// Out again to look at the day.
		if (Waited > 14.0)
		{
			if (Person)
			{
				Person->CommandMove(Step - In * 70.0 + Side * 110.0, false, nullptr);
			}
			Next(EKeeper::Done);
		}
		break;
	default:
		break;
	}
}

void UBCTitleShot::RemoveCar()
{
	if (APawn* Passing = Car.Get())
	{
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Passing);
		if (APawn* Driver = Seats ? Seats->GetOccupant(0) : nullptr)
		{
			Driver->Destroy();
		}
		Passing->Destroy();
	}
	Car.Reset();
}

void UBCTitleShot::TickCar()
{
	IBCAIService* Roads = IBCAIService::Get(this);
	if (!Roads || Plan.Cars.IsEmpty() || Plan.CarFrom.Equals(Plan.CarTo))
	{
		return;
	}
	if (APawn* Passing = Car.Get())
	{
		// Gone past the camera, or stuck for good.
		const FVector2D Way = (Plan.CarTo - Plan.CarFrom).GetSafeNormal();
		const double Past = FVector2D::DotProduct(FVector2D(Passing->GetActorLocation()) - Plan.From, Way);
		if (Past > 1500.0 || Age > NextCar + Plan.CarEvery)
		{
			RemoveCar();
			NextCar = FMath::Max(NextCar + Plan.CarEvery, Age + 12.0);
		}
		return;
	}
	if (Age < NextCar)
	{
		return;
	}
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Plan.CarTo.Y - Plan.CarFrom.Y, Plan.CarTo.X - Plan.CarFrom.X));
	FBCAISpawn Driver;
	Driver.Look = CarsMade % 2 == 0 ? FName(TEXT("farmer")) : FName(TEXT("man_town"));
	Driver.Weapon = TEXT("none");
	Driver.Id = TEXT("title_driver");
	Driver.bPersistent = false;
	Car = Roads->SpawnDrivenVehicle(Plan.Cars[CarsMade % Plan.Cars.Num()], FTransform(FRotator(0.0, Yaw, 0.0), FVector(Plan.CarFrom, BCTitle::Ground(this, Plan.CarFrom) + 20.0)), Driver);
	++CarsMade;
	if (Car.IsValid())
	{
		Roads->DriveTo(Car.Get(), FVector(Plan.CarTo, BCTitle::Ground(this, Plan.CarTo)), nullptr, static_cast<float>(Plan.CarSpeed), false);
	}
	else
	{
		NextCar = Age + Plan.CarEvery;
	}
}
