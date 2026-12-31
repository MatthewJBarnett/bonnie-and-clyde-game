#include "BCAudioParts.h"

#include "BCAudioWorldComponent.h"
#include "BCGameFramework.h"
#include "BCRadioProgramme.h"
#include "BCTestMap.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"

// ---------------------------------------------------------------- stations

bool FBCAudioRadio::Tune(const UBCAudioSubsystem& Audio, FName Station, float Time, FName& OutSound, float& OutFrom) const
{
	// Breaking news is on every station
	if (const UBCAudioWorldComponent* World = Audio.GetWorldPart())
	{
		const FBCBulletin& News = World->GetBulletin();
		const FName Sound(*(TEXT("say_bulletin_") + News.Kind.ToString()));
		const FBCSoundEntry* Entry = News.StartTime >= 0.f ? Audio.Find(Sound) : nullptr;
		if (Entry && Time >= News.StartTime && Time < News.StartTime + Entry->Seconds)
		{
			OutSound = Sound;
			OutFrom = Time - News.StartTime;
			return true;
		}
	}
	if (UBCAudioWorldComponent* World = Audio.GetWorldPart())
	{
		FBCRadioProgramme& Programme = World->GetProgramme();
		if (Programme.FindStation(Station))
		{
			const FBCOnAir* Now = World->GetOnAir().FindByPredicate([Station](const FBCOnAir& Other) { return Other.Station == Station; });
			if (!Now || Time < Now->StartTime || Time >= Now->StartTime + Now->Seconds)
			{
				return false;
			}
			OutSound = Now->Item;
			OutFrom = Time - Now->StartTime;
			if (const FBCRadioScript* Script = Programme.FindScript(Now->Item); Script && !Script->Music.IsNone() && OutFrom >= Script->Seconds)
			{
				// The song they have announced. Some moods exist only as held back and all out.
				static const TMap<FName, FName> RecordOf = { { TEXT("town"), TEXT("mus_rec_blues_trio") }, { TEXT("romance"), TEXT("mus_rec_foxtrot") }, { TEXT("church"), TEXT("mus_rec_gospel") }, { TEXT("sorrow"), TEXT("mus_rec_blues_slide") },
					{ TEXT("blues"), TEXT("mus_rec_blues_singer") }, { TEXT("explore"), TEXT("mus_rec_waltz") }, { TEXT("speakeasy"), TEXT("mus_rec_hotjazz") }, { TEXT("chase"), TEXT("mus_rec_blues_train") } };
				const FName* Record = RecordOf.Find(Script->Music);
				const FName Song = Record && Audio.Find(*Record) ? *Record : FName(*(TEXT("mus_") + Script->Music.ToString()));
				OutSound = Audio.Find(Song) ? Song : FName(*(Song.ToString() + TEXT("_lo")));
				OutFrom -= Script->Seconds;
			}
			return true;
		}
	}
	const UBCAudioBank* Bank = Audio.GetBank();
	const FBCStationEntry* Entry = Bank->FindStation(Station);
	if (!Entry)
	{
		return false;
	}
	float Whole = 0.f;
	for (const FName& Item : Entry->Items)
	{
		const FBCSoundEntry* Sound = Audio.Find(Item);
		Whole += Sound ? Sound->Seconds : 0.f;
	}
	if (Whole < 1.f)
	{
		return false;
	}
	// The stations do not begin together. The place in the list is the same on every machine
	const int32 Number = Bank->Stations.IndexOfByPredicate([Station](const FBCStationEntry& Other) { return Other.Id == Station; });
	float At = FMath::Fmod(FMath::Max(Time, 0.f) + static_cast<float>(Number) * 97.f, Whole);
	for (const FName& Item : Entry->Items)
	{
		const FBCSoundEntry* Sound = Audio.Find(Item);
		const float Seconds = Sound ? Sound->Seconds : 0.f;
		if (At < Seconds)
		{
			OutSound = Item;
			OutFrom = At;
			return true;
		}
		At -= Seconds;
	}
	return false;
}

void FBCAudioRadio::Caption(UBCAudioSubsystem& Audio, FName Station, FName Sound, float From)
{
	const FBCSoundEntry* Entry = Audio.Find(Sound);
	UBCUIServiceBase* UI = UBCUIServiceBase::Get(&Audio);
	if (!Entry || !UI)
	{
		return;
	}
	TArray<FString> Lines;
	const bool bLocalNews = Sound == TEXT("mus_newsreel");
	if (bLocalNews)
	{
		// Under the march the announcer reads what the crew has been up to
		if (const IBCLifeInterface* Life = IBCLifeInterface::Get(&Audio))
		{
			Life->GetRadioLines(3, Lines);
		}
		// When there is little to report, somebody has sent in a song. One verse, another each day.
		const IBCLegendInterface* Legend = Lines.Num() < 3 && !BCTestMap::IsLeftOut(Audio.GetWorld(), TEXT("legend")) ? IBCLegendInterface::Get(&Audio) : nullptr;
		const ABCGameState* Game = Audio.GetWorld() ? Audio.GetWorld()->GetGameState<ABCGameState>() : nullptr;
		TArray<FString> Verses;
		if (Legend && Game)
		{
			Legend->GetBallad(Verses);
		}
		if (Verses.Num() > 0)
		{
			Lines.Add(Verses[Game->Day % Verses.Num()].Replace(TEXT("\n"), TEXT(" / ")));
		}
	}
	else if (!Entry->Caption.IsEmpty())
	{
		// One sentence at a time
		FString Sentence;
		for (const TCHAR Letter : Entry->Caption)
		{
			Sentence.AppendChar(Letter);
			if (Letter == TEXT('.') || Letter == TEXT('!') || Letter == TEXT('?'))
			{
				Lines.Add(Sentence.TrimStartAndEnd());
				Sentence.Reset();
			}
		}
		if (!Sentence.TrimStartAndEnd().IsEmpty())
		{
			Lines.Add(Sentence.TrimStartAndEnd());
		}
	}
	if (Lines.IsEmpty())
	{
		return;
	}
	int32 Letters = 0;
	for (const FString& Line : Lines)
	{
		Letters += Line.Len() + 8;
	}
	if (CaptionSound != Sound)
	{
		CaptionSound = Sound;
		CaptionLine = INDEX_NONE;
	}
	float Start = 0.f;
	for (int32 At = 0; At < Lines.Num(); ++At)
	{
		const float Seconds = Entry->Seconds * static_cast<float>(Lines[At].Len() + 8) / static_cast<float>(Letters);
		if (From >= Start && From < Start + Seconds)
		{
			if (At != CaptionLine)
			{
				CaptionLine = At;
				const FBCStationEntry* Name = Audio.GetBank()->FindStation(Station);
				UBCAudioWorldComponent* World = Audio.GetWorldPart();
				const FBCRadioStation* Sender = World ? World->GetProgramme().FindStation(Station) : nullptr;
				UI->ShowSubtitle(Sender ? Sender->Name : (Name ? Name->Name : FString(TEXT("Radio"))), Lines[At], FMath::Clamp(Start + Seconds - From, 1.5f, 12.f), nullptr);
				if (bLocalNews)
				{
					Audio.Speak(nullptr, Lines[At], TEXT("announcer"));
				}
			}
			return;
		}
		Start += Seconds;
	}
}

void FBCAudioRadio::Read(UBCAudioSubsystem& Audio, FName Script, float From)
{
	UBCAudioWorldComponent* World = Audio.GetWorldPart();
	const FBCRadioScript* Text = World ? World->GetProgramme().FindScript(Script) : nullptr;
	if (!Text)
	{
		return;
	}
	if (ReadScript != Script)
	{
		ReadScript = Script;
		ReadLine = INDEX_NONE;
	}
	float Start = 0.f;
	for (int32 At = 0; At < Text->Lines.Num(); ++At)
	{
		const FBCRadioScript::FLine& Line = Text->Lines[At];
		if (From < Start + Line.Seconds)
		{
			if (From >= Start && At != ReadLine)
			{
				ReadLine = At;
				if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(&Audio))
				{
					UI->ShowSubtitle(Line.bNoise ? FString() : Line.Speaker, Line.bNoise ? TEXT("(") + Line.Text + TEXT(")") : Line.Text, FMath::Clamp(Start + Line.Seconds - From, 1.5f, 14.f), nullptr);
				}
				// Whoever switches on in the middle of a sentence reads it, and hears the next one.
				if (!Line.bNoise && From - Start < 1.f)
				{
					Audio.Speak(nullptr, Line.Text, FName(*Line.Speaker));
				}
			}
			return;
		}
		Start += Line.Seconds;
	}
}

bool FBCAudioRadio::FindRecord(const UBCAudioSubsystem& Audio, uint32 Seed, float Time, FName& OutSound, float& OutFrom) const
{
	// Eight of fourteen are blues, and never two others in a row. The names: RECORDS in assets-src/audio/radio.mjs.
	static const FName Records[] = { TEXT("mus_rec_blues"), TEXT("mus_rec_stringband"), TEXT("mus_rec_blues_piano"), TEXT("mus_rec_blues_singer"), TEXT("mus_rec_hotjazz"), TEXT("mus_rec_blues_slide"),
		TEXT("mus_rec_waltz"), TEXT("mus_rec_blues_train"), TEXT("mus_rec_boogie"), TEXT("mus_rec_foxtrot"), TEXT("mus_rec_blues_road"), TEXT("mus_rec_gospel"), TEXT("mus_rec_blues_trio"), TEXT("mus_rec_conjunto") };
	/** Somebody has to get up, choose the next one and wind it. */
	constexpr float Pause = 25.f;
	TArray<TPair<FName, float>, TInlineAllocator<16>> There;
	float Whole = 0.f;
	for (const FName& Record : Records)
	{
		if (const FBCSoundEntry* Entry = Audio.Find(Record))
		{
			There.Emplace(Record, Entry->Seconds);
			Whole += Entry->Seconds + Pause;
		}
	}
	if (There.IsEmpty() || Whole < 1.f)
	{
		return false;
	}
	// By the server's clock and the number of the house: two players at one table hear the same bar, and two cafes not the same record.
	const int32 First = static_cast<int32>(Seed % static_cast<uint32>(There.Num()));
	float At = FMath::Fmod(FMath::Max(Time, 0.f) + static_cast<float>(Seed % 977u), Whole);
	for (int32 Index = 0; Index < There.Num(); ++Index)
	{
		const TPair<FName, float>& Record = There[(First + Index) % There.Num()];
		if (At < Record.Value)
		{
			OutSound = Record.Key;
			OutFrom = At;
			return true;
		}
		At -= Record.Value + Pause;
		if (At < 0.f)
		{
			return false;
		}
	}
	return false;
}

void FBCAudioRadio::UpdateRooms(UBCAudioSubsystem& Audio, float DeltaTime)
{
	const UBCBuildingService* Buildings = UBCBuildingService::Get(&Audio);
	if (!Buildings)
	{
		return;
	}
	const FVector Ears = Audio.GetEars().Location;
	LookIn -= DeltaTime;
	if (LookIn <= 0.f)
	{
		LookIn = 1.f;
		for (TPair<FName, FRoomSet>& Pair : Rooms)
		{
			Pair.Value.bNear = false;
		}
		TArray<const FBCBuildingInfo*> Near;
		Buildings->GetBuildingsNear(Ears, 4000.f, Near);
		for (const FBCBuildingInfo* Info : Near)
		{
			if (!Info || !Info->bPower || Info->bDerelict)
			{
				continue;
			}
			if (FRoomSet* Known = Rooms.Find(Info->Id))
			{
				Known->bNear = true;
				continue;
			}
			TArray<FBCBuildingMarker> Marks;
			Buildings->GetMarkers(Info->Id, TEXT("radio"), Marks);
			if (Marks.Num() > 0)
			{
				FRoomSet& Set = Rooms.Add(Info->Id);
				Set.At = Marks[0].Transform.GetLocation() + FVector(0.0, 0.0, 90.0);
				Set.Building = Info->Location.IsNone() ? Info->Id : Info->Location;
				Set.bHome = Info->Use == TEXT("home") || Marks[0].Room.ToString().StartsWith(TEXT("living"));
				Set.bNear = true;
			}
		}
	}
	for (auto It = Rooms.CreateIterator(); It; ++It)
	{
		FRoomSet& Set = It.Value();
		const float Hour = Audio.GetHour();
		// People listen at home in the evening; a cafe has its phonograph going as long as it is open.
		const bool bPlays = Set.bNear && (Set.bHome ? Hour >= 18.f && Hour < 22.f : Buildings->IsOpen(It.Key())) && !Audio.IsMixState(EBCMixState::Cutscene);
		FName Record;
		float From = 0.f;
		if (!bPlays || !FindRecord(Audio, GetTypeHash(It.Key().ToString()), Audio.GetServerTime(), Record, From))
		{
			Set.Voice.Stop(0.6f);
			if (!Set.bNear)
			{
				It.RemoveCurrent();
			}
			continue;
		}
		const bool bHere = Audio.GetSpace().Building == Set.Building;
		FBCDrive How;
		How.Sound = Record;
		How.At = &Set.At;
		How.From = From;
		How.Shape = TEXT("small");
		How.Bus = TEXT("radio");
		How.Volume = (bHere ? 0.75f : 0.5f) * (Set.bHome ? 0.6f : 1.f);
		// The horn of a phonograph; through the wall only what is low comes out.
		How.LowPass = bHere ? 4200.f : 800.f;
		Set.Voice.Drive(Audio, How);
		bHeard |= bHere;
	}
}

void FBCAudioRadio::Update(UBCAudioSubsystem& Audio, float DeltaTime)
{
	bHeard = false;
	UpdateRooms(Audio, DeltaTime);
	for (TPair<FName, FSource>& Pair : Sources)
	{
		Pair.Value.bSeen = false;
	}
	UBCAudioWorldComponent* World = Audio.GetWorldPart();
	const float Time = Audio.GetServerTime();
	float CaptionReach = 7.f;
	FName CaptionStation, CaptionOf;
	float CaptionFrom = 0.f;
	if (World)
	{
		for (const FBCWorldSound& Item : World->GetWorldSounds())
		{
			const AActor* Anchor = Item.Anchor.Get();
			if (Item.bAnchored && !Anchor)
			{
				continue;
			}
			FSource& Source = Sources.FindOrAdd(Item.Id);
			Source.bSeen = true;
			const FVector Where = Anchor ? Anchor->GetActorLocation() + FVector(0.0, 0.0, 70.0) : FVector(Item.Location);
			const float Metres = Audio.GetMetres(Where);

			FBCDrive How;
			How.At = &Where;
			How.Volume = Item.Volume;
			FString Station = Item.Sound.ToString();
			if (!Station.RemoveFromStart(TEXT("station:")))
			{
				How.Sound = Item.Sound;
				How.From = FMath::Max(0.f, Time - Item.StartTime);
				Source.Voice.Drive(Audio, How);
				continue;
			}

			// ---- a wireless set. Tunnels and hills of rock swallow the wave
			const FName StationId(*Station);
			const bool bMine = Anchor && Anchor == Audio.GetVehicle();
			const bool bLost = Audio.GetSpace().Name == TEXT("cave");
			const float Storm = FMath::Clamp(Audio.GetWeather().Storm * 0.6f + Audio.GetWeather().Dust * 0.8f + (bLost ? 1.f : 0.f) + 0.7f * (1.f - World->GetProgramme().GetSignal(StationId, Where)), 0.f, 1.f);
			FName Sound;
			float From = 0.f;
			if (Tune(Audio, StationId, Time, Sound, From))
			{
				const FBCSoundEntry* Entry = Audio.Find(Sound);
				const bool bSpeech = Entry && !Entry->bLoop;
				How.Sound = Sound;
				How.From = From;
				How.Shape = TEXT("small");
				How.Bus = TEXT("radio");
				How.Volume = Item.Volume * (bSpeech ? 0.9f : 0.75f) * (1.f - 0.85f * Storm);
				// A cone of paper as wide as a hand
				How.LowPass = bMine ? 3400.f : 2200.f;
				Source.Voice.Drive(Audio, How);
				if (Metres < CaptionReach)
				{
					CaptionReach = Metres;
					CaptionStation = StationId;
					CaptionOf = Sound;
					CaptionFrom = From;
				}
			}
			FBCDrive Hiss;
			Hiss.Sound = TEXT("radio_static");
			Hiss.At = &Where;
			Hiss.Shape = TEXT("small");
			Hiss.Volume = Item.Volume * (0.35f + 1.8f * Storm);
			Source.Static.Drive(Audio, Hiss);
			bHeard |= bMine || Metres < 12.f;
		}
	}
	for (auto It = Sources.CreateIterator(); It; ++It)
	{
		if (!It.Value().bSeen)
		{
			It.Value().Voice.Stop(0.25f);
			It.Value().Static.Stop(0.25f);
			It.RemoveCurrent();
		}
	}
	if (!CaptionOf.IsNone())
	{
		Caption(Audio, CaptionStation, CaptionOf, CaptionFrom);
		Read(Audio, CaptionOf, CaptionFrom);
	}
}

// ---------------------------------------------------------------- friends

float FBCAudioChat::GetLevel(const APlayerState* Speaker) const
{
	const FFriend* Found = Friends.FindByPredicate([Speaker](const FFriend& Friend) { return Friend.State.Get() == Speaker; });
	return Found ? Found->Gain : 0.f;
}

void FBCAudioChat::Update(UBCAudioSubsystem& Audio, float DeltaTime)
{
	In -= DeltaTime;
	if (In > 0.f)
	{
		return;
	}
	In = 0.1f;
	bTalking = false;
	const UWorld* World = Audio.GetWorld();
	const AGameStateBase* State = World->GetGameState();
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(&Audio);
	const APlayerController* Player = Audio.GetPlayer();
	if (!State || !Online || !Player)
	{
		return;
	}
	IBCVoiceTransport* Transport = Cast<IBCVoiceTransport>(Online);
	TArray<FBCCrewMember> Crew;
	Online->GetCrew(Crew);
	const UBCAudioSettings& Settings = UBCAudioSettings::Get();
	const FBCEars& Ears = Audio.GetEars();
	Friends.RemoveAll([State](const FFriend& Friend) { return !Friend.State.IsValid() || !State->PlayerArray.Contains(Friend.State.Get()); });

	for (APlayerState* Other : State->PlayerArray)
	{
		if (!Other || Other == Player->PlayerState)
		{
			continue;
		}
		FFriend* Friend = Friends.FindByPredicate([Other](const FFriend& Item) { return Item.State.Get() == Other; });
		if (!Friend)
		{
			Friend = &Friends.AddDefaulted_GetRef();
			Friend->State = Other;
		}
		const APawn* Pawn = Other->GetPawn();
		float Goal = Settings.ChatFloor;
		float Wall = 0.f;
		float Pan = 0.f;
		if (Pawn)
		{
			const FVector Mouth = Pawn->GetActorLocation() + FVector(0.0, 0.0, 65.0);
			const float Metres = Audio.GetMetres(Mouth);
			const AActor* Mine = Audio.GetVehicle();
			const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
			const bool bSameCar = Mine && (Pawn == Mine || (Person && Person->GetSeat().Vehicle.Get() == Mine));
			if (bSameCar)
			{
				Goal = 1.f;
			}
			else if (Metres < Settings.ChatFar)
			{
				// Halves with each doubling, like a voice, and is gone at Far
				const float Close = Settings.ChatNear / FMath::Max(Metres, Settings.ChatNear);
				const float Edge = FMath::Clamp((Settings.ChatFar - Metres) / (Settings.ChatFar * 0.4f), 0.f, 1.f);
				FCollisionQueryParams Query(SCENE_QUERY_STAT(BCAudioChat), false, Pawn);
				if (Audio.GetPerson())
				{
					Query.AddIgnoredActor(Audio.GetPerson());
				}
				FHitResult Hit;
				Wall = World->LineTraceSingleByObjectType(Hit, Ears.Location, Mouth, FCollisionObjectQueryParams(ECC_WorldStatic), Query) ? 1.f : 0.f;
				Goal = FMath::Max(FMath::Pow(Close, 0.7f) * Edge * (1.f - 0.45f * Wall), Settings.ChatFloor);
				Pan = static_cast<float>(FVector::DotProduct((Mouth - Ears.Location).GetSafeNormal(), Ears.Right)) * FMath::Clamp((Metres - 1.f) / 4.f, 0.f, 0.8f);
			}
		}
		// Ringing ears do not hear friends either, however well the line works.
		Goal *= 1.f - 0.88f * Audio.GetDeafness();
		Wall = FMath::Max(Wall, Audio.GetDeafness());
		Friend->Gain = FMath::Lerp(Friend->Gain, Goal, 0.35f);
		Friend->Muffle = FMath::Lerp(Friend->Muffle, Wall, 0.35f);

		const FBCCrewMember* Member = Crew.FindByPredicate([Other](const FBCCrewMember& Item) { return Item.PlayerState == Other; });
		bool bSpeaks = Member && Member->bTalking;
		if (Transport)
		{
			Transport->SetSpeakerMix(Other, FMath::Clamp(Friend->Gain, 0.f, 1.f) * FMath::Pow(Audio.GetVolume(EBCVolume::Chat) * Audio.GetVolume(EBCVolume::Master), 1.6f), Pan, Friend->Muffle);
			bSpeaks = Transport->IsSpeaking(Other);
		}
		if (bSpeaks && !(Member && Online->IsMuted(Member->PlayerId)))
		{
			bTalking |= Friend->Gain > 0.1f;
			if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Other->GetPawn()))
			{
				Person->Speak(0.25f);
			}
		}
	}
}
