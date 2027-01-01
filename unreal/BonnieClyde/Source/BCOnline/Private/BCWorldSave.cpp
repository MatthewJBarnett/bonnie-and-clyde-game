#include "BCWorldSave.h"

#include "BCDates.h"
#include "BCOnlineSettings.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "Components/ActorComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "JsonObjectConverter.h"
#include "Misc/Compression.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/UObjectIterator.h"

namespace
{
	constexpr uint32 FileMagic = 0x56534342; // "BCSV"
	constexpr int32 MaxSections = 512;
	constexpr int32 MaxVehicles = 40;
	constexpr int32 MaxBags = 60;

	const FName CoreSection = TEXT("core");
	const FName VehicleSection = TEXT("vehicles");
	const FName PlantSection = TEXT("plants");
	const FName BagSection = TEXT("bags");
	const FName BuildingSection = TEXT("buildings");
	const FName LawSection = TEXT("law");
	const FName LifeSection = TEXT("life");
	const FName MissionSection = TEXT("missions");
	const TCHAR* const ModulePrefix = TEXT("m:");
	const TCHAR* const PlayerPrefix = TEXT("player:");

	/** Strings as counted UTF-8. The length is checked against what is left, because the bytes may come from another machine. */
	void Text(FArchive& Ar, FString& Value)
	{
		if (Ar.IsLoading())
		{
			Value.Reset();
			int32 Num = 0;
			Ar << Num;
			if (Ar.IsError() || Num < 0 || Num > Ar.TotalSize() - Ar.Tell())
			{
				Ar.SetError();
				return;
			}
			if (Num > 0)
			{
				TArray<ANSICHAR> Bytes;
				Bytes.SetNumUninitialized(Num);
				Ar.Serialize(Bytes.GetData(), Num);
				const FUTF8ToTCHAR Converted(Bytes.GetData(), Num);
				Value.AppendChars(Converted.Get(), Converted.Length());
			}
		}
		else
		{
			const FTCHARToUTF8 Converted(*Value, Value.Len());
			int32 Num = Converted.Length();
			Ar << Num;
			if (Num > 0)
			{
				Ar.Serialize(const_cast<ANSICHAR*>(reinterpret_cast<const ANSICHAR*>(Converted.Get())), Num);
			}
		}
	}

	void Name(FArchive& Ar, FName& Value)
	{
		FString String = Ar.IsLoading() ? FString() : Value.ToString();
		Text(Ar, String);
		if (Ar.IsLoading())
		{
			if (String.Len() >= NAME_SIZE)
			{
				Ar.SetError();
				return;
			}
			Value = FName(*String);
		}
	}

	bool Count(FArchive& Ar, int32& Num, int32 Max)
	{
		Ar << Num;
		if (Ar.IsError() || Num < 0 || Num > Max)
		{
			Ar.SetError();
			return false;
		}
		return true;
	}

	void Serialize(FArchive& Ar, FBCWorldSave& Save)
	{
		Text(Ar, Save.GameId);
		Text(Ar, Save.Code);
		Text(Ar, Save.Secret);
		Ar << Save.Generation;
		Text(Ar, Save.Title);
		Ar << Save.SavedAt;
		Ar << Save.Seconds;
		uint8 Flags = Save.bFromAnotherHost ? 1 : 0;
		Ar << Flags;
		Save.bFromAnotherHost = (Flags & 1) != 0;

		int32 Num = Save.Players.Num();
		if (!Count(Ar, Num, MaxSections))
		{
			return;
		}
		Save.Players.SetNum(Num);
		for (FString& Player : Save.Players)
		{
			Text(Ar, Player);
		}

		Num = Save.Sections.Num();
		if (!Count(Ar, Num, MaxSections))
		{
			return;
		}
		if (Ar.IsLoading())
		{
			for (int32 Index = 0; Index < Num && !Ar.IsError(); ++Index)
			{
				FName Key;
				FBCSaveSection Section;
				Name(Ar, Key);
				Ar << Section.Version;
				Text(Ar, Section.Text);
				Save.Sections.Add(Key, MoveTemp(Section));
			}
		}
		else
		{
			for (TPair<FName, FBCSaveSection>& Pair : Save.Sections)
			{
				Name(Ar, Pair.Key);
				Ar << Pair.Value.Version;
				Text(Ar, Pair.Value.Text);
			}
		}

		Num = Save.Removed.Num();
		if (!Count(Ar, Num, MaxSections))
		{
			return;
		}
		Save.Removed.SetNum(Num);
		for (FName& Key : Save.Removed)
		{
			Name(Ar, Key);
		}
	}

	template <class TStruct>
	FString ToText(const TStruct& Struct)
	{
		FString Out;
		FJsonObjectConverter::UStructToJsonObjectString(Struct, Out, 0, 0, 0, nullptr, false);
		return Out;
	}

	template <class TStruct>
	bool FromText(const FString& Json, TStruct& Out)
	{
		return !Json.IsEmpty() && FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Out, 0, 0);
	}

	void Put(FBCWorldSave& Save, FName Key, const FString& Value, int32 Version = 1)
	{
		if (Value.IsEmpty())
		{
			// Nothing to say is not the same as "gone": a module that is not ready yet must not wipe what the save knew.
			return;
		}
		FBCSaveSection& Section = Save.Sections.FindOrAdd(Key);
		Section.Version = Version;
		Section.Text = Value;
	}

	const FString& Find(const FBCWorldSave& Save, FName Key)
	{
		static const FString Empty;
		const FBCSaveSection* Section = Save.Sections.Find(Key);
		return Section ? Section->Text : Empty;
	}

	void ForEachSaveable(UWorld* World, TFunctionRef<void(IBCSaveable&)> Visit)
	{
		if (!World)
		{
			return;
		}
		// Collected first: reading a save may add components.
		TArray<UObject*> Objects;
		if (AGameStateBase* State = World->GetGameState())
		{
			Objects.Add(State);
			for (UActorComponent* Component : State->GetComponents())
			{
				Objects.Add(Component);
			}
		}
		for (TObjectIterator<UWorldSubsystem> It; It; ++It)
		{
			if (!It->IsTemplate() && It->GetWorld() == World)
			{
				Objects.Add(*It);
			}
		}
		for (TObjectIterator<UGameInstanceSubsystem> It; It; ++It)
		{
			if (!It->IsTemplate() && It->GetGameInstance() == World->GetGameInstance())
			{
				Objects.Add(*It);
			}
		}
		TArray<IBCSaveable*> Saveables;
		for (UObject* Object : Objects)
		{
			if (IBCSaveable* Saveable = Cast<IBCSaveable>(Object))
			{
				Saveables.Add(Saveable);
			}
		}
		// Missions last, because a running one looks for what the others bring back.
		for (const bool bMissions : { false, true })
		{
			for (IBCSaveable* Saveable : Saveables)
			{
				if ((Saveable->GetSaveName() == MissionSection) == bMissions)
				{
					Visit(*Saveable);
				}
			}
		}
	}

	/** Some modules have both ways of saving. One is enough. */
	template <class TInterface>
	TInterface* WithoutSaveable(TInterface* Interface)
	{
		return Interface && !Cast<IBCSaveable>(Cast<UObject>(Interface)) ? Interface : nullptr;
	}

	/** Money and things pass between these, the players, the sacks and the cars: all of them are read at the same moment, or something would be there twice. */
	bool HoldsThings(FName Module)
	{
		static const TSet<FName> Names = { FName(TEXT("economy")), FName(TEXT("film")), FName(TEXT("minigames")), FName(TEXT("missions")) };
		return Names.Contains(Module);
	}

	FName ModuleSection(FName Module)
	{
		return FName(*(ModulePrefix + Module.ToString()));
	}

	IBCBagInterface* AsBag(AActor* Actor)
	{
		if (IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor))
		{
			return Bag;
		}
		return Actor ? Cast<IBCBagInterface>(Actor->FindComponentByInterface(UBCBagInterface::StaticClass())) : nullptr;
	}

	TArray<FString> Troubles;

	void NoteTrouble(const FString& What)
	{
		UE_LOG(LogBC, Error, TEXT("Saved game: %s could not be read."), *What);
		Troubles.AddUnique(What);
	}

	/** For the player, who knows no names of files. */
	FString NameForPeople(FName Section)
	{
		static const TMap<FString, FString> Names = {
			{ TEXT("core"), TEXT("the day and the hour") }, { TEXT("vehicles"), TEXT("the cars") }, { TEXT("bags"), TEXT("the sacks") }, { TEXT("law"), TEXT("what the police know") },
			{ TEXT("life"), TEXT("what people remember") }, { TEXT("missions"), TEXT("the jobs") }, { TEXT("m:missions"), TEXT("the jobs") }, { TEXT("m:economy"), TEXT("houses, hidden money and shops") },
			{ TEXT("m:legend"), TEXT("your legend") }, { TEXT("m:film"), TEXT("the photographs") }, { TEXT("m:environment"), TEXT("the weather") }, { TEXT("m:record"), TEXT("the record of your deeds") } };
		const FString Key = Section.ToString();
		const FString* Found = Names.Find(Key);
		return Found ? *Found : Key.StartsWith(PlayerPrefix) ? FString(TEXT("what one of you carried")) : FString::Printf(TEXT("a small part (%s)"), *Key);
	}

	/** Text that says it is JSON and is not. What was written by an older version is no trouble: what it lacks gets the usual value. */
	bool IsBroken(const FString& Json)
	{
		if (!Json.StartsWith(TEXT("{")))
		{
			return false;
		}
		TSharedPtr<FJsonObject> Object;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		return !FJsonSerializer::Deserialize(Reader, Object) || !Object.IsValid();
	}

	/** Down to the disk before the old file is touched. Otherwise a cut of the power could leave a new name with nothing behind it. */
	bool WriteThrough(const FString& Path, const TArray<uint8>& Bytes)
	{
		const TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*Path));
		return File.IsValid() && File->Write(Bytes.GetData(), Bytes.Num()) && File->Flush(true);
	}

	FString PlateOf(const AActor* Vehicle)
	{
		FBCVehicleReadout Readout;
		if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle))
		{
			Car->GetReadout(Readout);
		}
		return Readout.Plate;
	}
}

// ---------------------------------------------------------------- bytes

bool BCSave::Pack(const FBCWorldSave& Save, TArray<uint8>& Out)
{
	TArray<uint8> Plain;
	FMemoryWriter Writer(Plain);
	FBCWorldSave Copy = Save;
	Serialize(Writer, Copy);
	if (Writer.IsError() || Plain.IsEmpty() || Plain.Num() > MaxBytes)
	{
		return false;
	}

	int32 PackedSize = FCompression::CompressMemoryBound(NAME_Zlib, Plain.Num());
	TArray<uint8> Packed;
	Packed.SetNumUninitialized(PackedSize);
	if (!FCompression::CompressMemory(NAME_Zlib, Packed.GetData(), PackedSize, Plain.GetData(), Plain.Num()))
	{
		return false;
	}

	Out.Reset();
	FMemoryWriter Header(Out);
	uint32 Magic = FileMagic;
	int32 Version = FBCWorldSave::Format;
	int32 PlainSize = Plain.Num();
	uint32 Crc = FCrc::MemCrc32(Plain.GetData(), Plain.Num());
	Header << Magic << Version << PlainSize << PackedSize << Crc;
	Header.Serialize(Packed.GetData(), PackedSize);
	return !Header.IsError();
}

EBCSaveResult BCSave::Unpack(const TArray<uint8>& Bytes, FBCWorldSave& Out)
{
	uint32 Magic = 0;
	int32 Version = 0;
	int32 PlainSize = 0;
	int32 PackedSize = 0;
	uint32 Crc = 0;
	constexpr int32 HeaderSize = 20;
	if (Bytes.Num() <= HeaderSize)
	{
		return EBCSaveResult::Damaged;
	}
	FMemoryReader Header(Bytes);
	Header << Magic << Version << PlainSize << PackedSize << Crc;
	if (Magic != FileMagic || Version < 1)
	{
		return EBCSaveResult::Damaged;
	}
	if (Version > FBCWorldSave::Format)
	{
		return EBCSaveResult::TooNew;
	}
	if (PlainSize <= 0 || PlainSize > MaxBytes || PackedSize <= 0 || PackedSize != Bytes.Num() - HeaderSize)
	{
		return EBCSaveResult::Damaged;
	}
	TArray<uint8> Plain;
	Plain.SetNumUninitialized(PlainSize);
	if (!FCompression::UncompressMemory(NAME_Zlib, Plain.GetData(), PlainSize, Bytes.GetData() + HeaderSize, PackedSize)
		|| FCrc::MemCrc32(Plain.GetData(), PlainSize) != Crc)
	{
		return EBCSaveResult::Damaged;
	}
	FMemoryReader Reader(Plain);
	FBCWorldSave Save;
	Serialize(Reader, Save);
	if (Reader.IsError() || !Save.IsValid())
	{
		return EBCSaveResult::Damaged;
	}
	Out = MoveTemp(Save);
	return EBCSaveResult::Ok;
}

FString BCSave::GetMap(const FBCWorldSave& Save)
{
	const FBCSaveSection* Map = Save.Sections.Find(MapSection);
	return Map && !Map->Text.IsEmpty() ? Map->Text : UBCOnlineSettings::Get().Map;
}

FString BCSave::GetPlace(const FBCWorldSave& Save)
{
	const FBCSaveSection* Kind = Save.Sections.Find(KindSection);
	const bool bTown = Kind ? Kind->Text == TEXT("town") : GetMap(Save) == UBCOnlineSettings::Get().Map;
	return bTown ? TEXT("Grapevine only") : TEXT("The whole country");
}

uint32 BCSave::HashSection(const FBCSaveSection& Section)
{
	return HashCombine(FCrc::StrCrc32(*Section.Text), static_cast<uint32>(Section.Version));
}

bool BCSave::MakePatch(const FBCWorldSave& Now, const TMap<FName, uint32>& Known, FBCWorldSave& OutPatch, TMap<FName, uint32>& OutKnown, bool bTalk)
{
	// What people have told each other changes every few seconds a little, and is sent as a whole.
	static const TSet<FName> Slow = { LifeSection, ModuleSection(TEXT("legend")), ModuleSection(TEXT("minds")), ModuleSection(TEXT("ripples")) };
	OutPatch = FBCWorldSave();
	OutPatch.GameId = Now.GameId;
	OutPatch.Code = Now.Code;
	OutPatch.Secret = Now.Secret;
	OutPatch.Generation = Now.Generation;
	OutPatch.Title = Now.Title;
	OutPatch.SavedAt = Now.SavedAt;
	OutPatch.Seconds = Now.Seconds;
	OutPatch.Players = Now.Players;
	OutKnown.Reset();
	for (const TPair<FName, FBCSaveSection>& Pair : Now.Sections)
	{
		const uint32* Old = Known.Find(Pair.Key);
		if (Old && !bTalk && Slow.Contains(Pair.Key))
		{
			OutKnown.Add(Pair.Key, *Old);
			continue;
		}
		const uint32 Hash = HashSection(Pair.Value);
		OutKnown.Add(Pair.Key, Hash);
		if (!Old || *Old != Hash)
		{
			OutPatch.Sections.Add(Pair.Key, Pair.Value);
		}
	}
	for (const TPair<FName, uint32>& Pair : Known)
	{
		if (!Now.Sections.Contains(Pair.Key))
		{
			OutPatch.Removed.Add(Pair.Key);
		}
	}
	return OutPatch.Sections.Num() > 0 || OutPatch.Removed.Num() > 0;
}

void BCSave::ApplyPatch(FBCWorldSave& Base, FBCWorldSave&& Patch)
{
	if (Base.GameId != Patch.GameId)
	{
		Base = FBCWorldSave();
	}
	TMap<FName, FBCSaveSection> Sections = MoveTemp(Base.Sections);
	for (TPair<FName, FBCSaveSection>& Pair : Patch.Sections)
	{
		Sections.Add(Pair.Key, MoveTemp(Pair.Value));
	}
	for (const FName Key : Patch.Removed)
	{
		Sections.Remove(Key);
	}
	Base = MoveTemp(Patch);
	Base.Sections = MoveTemp(Sections);
	Base.Removed.Reset();
}

bool BCSave::WriteFile(const FString& Path, const FBCWorldSave& Save)
{
	TArray<uint8> Bytes;
	const FString Fresh = Path + TEXT(".new");
	IFileManager& Files = IFileManager::Get();
	if (!Pack(Save, Bytes) || !Files.MakeDirectory(*FPaths::GetPath(Path), true) || !WriteThrough(Fresh, Bytes))
	{
		UE_LOG(LogBC, Error, TEXT("The game could not be saved to %s"), *Path);
		return false;
	}
	if (Files.FileExists(*Path))
	{
		Files.Move(*(Path + TEXT(".old")), *Path, true, true);
	}
	return Files.Move(*Path, *Fresh, true, true);
}

EBCSaveResult BCSave::ReadFile(const FString& Path, FBCWorldSave& Out)
{
	EBCSaveResult Result = EBCSaveResult::Missing;
	for (const FString& Candidate : { Path, Path + TEXT(".old") })
	{
		TArray<uint8> Bytes;
		if (IFileManager::Get().FileExists(*Candidate) && FFileHelper::LoadFileToArray(Bytes, *Candidate))
		{
			const EBCSaveResult One = Unpack(Bytes, Out);
			if (One == EBCSaveResult::Ok || One == EBCSaveResult::TooNew)
			{
				return One;
			}
			UE_LOG(LogBC, Warning, TEXT("Damaged saved game: %s"), *Candidate);
			Result = One;
		}
	}
	return Result;
}

// ---------------------------------------------------------------- players in a save

FName BCSave::PlayerSection(const FString& Id)
{
	return FName(*(PlayerPrefix + Id));
}

bool BCSave::IsPlayerSection(FName Key)
{
	return Key.ToString().StartsWith(PlayerPrefix);
}

bool BCSave::ReadPlayer(const FBCWorldSave& Save, const FString& Id, FBCPlayerSave& Out)
{
	return !Id.IsEmpty() && FromText(Find(Save, PlayerSection(Id)), Out);
}

void BCSave::WritePlayer(FBCWorldSave& Save, const FString& Id, const FBCPlayerSave& Player)
{
	if (!Id.IsEmpty())
	{
		Put(Save, PlayerSection(Id), ToText(Player));
	}
}

APawn* BCSave::GetPerson(const APlayerState* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	// On the server and for the owner the controller knows the person even while it possesses something else.
	if (const IBCPlayerInterface* Human = Cast<IBCPlayerInterface>(Player->GetOwner()))
	{
		if (APawn* Person = Human->GetPlayerCharacter())
		{
			return Person;
		}
	}
	return Player->GetPawn();
}

void BCSave::CapturePlayer(const ABCPlayerState* Player, APawn* Pawn, FBCPlayerSave& Out)
{
	if (Player)
	{
		Out.CastId = Player->CastId;
		Out.Money = Player->Money;
	}
	if (IsValid(Pawn))
	{
		if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
		{
			Person->WriteRecord(Out.Body);
			const FBCSeat& Seat = Person->GetSeat();
			Out.Plate = Seat.Vehicle ? PlateOf(Seat.Vehicle) : FString();
			Out.Seat = INDEX_NONE;
			if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Seat.Vehicle.Get()))
			{
				Out.Seat = Car->FindSeatOf(Pawn);
			}
		}
		else
		{
			Out.Body.Transform = Pawn->GetActorTransform();
		}
		Out.bHasBody = true;
		const IBCMinigameService* Games = IBCMinigameService::Get(Pawn);
		// At the shooting gallery one holds a gun of the house: what was saved before is what they own.
		const bool bLent = Games && Out.Loadout.Num() > 0 && Player && Games->FindSessionOf(Player);
		if (const IBCCombatantInterface* Combatant = bLent ? nullptr : IBCCombatantInterface::Get(Pawn))
		{
			Out.Loadout.Reset();
			Combatant->GetLoadout(Out.Loadout);
			Out.Equipped = Combatant->GetEquipped();
			Out.bHolstered = Combatant->IsHolstered();
		}
		if (const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(Pawn))
		{
			TArray<AActor*> Carried;
			Things->GetCarried(Pawn, Carried);
			Out.Bags.Reset();
			for (AActor* Actor : Carried)
			{
				if (const IBCBagInterface* Bag = AsBag(Actor))
				{
					Out.Bags.Add(Bag->GetBagContents());
				}
			}
		}
	}
	if (Player)
	{
		ForEachSaveable(Player->GetWorld(), [&](IBCSaveable& Saveable)
		{
			const FString Value = Saveable.WritePlayerSave(Player);
			if (!Value.IsEmpty())
			{
				const FString Key = Saveable.GetSaveName().ToString();
				Out.Extra.Add(Key, Value);
				Out.ExtraVersions.Add(Key, Saveable.GetSaveVersion());
			}
		});
	}
}

namespace
{
	/** In the small game nobody begins in a cell or in the yard around it: an older version could be saved there. */
	bool IsBehindBars(const UWorld* World, const FVector& Place)
	{
		const UBCDataSubsystem* Data = BCTestMap::IsTownGame(World) ? UBCDataSubsystem::Get(World) : nullptr;
		if (Data)
		{
			for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
			{
				if ((Pair.Value.Type == TEXT("police") || Pair.Value.Type == TEXT("prison")) && FVector::Dist2D(Pair.Value.Position, Place) < 6000.0)
				{
					return true;
				}
			}
		}
		return false;
	}
}

void BCSave::ApplyBody(APawn* Pawn, const FBCPlayerSave& Save, bool bPlace, bool bBags)
{
	if (!IsValid(Pawn) || !Save.bHasBody)
	{
		return;
	}
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn))
	{
		Combatant->SetLoadout(Save.Loadout, Save.Equipped);
		TArray<FBCLoadoutEntry> Got;
		Combatant->GetLoadout(Got);
		for (const FBCLoadoutEntry& Gun : Save.Loadout)
		{
			if (!Gun.Weapon.IsNone() && Gun.Weapon != TEXT("fists") && !Got.ContainsByPredicate([&Gun](const FBCLoadoutEntry& One) { return One.Weapon == Gun.Weapon; }))
			{
				NoteTrouble(FString::Printf(TEXT("a weapon that this version does not know (%s)"), *Gun.Weapon.ToString()));
			}
		}
		Combatant->SetHolstered(Save.bHolstered);
	}
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		FBCCharacterRecord Record = Save.Body;
		if (!Save.CastId.IsNone())
		{
			Record.CastId = Save.CastId;
		}
		if (!bPlace || !Record.Transform.IsValid())
		{
			Record.Transform = Pawn->GetActorTransform();
		}
		const bool bBars = bPlace && Save.Body.Transform.IsValid() && IsBehindBars(Pawn->GetWorld(), Record.Transform.GetLocation());
		if (bBars)
		{
			Record.Transform = Pawn->GetActorTransform();
		}
		Person->ReadRecord(Record);
		const AGameStateBase* State = bBars ? Pawn->GetWorld()->GetGameState() : nullptr;
		if (IBCPartyInterface* Party = State ? Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass())) : nullptr)
		{
			Party->Respawn(Pawn, false);
		}
	}
	if (bBags)
	{
		if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(Pawn))
		{
			for (const FBCBagContents& Bag : Save.Bags)
			{
				Things->SpawnBag(Bag, Pawn->GetActorLocation(), Pawn);
			}
		}
	}
}

void BCSave::ApplyPartner(APawn* Partner, const FBCPlayerSave& Save)
{
	if (!IsValid(Partner) || !Save.bHasPartner)
	{
		return;
	}
	if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Partner))
	{
		Combatant->SetLoadout(Save.PartnerLoadout, Save.PartnerEquipped);
		Combatant->SetHolstered(true);
	}
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Partner))
	{
		FBCCharacterRecord Record = Save.PartnerBody;
		Record.Transform = Partner->GetActorTransform();
		Person->ReadRecord(Record);
	}
}

TArray<FString> BCSave::TakeTrouble()
{
	TArray<FString> All = MoveTemp(Troubles);
	Troubles.Reset();
	return All;
}

void BCSave::ApplyExtras(ABCPlayerState* Player, const FBCPlayerSave& Save)
{
	if (!Player)
	{
		return;
	}
	ForEachSaveable(Player->GetWorld(), [&](IBCSaveable& Saveable)
	{
		const FString Key = Saveable.GetSaveName().ToString();
		if (const FString* Value = Save.Extra.Find(Key))
		{
			Saveable.ReadPlayerSave(Player, *Value, Save.ExtraVersions.FindRef(Key));
		}
	});
}

// ---------------------------------------------------------------- the world

void BCSave::CaptureWorld(UWorld* World, const TArray<FBCVehicleRecord>& Waiting, const TArray<FBCLooseBag>& WaitingBags, FBCWorldSave& InOut)
{
	int32 Next = 0;
	CaptureModules(World, InOut, Next, 1000.0);
	CaptureThings(World, Waiting, WaitingBags, InOut);
}

namespace
{
	double SlowestPart = 0.0;
}

double BCSave::GetSlowestPart()
{
	return SlowestPart;
}

bool BCSave::CaptureModules(UWorld* World, FBCWorldSave& InOut, int32& Next, double Seconds)
{
	TArray<TFunction<void()>> Parts;
	if (World && World->GetGameState())
	{
		if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World))
		{
			Parts.Add([Map, &InOut]()
			{
				// Two numbers a plant: short text instead of field names repeated a thousand times.
				FString Plants;
				for (const FBCFelledPlant& Plant : Map->GetFelledPlants())
				{
					Plants += FString::Printf(TEXT("%d,%d;"), Plant.Plant, FMath::RoundToInt32(Plant.Yaw));
				}
				if (Plants.IsEmpty())
				{
					InOut.Sections.Remove(PlantSection);
				}
				else
				{
					Put(InOut, PlantSection, Plants);
				}
			});
		}
		if (const UBCBuildingService* Buildings = WithoutSaveable(UBCBuildingService::Get(World)))
		{
			Parts.Add([Buildings, &InOut]() { Put(InOut, BuildingSection, Buildings->ExportSave()); });
		}
		if (const IBCLawInterface* Law = WithoutSaveable(IBCLawInterface::Get(World)))
		{
			Parts.Add([Law, &InOut]() { Put(InOut, LawSection, Law->ExportSave()); });
		}
		if (const IBCLifeInterface* Life = WithoutSaveable(IBCLifeInterface::Get(World)))
		{
			Parts.Add([Life, &InOut]() { Put(InOut, LifeSection, Life->ExportSave()); });
		}
		ForEachSaveable(World, [&InOut, &Parts](IBCSaveable& Saveable)
		{
			if (!HoldsThings(Saveable.GetSaveName()))
			{
				IBCSaveable* Module = &Saveable;
				Parts.Add([Module, &InOut]() { Put(InOut, ModuleSection(Module->GetSaveName()), Module->WriteSave(), Module->GetSaveVersion()); });
			}
		});
	}
	const double Stop = FPlatformTime::Seconds() + Seconds;
	while (Next < Parts.Num())
	{
		const double Begin = FPlatformTime::Seconds();
		Parts[Next++]();
		if (const double Took = FPlatformTime::Seconds() - Begin; Took > SlowestPart)
		{
			// One part is one module, and cannot be stopped in the middle. The slowest so far goes into the log, and into the report of Scripts/net_soak.py.
			SlowestPart = Took;
			UE_CLOG(Took > 0.003, LogBC, Log, TEXT("Saving: part %d of %d took %.1f ms."), Next, Parts.Num(), Took * 1000.0);
		}
		if (FPlatformTime::Seconds() >= Stop)
		{
			break;
		}
	}
	return Next >= Parts.Num();
}

namespace
{
	FString CoreText(const ABCGameState& State)
	{
		// Three numbers for every time the calendar began to wait or went on: day lived, date, limit.
		FString Dates;
		for (const FBCDateMark& Mark : State.GetDateMarks())
		{
			Dates += FString::Printf(TEXT("%s%d,%d,%d"), Dates.IsEmpty() ? TEXT("") : TEXT(","), Mark.Day, Mark.Date, Mark.Limit);
		}
		return FString::Printf(TEXT("{\"day\":%d,\"hour\":%.3f,\"scale\":%.2f,\"dates\":[%s]}"), State.Day, State.Hour, State.TimeScale, *Dates);
	}
}

void BCSave::CaptureThings(UWorld* World, const TArray<FBCVehicleRecord>& Waiting, const TArray<FBCLooseBag>& WaitingBags, FBCWorldSave& InOut)
{
	const double Begin = FPlatformTime::Seconds();
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	if (!State)
	{
		return;
	}
	Put(InOut, CoreSection, CoreText(*State));
	Put(InOut, EditionSection, FString::FromInt(FBCWorldSave::Edition));

	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World);
	TSet<FString> Kept;
	if (const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World))
	{
		TArray<APawn*> Vehicles;
		Service->GetVehicles(Vehicles);
		FBCVehicleSaveList List;
		List.Vehicles = Waiting;
		static const FName OwnedByPlayer = TEXT("player");
		for (APawn* Vehicle : Vehicles)
		{
			const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
			if (!IsValid(Vehicle) || !Car)
			{
				continue;
			}
			FBCVehicleRecord Record;
			Car->WriteRecord(Record);
			bool bKeep = Record.Owner == OwnedByPlayer || Record.bStolen;
			for (int32 Seat = 0; Seat < Car->GetNumSeats() && !bKeep; ++Seat)
			{
				const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Car->GetOccupant(Seat));
				bKeep = Person && Person->IsPlayerSide();
			}
			if (!bKeep && Things)
			{
				// Whoever put a sack in it will look for it there.
				TArray<AActor*> Sacks;
				Things->GetCarried(Vehicle, Sacks);
				bKeep = Sacks.Num() > 0;
			}
			if (bKeep && Record.Health > 0.f)
			{
				List.Vehicles.Add(Record);
			}
		}
		// The same order every time, and the crew's own cars first when there are too many.
		List.Vehicles.Sort([](const FBCVehicleRecord& A, const FBCVehicleRecord& B)
		{
			const bool bOwnA = A.Owner == OwnedByPlayer;
			const bool bOwnB = B.Owner == OwnedByPlayer;
			return bOwnA != bOwnB ? bOwnA : A.Plate < B.Plate;
		});
		if (List.Vehicles.Num() > MaxVehicles)
		{
			List.Vehicles.SetNum(MaxVehicles);
		}
		for (const FBCVehicleRecord& Record : List.Vehicles)
		{
			Kept.Add(Record.Plate);
		}
		Put(InOut, VehicleSection, ToText(List));
	}

	if (Things)
	{
		TArray<AActor*> Bags;
		Things->GetBags(Bags);
		const IBCPartyInterface* Party = Cast<IBCPartyInterface>(State->FindComponentByInterface(UBCPartyInterface::StaticClass()));
		const AActor* Partner = Party ? Party->GetPartner() : nullptr;
		FBCLooseBagList List;
		List.Bags = WaitingBags;
		for (AActor* Actor : Bags)
		{
			const IBCBagInterface* Bag = AsBag(Actor);
			// Carried sacks are saved with the player who carries them. The partner has no record of sacks: theirs lie on the ground beside them, or nobody would save them.
			const IBCCharacterInterface* Holder = Bag ? Cast<IBCCharacterInterface>(Bag->GetBagHolder()) : nullptr;
			if (Bag && !(Holder && Holder->IsPlayerSide() && Bag->GetBagHolder() != Partner) && !Bag->GetBagContents().IsEmpty() && List.Bags.Num() < MaxBags)
			{
				FBCLooseBag& Loose = List.Bags.AddDefaulted_GetRef();
				Loose.Location = Actor->GetActorLocation();
				Loose.Contents = Bag->GetBagContents();
				const FString Plate = PlateOf(Bag->GetBagHolder());
				Loose.Plate = Kept.Contains(Plate) ? Plate : FString();
			}
		}
		Put(InOut, BagSection, ToText(List));
	}

	if (const IBCMissionsInterface* Missions = WithoutSaveable(IBCMissionsInterface::Get(World)))
	{
		Put(InOut, MissionSection, Missions->ExportSave());
	}
	ForEachSaveable(World, [&InOut](IBCSaveable& Saveable)
	{
		if (HoldsThings(Saveable.GetSaveName()))
		{
			Put(InOut, ModuleSection(Saveable.GetSaveName()), Saveable.WriteSave(), Saveable.GetSaveVersion());
		}
	});
	if (const double Took = FPlatformTime::Seconds() - Begin; Took > SlowestPart)
	{
		SlowestPart = Took;
		UE_CLOG(Took > 0.003, LogBC, Log, TEXT("Saving: clock, cars, sacks, houses and jobs took %.1f ms in one piece."), Took * 1000.0);
	}
}

void BCSave::ApplyWorld(UWorld* World, const FBCWorldSave& Save, TArray<FBCVehicleRecord>& OutVehicles, TArray<FBCLooseBag>& OutBags)
{
	OutVehicles.Reset();
	OutBags.Reset();
	Troubles.Reset();
	for (const TPair<FName, FBCSaveSection>& Pair : Save.Sections)
	{
		if (IsBroken(Pair.Value.Text))
		{
			NoteTrouble(NameForPeople(Pair.Key));
		}
	}
	ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	if (!State)
	{
		return;
	}
	TSharedPtr<FJsonObject> Core;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Find(Save, CoreSection));
	if (FJsonSerializer::Deserialize(Reader, Core) && Core.IsValid())
	{
		double Day = 0.0;
		double Hour = 9.0;
		double Scale = 60.0;
		Core->TryGetNumberField(TEXT("day"), Day);
		Core->TryGetNumberField(TEXT("hour"), Hour);
		Core->TryGetNumberField(TEXT("scale"), Scale);
		TArray<FBCDateMark> Marks;
		const TArray<TSharedPtr<FJsonValue>>* Dates = nullptr;
		if (Core->TryGetArrayField(TEXT("dates"), Dates))
		{
			for (int32 Index = 0; Index + 2 < Dates->Num(); Index += 3)
			{
				FBCDateMark& Mark = Marks.AddDefaulted_GetRef();
				Mark.Day = static_cast<int32>((*Dates)[Index]->AsNumber());
				Mark.Date = static_cast<int32>((*Dates)[Index + 1]->AsNumber());
				Mark.Limit = static_cast<int32>((*Dates)[Index + 2]->AsNumber());
			}
		}
		// Older games have none: their date is their day.
		State->SetDateMarks(Marks);
		State->SetClock(FMath::Clamp(static_cast<int32>(Day), 0, 100000), static_cast<float>(Hour));
		// A cutscene may have stopped the clock when the game was saved; nobody would start it again.
		State->SetTimeScale(Scale > 1.0 ? static_cast<float>(Scale) : 60.f);
	}

	if (UBCWorldMapBase* Map = UBCWorldMapBase::Get(World))
	{
		TArray<FString> Entries;
		Find(Save, PlantSection).ParseIntoArray(Entries, TEXT(";"));
		TArray<FBCFelledPlant> Plants;
		for (const FString& Entry : Entries)
		{
			FString Plant;
			FString Yaw;
			if (Entry.Split(TEXT(","), &Plant, &Yaw))
			{
				FBCFelledPlant& Felled = Plants.AddDefaulted_GetRef();
				Felled.Plant = FCString::Atoi(*Plant);
				Felled.Yaw = FCString::Atof(*Yaw);
			}
		}
		if (Plants.Num() > 0)
		{
			Map->SetFelledPlants(Plants);
		}
	}

	const auto Report = [](const TCHAR* What, bool bDone)
	{
		if (!bDone)
		{
			UE_LOG(LogBC, Warning, TEXT("Saved game: the part \"%s\" could not be read and starts afresh."), What);
		}
	};
	UBCBuildingService* Buildings = WithoutSaveable(UBCBuildingService::Get(World));
	if (Buildings && Save.Sections.Contains(BuildingSection))
	{
		Report(TEXT("buildings"), Buildings->ImportSave(Find(Save, BuildingSection)));
	}
	IBCLawInterface* Law = WithoutSaveable(IBCLawInterface::Get(World));
	if (Law && Save.Sections.Contains(LawSection))
	{
		Report(TEXT("law"), Law->ImportSave(Find(Save, LawSection)));
	}
	IBCLifeInterface* Life = WithoutSaveable(IBCLifeInterface::Get(World));
	if (Life && Save.Sections.Contains(LifeSection))
	{
		Report(TEXT("life"), Life->ImportSave(Find(Save, LifeSection)));
	}
	ForEachSaveable(World, [&Save](IBCSaveable& Saveable)
	{
		if (const FBCSaveSection* Section = Save.Sections.Find(ModuleSection(Saveable.GetSaveName())))
		{
			if (Section->Version > Saveable.GetSaveVersion())
			{
				// Written by a newer version of this module, which this one would misunderstand.
				NoteTrouble(NameForPeople(ModuleSection(Saveable.GetSaveName())));
				return;
			}
			Saveable.ReadSave(Section->Text, Section->Version);
		}
	});
	FBCVehicleSaveList Cars;
	if (FromText(Find(Save, VehicleSection), Cars))
	{
		OutVehicles = MoveTemp(Cars.Vehicles);
		TArray<FName> Models;
		if (const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World))
		{
			Service->GetModels(Models);
		}
		for (const FBCVehicleRecord& Record : OutVehicles)
		{
			if (Models.Num() > 0 && !Models.Contains(Record.Model))
			{
				NoteTrouble(FString::Printf(TEXT("a car that this version does not know (%s), another one stands in its place"), *Record.Model.ToString()));
			}
		}
	}
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(World))
	{
		FBCLooseBagList List;
		if (FromText(Find(Save, BagSection), List))
		{
			for (const FBCLooseBag& Loose : List.Bags)
			{
				if (!Loose.Plate.IsEmpty() && OutVehicles.ContainsByPredicate([&Loose](const FBCVehicleRecord& Car) { return Car.Plate == Loose.Plate; }))
				{
					OutBags.Add(Loose);
					continue;
				}
				Things->SpawnBag(Loose.Contents, Loose.Location + FVector(0.0, 0.0, 20.0), nullptr);
			}
		}
	}
	// Last, because a running mission looks for everything above.
	IBCMissionsInterface* Missions = WithoutSaveable(IBCMissionsInterface::Get(World));
	if (Missions && Save.Sections.Contains(MissionSection))
	{
		Report(TEXT("missions"), Missions->ImportSave(Find(Save, MissionSection)));
	}
}

void BCSave::FreshenFromClientWorld(UWorld* World, const TMap<int32, FString>& Ids, FBCWorldSave& InOut)
{
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	if (!State)
	{
		return;
	}
	Put(InOut, CoreSection, CoreText(*State));

	for (const APlayerState* Other : State->PlayerArray)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(Other);
		const FString* Id = Player ? Ids.Find(Player->GetPlayerId()) : nullptr;
		if (!Id)
		{
			continue;
		}
		FBCPlayerSave Saved;
		ReadPlayer(InOut, *Id, Saved);
		Saved.CastId = Player->CastId;
		// Not the money: sacks, rewards and purchases in the copy are older, and money that is newer than they are would exist twice or not at all.
		if (const APawn* Pawn = GetPerson(Player))
		{
			Saved.Body.CastId = Player->CastId;
			Saved.Body.Transform = Pawn->GetActorTransform();
			Saved.bHasBody = true;
			if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
			{
				const FBCSeat& Seat = Person->GetSeat();
				Saved.Plate = Seat.Vehicle ? PlateOf(Seat.Vehicle) : FString();
				Saved.Seat = Seat.Vehicle ? Seat.Index : INDEX_NONE;
			}
		}
		WritePlayer(InOut, *Id, Saved);
	}

	FBCVehicleSaveList List;
	const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
	if (Service && FromText(Find(InOut, VehicleSection), List))
	{
		TArray<APawn*> Vehicles;
		Service->GetVehicles(Vehicles);
		for (const APawn* Vehicle : Vehicles)
		{
			const FString Plate = IsValid(Vehicle) ? PlateOf(Vehicle) : FString();
			FBCVehicleRecord* Record = Plate.IsEmpty() ? nullptr : List.Vehicles.FindByPredicate([&Plate](const FBCVehicleRecord& One) { return One.Plate == Plate; });
			if (Record)
			{
				Record->Transform = Vehicle->GetActorTransform();
			}
		}
		Put(InOut, VehicleSection, ToText(List));
	}
}

FString BCSave::Describe(const UWorld* World)
{
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	if (!State)
	{
		return FString();
	}
	const FDateTime Date = State->GetDate();
	FString Title = BCDates::LongText(Date);
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
	for (const APlayerState* Player : State->PlayerArray)
	{
		const APawn* Pawn = GetPerson(Player);
		const FBCLocation* Place = Data && Pawn ? Data->FindNearestLocation(Pawn->GetActorLocation()) : nullptr;
		if (Place)
		{
			return Title + TEXT(", near ") + Place->Name;
		}
	}
	return Title;
}
