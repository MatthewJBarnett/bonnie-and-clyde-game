#include "BCMindStateComponent.h"

#include "BCGameFramework.h"
#include "BCMindSubsystem.h"
#include "Engine/World.h"

UBCMindSubsystem* UBCMindStateComponent::Minds() const
{
	UBCMindSubsystem* Found = GetWorld() ? GetWorld()->GetSubsystem<UBCMindSubsystem>() : nullptr;
	return Found && Found->IsReady() ? Found : nullptr;
}

bool UBCMindStateComponent::GetMind(FName Id, FBCMindView& Out) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found && Found->GetMind(Id, Out);
}

bool UBCMindStateComponent::GetErrand(FName ResidentId, FName& OutPlace, FName& OutDo, float& OutUntil) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found && Found->GetErrand(ResidentId, OutPlace, OutDo, OutUntil);
}

void UBCMindStateComponent::AddTalkOptions(FName ResidentId, const ABCPlayerState* Player, float Opinion, TArray<FBCLifeOption>& Out) const
{
	if (const UBCMindSubsystem* Found = Minds())
	{
		Found->AddTalkOptions(ResidentId, Player, Opinion, Out);
	}
}

bool UBCMindStateComponent::ChooseTalkOption(FName ResidentId, ABCPlayerState* Player, FName Option, float Opinion, FString& OutAnswer)
{
	UBCMindSubsystem* Found = Minds();
	return Found && Found->ChooseTalkOption(ResidentId, Player, Option, Opinion, OutAnswer);
}

float UBCMindStateComponent::GetTill(FName PlaceId) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found ? static_cast<float>(Found->GetTill(PlaceId)) : 1.f;
}

float UBCMindStateComponent::GetHoursSinceRobbed(FName PlaceId) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found ? Found->GetHoursSinceRobbed(PlaceId) : -1.f;
}

FString UBCMindStateComponent::GetBelongings(const AActor* Person) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found ? Found->GetBelongings(Person) : FString();
}

FName UBCMindStateComponent::FindHeir(FName PlaceId) const
{
	const UBCMindSubsystem* Found = Minds();
	return Found ? Found->FindHeir(PlaceId) : FName();
}

void UBCMindStateComponent::TakePlace(FName PlaceId, FName MindId)
{
	if (UBCMindSubsystem* Found = Minds())
	{
		Found->TakePlace(PlaceId, MindId);
	}
}

void UBCMindStateComponent::Arrested(const AActor* Person)
{
	if (UBCMindSubsystem* Found = Minds())
	{
		Found->Arrested(Person);
	}
}

bool UBCMindStateComponent::GetCarThings(const AActor* Car, FString& OutNote, TArray<FName>& OutThings) const
{
	const UBCMindSubsystem* Known = GetWorld() ? GetWorld()->GetSubsystem<UBCMindSubsystem>() : nullptr;
	return Known && Known->GetCarThings(Car, OutNote, OutThings);
}
