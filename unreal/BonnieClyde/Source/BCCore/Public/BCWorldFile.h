#pragma once

#include "CoreMinimal.h"
#include "Templates/SharedPointer.h"

class FJsonObject;

/** Reads Content/Data/World/<Name>, such as network.json. Several modules want the same big files while the game starts, so what was read
    stays for a moment and is then thrown away: build your own tables from it and do not keep the pointer. Do not change what is in it.
    Null when the file is missing or broken. Game thread. */
BCCORE_API TSharedPtr<FJsonObject> BCReadWorldFile(const FString& Name);
