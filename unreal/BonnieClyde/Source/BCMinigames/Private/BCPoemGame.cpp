#include "BCPoemGame.h"

#include "BCDataSubsystem.h"
#include "BCMinigamePainter.h"
#include "BCMinigamePlayerComponent.h"
#include "BCMinigameSynth.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	enum EPoemVerb : uint8 { VerbChoose = 1 };
	const TCHAR* const Gap = TEXT("___");
}

void ABCPoemGame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCPoemGame, State, Params);
}

void ABCPoemGame::MarkState()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCPoemGame, State, this);
}

FString ABCPoemGame::GetHelp(bool bGamepad) const
{
	return bGamepad ? TEXT("Left stick: choose a word   A: write it") : TEXT("W, S, A, D or wheel: choose a word   Click: write it");
}

bool ABCPoemGame::LoadTheme(FName Name)
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const TSharedPtr<FJsonObject> Entry = Data ? Data->FindEntry(TEXT("minigames"), FName(*(TEXT("poem_") + Name.ToString()))) : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Entry.IsValid() || !Entry->TryGetArrayField(TEXT("lines"), List))
	{
		return false;
	}
	State.Title = Entry->GetStringField(TEXT("title"));
	Theme = Name;
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* Words = nullptr;
		if (!Object.IsValid() || !Object->TryGetArrayField(TEXT("w"), Words))
		{
			continue;
		}
		FLine& Line = Lines.AddDefaulted_GetRef();
		Line.Text = Object->GetStringField(TEXT("t"));
		double With = -1.0;
		Object->TryGetNumberField(TEXT("with"), With);
		Line.With = static_cast<int32>(With);
		for (const TSharedPtr<FJsonValue>& Word : *Words)
		{
			// Word, worth 0 to 3, sound of its ending.
			const TArray<TSharedPtr<FJsonValue>>& Three = Word->AsArray();
			if (Three.Num() == 3)
			{
				FWord& Made = Line.Words.AddDefaulted_GetRef();
				Made.Text = Three[0]->AsString();
				Made.Worth = FMath::Clamp(static_cast<int32>(Three[1]->AsNumber()), 0, 3);
				Made.Rhyme = static_cast<int32>(Three[2]->AsNumber());
			}
		}
	}
	return !Lines.IsEmpty();
}

void ABCPoemGame::MakeRecital()
{
	State.Title = Request.Title.IsEmpty() ? Shared.Label : Request.Title;
	Theme = TEXT("recital");
	State.ReadText = Request.Lines;
	State.ReadUntil = GetNow() + 3.0 + (2.6 - 0.25 * Shared.Difficulty) * Request.Lines.Num();

	// The last word of each line is left out; the wrong answers are last words of the other lines and a few that would fit anywhere.
	TArray<FString> Endings;
	for (const FString& Text : Request.Lines)
	{
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		Endings.Add(Words.IsEmpty() ? FString(TEXT("so")) : Words.Last());
	}
	static const TCHAR* const Spare[] = { TEXT("home"), TEXT("alone"), TEXT("morning"), TEXT("dollar"), TEXT("mercy"), TEXT("nothing"), TEXT("water"), TEXT("again") };
	for (int32 LineIndex = 0; LineIndex < Request.Lines.Num(); ++LineIndex)
	{
		FLine& Line = Lines.AddDefaulted_GetRef();
		const FString& Right = Endings[LineIndex];
		Line.Text = Request.Lines[LineIndex].LeftChop(Right.Len()) + Gap;
		FWord& Answer = Line.Words.AddDefaulted_GetRef();
		Answer.Text = Right;
		Answer.Worth = 3;
		TArray<FString> Pool;
		for (const FString& Other : Endings)
		{
			if (!Other.Equals(Right, ESearchCase::IgnoreCase))
			{
				Pool.AddUnique(Other);
			}
		}
		for (const TCHAR* Word : Spare)
		{
			if (!Right.Equals(Word, ESearchCase::IgnoreCase))
			{
				Pool.AddUnique(Word);
			}
		}
		while (Line.Words.Num() < 4 && !Pool.IsEmpty())
		{
			// Those of the text itself come first: they are the likely mistakes.
			const int32 Pick = Random.RandRange(0, FMath::Min(Pool.Num(), 4) - 1);
			Line.Words.AddDefaulted_GetRef().Text = Pool[Pick];
			Pool.RemoveAt(Pick);
		}
	}
}

bool ABCPoemGame::Setup()
{
	if (!Request.Lines.IsEmpty())
	{
		MakeRecital();
	}
	else if (!LoadTheme(Request.Variant) && !LoadTheme(TEXT("waiting")))
	{
		UE_LOG(LogBCMinigames, Warning, TEXT("Poem: no theme called %s"), *Request.Variant.ToString());
		return false;
	}
	else if (Request.Count > 0 && Request.Count < Lines.Num())
	{
		Lines.SetNum(Request.Count);
	}
	State.Total = static_cast<uint8>(Lines.Num());
	State.bScramble = Request.bScramble;
	if (Shared.Label.IsEmpty())
	{
		Shared.Label = State.Title;
	}
	Offer();
	return true;
}

float ABCPoemGame::OnHelped(const FString& Name)
{
	if (!Lines.IsValidIndex(Index) || Lines[Index].Words.Num() < 3)
	{
		return 0.f;
	}
	// The word that limps is heard at once. Which of the others is right they cannot say.
	const FLine& Line = Lines[Index];
	const auto Value = [&](const FWord& Word) { return Word.Worth + (ChosenRhyme.IsValidIndex(Line.With) && Word.Rhyme == ChosenRhyme[Line.With] ? 2 : 0); };
	const FWord* Worst = &Line.Words[0];
	for (const FWord& Word : Line.Words)
	{
		Worst = Value(Word) < Value(*Worst) ? &Word : Worst;
	}
	Say(FString::Printf(TEXT("%s claps the beat. \"%s\" doesn't fit."), *Name, *Worst->Text));
	return 12.f;
}

void ABCPoemGame::Offer()
{
	State.Words.Reset();
	State.Line.Reset();
	if (!Lines.IsValidIndex(Index))
	{
		return;
	}
	TArray<FWord>& Words = Lines[Index].Words;
	for (int32 Word = Words.Num() - 1; Word > 0; --Word)
	{
		Words.Swap(Word, Random.RandRange(0, Word));
	}
	State.Line = Lines[Index].Text;
	for (const FWord& Word : Words)
	{
		State.Words.Add(Word.Text);
	}
}

void ABCPoemGame::HandleAct(int32 Seat, const FBCMinigameAct& Act)
{
	// B is the line the player was looking at, so that a double click does not answer the next one too.
	if (Act.Verb != VerbChoose || Act.B != Index || GetNow() < State.ReadUntil || !Lines.IsValidIndex(Index) || !Lines[Index].Words.IsValidIndex(Act.A))
	{
		return;
	}
	const FLine& Line = Lines[Index];
	const FWord& Word = Line.Words[Act.A];
	float Value = static_cast<float>(Word.Worth);
	float Most = 3.f;
	if (ChosenRhyme.IsValidIndex(Line.With))
	{
		// Rhyme counts for as much as a good word; it is judged against what the player really wrote.
		Most += 2.f;
		Value += Word.Rhyme == ChosenRhyme[Line.With] ? 2.f : 0.f;
	}
	Points += Value;
	Possible += Most;
	ChosenRhyme.Add(Word.Rhyme);
	State.Verdict = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(3.f * Value / Most), 0, 3));
	State.Written.Add(Line.Text.Replace(Gap, *Word.Text));
	Shared.Seats[Seat].Score = Points / Possible;
	++Index;
	Offer();
	if (!Lines.IsValidIndex(Index))
	{
		Conclude();
	}
}

void ABCPoemGame::OnDeadline()
{
	// Lines never written count as empty.
	Possible += 3.f * FMath::Max(0, Lines.Num() - Index);
	Conclude();
}

void ABCPoemGame::Conclude()
{
	const int32 Seat = FirstPlayer();
	if (Seat == INDEX_NONE)
	{
		return;
	}
	const float Score = FMath::Clamp(Points / FMath::Max(1.f, Possible) + 0.02f * (GetSkill(Seat, TEXT("charm")) - 3), 0.f, 1.f);
	Shared.Seats[Seat].Score = Score;
	Shared.Seats[Seat].bWon = Score >= 0.4f + 0.06f * Shared.Difficulty;
	Shared.Seats[Seat].Count = State.Written.Num();
	const FString Text = FString::Join(State.Written, TEXT("\n"));
	Request.Title = State.Title.IsEmpty() ? Text : State.Title + TEXT("\n") + Text;
	RaiseEvent(TEXT("BC.Event.Minigame.Poem"), Seat, this, Theme, Score);
	Say(Score > 0.85f ? TEXT("It's a very good poem.") : Score > 0.6f ? TEXT("It's a good poem.") : Shared.Seats[Seat].bWon ? TEXT("It's all right, but some lines don't fit.") : TEXT("You put the poem away."));
	Finish(Shared.Seats[Seat].bWon);
}

void ABCPoemGame::LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds)
{
	const int32 Num = State.Words.Num();
	if (Num == 0 || GetNow() < State.ReadUntil)
	{
		return;
	}
	const int32 Step = (Input.bRight || Input.bDown || Input.bPrevious ? 1 : 0) - (Input.bLeft || Input.bUp || Input.bNext ? 1 : 0);
	Me.Picked = (FMath::Clamp(Me.Picked, 0, Num - 1) + Step + Num) % Num;
	if (Input.bPrimaryPressed)
	{
		Me.Act(VerbChoose, Me.Picked, State.Written.Num());
	}
}

void ABCPoemGame::CosmeticTick(float DeltaSeconds)
{
	if (HeardLines != State.Written.Num())
	{
		HeardLines = State.Written.Num();
		if (UBCMinigameSynth* Sound = GetSynth())
		{
			// The pencil.
			Sound->Strike(2600.f, 0.16f, 1.f, 0.25f);
			Sound->Strike(1900.f, 0.3f, 1.f, 0.16f);
		}
	}
}

void ABCPoemGame::Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const
{
	const double Now = GetNow();
	const FVector2D Middle(0.0, -40.0);
	const FVector2D Size(860.0, 800.0);
	// A page from a ruled notebook.
	Painter.Box(Middle + FVector2D(8.0, 10.0), Size, FLinearColor(0.f, 0.f, 0.f, 0.5f), 4.f);
	Painter.Box(Middle, Size, FLinearColor(0.66f, 0.58f, 0.42f, 0.97f), 4.f);
	for (int32 Rule = 0; Rule < 17; ++Rule)
	{
		const double Y = Middle.Y - 300.0 + Rule * 42.0;
		Painter.Line(FVector2D(-410.0, Y), FVector2D(410.0, Y), FLinearColor(0.2f, 0.25f, 0.35f, 0.25f), 1.f);
	}
	Painter.Line(FVector2D(-345.0, Middle.Y - 398.0), FVector2D(-345.0, Middle.Y + 398.0), FLinearColor(0.5f, 0.1f, 0.08f, 0.35f), 1.5f);
	Painter.Text(FVector2D(0.0, Middle.Y - 345.0), State.Title, 30.f, BCInk::Ink, 0.5f, true);

	double Y = Middle.Y - 280.0;
	if (Now < State.ReadUntil)
	{
		for (const FString& Line : State.ReadText)
		{
			Y += Painter.Paragraph(FVector2D(-325.0, Y - 14.0), Line, 25.f, 700.f, BCInk::Ink, 0.f) + 8.0;
		}
		Painter.Text(FVector2D(0.0, Middle.Y + 360.0), FString::Printf(TEXT("Learn it: %d"), FMath::CeilToInt32(State.ReadUntil - Now)), 24.f, BCInk::Red, 0.5f, true);
		return;
	}
	for (const FString& Line : State.Written)
	{
		Y += Painter.Paragraph(FVector2D(-325.0, Y - 14.0), Line, 25.f, 700.f, BCInk::Ink, 0.f) + 8.0;
	}
	if (State.Line.IsEmpty())
	{
		return;
	}
	const FString Picked = State.Words.IsValidIndex(Me.Picked) ? State.Words[Me.Picked] : FString();
	Painter.Paragraph(FVector2D(-325.0, Y - 14.0), State.Line.Replace(Gap, *(TEXT("[") + Picked + TEXT("]"))), 25.f, 700.f, BCInk::Ink * 0.75f + FLinearColor(0.f, 0.f, 0.f, 0.25f), 0.f);

	for (int32 Word = 0; Word < State.Words.Num(); ++Word)
	{
		FVector2D At((Word % 2 == 0 ? -1.0 : 1.0) * 185.0, Middle.Y + 270.0 + (Word / 2) * 62.0);
		FString Text = State.Words[Word];
		if (State.bScramble)
		{
			// Fever: they drift, and letters change places while nobody looks.
			At += FVector2D(FMath::Sin(Now * 1.1 + Word * 2.0) * 60.0, FMath::Cos(Now * 0.9 + Word) * 18.0);
			const int32 Beat = static_cast<int32>(Now * 1.5) + Word;
			if (Text.Len() > 3 && Beat % 3 != 0)
			{
				const int32 First = 1 + Beat % (Text.Len() - 2);
				Swap(Text[First], Text[First + 1 < Text.Len() ? First + 1 : First - 1]);
			}
		}
		const bool bHere = Word == Me.Picked;
		Painter.Box(At, FVector2D(340.0, 50.0), bHere ? BCInk::Brass : FLinearColor(0.1f, 0.075f, 0.05f, 0.85f), 5.f, bHere ? BCInk::Ink : BCInk::Faint, bHere ? 3.f : 1.f);
		Painter.Text(At, Text, 25.f, BCInk::Paper, 0.5f, bHere);
	}
	Painter.Text(FVector2D(400.0, Middle.Y - 345.0), FString::Printf(TEXT("%d of %d"), State.Written.Num() + 1, static_cast<int32>(State.Total)), 19.f, BCInk::Ink * 0.6f + FLinearColor(0.f, 0.f, 0.f, 0.4f), 1.f);
}
