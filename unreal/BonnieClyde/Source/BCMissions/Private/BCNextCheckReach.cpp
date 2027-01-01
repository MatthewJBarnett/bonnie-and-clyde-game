// The step "reach" of Scripts/check_next.sh: from 24 places around each mixture of things, everything that lies within two metres can be done, and the first line does not jump.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCMissionWorld.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace BCReachCheck
{
	const TCHAR* const Kinds[] = { TEXT("a body"), TEXT("a body, a gun and a car"), TEXT("two bodies, a sack and a car"), TEXT("somebody and a car"), TEXT("the door of the store"), TEXT("the counter of the store") };
	constexpr int32 Places = 24;

	FString NameOf(const FBCPromptView& View, int32 Index)
	{
		const FBCInteractTarget& Target = View.Things[Index].Target;
		return FString::Printf(TEXT("%s:%u:%s"), *GetNameSafe(Target.Actor.Get()), Target.Fixture, *View.Options[Index].Action.ToString());
	}

	FString AllOf(const FBCPromptView& View)
	{
		FString Text;
		for (int32 Index = 0; Index < View.Options.Num(); ++Index)
		{
			Text += (Index > 0 ? TEXT(" | ") : TEXT("")) + View.GetWords(Index);
		}
		return Text.IsEmpty() ? FString(TEXT("nothing")) : Text;
	}
}

void FBCNextCheck::MakeReach()
{
	IBCAIService* People = IBCAIService::Get(World());
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World());
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const FVector Side(-RunWay.Y, RunWay.X, 0.0);
	const auto Person = [&](const FVector& Where, FName Weapon, bool bDead)
	{
		FBCAISpawn One;
		FVector Spot = Where;
		BCMissionWorld::HasFloor(World(), Spot);
		One.Transform = FTransform((-RunWay).Rotation(), Spot + FVector(0.0, 0.0, 95.0));
		One.Seed = 8200 + Reach.Num();
		One.Weapon = Weapon;
		One.Bravery = 0.2f;
		One.bPersistent = false;
		APawn* Made = People ? People->SpawnNPC(One) : nullptr;
		if (IBCCombatantInterface* Arms = bDead ? IBCCombatantInterface::Get(Made) : nullptr)
		{
			Arms->Kill(nullptr);
		}
		Reach.Add({ Made, 0, TEXT("person"), bDead });
	};
	const auto Motor = [&]()
	{
		FBCVehicleSpawn One;
		One.Model = TEXT("ford_v8_b400");
		One.Transform = FTransform(RunWay.Rotation(), RunSpot + Side * 240.0 + FVector(0.0, 0.0, 30.0));
		Reach.Add({ Vehicles ? Vehicles->SpawnVehicle(One) : nullptr, 0, TEXT("enter_vehicle"), false });
	};
	Reach.Reset();
	switch (ReachKind)
	{
	case 0:
		Person(RunSpot, NAME_None, true);
		break;
	case 1:
		Person(RunSpot, TEXT("revolver"), true);
		Motor();
		break;
	case 2:
	{
		Person(RunSpot, NAME_None, true);
		Person(RunSpot - RunWay * 150.0, NAME_None, true);
		FBCBagContents Money;
		Money.Cents = 5000;
		FVector Spot = RunSpot - Side * 110.0;
		BCMissionWorld::HasFloor(World(), Spot);
		Reach.Add({ Things ? Things->SpawnBag(Money, Spot + FVector(0.0, 0.0, 16.0), nullptr) : nullptr, 0, NAME_None, false });
		Motor();
		break;
	}
	case 3:
		Person(RunSpot, NAME_None, false);
		Motor();
		break;
	default:
		if (const FBCPlace* Store = Things ? Things->FindPlace(TEXT("grapevine_store")) : nullptr)
		{
			const FBCDoorInfo* Door = Store->MainDoor();
			const FBCMark* Counter = Store->Marks.FindByPredicate([](const FBCMark& One) { return One.Kind == TEXT("counter"); });
			if (ReachKind == 4 && Door)
			{
				RunSpot = Door->Location;
				Reach.Add({ nullptr, Door->Id, NAME_None, false });
			}
			else if (ReachKind == 5 && Counter)
			{
				RunSpot = Counter->Location;
				Reach.Add({ nullptr, Counter->Id, TEXT("eco_shop"), false });
			}
		}
		break;
	}
}

FBCNextCheck::EResult FBCNextCheck::Reaching()
{
	const IBCPromptInterface* Hands = BCInteract::Find<IBCPromptInterface>(Player());
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player());
	if (!Hands || !Things || !Screen || !Me())
	{
		return EResult::Going;
	}
	const FBCPromptView& View = Hands->GetPrompt();
	if (Part == 0)
	{
		if (T() < 0.5)
		{
			return EResult::Going;
		}
		if (!FindWay(900.0, RunWay))
		{
			Note = TEXT("there is no room in the street");
			return T() > 8.0 ? EResult::No : EResult::Going;
		}
		if (IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Me()))
		{
			Arms->SetHolstered(true);
		}
		From = Me()->GetActorLocation() + RunWay * 480.0 - FVector(0.0, 0.0, 90.0);
		ReachKind = ReachPlace = ReachTried = ReachWrong = 0;
		ReachFaults.Reset();
		Next();
		return EResult::Going;
	}
	if (Part == 1)
	{
		if (ReachKind >= static_cast<int32>(UE_ARRAY_COUNT(BCReachCheck::Kinds)))
		{
			Note = FString::Printf(TEXT("%d places tried, %d wrong"), ReachTried, ReachWrong) + (ReachFaults.IsEmpty() ? TEXT("") : TEXT(": ")) + ReachFaults;
			return ReachWrong == 0 && ReachFaults.IsEmpty() && ReachTried > 60 ? EResult::Yes : EResult::No;
		}
		RunSpot = From;
		MakeReach();
		ReachPlace = 0;
		if (Reach.IsEmpty())
		{
			ReachFaults += FString(BCReachCheck::Kinds[ReachKind]) + TEXT(" is not there; ");
			++ReachKind;
			return EResult::Going;
		}
		Next();
		return EResult::Going;
	}
	if (Part == 2)
	{
		// Until they lie still.
		if (T() > (ReachKind < 4 ? 4.0 : 0.3))
		{
			Next();
		}
		return EResult::Going;
	}
	const auto PlaceOf = [this, Things](const FReachThing& One)
	{
		const FBCMark* Mark = One.Fixture != 0 ? Things->FindMark(One.Fixture) : nullptr;
		const APawn* Body = Cast<APawn>(One.Actor.Get());
		return Mark ? Mark->Location : One.Fixture != 0 ? RunSpot : One.bBody && Body ? BodyOf(*Body) : One.Actor.IsValid() ? One.Actor->GetActorLocation() : FVector::ZeroVector;
	};
	if (Part == 3)
	{
		// Two rings of twelve. One looks at the first thing, every second time a little past it.
		const FVector Middle = PlaceOf(Reach[0]);
		if (T() < 0.05)
		{
			const FVector Way = FRotator(0.0, 30.0 * (ReachPlace % 12) + (ReachPlace < 12 ? 0.0 : 15.0), 0.0).Vector();
			FVector Feet = Middle + Way * (ReachPlace < 12 ? 95.0 : 180.0);
			BCMissionWorld::HasFloor(World(), Feet);
			if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Me()))
			{
				Body->TeleportCharacter(Feet + FVector(0.0, 0.0, 96.0), (-Way).Rotation());
			}
			ReachFirst.Reset();
			PartSince = FPlatformTime::Seconds() - 0.06;
			return EResult::Going;
		}
		const double Past = ReachPlace % 2 == 0 ? 0.0 : 25.0;
		LookAt(Middle + FVector(0.0, 0.0, 40.0));
		Player()->SetControlRotation(Player()->GetControlRotation() + FRotator(0.0, Past, 0.0));
		if (T() < 0.45)
		{
			return EResult::Going;
		}
		const FVector Here = Me()->GetActorLocation();
		const FString First = View.Options.IsEmpty() ? FString() : BCReachCheck::NameOf(View, 0);
		const FString Where = FString::Printf(TEXT("%s, place %d"), BCReachCheck::Kinds[ReachKind], ReachPlace + 1);
		if (ReachFirst.IsEmpty())
		{
			ReachFirst = First + TEXT("?");
		}
		FString Wrong;
		if (ReachFirst != First + TEXT("?"))
		{
			Wrong = TEXT("the first line jumps from ") + ReachFirst + TEXT(" to ") + First;
		}
		if (T() < 0.75 && Wrong.IsEmpty())
		{
			return EResult::Going;
		}
		const FBCPlace* Room = Things->FindPlaceAt(Here, 0.f);
		bool bJudged = false;
		int32 Cars = 0;
		for (int32 Index = 0; Index < Reach.Num() && Wrong.IsEmpty(); ++Index)
		{
			const FReachThing& One = Reach[Index];
			if (One.Fixture == 0 && !One.Actor.IsValid())
			{
				continue;
			}
			double Away = FVector::Dist2D(PlaceOf(One), Here);
			const bool bCar = One.Action == TEXT("enter_vehicle");
			if (bCar)
			{
				Away = FMath::Sqrt(One.Actor->GetComponentsBoundingBox().ComputeSquaredDistanceToPoint(Here));
			}
			// Whoever only stands there is offered a talk when one looks at them; the counter from inside, the front door from outside.
			const bool bTalk = One.Action == TEXT("person") && !One.bBody;
			const FBCMark* Mark = One.Fixture != 0 ? Things->FindMark(One.Fixture) : nullptr;
			const bool bOther = Mark ? !Room || Room->Id != TEXT("grapevine_store") : One.Fixture != 0 && Room != nullptr;
			if (Away > 190.0 || (bTalk && Past > 0.0) || bOther)
			{
				continue;
			}
			bJudged = true;
			Cars += bCar ? 1 : 0;
			bool bThere = false;
			for (int32 Line = 0; Line < View.Options.Num() && !bThere; ++Line)
			{
				const FBCInteractTarget& Target = View.Things[Line].Target;
				// Shop: the counter or whoever stands behind it, both open the same page.
				bThere = Mark ? View.Options[Line].Action == One.Action : (One.Fixture != 0 ? Target.Fixture == One.Fixture : Target.Actor == One.Actor.Get()) && (One.Action.IsNone() || View.Options[Line].Action == One.Action);
			}
			// Two that nobody could tell apart stand there once.
			if (!bThere && One.bBody && View.Options.ContainsByPredicate([](const FBCInteractOption& Option) { return Option.Label.ToString().StartsWith(TEXT("Search")); }) && Index > 0)
			{
				bThere = true;
			}
			if (!bThere)
			{
				Wrong = FString::Printf(TEXT("%.0f cm from thing %d and it cannot be done; there is: %s"), Away, Index + 1, *BCReachCheck::AllOf(View));
			}
		}
		if (Wrong.IsEmpty() && Cars > 0 && View.Options.Num() > 1 && View.Options[0].Action != TEXT("enter_vehicle") && !(View.bSecondKey && View.Options[1].Action == TEXT("enter_vehicle")))
		{
			Wrong = TEXT("the car does not have the second key; there is: ") + BCReachCheck::AllOf(View);
		}
		ReachTried += bJudged ? 1 : 0;
		if (!Wrong.IsEmpty())
		{
			++ReachWrong;
			Write(TEXT("  ") + Where + TEXT(": ") + Wrong);
			if (ReachFaults.Len() < 500)
			{
				ReachFaults += Where + TEXT(": ") + Wrong + TEXT("; ");
			}
		}
		if (++ReachPlace < BCReachCheck::Places)
		{
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		if (ReachKind == 1 || ReachKind == 2)
		{
			Picture(FString::FromInt(View.Options.Num()), {});
		}
		Next();
		return EResult::Going;
	}
	if (Part == 4)
	{
		// From the last place: one press searches the body; with a list, holding opens it.
		const bool bList = ReachKind == 2;
		if (ReachKind != 0 && !bList)
		{
			Part = 6;
			PartSince = FPlatformTime::Seconds();
			return EResult::Going;
		}
		Player()->SetControlRotation(FRotator(-18.0, (PlaceOf(Reach[0]) - Me()->GetActorLocation()).Rotation().Yaw, 0.0));
		if (T() > 1.0)
		{
			Key(EKeys::E, T() < (bList ? 1.6 : 1.12));
		}
		if (bList && T() > 1.5)
		{
			const bool bOpen = Screen->GetPage() == EBCUIPage::Choice;
			if (bOpen && T() > 2.2)
			{
				Picture(TEXT("list"), {});
				Next();
			}
			else if (T() > 4.0)
			{
				ReachFaults += FString::Printf(TEXT("holding E opens no list of %s; "), *BCReachCheck::AllOf(View));
				Next();
			}
		}
		else if (!bList && T() > 1.6)
		{
			const bool bLeft = View.Options.ContainsByPredicate([](const FBCInteractOption& Option) { return Option.Label.ToString().StartsWith(TEXT("Search")); });
			if (!bLeft)
			{
				Next();
			}
			else if (T() > 6.0)
			{
				ReachFaults += TEXT("one press of E does not search the body; ");
				Next();
			}
		}
		return EResult::Going;
	}
	if (Part == 5)
	{
		Key(EKeys::E, false);
		if (T() < 0.6)
		{
			return EResult::Going;
		}
		if (Screen->GetPage() == EBCUIPage::Choice)
		{
			Screen->ClosePage(EBCUIPage::Choice);
		}
		Next();
		return EResult::Going;
	}
	// 6: whoever walks over a gun has it. Then the next mixture.
	AActor* Gun = nullptr;
	for (TActorIterator<AActor> It(World()); It && !Gun && ReachKind == 1; ++It)
	{
		Gun = It->GetClass()->GetFName() == TEXT("BCWeaponPickup") && FVector::Dist2D(It->GetActorLocation(), RunSpot) < 400.0 ? *It : nullptr;
	}
	if (Gun && T() < 3.0)
	{
		if (FVector::Dist2D(Gun->GetActorLocation(), Me()->GetActorLocation()) > 60.0)
		{
			Put(Gun->GetActorLocation(), Gun->GetActorLocation() + RunWay * 100.0);
		}
		return EResult::Going;
	}
	if (Gun)
	{
		ReachFaults += TEXT("standing on a gun does not take it; ");
	}
	for (const FReachThing& One : Reach)
	{
		if (One.Actor.IsValid())
		{
			One.Actor->Destroy();
		}
	}
	Reach.Reset();
	++ReachKind;
	Part = 1;
	PartSince = FPlatformTime::Seconds();
	return EResult::Going;
}

#endif
