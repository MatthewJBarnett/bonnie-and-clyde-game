#include "BCLawStateComponent.h"

#include "BCDataSubsystem.h"
#include "BCLawCourts.h"
#include "BCLawDirector.h"
#include "BCLawHunter.h"
#include "BCLawPlayerComponent.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCLawStateComponent::UBCLawStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCLawStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, CutLines, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Calls, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Verdicts, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, Notices, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, HunterStage, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCLawStateComponent, HunterExpects, Params);
}

void UBCLawStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Notices.Num() > 0)
	{
		// What was said before we came in is history.
		LastNoticeId = Notices.Last().Id;
	}
}

UBCLawSubsystem* UBCLawStateComponent::GetServer() const
{
	UBCLawSubsystem* Law = GetWorld() ? GetWorld()->GetSubsystem<UBCLawSubsystem>() : nullptr;
	return Law && Law->IsAuthority() && Law->IsReady() ? Law : nullptr;
}

void UBCLawStateComponent::OnRep_Any()
{
	OnChanged.Broadcast();
}

void UBCLawStateComponent::OnRep_Notices()
{
	if (!HasBegunPlay())
	{
		return;
	}
	for (const FBCLawNotice& Notice : Notices)
	{
		if (Notice.Id > LastNoticeId)
		{
			LastNoticeId = Notice.Id;
			OnNotice.Broadcast(Notice);
		}
	}
}

void UBCLawStateComponent::AddNotice(const FString& Speaker, const FString& Text, FName About)
{
	FBCLawNotice Notice;
	Notice.Id = Notices.Num() > 0 ? Notices.Last().Id + 1 : LastNoticeId + 1;
	Notice.Speaker = Speaker;
	Notice.Text = Text;
	Notice.About = About;
	Notices.Add(Notice);
	if (Notices.Num() > 6)
	{
		Notices.RemoveAt(0);
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Notices, this);
	OnRep_Notices();
}

void UBCLawStateComponent::SetCutLines(const TArray<FBCLawCutLine>& Lines)
{
	CutLines = Lines;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, CutLines, this);
	OnRep_Any();
}

void UBCLawStateComponent::SetCalls(const TArray<FBCLawCall>& NewCalls)
{
	bool bSame = NewCalls.Num() == Calls.Num();
	for (int32 Index = 0; bSame && Index < Calls.Num(); ++Index)
	{
		bSame = Calls[Index].Id == NewCalls[Index].Id && Calls[Index].Stage == NewCalls[Index].Stage && Calls[Index].Witness == NewCalls[Index].Witness
			&& FVector::DistSquared(Calls[Index].Location, NewCalls[Index].Location) < FMath::Square(300.0);
	}
	if (!bSame)
	{
		Calls = NewCalls;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Calls, this);
		OnRep_Any();
	}
}

void UBCLawStateComponent::SetVerdicts(const TArray<FBCTownVerdict>& NewVerdicts)
{
	bool bSame = NewVerdicts.Num() == Verdicts.Num();
	for (int32 Index = 0; bSame && Index < Verdicts.Num(); ++Index)
	{
		const FBCTownVerdict& Old = Verdicts[Index];
		const FBCTownVerdict& New = NewVerdicts[Index];
		bSame = Old.Town == New.Town && Old.OutlawId == New.OutlawId && Old.Opinion == New.Opinion && Old.Fame == New.Fame;
	}
	if (!bSame)
	{
		Verdicts = NewVerdicts;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, Verdicts, this);
		OnRep_Any();
	}
}

void UBCLawStateComponent::SetHunter(int32 Stage, FName Expects)
{
	if (HunterStage != Stage || HunterExpects != Expects)
	{
		HunterStage = static_cast<uint8>(FMath::Clamp(Stage, 0, 5));
		HunterExpects = Expects;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, HunterStage, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCLawStateComponent, HunterExpects, this);
		OnRep_Any();
	}
}

// ---- Service, server side

void UBCLawStateComponent::ReportCrime(const FBCCrimeReport& Report)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ReportCrime(Report);
	}
}

void UBCLawStateComponent::ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ReportHelp(Helper, Helped, Help);
	}
}

void UBCLawStateComponent::SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->Courts().Spread(OutlawId, Deed, FMath::Clamp(Sympathy, -1.f, 1.f), FMath::Clamp(Weight, 0.f, 3.f), Where);
		if (Deed == TEXT("eastham_raid"))
		{
			Law->Hunter().Begin();
		}
	}
}

bool UBCLawStateComponent::SilenceWitness(AActor* Witness)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->Witnesses().Silence(Witness);
}

bool UBCLawStateComponent::CutPhoneLine(AActor* By, FName LineKey)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->Witnesses().Cut(Law->OutlawOf(By), LineKey);
}

void UBCLawStateComponent::NotifySleep(const APlayerState* Player, FName LocationId)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->NotifySleep(Player, LocationId);
	}
}

void UBCLawStateComponent::SetHeat(const APlayerState* Player, float Stars)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->SetHeat(Player, Stars);
	}
}

void UBCLawStateComponent::ClearHeat(const APlayerState* Player)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->ClearHeat(Player);
	}
}

void UBCLawStateComponent::SetSuppressed(FName Reason, bool bSuppressed)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->SetSuppressed(Reason, bSuppressed);
	}
}

void UBCLawStateComponent::SpawnPolice(FName Agency, const FVector& Near, int32 Cars)
{
	UBCLawSubsystem* Law = GetServer();
	EBCLawAgency Kind = EBCLawAgency::Deputy;
	if (Law && BCLawTables::FindAgency(Agency, Kind))
	{
		for (int32 Index = 0; Index < FMath::Clamp(Cars, 1, 6); ++Index)
		{
			Law->Director().SpawnNear(Kind, Near, 120.f, nullptr, nullptr);
		}
	}
}

void UBCLawStateComponent::RegisterCrowd(UObject* Crowd)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->Crowd = Crowd;
	}
}

void UBCLawStateComponent::RegisterRoad(const TArray<FVector>& Points, float Width, bool bDirt)
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->RegisterRoad(Points, Width, bDirt);
	}
}

void UBCLawStateComponent::FinishRoads()
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		Law->FinishRoads();
	}
}

FString UBCLawStateComponent::ExportSave() const
{
	const UBCLawSubsystem* Law = GetServer();
	return Law ? Law->ExportSave() : FString();
}

bool UBCLawStateComponent::ImportSave(const FString& Json)
{
	UBCLawSubsystem* Law = GetServer();
	return Law && Law->ImportSave(Json);
}

// ---- Service, everywhere: from replicated state only

float UBCLawStateComponent::GetHeat(const APlayerState* Player) const
{
	const UBCLawPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
	return Component ? Component->Heat10 / 10.f : 0.f;
}

EBCCustody UBCLawStateComponent::GetCustody(const APlayerState* Player) const
{
	const UBCLawPlayerComponent* Component = Player ? Player->FindComponentByClass<UBCLawPlayerComponent>() : nullptr;
	return Component ? Component->Custody : EBCCustody::Free;
}

bool UBCLawStateComponent::IsWanted(const AActor* Actor) const
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		const FBCOutlaw* Outlaw = Law->OutlawOf(Actor);
		return Outlaw && Outlaw->Shown >= 1.f;
	}
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && GetHeat(Pawn->GetPlayerState()) >= 1.f;
}

bool UBCLawStateComponent::IsPhoneWorking(FName LocationId) const
{
	if (UBCLawSubsystem* Law = GetServer())
	{
		return Law->Witnesses().IsWorking(LocationId);
	}
	FName Trunk;
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	const FBCLocation* Place = Data ? Data->FindLocation(LocationId) : nullptr;
	if (Place)
	{
		double Best = 1.0e12;
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Edge = FVector::Dist2D(Pair.Value.Position, Place->Position) - Pair.Value.Radius;
			if (Pair.Value.Radius > 0.f && Edge < Best)
			{
				Best = Edge;
				Trunk = FName(*(TEXT("trunk_") + Pair.Key.ToString()));
			}
		}
	}
	return !CutLines.ContainsByPredicate([LocationId, Trunk](const FBCLawCutLine& Line) { return Line.Key == LocationId || Line.Key == Trunk; });
}

float UBCLawStateComponent::GetOpinion(FName OutlawId, FName TownId) const
{
	for (const FBCTownVerdict& Verdict : Verdicts)
	{
		if (Verdict.Town == TownId && Verdict.OutlawId == OutlawId)
		{
			return Verdict.Opinion / 100.f;
		}
	}
	return 0.f;
}

FName UBCLawStateComponent::GetRegion(const FVector& Location) const
{
	return BCLawTables::GetRegion(Location);
}
