#include "BCSaxGame.h"

#include "BCDataSubsystem.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	/** Highest pitch, in semitones. */
	constexpr float TopPitch = 24.f;

	float ToHertz(float Midi)
	{
		return 440.f * FMath::Pow(2.f, (Midi - 69.f) / 12.f);
	}
}

void ABCSaxGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCSaxGame, State, Params);
}

void ABCSaxGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCSaxGame, State, this);
}

FString ABCSaxGame::GetHelp(bool bGamepad) const
{
	return bGamepad ? TEXT("Hold A: blow   Left stick: bend the pitch along the line") : TEXT("Hold the mouse button: blow   Mouse or W, S: bend the pitch along the line");
}

bool ABCSaxGame::LoadSong(FName Id)
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Entry = Data ? Data->FindEntry(TEXT("minigames"), Id) : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	FString Kind;
	if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("kind"), Kind) || Kind != TEXT("song") || !Entry->TryGetArrayField(TEXT("notes"), List))
	{
		return false;
	}
	Song = FBCSong();
	Song.Id = Id;
	Song.Title = Entry->GetStringField(TEXT("title"));
	Song.Tempo = static_cast<float>(Entry->GetNumberField(TEXT("tempo")));
	Song.BeatsPerBar = FMath::Max(1, static_cast<int32>(Entry->GetNumberField(TEXT("beats"))));
	Song.Root = static_cast<int32>(Entry->GetNumberField(TEXT("root")));
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		// Pitch, start and length in beats.
		const TArray<TSharedPtr<FJsonValue>>& Three = Value->AsArray();
		if (Three.Num() == 3)
		{
			FBCSongNote& Note = Song.Notes.AddDefaulted_GetRef();
			Note.Pitch = FMath::Clamp(static_cast<int32>(Three[0]->AsNumber()), 0, static_cast<int32>(TopPitch));
			Note.Start = static_cast<float>(Three[1]->AsNumber());
			Note.Length = static_cast<float>(Three[2]->AsNumber());
			Song.Beats = FMath::Max(Song.Beats, Note.Start + Note.Length);
		}
	}
	if (Entry->TryGetArrayField(TEXT("bars"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			Song.Bars.Add(static_cast<int32>(Value->AsNumber()));
		}
	}
	return !Song.Notes.IsEmpty();
}

const FBCSongNote* ABCSaxGame::FindNote(float Beat) const
{
	for (const FBCSongNote& Note : Song.Notes)
	{
		if (Beat >= Note.Start && Beat < Note.Start + Note.Length)
		{
			return &Note;
		}
	}
	return nullptr;
}

bool ABCSaxGame::Setup()
{
	if (!LoadSong(Request.Variant) && !LoadSong(TEXT("levee_blues")))
	{
		UE_LOG(LogBCMinigames, Warning, TEXT("Saxophone: no song called %s"), *Request.Variant.ToString());
		return false;
	}
	State.Song = Song.Id;
	State.Tempo = FMath::Clamp(Request.Tempo > 0.f ? Request.Tempo : Song.Tempo, 40.f, 200.f);
	State.StartAt = GetNow() + 4.0;
	State.Seats.SetNum(Shared.Seats.Num());
	Takes.SetNum(Shared.Seats.Num());
	if (Shared.Label.IsEmpty())
	{
		Shared.Label = Song.Title;
	}
	return true;
}

void ABCSaxGame::OnJoined(int32 Seat)
{
	State.Seats.SetNum(FMath::Max(State.Seats.Num(), Shared.Seats.Num()));
	Takes.SetNum(State.Seats.Num());
	State.Seats[Seat] = FBCSaxSeat();
	Takes[Seat] = FTake();
	Takes[Seat].LastClock = static_cast<float>(GetNow() - State.StartAt);
}

float ABCSaxGame::GetTolerance(int32 Seat) const
{
	return 1.15f - 0.1f * Shared.Difficulty + 0.09f * (GetSkill(Seat, TEXT("charm")) - 3);
}

void ABCSaxGame::HandleStick(int32 Seat, const FBCMinigameStick& Stick)
{
	if (!State.Seats.IsValidIndex(Seat) || !Takes.IsValidIndex(Seat))
	{
		return;
	}
	const bool bBlow = Stick.Buttons != 0;
	const float Pitch = FMath::Clamp(static_cast<int32>(Stick.X), 0, 96) * 0.25f;
	State.Seats[Seat].Note = bBlow ? static_cast<uint8>(FMath::RoundToInt32(Pitch * 4.f)) : 255;
	FTake& Take = Takes[Seat];
	Take.LastArrival = GetNow();

	// The player keeps time by the own clock; it has to run forward and stay near the server's.
	const float Clock = Stick.Clock * 0.01f;
	const float Now = static_cast<float>(GetNow() - State.StartAt);
	const float Step = Clock - Take.LastClock;
	if (Step <= 0.f || FMath::Abs(Clock - Now) > 0.7f)
	{
		return;
	}
	Take.LastClock = Clock;
	if (Clock < 0.f)
	{
		return;
	}
	const float Weight = FMath::Min(Step, 0.15f);
	const float Beat = Clock * State.Tempo / 60.f;
	const FBCSongNote* Note = FindNote(Beat);
	const float Tolerance = GetTolerance(Seat);
	bool bGood = false;
	if (Note)
	{
		Take.Heard += Weight;
		// The first moment of a note is for getting there.
		const bool bSlide = Beat - Note->Start < 0.22f;
		bGood = bBlow && (FMath::Abs(Pitch - Note->Pitch) <= Tolerance || bSlide);
		Take.Good += bGood ? Weight : 0.f;
	}
	else
	{
		// Leave the holes in it.
		bGood = !bBlow || FindNote(Beat - 0.3f) || FindNote(Beat + 0.3f);
		Take.Noise += bGood ? 0.f : Weight;
	}
	Take.Mood = FMath::Lerp(Take.Mood, bGood ? 1.f : 0.f, FMath::Min(1.f, Weight * 0.9f));
	State.Seats[Seat].Mood = static_cast<uint8>(FMath::RoundToInt32(Take.Mood * 100.f));
}

void ABCSaxGame::ServerTick(float DeltaSeconds)
{
	const double Now = GetNow();
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		// A lost connection must not leave a horn sounding.
		if (Shared.Seats[Seat].bEmpty || Now - Takes[Seat].LastArrival > 1.5)
		{
			State.Seats[Seat].Note = 255;
		}
	}
	if (Now - State.StartAt > Song.Beats * 60.f / State.Tempo + 1.2f)
	{
		Conclude();
	}
}

void ABCSaxGame::Conclude()
{
	float NoteBeats = 0.f;
	for (const FBCSongNote& Note : Song.Notes)
	{
		NoteBeats += Note.Length;
	}
	const float Total = FMath::Max(0.1f, NoteBeats * 60.f / State.Tempo);
	const float Needed = 0.42f + 0.06f * Shared.Difficulty;
	bool bAny = false;
	float Best = 0.f;
	for (int32 Seat = 0; Seat < Shared.Seats.Num(); ++Seat)
	{
		FBCMinigameSeat& Who = Shared.Seats[Seat];
		if (Who.bEmpty)
		{
			continue;
		}
		const FTake& Take = Takes[Seat];
		// Lost packets are not held against the player, silence is: at least half the song must have been heard.
		Who.Score = Take.Heard < 0.5f * Total ? 0.f : FMath::Clamp(Take.Good / Take.Heard - 0.5f * Take.Noise / Total, 0.f, 1.f);
		Who.bWon = Who.Score >= Needed;
		bAny = bAny || Who.bWon;
		Best = FMath::Max(Best, Who.Score);
	}
	Say(Best > 0.9f ? TEXT("That was beautiful. Everybody is silent.") : Best > 0.7f ? TEXT("That was good. Everybody claps.") : bAny ? TEXT("You missed some notes, but people liked it.") : TEXT("People didn't like it. Somebody asks for the radio."));
	Finish(bAny);
}

void ABCSaxGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	if (Song.Id != State.Song && !State.Song.IsNone())
	{
		LoadSong(State.Song);
	}
	float& Pitch = Me.Local[0];
	float& Rate = Me.Local[1];
	if (Me.Mask == 0 && !Song.Notes.IsEmpty())
	{
		// Begins on the first note.
		Me.Mask = 1;
		Pitch = static_cast<float>(Song.Notes[0].Pitch);
	}
	Rate = FMath::FInterpTo(Rate, static_cast<float>(Input.Stick.Y) * 16.f, DeltaSeconds, 14.f);
	Pitch = FMath::Clamp(Pitch + Rate * DeltaSeconds + static_cast<float>(Input.Drag.Y) * 0.16f, 0.f, TopPitch);
	if (FMath::Abs(Rate) < 2.f && FMath::Abs(Input.Drag.Y) < 0.3)
	{
		// Keys have places: the pitch settles on the nearest one.
		Pitch = FMath::FInterpTo(Pitch, FMath::RoundToFloat(Pitch), DeltaSeconds, 9.f);
	}
	const float Clock = static_cast<float>(GetNow() - State.StartAt);
	Me.Local[2] = Input.bPrimary ? 1.f : 0.f;
	Me.SendStick(FMath::RoundToInt32(Pitch * 4.f), 0, Input.bPrimary ? 1 : 0, Clock);
}

void ABCSaxGame::CosmeticTick(float DeltaSeconds)
{
	if (Song.Id != State.Song && !State.Song.IsNone())
	{
		LoadSong(State.Song);
	}
	const UBCMinigamePlayerComponent* Me = GetLocalPlayer();
	const int32 Mine = Me ? FindSeat(Me->GetPlayer()) : INDEX_NONE;
	for (int32 Seat = 0; Seat < State.Seats.Num(); ++Seat)
	{
		TObjectPtr<UBCMinigameSynth>& Horn = Horns.FindOrAdd(Seat);
		if (!Horn)
		{
			Horn = NewObject<UBCMinigameSynth>(this);
			Horn->SetupAttachment(Root);
			Horn->RegisterComponent();
			Horn->Start();
		}
		if (const APawn* Pawn = GetSeatPawn(Seat))
		{
			Horn->SetWorldLocation(Pawn->GetActorLocation() + FVector(0.0, 0.0, 30.0));
		}
		const FBCSaxSeat& Who = State.Seats[Seat];
		// The own horn answers at once; everybody else's comes from the server.
		const bool bOwn = Seat == Mine && Me;
		const bool bBlow = IsPlaying() && (bOwn ? Me->Local[2] > 0.5f : Who.Note != 255);
		const float Pitch = bOwn ? Me->Local[0] : Who.Note == 255 ? 0.f : Who.Note * 0.25f;
		if (bBlow)
		{
			Horn->SetReed(ToHertz(Song.Root + Pitch), 0.75f, 0.5f - 0.004f * Who.Mood);
		}
		else
		{
			Horn->SetReed(ToHertz(Song.Root + Pitch), 0.f, 0.f);
		}
	}

	// A bass and a brush keep the time, for players and listeners alike.
	const float Beat = static_cast<float>(GetNow() - State.StartAt) * State.Tempo / 60.f;
	const int32 Whole = FMath::FloorToInt32(Beat);
	if (Whole != HeardBeat && IsPlaying() && Beat < Song.Beats + 0.5f)
	{
		HeardBeat = Whole;
		if (UBCMinigameSynth* Sound = GetSynth())
		{
			const int32 InBar = ((Whole % Song.BeatsPerBar) + Song.BeatsPerBar) % Song.BeatsPerBar;
			if (Whole >= 0 && !Song.Bars.IsEmpty())
			{
				const int32 Chord = Song.Bars[(Whole / Song.BeatsPerBar) % Song.Bars.Num()];
				// Root, fifth, and the root again: a walking bass that does not get in the way.
				const int32 Step = InBar % 2 == 0 ? 0 : 7;
				Sound->Strike(ToHertz(static_cast<float>(Song.Root - 12 + Chord + Step)), 0.55f, 0.15f, InBar == 0 ? 0.55f : 0.4f);
			}
			Sound->Strike(5200.f, InBar == 0 ? 0.05f : 0.11f, 1.f, InBar == 0 ? 0.14f : 0.2f);
		}
	}
}

void ABCSaxGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const int32 Seat = FindSeat(Me.GetPlayer());
	if (Song.Notes.IsEmpty() || !State.Seats.IsValidIndex(Seat))
	{
		return;
	}
	const float Clock = static_cast<float>(GetNow() - State.StartAt);
	const float Beat = Clock * State.Tempo / 60.f;
	const FVector2D Middle(0.0, 150.0);
	const FVector2D Size(1240.0, 400.0);
	Painter.Panel(Middle, Size);
	const auto PlaceY = [&Middle, &Size](float Pitch) { return Middle.Y + Size.Y * 0.5 - 24.0 - (Size.Y - 48.0) * Pitch / TopPitch; };
	const double Hand = -380.0;
	const double PerBeat = 118.0;
	for (int32 Line = 0; Line <= 24; Line += 4)
	{
		Painter.Line(FVector2D(-600.0, PlaceY(static_cast<float>(Line))), FVector2D(600.0, PlaceY(static_cast<float>(Line))), BCInk::Faint * 0.35f, 1.f);
	}
	for (int32 Bar = FMath::Max(0, FMath::FloorToInt32(Beat / Song.BeatsPerBar)); Bar < Beat / Song.BeatsPerBar + 4.f; ++Bar)
	{
		const double X = Hand + (Bar * Song.BeatsPerBar - Beat) * PerBeat;
		if (X > -600.0 && X < 600.0)
		{
			Painter.Line(FVector2D(X, Middle.Y - 176.0), FVector2D(X, Middle.Y + 176.0), BCInk::Faint * 0.5f, 1.f);
		}
	}
	const FBCSongNote* Before = nullptr;
	for (const FBCSongNote& Note : Song.Notes)
	{
		const double From = FMath::Max(-600.0, Hand + (Note.Start - Beat) * PerBeat);
		const double To = FMath::Min(600.0, Hand + (Note.Start + Note.Length - Beat) * PerBeat - 5.0);
		if (To > From)
		{
			const bool bNow = Beat >= Note.Start && Beat < Note.Start + Note.Length;
			const double Y = PlaceY(static_cast<float>(Note.Pitch));
			Painter.Box(FVector2D((From + To) * 0.5, Y), FVector2D(To - From, 17.0), bNow ? BCInk::Brass : BCInk::Dim(BCInk::Paper, 0.65f), 8.f, bNow ? BCInk::Paper : BCInk::Ink, 1.f);
			if (Before && Note.Start - (Before->Start + Before->Length) < 0.05f && From > -599.0)
			{
				// Slurred: the way to the next note.
				Painter.Line(FVector2D(From - 5.0, PlaceY(static_cast<float>(Before->Pitch))), FVector2D(From, Y), BCInk::Faint, 2.f);
			}
		}
		Before = &Note;
	}
	Painter.Line(FVector2D(Hand, Middle.Y - 185.0), FVector2D(Hand, Middle.Y + 185.0), BCInk::Paper, 2.f);
	const bool bBlow = Me.Local[2] > 0.5f;
	Painter.Disc(FVector2D(Hand, PlaceY(Me.Local[0])), bBlow ? 15.f : 10.f, bBlow ? BCInk::Red : BCInk::Shade, BCInk::Paper, 3.f);
	Painter.Bar(FVector2D(0.0, Middle.Y + 222.0), FVector2D(420.0, 9.0), State.Seats[Seat].Mood / 100.f, BCInk::Brass);
	if (Clock < 0.f)
	{
		Painter.Text(FVector2D(0.0, -110.0), FString::FromInt(FMath::CeilToInt32(-Clock)), 80.f, BCInk::Paper, 0.5f, true);
	}
}
