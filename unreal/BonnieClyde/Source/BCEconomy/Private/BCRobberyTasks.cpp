// What a robbery asks of more than one person: a friend in the street, at the wheel, at the door or among the customers has something to do as well.
// Nobody chooses a job. It follows from where somebody stands, and what happens comes from src/content/shops/posts.js. Alone nothing of this happens.

#include "BCEconomyContent.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCTestMap.h"
#include "BCRobberySubsystem.h"
#include "BCSight.h"
#include "BCGameFramework.h"
#include "BCWalletComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace BCRobTasks
{
	/** Centimetres from the door within which a friend belongs to the robbery. */
	constexpr double Near = 6000.0;
	/** A car this close to the door can be made ready. */
	constexpr double CarNear = 4500.0;

	static AActor* CarOf(const APawn* Person)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		return Body ? Body->GetSeat().Vehicle.Get() : nullptr;
	}

	static const FBCRobTask* FindRow(const UObject* World, FName Id)
	{
		return FBCEconomyContent::Get(World).Tasks.FindByPredicate([Id](const FBCRobTask& Row) { return Row.Id == Id; });
	}

	static bool HasMask(const APawn* Person)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		return Body && Body->IsMasked();
	}
}

void UBCRobberySubsystem::AddTaskOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCEconomyStateComponent* State = GetState();
	const UBCInteractionServiceBase* Things = GetThings();
	if (!State || !Things || !By)
	{
		return;
	}
	const auto Add = [&Out](const TCHAR* Action, const FString& Label, float Hold, int32 Order, float Range) -> FBCInteractOption&
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = FText::FromString(Label);
		Option.Hold = Hold;
		Option.Order = Order;
		Option.Range = Range;
		return Option;
	};
	const bool bGun = IsArmed(By);
	const bool bPlain = !bGun && !BCRobTasks::HasMask(By);
	for (const FBCRobberyView& View : State->Robberies)
	{
		for (const FBCRobberyTaskView& Task : View.Tasks)
		{
			const bool bThis = Target.Fixture == 0 ? IsValid(Target.Actor) && Task.Who == Target.Actor : Task.Mark == Target.Fixture;
			const FBCRobTask* Row = bThis ? BCRobTasks::FindRow(this, Task.Id) : nullptr;
			if (!Row)
			{
				continue;
			}
			const bool bPhone = Row->Kind == TEXT("ring");
			FBCInteractOption& Option = Add(TEXT("rob_task"), Row->Ask, bPhone ? 1.2f : 0.f, -9, bPhone ? 200.f : 420.f);
			if (!bPlain && (Row->Kind == TEXT("guest") || Row->Kind == TEXT("officer")))
			{
				Option.Refusal = FText::FromString(bGun ? TEXT("Put your gun away first") : TEXT("Take your mask off first"));
			}
		}
		if (View.Phase != EBCRobberyPhase::Inside || View.Mode != EBCRobberyMode::HoldUp || Target.Fixture != 0 || !IsValid(Target.Actor))
		{
			continue;
		}
		const FBCPlace* Place = Things->FindPlace(View.Place);
		if (!Place)
		{
			continue;
		}
		if (View.Crew.Num() < 2)
		{
			continue;
		}
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Target.Actor);
		if (Person && bPlain && Person->IsAliveAndUp() && Person->GetFaction() != EBCAIFaction::Police && Place->Contains(Target.Actor->GetActorLocation(), 0.f))
		{
			Add(TEXT("rob_calm"), TEXT("\"Stay calm, and nothing will happen to us.\""), 0.f, -8, 420.f);
		}
		const IBCVehicleInterface* Car = View.bCarReady ? nullptr : Cast<IBCVehicleInterface>(Target.Actor);
		if (Car && FVector::DistSquared2D(Target.Actor->GetActorLocation(), Place->GetDoorLocation()) < FMath::Square(BCRobTasks::CarNear))
		{
			Add(TEXT("rob_car"), TEXT("Start car"), 3.f, 1, 280.f).Clip = TEXT("use");
		}
	}
}

bool UBCRobberySubsystem::DoTask(const FBCInteractTarget& Target, APawn* By, FName Action, FText& OutMessage)
{
	UBCInteractionServiceBase* Things = GetThings();
	if (!IsValid(By) || !Things || !IsAbleToAct(By))
	{
		return false;
	}
	const bool bPlain = !IsArmed(By) && !BCRobTasks::HasMask(By);
	for (const TSharedPtr<FBCRobbery>& Entry : Active)
	{
		FBCRobbery& Robbery = *Entry;
		const FBCPlace* Place = Robbery.Id >= 0 ? PlaceOf(Robbery) : nullptr;
		if (!Place)
		{
			continue;
		}
		if (Action == TEXT("rob_car"))
		{
			IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Target.Actor);
			if (!Car || Robbery.ReadyCar.IsValid() || FVector::DistSquared2D(Target.Actor->GetActorLocation(), Place->GetDoorLocation()) > FMath::Square(BCRobTasks::CarNear + 300.0))
			{
				continue;
			}
			const FName Owner = Car->GetLastDriver();
			if (Owner.IsNone())
			{
				OutMessage = FText::FromString(TEXT("This isn't your car"));
				return false;
			}
			Join(Robbery, By);
			Car->SetEngineOn(true);
			Robbery.ReadyCar = Target.Actor;
			Robbery.WarmFor = 100.f;
			OutMessage = FText::FromString(TEXT("The engine is running. The car will start faster."));
			bDirty = true;
			return true;
		}
		if (Action == TEXT("rob_calm"))
		{
			FBCRobbedPerson* Told = bPlain ? Robbery.People.FindByPredicate([&Target](const FBCRobbedPerson& P) { return P.Pawn.Get() == Target.Actor; }) : nullptr;
			if (!Told)
			{
				continue;
			}
			Join(Robbery, By);
			for (FBCRobbedPerson& Person : Robbery.People)
			{
				const APawn* Body = Person.Pawn.Get();
				if (Body && !Person.bArmed && Person.Mood != EBCRobbedMood::Running && Person.Mood != EBCRobbedMood::Gone && Person.Mood != EBCRobbedMood::Fighting
					&& FVector::DistSquared(Body->GetActorLocation(), By->GetActorLocation()) < FMath::Square(600.0))
				{
					// Said by one of their own it lasts longer than a gun.
					Person.Fear = FMath::Clamp(Person.Fear, 50.f, 70.f);
					Person.Courage = FMath::Max(0.05f, Person.Courage - 0.08f);
					Person.Unwatched = -6.f;
					if (Person.Mood == EBCRobbedMood::Reaching)
					{
						Obey(Robbery, Person, EBCRobbedMood::Quiet, Robbery.Leader.Get());
					}
				}
			}
			bDirty = true;
			return true;
		}
		const int32 Index = Robbery.Tasks.IndexOfByPredicate([&Target](const FBCRunningTask& T)
		{
			return Target.Fixture != 0 ? T.Mark == Target.Fixture : T.Who.IsValid() && T.Who.Get() == Target.Actor;
		});
		if (Index == INDEX_NONE)
		{
			continue;
		}
		const FBCRobTask& Row = *Robbery.Tasks[Index].Row;
		APawn* Who = Robbery.Tasks[Index].Who.Get();
		IBCAIPerson* Person = Cast<IBCAIPerson>(Who);
		const bool bOutside = Row.Kind == TEXT("guest") || Row.Kind == TEXT("officer");
		if (bOutside && !bPlain)
		{
			return false;
		}
		Join(Robbery, By);
		if (Person)
		{
			Say(Who, *Row.Good);
		}
		if (bOutside && Person)
		{
			// Away from the bank: a guest goes home, a policeman comes along to look at a car that will not start.
			const FVector Off = (Who->GetActorLocation() - Place->GetDoorLocation()).GetSafeNormal2D();
			const FVector Goal = Who->GetActorLocation() + (Off.IsNearlyZero() ? FVector::RightVector : Off) * (Row.Kind == TEXT("officer") ? 5500.0 : 4000.0);
			Person->CommandMove(Goal, false, [](bool) {});
			Person->SetCommandSoft();
		}
		else if (Row.Kind == TEXT("person"))
		{
			for (FBCRobbedPerson& Other : Robbery.People)
			{
				if (Other.Pawn.Get() == Who)
				{
					Other.Fear = FMath::Clamp(Other.Fear, 55.f, 80.f);
					Other.Courage *= 0.4f;
					Other.Unwatched = 0.f;
				}
			}
		}
		else if (Row.Kind == TEXT("ring"))
		{
			OutMessage = FText::FromString(TEXT("You told the operator everything's all right. She believed you."));
		}
		Robbery.Tasks.RemoveAt(Index);
		Robbery.TaskIn = FMath::Max(Robbery.TaskIn, 6.f);
		bDirty = true;
		return true;
	}
	return false;
}

void UBCRobberySubsystem::TellTask(const FBCRobbery& Robbery, const FBCRobTask& Row, const FString& Text, bool bBad) const
{
	const FBCPlace* Place = PlaceOf(Robbery);
	if (!Place || Text.IsEmpty())
	{
		return;
	}
	// Those who can do something about it. When nobody is there, everybody.
	const bool bOutside = Row.Kind == TEXT("guest") || Row.Kind == TEXT("officer");
	TArray<const APawn*> Here;
	TArray<const APawn*> All;
	for (const FBCHeistMember& Member : Robbery.Crew)
	{
		const APawn* Mate = UBCEconomySubsystem::PersonOf(Member.Player);
		if (Mate)
		{
			All.Add(Mate);
			if (IsInside(*Place, Mate) != bOutside)
			{
				Here.Add(Mate);
			}
		}
	}
	for (const APawn* Mate : Here.IsEmpty() || bBad ? All : Here)
	{
		GetThings()->Notify(Mate, FText::FromString(Text), bBad);
	}
}

void UBCRobberySubsystem::TickPosts(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (!Place || Robbery.Mode != EBCRobberyMode::HoldUp)
	{
		return;
	}
	// Whoever waits outside has a part in it, and in the money, before they have touched any of it.
	TArray<APawn*> Pawns;
	GetCrewPawns(Pawns);
	int32 Players = 0;
	for (APawn* Pawn : Pawns)
	{
		const ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(Pawn);
		if (!Player || Player->CastId.IsNone() || (Law && Law->GetCustody(Player) != EBCCustody::Free) || FVector::DistSquared2D(Pawn->GetActorLocation(), Place->GetDoorLocation()) > FMath::Square(BCRobTasks::Near))
		{
			continue;
		}
		++Players;
		FBCPostWatch& Watch = Robbery.Posts.FindOrAdd(Player->CastId);
		const bool bInside = IsInside(*Place, Pawn);
		Watch.bShown |= bInside && (IsArmed(Pawn) || BCRobTasks::HasMask(Pawn));
		const AActor* Car = BCRobTasks::CarOf(Pawn);
		FName Post = TEXT("post:street");
		if (Car)
		{
			Post = TEXT("post:car");
		}
		else if (bInside)
		{
			Post = !Watch.bShown ? FName(TEXT("post:quiet")) : FVector::DistSquared2D(Pawn->GetActorLocation(), Place->GetDoorLocation()) < FMath::Square(260.0) ? FName(TEXT("post:door"))
				: Robbery.Safe != EBCSafeState::None && FVector::DistSquared2D(Pawn->GetActorLocation(), Robbery.SafeLocation) < FMath::Square(260.0) ? FName(TEXT("post:safe")) : FName(TEXT("post:people"));
		}
		Watch.Time = Post == Watch.Post ? Watch.Time + DeltaTime : 0.f;
		Watch.Post = Post;
		if (!bInside && Watch.Time > 4.f)
		{
			Join(Robbery, Pawn);
		}
		if (Car && Cast<IBCVehicleInterface>(Car) && Cast<IBCVehicleInterface>(Car)->GetOccupant(0) == Pawn && Car->GetVelocity().SizeSquared() < FMath::Square(200.0))
		{
			// Fifteen seconds at the wheel, and the oil is thin.
			if (!Robbery.ReadyCar.IsValid())
			{
				Robbery.ReadyCar = const_cast<AActor*>(Car);
			}
			Robbery.WarmFor += Robbery.ReadyCar.Get() == Car ? DeltaTime : 0.f;
		}
	}
	Robbery.Players = Players;
	// In Grapevine two read the same goal as one.
	if (Players < 2 || BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_tasks")))
	{
		return;
	}
	for (APawn* Pawn : Pawns)
	{
		const ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(Pawn);
		FBCPostWatch* Watch = Player ? Robbery.Posts.Find(Player->CastId) : nullptr;
		if (!Watch || Watch->Time < 3.f || Watch->Told.Num() >= 2 || Watch->Told.Contains(Watch->Post))
		{
			continue;
		}
		const FName Post = Watch->Post;
		Watch->Told.Add(Post);
		if (const FBCRobTask* Row = FBCEconomyContent::Get(this).Posts.FindByPredicate([Post](const FBCRobTask& One) { return One.Id == Post; }))
		{
			GetThings()->Notify(Pawn, FText::FromString(Row->Tell), false);
		}
	}
}

bool UBCRobberySubsystem::BeginTask(FBCRobbery& Robbery, const FBCRobTask& Row)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	FBCRunningTask New;
	New.Row = &Row;
	const FVector Door = Place->GetDoorLocation();
	const FVector Out = (Door - Place->Transform.GetLocation()).GetSafeNormal2D();
	if (Row.Kind == TEXT("ring"))
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		const FBCMark* Phone = Place->Marks.FindByPredicate([](const FBCMark& Mark) { return Mark.Kind == TEXT("phone"); });
		if (!Phone || (Law && !Place->LocationId.IsNone() && !Law->IsPhoneWorking(Place->LocationId)))
		{
			return false;
		}
		New.Mark = Phone->Id;
		New.Left = 16.f;
	}
	else if (Row.Kind == TEXT("person"))
	{
		for (const FBCRobbedPerson& Person : Robbery.People)
		{
			if (Person.Role == EBCAIRole::Civilian && Person.Mood == EBCRobbedMood::Quiet && Person.Pawn.IsValid() && !New.Who.IsValid()
				&& !Robbery.Tasks.ContainsByPredicate([&Person](const FBCRunningTask& T) { return T.Who == Person.Pawn; }))
			{
				New.Who = Person.Pawn;
			}
		}
		New.Left = 16.f;
	}
	else if (Row.Kind == TEXT("officer"))
	{
		double Best = FMath::Square(12000.0);
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
			const double Away = Person ? FVector::DistSquared2D(It->GetActorLocation(), Door) : Best;
			if (Person && Away < Best && Away > FMath::Square(1500.0) && Person->GetFaction() == EBCAIFaction::Police && Person->IsAliveAndUp() && !Person->GetEnemyActor() && Person->GetBehavior() != EBCAIBehavior::Combat)
			{
				Best = Away;
				New.Who = *It;
			}
		}
		New.Left = 70.f;
	}
	else if (Row.Kind == TEXT("guest"))
	{
		if (Robbery.bDoorShut)
		{
			// They read the sign from across the street.
			return false;
		}
		IBCAIService* People = IBCAIService::Get(this);
		FBCAISpawn Guest;
		const FVector Along(-Out.Y, Out.X, 0.0);
		FVector From = Door + Out * 500.0 + Along * (Random.FRand() < 0.5f ? 2600.0 : -2600.0);
		if (BCSight::IsSeen(GetWorld(), From))
		{
			// The other end of the street, or nobody comes.
			From = Door * 2.0 + Out * 1000.0 - From;
			if (BCSight::IsSeen(GetWorld(), From))
			{
				return false;
			}
		}
		Guest.Transform = FTransform((-Out).Rotation(), From + FVector(0.0, 0.0, 95.0));
		Guest.Look = Row.Look.IsNone() ? FName(TEXT("man_town")) : Row.Look;
		Guest.bPersistent = false;
		Guest.Seed = Random.RandHelper(1 << 20);
		New.Who = People ? People->SpawnNPC(Guest) : nullptr;
		New.Left = 45.f;
	}
	if (New.Mark == 0 && !New.Who.IsValid())
	{
		return false;
	}
	if (IBCAIPerson* Person = Cast<IBCAIPerson>(New.Who.Get()))
	{
		if (!Row.Say.IsEmpty())
		{
			Say(New.Who.Get(), *Row.Say);
		}
		if (Row.Kind != TEXT("person"))
		{
			Person->CommandMove(Row.Kind == TEXT("guest") ? Door - Out * 180.0 : Door + Out * 220.0, false, [](bool) {});
			Person->SetCommandSoft();
		}
	}
	Robbery.Tasks.Add(New);
	TellTask(Robbery, Row, Row.Tell, false);
	bDirty = true;
	return true;
}

bool UBCRobberySubsystem::TickTask(FBCRobbery& Robbery, FBCRunningTask& Task, float DeltaTime)
{
	const FBCRobTask& Row = *Task.Row;
	const FBCPlace* Place = PlaceOf(Robbery);
	const float Before = Task.Time;
	Task.Time += DeltaTime;
	APawn* Who = Task.Who.Get();
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Who);
	if (Task.Mark == 0 && (!Person || !Person->IsAliveAndUp()))
	{
		return false;
	}
	if (Row.Kind == TEXT("ring"))
	{
		if (FMath::FloorToInt32(Before / 3.f) != FMath::FloorToInt32(Task.Time / 3.f) || Before <= 0.f)
		{
			TellCrew(Robbery, FString(), false, TEXT("telephone"));
		}
		if (Task.Time > Task.Left)
		{
			TellTask(Robbery, Row, Row.Lost, true);
			Raise(Robbery, EBCAlarm::Silent);
			return false;
		}
		return true;
	}
	FBCRobbedPerson* Robbed = Robbery.People.FindByPredicate([Who](const FBCRobbedPerson& P) { return P.Pawn.Get() == Who; });
	if (Row.Kind == TEXT("person"))
	{
		if (!Robbed || Robbed->Mood != EBCRobbedMood::Quiet)
		{
			return false;
		}
		if (Task.Time <= Task.Left)
		{
			return true;
		}
		if (Robbery.bDoorShut || Robbed->Unwatched <= 0.f)
		{
			// A shut door, or a gun that has not moved: they think better of it.
			return false;
		}
		Say(Who, *Row.Bad);
		TellTask(Robbery, Row, Row.Lost, true);
		Obey(Robbery, *Robbed, EBCRobbedMood::Running, Robbery.Leader.Get());
		return false;
	}
	if (Row.Kind == TEXT("officer"))
	{
		if (Person->GetEnemyActor())
		{
			return false;
		}
		if (FVector::DistSquared2D(Who->GetActorLocation(), Place->GetDoorLocation()) < FMath::Square(500.0))
		{
			Say(Who, *Row.Bad);
			TellTask(Robbery, Row, Row.Lost, true);
			Raise(Robbery, EBCAlarm::Heard);
			return false;
		}
		return Task.Time < Task.Left;
	}
	// A guest: on the way, then three seconds inside in which somebody can point a gun
	if (!Task.bInside)
	{
		if (Robbery.bDoorShut)
		{
			if (IBCAIPerson* Walker = Cast<IBCAIPerson>(Who))
			{
				Walker->CommandMove(Who->GetActorLocation() + (Who->GetActorLocation() - Place->GetDoorLocation()).GetSafeNormal2D() * 3500.0, false, [](bool) {});
				Walker->SetCommandSoft();
			}
			return false;
		}
		if (Place->Contains(Who->GetActorLocation(), 0.f))
		{
			Task.bInside = true;
			Task.Time = 0.f;
			bDirty = true;
		}
		return Task.Time < Task.Left;
	}
	if (Robbed && Robbed->Mood != EBCRobbedMood::Up)
	{
		return false;
	}
	if (Task.Time < 3.f)
	{
		return true;
	}
	Say(Who, *Row.Bad);
	TellTask(Robbery, Row, Row.Lost, true);
	if (Robbed)
	{
		Obey(Robbery, *Robbed, EBCRobbedMood::Running, Robbery.Leader.Get());
	}
	return false;
}

void UBCRobberySubsystem::TickTasks(FBCRobbery& Robbery, float DeltaTime)
{
	const FBCPlace* Place = PlaceOf(Robbery);
	TickPosts(Robbery, DeltaTime);
	if (!Place)
	{
		return;
	}
	if (Robbery.Outside > 0.5f && Robbery.ReadyCar.IsValid())
	{
		// Out of the door and gone: once, when somebody sits in it.
		IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Robbery.ReadyCar.Get());
		const bool bRolls = Robbery.ReadyCar->GetVelocity().SizeSquared() > FMath::Square(150.0);
		if (Car && bRolls && !Robbery.bCarUsed)
		{
			Robbery.bCarUsed = true;
			if (Robbery.WarmFor > 15.f && Robbery.Players > 1)
			{
				Car->Boost(1.2f, 1.1f, 25.f);
			}
		}
	}
	for (int32 Index = Robbery.Tasks.Num() - 1; Index >= 0; --Index)
	{
		// A copy: what happens may ask for the alarm and tell everybody.
		FBCRunningTask Task = Robbery.Tasks[Index];
		const bool bGoesOn = Robbery.Mode == EBCRobberyMode::HoldUp && Robbery.Outside <= 0.f && TickTask(Robbery, Task, DeltaTime);
		if (!Robbery.Tasks.IsValidIndex(Index))
		{
			return;
		}
		if (bGoesOn)
		{
			Robbery.Tasks[Index] = Task;
		}
		else
		{
			Robbery.Tasks.RemoveAt(Index);
			Robbery.TaskIn = FMath::Max(Robbery.TaskIn, 6.f);
			bDirty = true;
		}
	}
	if (Robbery.Mode != EBCRobberyMode::HoldUp || Robbery.Players < 2 || Robbery.Outside > 0.f || BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_tasks")))
	{
		return;
	}
	Robbery.TaskIn -= DeltaTime;
	const bool bCalm = Robbery.Alarm == EBCAlarm::None || (Robbery.Alarm == EBCAlarm::Silent && !Robbery.bAlarmKnown);
	if (Robbery.TaskIn > 0.f || Robbery.Tasks.Num() >= (Robbery.Players > 4 ? 2 : 1))
	{
		return;
	}
	const TArray<FBCRobTask>& Deck = FBCEconomyContent::Get(this).Tasks;
	for (const FBCRobTask& Row : Deck)
	{
		// Once the bell rings nobody comes to look and nobody telephones. The people in the room are still there.
		if (Row.Crew > Robbery.Players || Robbery.TasksSeen.Contains(Row.Id) || (!bCalm && Row.Kind != TEXT("person"))
			|| (Row.Places.Num() > 0 ? !Row.Places.Contains(Place->Id) : Row.Uses.Num() > 0 && !Row.Uses.Contains(Place->Use) && !(Robbery.Profile->bBank && Row.Uses.Contains(TEXT("bank")))))
		{
			continue;
		}
		if (BeginTask(Robbery, Row))
		{
			Robbery.TasksSeen.Add(Row.Id);
			// The more people, the closer together.
			Robbery.TaskIn = FMath::Max(9.f, 32.f - 4.f * Robbery.Players);
			return;
		}
	}
	Robbery.TaskIn = 5.f;
}

void UBCRobberySubsystem::OnHorn(const FBCEvent& Event)
{
	const APawn* Driver = Cast<APawn>(Event.Instigator);
	const ABCPlayerState* Player = UBCEconomySubsystem::PlayerOf(Driver);
	if (!Player || !GetThings())
	{
		return;
	}
	for (const TSharedPtr<FBCRobbery>& Entry : Active)
	{
		FBCRobbery& Robbery = *Entry;
		const FBCPlace* Place = Robbery.Id >= 0 ? PlaceOf(Robbery) : nullptr;
		if (!Place || Now() < Robbery.HornAt + 8.0 || FVector::DistSquared2D(Place->GetDoorLocation(), Driver->GetActorLocation()) > FMath::Square(BCRobTasks::Near + 4000.0))
		{
			continue;
		}
		Robbery.HornAt = Now();
		for (const FBCHeistMember& Member : Robbery.Crew)
		{
			const APawn* Mate = UBCEconomySubsystem::PersonOf(Member.Player);
			if (Mate && Mate != Driver && IsInside(*Place, Mate))
			{
				GetThings()->Notify(Mate, FText::FromString(FString::Printf(TEXT("%s is honking the horn outside!"), *Player->GetPlayerName())), true);
			}
		}
		if (Robbery.Alarm != EBCAlarm::None && !Robbery.bAlarmKnown)
		{
			Robbery.bAlarmKnown = true;
			bDirty = true;
		}
	}
}
