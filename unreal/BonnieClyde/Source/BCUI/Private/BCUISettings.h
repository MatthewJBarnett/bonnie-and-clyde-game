#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BCUISettings.generated.h"

USTRUCT()
struct FBCUIValue
{
	GENERATED_BODY()

	UPROPERTY(Config) FName Key;
	UPROPERTY(Config) float Value = 0.f;
};

/** One line of the settings page. */
struct FBCSettingDef
{
	const TCHAR* Key;
	const TCHAR* Tab;
	const TCHAR* Label;
	const TCHAR* Help;
	float Min;
	float Max;
	float Step;
	float Default;
	/** Names separated by |, for values 0, 1, 2... Null for a number. */
	const TCHAR* Options;
};

/** What a person chose, per computer. Graphics (gfx.*) are read from and written to UBCGameUserSettings, so there is one truth. */
UCLASS(Config = GameUserSettings)
class UBCUISettings : public UObject
{
	GENERATED_BODY()

public:
	static UBCUISettings* Get() { return GetMutableDefault<UBCUISettings>(); }
	static const TArray<FBCSettingDef>& Defs();
	static const FBCSettingDef* FindDef(FName Key);

	float GetValue(FName Key, float Default) const;
	/**
	 * Something was done that only a mouse can do. From then on, until the game ends, its speed and its words count, asked for as "input.mouse_now";
	 * the keys are the same for both. True when that is new.
	 */
	bool NoteRealMouse();
	bool bMouseNow = false;
	/** Clamps, applies and saves. */
	void SetValue(FName Key, float Value);
	/** As shown: "High", "1920 x 1080", "80 %". */
	FString Describe(const FBCSettingDef& Def) const;
	/** Largest value now: the number of screen sizes differs per computer. */
	float GetMax(const FBCSettingDef& Def) const;
	void ResetTab(const FString& Tab);

	/** Everything this module can do by itself: letter size, colours, motion blur, grain, brightness. */
	void Apply(const UObject* WorldContext) const;

	bool WasHintSeen(FName Id) const { return HintRound >= ThisRound && SeenHints.Contains(Id); }
	void MarkHintSeen(FName Id);

	/** The code typed last, for coming back. */
	UPROPERTY(Config) FString LastCode;

private:
	UPROPERTY(Config) TArray<FBCUIValue> Values;
	UPROPERTY(Config) TArray<FName> SeenHints;
	/** The keys and the words have changed since the game of 30 December: whoever has seen its hints sees the new ones once. One more here, and everybody does again. */
	static constexpr int32 ThisRound = 1;
	UPROPERTY(Config) int32 HintRound = 0;
};
