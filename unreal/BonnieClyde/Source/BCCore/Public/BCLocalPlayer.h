#pragma once

#include "Engine/LocalPlayer.h"
#include "BCLocalPlayer.generated.h"

/**
 * Without an account service the engine calls a player by the name of the computer and sends that to the host, twice: as the name and inside the id.
 * That name says who somebody is, so it stays here. Set in Config/DefaultEngine.ini, LocalPlayerClassName.
 */
UCLASS()
class BCCORE_API UBCLocalPlayer : public ULocalPlayer
{
	GENERATED_BODY()

public:
	/** Never a name: BCOnline sends the one that was typed, or the host takes the name of the character. */
	virtual FString GetNickname() const override { return FString(); }
	virtual FUniqueNetIdRepl GetPreferredUniqueNetId() const override;
};
