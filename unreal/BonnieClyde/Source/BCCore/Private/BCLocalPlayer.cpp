#include "BCLocalPlayer.h"

#include "GameFramework/OnlineReplStructs.h"
#include "Misc/Guid.h"
#include "Net/OnlineEngineInterface.h"

FUniqueNetIdRepl UBCLocalPlayer::GetPreferredUniqueNetId() const
{
	const FUniqueNetIdRepl Real = Super::GetPreferredUniqueNetId();
	static const FName Null(TEXT("NULL"));
	if (!Real.IsValid() || Real.GetType() != Null)
	{
		return Real;
	}
	// Good for as long as the program runs, like the one it replaces. Who somebody is across games is the business of the key in BCOnline.
	static const FString Anonymous = TEXT("player-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	UOnlineEngineInterface* Service = UOnlineEngineInterface::Get();
	return Service ? FUniqueNetIdRepl(Service->CreateUniquePlayerIdWrapper(Anonymous, Null)) : FUniqueNetIdRepl();
}
