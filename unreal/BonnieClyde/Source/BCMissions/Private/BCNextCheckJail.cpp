// The step "nojail" of Scripts/check_next.sh: the small game has no cell. Whatever happens, one is free again, in Grapevine, without stars, and can walk.

#include "BCNextCheck.h"

#if !UE_BUILD_SHIPPING

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"

namespace BCJailCheck
{
	const TCHAR* const Cases[] = { TEXT("a saved game from a cell in Dallas"), TEXT("arrested"), TEXT("dead after that"), TEXT("arrested again"), TEXT("dead in handcuffs") };
	constexpr int32 Most = UE_ARRAY_COUNT(Cases);
	const FName LawReason(TEXT("next_check"));
}

FBCNextCheck::EResult FBCNextCheck::NoJail()
{
	IBCLawInterface* Law = IBCLawInterface::Get(World());
	const ABCPlayerState* Mine = Player()->GetPlayerState<ABCPlayerState>();
	IBCCombatantInterface* Body = IBCCombatantInterface::Get(Me());
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World());
	const FBCPlace* Store = Things ? Things->FindPlace(TEXT("grapevine_store")) : nullptr;
	if (!Law || !Mine || !Body || !Store || JailCase >= BCJailCheck::Most)
	{
		return EResult::Going;
	}
	const EBCCustody Custody = Law->GetCustody(Mine);
	const FString Case = BCJailCheck::Cases[JailCase];
	const bool bDies = JailCase == 2 || JailCase == 4;
	if (Custody == EBCCustody::Jailed)
	{
		Note = Case + TEXT(": in a cell");
		return EResult::No;
	}
	if (Part == 0)
	{
		Law->SetSuppressed(BCJailCheck::LawReason, false, Mine);
		Count = 0;
		if (JailCase == 0)
		{
			const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World());
			const FBCLocation* Station = Data ? Data->FindLocation(TEXT("dallas_police")) : nullptr;
			if (IBCCharacterInterface* Person = Station ? Cast<IBCCharacterInterface>(Me()) : nullptr)
			{
				Person->TeleportCharacter(Station->Position + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
			}
			Body->GiveWeapon(TEXT("revolver"), 24, false);
			// As the version of 31 December wrote it.
			Law->ImportSave(FString::Printf(TEXT("{\"version\":1,\"people\":[{\"id\":\"%s\",\"bounty\":0,\"federal\":0,\"arrests\":1,\"bribes\":0,\"escapes\":1,\"officers\":2,\"civilians\":1,\"jail\":\"dallas_police\",\"sentence\":90,\"fine\":9500,\"search\":3,\"memory\":{\"texas\":3}}]}"), *Mine->CastId.ToString()));
			Part = 2;
		}
		else if (JailCase == 2)
		{
			Body->Kill(nullptr);
			Part = 2;
		}
		else
		{
			Body->GiveWeapon(TEXT("revolver"), 24, false);
			Law->SetHeat(Mine, 1.6f);
			Law->SpawnPolice(TEXT("deputy"), Me()->GetActorLocation(), 1);
			Part = 1;
		}
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	if (Part == 1)
	{
		Note = Case + TEXT(": nobody comes with the handcuffs");
		if (Count == 0 && T() > 2.0)
		{
			Count = 1;
			Body->RequestSurrender(true);
		}
		if (Custody == EBCCustody::Held)
		{
			Moment();
			if (bDies)
			{
				Body->Kill(nullptr);
			}
			Next();
		}
		return T() > 60.0 ? EResult::No : EResult::Going;
	}
	const double Away = FVector::Dist2D(Me()->GetActorLocation(), Store->GetDoorLocation());
	if (Part == 2)
	{
		// The ground and the partner come a moment later.
		if (T() > (bDies ? 3.6 : 1.0) && Custody == EBCCustody::Free && Body->GetCondition() == EBCCondition::Able && Law->GetHeat(Mine) < 0.5f && Away < 40000.0)
		{
			Measured[0] = T();
			Count = 0;
			Next();
		}
		else if (T() > 15.0)
		{
			Note = FString::Printf(TEXT("%s: after 15 s handcuffs %d, condition %d, %.1f stars, %.0f m from the store"), *Case, Custody == EBCCustody::Free ? 0 : 1, static_cast<int32>(Body->GetCondition()), Law->GetHeat(Mine), Away / 100.0);
			return EResult::No;
		}
		return EResult::Going;
	}
	// 3: one way after the other until one is free, and for eight seconds nobody does anything to them.
	if (Custody != EBCCustody::Free || Law->GetHeat(Mine) >= 1.f || Body->GetCondition() != EBCCondition::Able)
	{
		Note = Case + TEXT(": free, and then the police begin again");
		return EResult::No;
	}
	if (T() < 1.5)
	{
		From = Me()->GetActorLocation();
		Measured[1] = Body->GetHealth();
		return EResult::Going;
	}
	if (Count < 100 && FVector::Dist2D(Me()->GetActorLocation(), From) > 150.0)
	{
		Count = 100;
		AllUp();
	}
	else if (Count < 100)
	{
		const int32 Turn = static_cast<int32>((T() - 1.5) / 1.3);
		if (Turn >= 4)
		{
			Note = Case + TEXT(": free, but cannot walk in any direction");
			return EResult::No;
		}
		if (Turn >= Count)
		{
			AllUp();
			Count = Turn + 1;
			Key(Turn == 0 ? EKeys::W : Turn == 1 ? EKeys::D : Turn == 2 ? EKeys::S : EKeys::A, true);
		}
	}
	if (T() < 8.0)
	{
		return EResult::Going;
	}
	if (Body->GetHealth() < Measured[1] - 1.0)
	{
		Note = Case + TEXT(": free, and then hurt");
		return EResult::No;
	}
	TArray<FBCLoadoutEntry> Guns;
	Body->GetLoadout(Guns);
	if (!bDies && Guns.ContainsByPredicate([](const FBCLoadoutEntry& Gun) { return !Gun.Weapon.IsNone() && Gun.Weapon != TEXT("fists"); }))
	{
		Note = Case + TEXT(": still has the gun");
		return EResult::No;
	}
	const AGameStateBase* State = World()->GetGameState();
	const IBCPartyInterface* Party = State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr;
	const APawn* Partner = Party ? Party->GetPartner() : nullptr;
	if (Partner && FVector::Dist2D(Partner->GetActorLocation(), Me()->GetActorLocation()) > 2500.0)
	{
		Note = FString::Printf(TEXT("%s: the partner is %.0f m away"), *Case, FVector::Dist2D(Partner->GetActorLocation(), Me()->GetActorLocation()) / 100.0);
		return EResult::No;
	}
	Write(FString::Printf(TEXT("  %s: free after %.1f s, and walks"), *Case, Measured[0]));
	if (++JailCase < BCJailCheck::Most)
	{
		Part = 0;
		PartSince = FPlatformTime::Seconds();
		return EResult::Going;
	}
	Law->ClearHeat(Mine);
	Law->SetSuppressed(BCJailCheck::LawReason, true, Mine);
	Note = TEXT("a saved game from a cell, arrested, dead, arrested again, dead in handcuffs: each time free in Grapevine without stars, walking, the partner near");
	return EResult::Yes;
}

#endif
