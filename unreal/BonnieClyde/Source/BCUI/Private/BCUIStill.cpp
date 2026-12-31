// The photograph that is shown while a map opens.

#include "BCLog.h"
#include "BCTestMap.h"
#include "BCUIStyle.h"
#include "BCUISubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void UBCUISubsystem::DrawCurtain()
{
	if (Curtain <= 0.f || !bStill)
	{
		PickStill();
	}
	Curtain = 45.f;
	CurtainSeen = 0.f;
	CurtainWorld = GetPlayWorld();
}

void UBCUISubsystem::PickStill()
{
	// Words of their own, for as long as there are no pictures.
	static const TCHAR* const Help[] = {
		TEXT("Press {Map} to see where you are and where you need to go."),
		TEXT("The police only come if somebody sees what you do and tells them."),
		TEXT("When the police are looking for you, get out of sight and take a different car."),
		TEXT("If a friend is badly hurt, go to them and hold {Interact} to help them up.") };
	Still = FBCStill();
	Still.Help = Help[FMath::RandHelper(UE_ARRAY_COUNT(Help))];
	bStill = true;

	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data") / TEXT("UI") / TEXT("stills.json"))))
	{
		return;
	}
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() || !Root->TryGetArrayField(TEXT("stills"), List))
	{
		UE_LOG(LogBC, Warning, TEXT("stills.json cannot be read."));
		return;
	}
	TArray<FBCStill> Found;
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject>* Entry = nullptr;
		FString Picture;
		if (!Value.IsValid() || !Value->TryGetObject(Entry) || !(*Entry)->TryGetStringField(TEXT("picture"), Picture) || !BCStyle::HasPicture(FName(*Picture)))
		{
			continue;
		}
		FBCStill& One = Found.AddDefaulted_GetRef();
		One.Picture = FName(*Picture);
		(*Entry)->TryGetStringField(TEXT("caption"), One.Caption);
		(*Entry)->TryGetStringField(TEXT("help"), One.Help);
		(*Entry)->TryGetBoolField(TEXT("right"), One.bRight);
		(*Entry)->TryGetBoolField(TEXT("top"), One.bTop);
	}
	if (BCTestMap::IsTownGame(GetPlayWorld()))
	{
		// The small game has only these places. Nobody is shown a town that they cannot go to.
		TArray<FBCStill> Here = Found.FilterByPredicate([](const FBCStill& One) { return One.Picture.ToString().Contains(TEXT("grapevine")) || One.Picture.ToString().Contains(TEXT("dallas")); });
		if (Here.Num() > 0)
		{
			Found = MoveTemp(Here);
		}
	}
	if (Found.Num() > 1)
	{
		Found.RemoveAll([this](const FBCStill& One) { return One.Picture == LastStill; });
	}
	if (Found.Num() > 0)
	{
		Still = Found[FMath::RandHelper(Found.Num())];
		LastStill = Still.Picture;
		// Loaded now: while the map opens there is no time for it.
		BCStyle::Brush(Still.Picture);
	}
}
