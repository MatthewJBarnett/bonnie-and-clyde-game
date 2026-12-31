#pragma once

#include "BCMinigameSession.h"
#include "BCPoemGame.generated.h"

USTRUCT()
struct FBCPoemState
{
	GENERATED_BODY()

	UPROPERTY() FString Title;
	UPROPERTY() TArray<FString> Written;
	/** The line being written, with ___ where the word goes. Empty when done. */
	UPROPERTY() FString Line;
	UPROPERTY() TArray<FString> Words;
	UPROPERTY() uint8 Total = 4;
	/** Until this server time the whole text can be read; then it has to be known. */
	UPROPERTY() double ReadUntil = 0.0;
	UPROPERTY() TArray<FString> ReadText;
	UPROPERTY() bool bScramble = false;
	/** The last word: 0 poor, 1 fair, 2 good, 3 right. */
	UPROPERTY() uint8 Verdict = 0;
};

/** Writing a poem word by word: sense, metre and rhyme with what was chosen before. Or learning somebody's text by heart and saying it. */
UCLASS(NotPlaceable)
class ABCPoemGame : public ABCMinigameSession
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetHelp(bool bGamepad) const override;
	/** Not while a text is learned by heart. */
	virtual FString GetHelpPrompt() const override { return State.Line.IsEmpty() || State.bScramble || State.ReadText.Num() > 0 ? FString() : FString(TEXT("Clap the beat")); }
	virtual void LocalTick(UBCMinigamePlayerComponent& Me, const FBCMinigameInput& Input, float DeltaSeconds) override;
	virtual void Draw(FBCMinigamePainter& Painter, const UBCMinigamePlayerComponent& Me) const override;

protected:
	virtual bool Setup() override;
	virtual void HandleAct(int32 Seat, const FBCMinigameAct& Act) override;
	virtual void OnDeadline() override;
	virtual void CosmeticTick(float DeltaSeconds) override;
	virtual void MarkState() override;
	virtual float OnHelped(const FString& Name) override;
	virtual FName GetClip(int32 Seat) const override { return TEXT("write"); }

private:
	struct FWord
	{
		FString Text;
		int32 Worth = 0;
		/** Sound of the ending; words with the same one rhyme. */
		int32 Rhyme = 0;
	};
	struct FLine
	{
		FString Text;
		TArray<FWord> Words;
		/** Index of an earlier line this one should rhyme with, or -1. */
		int32 With = -1;
	};

	bool LoadTheme(FName Theme);
	void MakeRecital();
	void Offer();
	void Conclude();

	UPROPERTY(Replicated) FBCPoemState State;

	// Server
	TArray<FLine> Lines;
	TArray<int32> ChosenRhyme;
	int32 Index = 0;
	float Points = 0.f;
	float Possible = 0.f;
	FName Theme;

	// Each machine
	int32 HeardLines = 0;
};
