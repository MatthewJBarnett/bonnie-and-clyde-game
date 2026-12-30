#include "BCPlayStyle.h"

#include "BCDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/SubsystemCollection.h"

namespace
{
	float Number(const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, float Default)
	{
		double Value = Default;
		if (Object.IsValid())
		{
			Object->TryGetNumberField(Key, Value);
		}
		return static_cast<float>(Value);
	}

	TSharedPtr<FJsonObject> Child(const TSharedPtr<FJsonObject>& Object, const TCHAR* Key)
	{
		const TSharedPtr<FJsonObject>* Found = nullptr;
		return Object.IsValid() && Object->TryGetObjectField(Key, Found) && Found ? *Found : nullptr;
	}
}

UBCPlayStyleSubsystem* UBCPlayStyleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBCPlayStyleSubsystem>() : nullptr;
}

void UBCPlayStyleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UBCDataSubsystem>();
	Super::Initialize(Collection);

	UBCDataSubsystem* Data = GetGameInstance()->GetSubsystem<UBCDataSubsystem>();
	if (!Data)
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("cast")))
	{
		const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
		FString Id;
		if (!Object.IsValid() || !Object->TryGetStringField(TEXT("id"), Id))
		{
			continue;
		}

		TUniquePtr<FBCPlayStyle> Style = MakeUnique<FBCPlayStyle>();
		const TSharedPtr<FJsonObject> Move = Child(Object, TEXT("move"));
		Style->Walk = Number(Move, TEXT("walk"), 1.5f) * 100.f;
		Style->Run = Number(Move, TEXT("run"), 3.9f) * 100.f;
		Style->Sprint = Number(Move, TEXT("sprint"), 5.9f) * 100.f;
		Style->Crouch = Number(Move, TEXT("crouch"), 1.5f) * 100.f;
		Style->StaminaSeconds = FMath::Max(1.f, Number(Move, TEXT("stamina"), 9.f));
		Style->Turn = Number(Move, TEXT("turn"), 10.f);

		const TSharedPtr<FJsonObject> Gait = Child(Object, TEXT("gait"));
		Style->Limp = Number(Gait, TEXT("limp"), 0.f);
		Style->Sway = Number(Gait, TEXT("sway"), .3f);
		Style->Swagger = Number(Gait, TEXT("swagger"), .2f);
		Style->Stoop = Number(Gait, TEXT("stoop"), 0.f);

		if (const TSharedPtr<FJsonObject> Mods = Child(Object, TEXT("mods")))
		{
			for (const auto& Pair : Mods->Values)
			{
				double Mod = 1.0;
				if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Mod))
				{
					Style->Mods.Add(FName(*FString(Pair.Key)), static_cast<float>(Mod));
				}
			}
		}
		CastIds.Add(FName(*Id));
		Styles.Add(FName(*Id), MoveTemp(Style));
	}
}

void UBCPlayStyleSubsystem::SetProvider(TScriptInterface<IBCCastProvider> NewProvider)
{
	Provider = NewProvider;
	if (const IBCCastProvider* Source = Provider.GetInterface())
	{
		for (TPair<FName, TUniquePtr<FBCPlayStyle>>& Pair : Styles)
		{
			// Written in place: the default stays when the provider has nothing better.
			Source->GetPlayStyle(Pair.Key, *Pair.Value);
		}
	}
}

const FBCPlayStyle& UBCPlayStyleSubsystem::GetStyle(FName CastId)
{
	if (const TUniquePtr<FBCPlayStyle>* Found = Styles.Find(CastId))
	{
		return **Found;
	}
	TUniquePtr<FBCPlayStyle> Style = MakeUnique<FBCPlayStyle>();
	if (const IBCCastProvider* Source = Provider.GetInterface())
	{
		Source->GetPlayStyle(CastId, *Style);
	}
	return *Styles.Add(CastId, MoveTemp(Style));
}

TSoftObjectPtr<UBCCharacterBody> UBCPlayStyleSubsystem::GetBody(FName CastId) const
{
	TSoftObjectPtr<UBCCharacterBody> Body;
	const IBCCastProvider* Source = Provider.GetInterface();
	if (Source && Source->GetBody(CastId, Body))
	{
		return Body;
	}
	const FString Name = TEXT("DA_Body_") + CastId.ToString();
	return TSoftObjectPtr<UBCCharacterBody>(FSoftObjectPath(TEXT("/Game/Generated/Characters/") + Name + TEXT(".") + Name));
}
