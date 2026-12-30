#include "BCEconomyStateComponent.h"

#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCWalletComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	FString ToText(const TSharedRef<FJsonObject>& Root)
	{
		FString Text;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
		FJsonSerializer::Serialize(Root, Writer);
		return Text;
	}

	TSharedPtr<FJsonObject> FromText(const FString& Text)
	{
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Root) ? Root : nullptr;
	}
}

UBCEconomyStateComponent::UBCEconomyStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCEconomyStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEconomyStateComponent, Robberies, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEconomyStateComponent, Plan, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEconomyStateComponent, Notes, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEconomyStateComponent, Safehouses, Params);
}

UBCEconomyStateComponent* UBCEconomyStateComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCEconomyStateComponent>() : nullptr;
}

void UBCEconomyStateComponent::MarkNotes()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEconomyStateComponent, Notes, this);
}

void UBCEconomyStateComponent::MarkSafehouses()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEconomyStateComponent, Safehouses, this);
}

void UBCEconomyStateComponent::MarkRobberies()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEconomyStateComponent, Robberies, this);
}

void UBCEconomyStateComponent::MarkPlan()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEconomyStateComponent, Plan, this);
}

const FBCPlaceNote* UBCEconomyStateComponent::FindNote(FName Place) const
{
	return Notes.FindByPredicate([Place](const FBCPlaceNote& Note) { return Note.Place == Place; });
}

FBCPlaceNote& UBCEconomyStateComponent::EditNote(FName Place)
{
	FBCPlaceNote* Found = Notes.FindByPredicate([Place](const FBCPlaceNote& Note) { return Note.Place == Place; });
	if (!Found)
	{
		Found = &Notes.AddDefaulted_GetRef();
		Found->Place = Place;
	}
	return *Found;
}

const FBCSafehouse* UBCEconomyStateComponent::FindSafehouse(FName Place) const
{
	return Safehouses.FindByPredicate([Place](const FBCSafehouse& House) { return House.Place == Place; });
}

FBCSafehouse* UBCEconomyStateComponent::EditSafehouse(FName Place)
{
	return Safehouses.FindByPredicate([Place](const FBCSafehouse& House) { return House.Place == Place; });
}

void UBCEconomyStateComponent::RemoveSafehouse(FName Place)
{
	if (Safehouses.RemoveAll([Place](const FBCSafehouse& House) { return House.Place == Place; }) > 0)
	{
		MarkSafehouses();
	}
}

const FBCRobberyView* UBCEconomyStateComponent::FindRobbery(FName Place) const
{
	return Robberies.FindByPredicate([Place](const FBCRobberyView& View) { return View.Place == Place && View.Phase != EBCRobberyPhase::Over; });
}

// ---------------------------------------------------------------- the interface

bool UBCEconomyStateComponent::GetItemInfo(FName Item, FBCItemInfo& Out) const
{
	if (const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item))
	{
		Out = *Def;
		return true;
	}
	Out = FBCItemInfo();
	Out.Id = Item;
	Out.Name = BCEconomyTables::GetName(this, Item);
	if (const FBCGunOffer* Gun = BCEconomyTables::FindGun(Item))
	{
		Out.Kind = EBCItemKind::Weapon;
		Out.Price = Gun->Price;
		Out.Sell = Gun->Price * 2 / 5;
		Out.Weight = 4.f;
		return true;
	}
	return false;
}

bool UBCEconomyStateComponent::GiveItem(APlayerState* Player, FName Item, int32 Count)
{
	UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	return Economy && Economy->Give(Cast<ABCPlayerState>(Player), Item, Count);
}

bool UBCEconomyStateComponent::TakeItem(APlayerState* Player, FName Item, int32 Count)
{
	UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	return Economy && Economy->TakeFrom(Cast<ABCPlayerState>(Player), Item, Count);
}

int32 UBCEconomyStateComponent::CountItem(const APlayerState* Player, FName Item) const
{
	const UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	return Economy ? Economy->Count(Cast<ABCPlayerState>(Player), Item) : 0;
}

void UBCEconomyStateComponent::GiveOutfit(APlayerState* Player, FName Outfit)
{
	if (UBCWalletComponent* Wallet = UBCEconomySubsystem::WalletOf(Player))
	{
		Wallet->AddOutfit(Outfit);
	}
}

void UBCEconomyStateComponent::GiveSafehouse(FName Place)
{
	if (GetOwner()->HasAuthority() && !Place.IsNone() && !FindSafehouse(Place))
	{
		Safehouses.AddDefaulted_GetRef().Place = Place;
		MarkSafehouses();
	}
}

int32 UBCEconomyStateComponent::StartRobbery(FName Place, APawn* By, EBCRobberyMode Mode, int64 MinimumCents)
{
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	FText Unused;
	return Robbery && GetOwner()->HasAuthority() ? Robbery->Start(Place, By, Mode, MinimumCents, true, Unused) : 0;
}

void UBCEconomyStateComponent::AbortRobbery(int32 Id)
{
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	if (Robbery && GetOwner()->HasAuthority())
	{
		Robbery->Abort(Id);
	}
}

void UBCEconomyStateComponent::PrepareRobbery(FName Place, int64 MinimumCents, bool bInDrawers, const FString& Till)
{
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	if (Robbery && GetOwner()->HasAuthority())
	{
		Robbery->Prepare(Place, MinimumCents, bInDrawers, Till);
	}
}

void UBCEconomyStateComponent::ResetRobbery(FName Place)
{
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	if (Robbery && GetOwner()->HasAuthority())
	{
		Robbery->Reset(Place);
	}
}

void UBCEconomyStateComponent::ClaimStaff(FName Place)
{
	UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	if (Economy && GetOwner()->HasAuthority())
	{
		Economy->ClaimStaff(Place);
	}
}

// ---------------------------------------------------------------- save

FString UBCEconomyStateComponent::WriteSave() const
{
	const UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> List;
	// A job that is running is not saved. It is written down as done, or the vault would be full again after loading.
	TArray<FBCPlaceNote> Written = Notes;
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	for (const FBCRobberyView& View : Robberies)
	{
		const FBCPlace* Place = Things ? Things->FindPlace(View.Place) : nullptr;
		const FBCTakeProfile* Profile = Place ? BCEconomyTables::FindProfile(this, *Place) : nullptr;
		if (View.Taken <= 0 || !Profile || !Game)
		{
			continue;
		}
		FBCPlaceNote* Note = Written.FindByPredicate([&View](const FBCPlaceNote& One) { return One.Place == View.Place; });
		if (!Note)
		{
			Note = &Written.AddDefaulted_GetRef();
			Note->Place = View.Place;
		}
		Note->LastRobbed = static_cast<float>(Game->GetTotalHours());
		Note->ClosedUntil = Note->LastRobbed + Profile->CooldownDays * 24.f;
		Note->Level = static_cast<uint8>(FMath::Min(3, Note->Level + 1));
	}
	for (const FBCPlaceNote& Note : Written)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("id"), Note.Place.ToString());
		Entry->SetNumberField(TEXT("f"), Note.Facts);
		Entry->SetNumberField(TEXT("l"), Note.Level);
		Entry->SetNumberField(TEXT("n"), Note.TimesRobbed);
		Entry->SetNumberField(TEXT("u"), FMath::RoundToInt32(Note.ClosedUntil));
		Entry->SetNumberField(TEXT("r"), FMath::RoundToInt32(Note.LastRobbed));
		Entry->SetBoolField(TEXT("b"), Note.bBooksBurnt);
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root->SetArrayField(TEXT("places"), List);
	List.Reset();
	for (const FBCSafehouse& House : Safehouses)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("id"), House.Place.ToString());
		Entry->SetNumberField(TEXT("up"), House.Upgrades);
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root->SetArrayField(TEXT("houses"), List);
	if (!Plan.Place.IsNone())
	{
		// Roles and shares are agreed anew: who sits at the table may be somebody else.
		Root->SetStringField(TEXT("plan"), Plan.Place.ToString());
		Root->SetNumberField(TEXT("chosen"), Plan.Chosen);
	}
	const UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	Root->SetBoolField(TEXT("bribed"), Robbery && Robbery->IsBribed());
	if (Economy)
	{
		Economy->WriteTo(*Root);
	}
	return ToText(Root);
}

void UBCEconomyStateComponent::ReadSave(const FString& Text, int32 Version)
{
	const TSharedPtr<FJsonObject> Root = FromText(Text);
	if (!Root.IsValid() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const auto Number = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key)
	{
		double Value = 0.0;
		Object->TryGetNumberField(Key, Value);
		return Value;
	};
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	Notes.Reset();
	if (Root->TryGetArrayField(TEXT("places"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			FString Id;
			if (Value.IsValid() && Value->TryGetObject(Entry) && (*Entry)->TryGetStringField(TEXT("id"), Id))
			{
				FBCPlaceNote& Note = EditNote(FName(*Id));
				Note.Facts = static_cast<uint8>(Number(*Entry, TEXT("f")));
				Note.Level = static_cast<uint8>(FMath::Clamp(Number(*Entry, TEXT("l")), 0.0, 3.0));
				Note.TimesRobbed = static_cast<uint8>(Number(*Entry, TEXT("n")));
				Note.ClosedUntil = static_cast<float>(Number(*Entry, TEXT("u")));
				Note.LastRobbed = static_cast<float>(Number(*Entry, TEXT("r")));
				bool bBurnt = false;
				(*Entry)->TryGetBoolField(TEXT("b"), bBurnt);
				Note.bBooksBurnt = bBurnt;
			}
		}
	}
	Safehouses.Reset();
	if (Root->TryGetArrayField(TEXT("houses"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			FString Id;
			if (Value.IsValid() && Value->TryGetObject(Entry) && (*Entry)->TryGetStringField(TEXT("id"), Id) && !FindSafehouse(FName(*Id)))
			{
				FBCSafehouse& House = Safehouses.AddDefaulted_GetRef();
				House.Place = FName(*Id);
				House.Upgrades = static_cast<uint8>(Number(*Entry, TEXT("up")));
			}
		}
	}
	if (UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>())
	{
		Economy->ReadFrom(*Root);
	}
	FString Planned;
	if (Root->TryGetStringField(TEXT("plan"), Planned) && !Planned.IsEmpty())
	{
		Plan.Place = FName(*Planned);
		Plan.Chosen = static_cast<uint8>(Number(Root, TEXT("chosen")));
		MarkPlan();
	}
	bool bPaid = false;
	UBCRobberySubsystem* Robbery = GetWorld()->GetSubsystem<UBCRobberySubsystem>();
	if (Robbery && Root->TryGetBoolField(TEXT("bribed"), bPaid) && bPaid)
	{
		Robbery->SetBribed();
	}
	MarkNotes();
	MarkSafehouses();
}

FString UBCEconomyStateComponent::WritePlayerSave(const ABCPlayerState* Player) const
{
	const UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	if (!Economy || !Player || !UBCEconomySubsystem::WalletOf(Player))
	{
		return FString();
	}
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Economy->WritePlayer(*Player, *Root);
	return ToText(Root);
}

void UBCEconomyStateComponent::ReadPlayerSave(ABCPlayerState* Player, const FString& Text, int32 Version)
{
	UBCEconomySubsystem* Economy = GetWorld()->GetSubsystem<UBCEconomySubsystem>();
	const TSharedPtr<FJsonObject> Root = FromText(Text);
	if (Economy && Player && Root.IsValid() && GetOwner()->HasAuthority())
	{
		Economy->ReadPlayer(*Player, *Root);
	}
}
