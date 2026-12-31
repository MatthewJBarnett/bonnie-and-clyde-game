#include "BCLifeTypes.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "Dom/JsonObject.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY(LogBCLife);

uint32 BCLife::HashName(FName Name)
{
	return FCrc::StrCrc32(*Name.ToString().ToLower());
}

FString BCLife::CastName(const UObject* WorldContext, FName CastId)
{
	FString Name;
	if (UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext))
	{
		const TSharedPtr<FJsonObject> Entry = Data->FindEntry(TEXT("cast"), CastId);
		if (Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Name) && !Name.IsEmpty())
		{
			return Name;
		}
	}
	Name = CastId.ToString().Replace(TEXT("_"), TEXT(" "));
	return FName::NameToDisplayString(Name, false);
}

FString BCLife::PlaceName(const UObject* WorldContext, FName PlaceId)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	const FBCLocation* Location = Data ? Data->FindLocation(PlaceId) : nullptr;
	return Location ? Location->Name : FString();
}

FName BCLife::PaperTownAt(const UObject* WorldContext, const FVector& Position)
{
	static const FName Papers[] = { FName(TEXT("dallas")), FName(TEXT("joplin")), FName(TEXT("gibsland")), FName(TEXT("boise_city")) };
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
	FName Best = Papers[0];
	double BestDistance = TNumericLimits<double>::Max();
	for (const FName Town : Papers)
	{
		const FBCLocation* Location = Data ? Data->FindLocation(Town) : nullptr;
		const double Distance = Location ? FVector::DistSquared2D(Location->Position, Position) : TNumericLimits<double>::Max();
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Town;
		}
	}
	return Best;
}

FString BCLife::PaperName(FName PaperTown)
{
	if (PaperTown == TEXT("joplin"))
	{
		return TEXT("The Joplin Register");
	}
	if (PaperTown == TEXT("gibsland"))
	{
		return TEXT("The Bienville Ledger");
	}
	if (PaperTown == TEXT("boise_city"))
	{
		return TEXT("The Cimarron Sentinel");
	}
	return TEXT("The Dallas Dispatch");
}

FString BCLife::Money(int32 Cents)
{
	const int32 Whole = FMath::Abs(Cents) / 100;
	const int32 Rest = FMath::Abs(Cents) % 100;
	const FString Dollars = Whole >= 1000 ? FString::Printf(TEXT("%d,%03d"), Whole / 1000, Whole % 1000) : FString::FromInt(Whole);
	return Rest == 0 ? TEXT("$") + Dollars : FString::Printf(TEXT("$%s.%02d"), *Dollars, Rest);
}

double BCLife::TotalHours(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	return State ? State->GetTotalHours() : 0.0;
}
