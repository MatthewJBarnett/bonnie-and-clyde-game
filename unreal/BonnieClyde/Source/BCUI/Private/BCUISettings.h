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
	/** A button that only a mouse has was pressed. True when the keys have to change for it. */
	bool NoteRealMouse();
	/** Clamps, applies and saves. */
	void SetValue(FName Key, float Value);
	/** As shown: "High", "1920 x 1080", "80 %". */
	FString Describe(const FBCSettingDef& Def) const;
	/** Largest value now: the number of screen sizes differs per computer. */
	float GetMax(const FBCSettingDef& Def) const;
	void ResetTab(const FString& Tab);

	/** Everything this module can do by itself: letter size, colours, motion blur, grain, brightness. */
	void Apply(const UObject* WorldContext) const;

	bool WasHintSeen(FName Id) const { return SeenHints.Contains(Id); }
	void MarkHintSeen(FName Id);

	/** The code typed last, for coming back. */
	UPROPERTY(Config) FString LastCode;

private:
	UPROPERTY(Config) TArray<FBCUIValue> Values;
	UPROPERTY(Config) TArray<FName> SeenHints;
};
