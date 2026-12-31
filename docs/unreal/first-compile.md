# First compile: likely errors and their corrections
For whoever answers a compile error of `next`. Written on 31 December 2026 by reading, without the engine. **`4d214302` compiled at the first try, 0 errors, editor and game, 5.8.2.** `4157f017` compiled with 5.9 and Xcode 27.3, `d85c45a` with 5.8.2; what is newer than `4d214302` has not. The places below are the ones we are least sure of, the least sure first. Causes outside of our code (Xcode, templates, SDK) are in `unreal-5.9.md`, "If the build stops".

**How to answer**
1. Take the **first** error only. Most of what follows it comes from it.
2. Our code is compiled in joined files. An error in `Module.BCAI.3.cpp` belongs to the file named after "In file included from".
3. Mend it on `next`, run `python3 tools/unreal-lint.py`, search the other modules for the same pattern, then send everything together: one round costs the build computer half an hour.
4. A mend must hold for 5.8 and 5.9. Only when that is impossible: `#include "Misc/EngineVersionComparison.h"` and `#if UE_VERSION_OLDER_THAN(5, 9, 0)`.

## Named places
Paths are below `unreal/BonnieClyde/Source`.

| Place | Likely text | Correction (both versions, if nothing else is said) |
|---|---|---|
| `BCEditor/Private/BCEditorLibrary.cpp`, `WritePackages` | `no matching function for call to 'SavePackage'`, or `no member named 'SaveFlags'` | `const FSavePackageResultStruct Result = UPackage::Save(Package, Asset, *File, Arguments);` and test `Result.Result == ESavePackageResult::Success`. If all of it fails: delete `SaveQuietly` and `SaveChanged` from .h and .cpp. `keep.py` then saves in the old way, only slower |
| same, `FindAssetInPackage` | `no member named 'FindAssetInPackage' in 'UPackage'` | `UObject* Asset = nullptr; ForEachObjectWithPackage(Package, [&Asset](UObject* One) { if (One->IsAsset()) { Asset = One; return false; } return true; }, false);` with `UObject/UObjectHash.h` |
| `BCMissions/Private/BCNextCheck.cpp`, `PressButton` | `no member named 'HasAnyUserFocus'`, or no matching `SetAllUserFocus` | Leave out the focus: only the two lines `Button->OnKeyDown(...)` and `Button->OnKeyUp(...)` |
| same, whole file | anything that takes longer than a minute | It is only a test. Put `#if 0` round the body of `FBCNextCheck::Create` and `return nullptr;` behind it; if other functions fail too, exclude `BCNextCheck.*` and the `#if !UE_BUILD_SHIPPING` block in `BCMissionsModule.cpp` |
| `BCMissions/Private/BCMissionsModule.cpp` | `no matching conversion ... FTickerDelegate`, or `Tick` marked const | The lambda needs `[Check](float) -> bool` |
| `BCCore/Private/BCVoiceLines.cpp`, table `Alike` | `no matching constructor for initialization of 'const TMap<FName, TArray<FName>>'` | Make the map empty and not const inside a lambda that is called at once, with one `Map.Add(TEXT("man"), TArray<FName>{ TEXT("worker"), ... });` for each row |
| `BCAI/Private/BCNPCActs.h` | `unknown type name 'FSoftObjectPath'` | `#include "UObject/SoftObjectPath.h"` |
| `BCAI/Public/BCNPCCharacter.h`, `TPimplPtr<FBCNPCLife> Life` | `implicit instantiation of undefined template`, or `invalid application of 'sizeof' to an incomplete type 'FBCNPCLife'` | `#include "Templates/PimplPtr.h"` in the header; `BCNPCLife.h` has to come before `MakePimpl` in the .cpp. Never `TUniquePtr` here |
| `BCAI/Private/BCNPCAnimInstance.cpp`, `GetAnimationPose` | `no matching constructor for initialization of 'FAnimExtractContext'` | `FAnimExtractContext Context; Context.CurrentTime = Time;` and pass `Context` |
| `BCAI/Private/BCPerceptionSubsystem.cpp`, `Voices.Add({ Person, Now + Seconds })` | `call to member function 'Add' is ambiguous` | `FVoice& One = Voices.AddDefaulted_GetRef(); One.Person = Person; One.Until = Now + Seconds;` |
| `BCUI/Private/BCNotes.cpp`, `OnHandleSystemError` | `no member named 'OnHandleSystemError' in 'FCoreDelegates'` | Leave out the two lines with `CrashHandle` (constructor and destructor). The file that is written every five seconds still tells of a crash |
| `BCUI/Private/BCNotes.cpp`, `class FBCNotesKey` | `allocating an object of abstract class type`, or `marked 'override' but does not override` | Copy the signatures of `Tick` and `HandleKeyDownEvent` from `Framework/Application/IInputProcessor.h`; leave out `GetDebugName` if it is not there |
| `BCCore/Private/BCPerfPasses.cpp`, `GetStatUnitData` | `no member named 'RHITTime'` (or another of the times) | Leave that line out: it is only a number in a table |
| `BCOnline/Private/BCSoak.cpp`, `GUObjectArray` | `no member named 'GetObjectArrayNumMinusAvailable'`, or an undefined symbol | `GUObjectArray.GetObjectArrayNum()`, with `UObject/UObjectArray.h` |
| `BCOnline/Private/BCOnlineLink.cpp`, `Packing = Async(...)` | `no viable overloaded '='` for a `TFuture` | The lambda must return exactly the type of `Packing`: write it out, `[...]() mutable -> <type>` |
| `BCOnline/Private/BCLanBeacon.cpp` | `undefined symbol ... FUdpSocketBuilder` or `ISocketSubsystem` | `Networking` and `Sockets` in `BCOnline.Build.cs`. They are there; look whether a merge has lost them |
| `BCLaw/Public/BCLawPlayerComponent.h`, `Kept` | UnrealHeaderTool complains about the default value of `FVector_NetQuantize` | Leave out ` = FVector_NetQuantize(ForceInitToZero)`. `FVector_NetQuantize` begins as zero when the component is made |

## Engine names that are new since `d85c45a`, by file
Everything else that `8aa563f2` calls in the engine was called by `d85c45a` already, and that compiled with 5.8.2. What can be left out costs the player nothing.

**Seen, not remembered:** on 31 December 2026 the names below were looked up in Epic's reference pages of 5.8 and of 5.9. All of them are there in both, with the same arguments, and our calls fit. So an error at one of them is more likely a missing include than a wrong name. The pages do not say everything about `const`. **No page could be found, so still from memory:** `TMap::ValueSort`, `FCriticalSection::TryLock` (the class behind it on a Mac, `FPThreadsRecursiveMutex`, has it), and `SBorder` with `OnMouseButtonDown_Lambda` (the pages leave out what Slate macros make). The engine's source could not be reached.

| File | New here | If it fails |
|---|---|---|
| `BCAI/BCMarshalSubsystem.cpp` | `FParse::Bool` | The target must be a `bool` and not a bit field: read into a local one |
| `BCAI/BCNPCCharacter.cpp`, `BCCharacter/BCCharacter.cpp` | `SetAllUseCCD`, `GetComponentTickInterval`, `GetCurrentAcceleration` | Leave out the line with `SetAllUseCCD` |
| `BCAI/BCPeopleSubsystem.cpp` | `FStreamableHandle::WasCanceled` | Leave out this one condition, `LongestWait` covers it |
| `BCCore/BCFrameKeeper.cpp` | `FCoreDelegates::OnGetOnScreenMessages`, `FSeverityMessageMap`, `FApp::HasFocus`, `IConsoleVariable::GetFlags` | The messages are only a line in the log: empty that function |
| `BCCore/BCLocalPlayer.cpp` | `UOnlineEngineInterface::CreateUniquePlayerIdWrapper`, `Net/OnlineEngineInterface.h`, `FUniqueNetIdRepl::GetType` | Do not simply return `Real`: this keeps the computer's name from other players. Ask for the declaration in the header |
| `BCCore/BCPerfPasses.cpp` | `GetStatUnitData`, `GetNumSections`, `GetSkinnedAsset`, `TMap::ValueSort`, `Engine/SkinnedAsset.h` | Only measuring: leave the number out |
| `BCCore/BCPerfSoak.cpp` | `FCoreDelegates::OnSyncLoadPackage`, `OnEnginePreExit`, `FWorldDelegates::LevelAddedToWorld`, `GetPreGarbageCollectDelegate`, `ELogVerbosity::VerbosityMask`, `ForceGarbageCollection` | Only measuring: leave out the line that adds and the one that removes the listener |
| `BCCore/BCQuietGarbage.cpp` | `GetPostGarbageCollect`, `ForceGarbageCollection`, `IsPaused` | Let the engine clean up by itself: make the tick return at once |
| `BCEditor/BCEditorLibrary.cpp` | `FindAssetInPackage`, `HasAnyPackageFlags`, `TryConvertLongPackageNameToFilename`, `SetDirtyFlag` | See the first two rows above |
| `BCEnvironment/BCEnvironmentRig.cpp` | `SetMieScattering`, `SetLayerHeight` | Set the property and call `MarkRenderStateDirty()` |
| `BCMinigames/BCPokerGame.cpp` | `FMath::CountBits64` | It stands in `FGenericPlatformMath`: `FPlatformMath::CountBits64` |
| `BCMissions/BCSliceTest.cpp`, `BCStoryTest.cpp` | `GetUnpausedTimeSeconds`, `AWorldSettings::SetTimeDilation` | Only tests |
| `BCOnline/BCLanBeacon.cpp` | `GetLocalAdapterAddresses` | The list is `TArray<TSharedPtr<FInternetAddr>>` |
| `BCOnline/BCOnlineTypes.cpp`, `BCOnlineGameMode.cpp` | `FEngineVersion::Current().ToString(EVersionComponent::Minor)`, `UWorld::RemovePIEPrefix` | `ENGINE_MAJOR_VERSION` and `ENGINE_MINOR_VERSION`; `UGameplayStatics::GetCurrentLevelName` with its path does not do for the second: cut the prefix off by hand |
| `BCOnline/BCSessionService.cpp` | `GConfig->SetString`, `SetBool`, `SetArray`, `UObject::LoadConfig` | The arguments: section, key, value, file name. For the list in braces: a `TArray<FString>` of its own |
| `BCUI/BCNotes.cpp` | `FOutputDeviceHelper::FormatLogLine`, `IsApplicationRunning`, `IsScreenshotRequested`, `RegisterInputPreProcessor`, `FRegexMatcher`, `FCriticalSection::TryLock` | `FormatLogLine`: build the line from category and text by hand |
| `BCUI/SBCMap.cpp` | `FSlateRect::DoRectanglesIntersect` | Compare the four sides by hand |
| `BCUI/SBCPage.cpp`, `BCPagesFront.cpp` | `SScaleBox` with `StretchDirection`, `OnMouseButtonDown_Lambda` | Leave out `.StretchDirection(...)` |
| `BCVehicles/BCVehicle.cpp`, `BCVehicleSeats.cpp`, `BCVehicleVisualsComponent.cpp` | `FBase64::Encode` and `Decode` with a `TArray<uint8>`, `FRotationMatrix::MakeFromYZ`, `SetVolumetricScatteringIntensity` | For the light: set `VolumetricScatteringIntensity` before it is registered |

The largest new files, where errors of our own are most likely: `BCStoryTest` (1774 lines), `BCNextCheck` (1092) and `BCPerfSoak` (930), which are only tests and may be cut out for a first program; then `BCNPCLife` (779), `BCVehicleVisualsComponent` (771), `BCNotes` (664), `BCRobberyTasks` (611), `BCMissionsComponent` (570), `BCLawBooking` (546).

## Patterns
| Text | What it means | Correction |
|---|---|---|
| `declaration shadows a field of ...` or `... a local variable` | `-Wshadow` is an error here | Rename the inner one. `Owner`, `Role`, `Instigator`, `Tags`, `Name` and `Slot` belong to engine classes |
| `redefinition of ...` in a `Module.*.cpp` | Two files of one module have the same name at file scope, and are joined | Rename one, or put it into a named namespace |
| `no matching constructor for initialization of 'const TPair<...>'` or `chosen constructor is explicit` | A `TPair` between braces only | `TPair<A, B>(a, b)`. All that we found are written so since 31 December |
| `incompatible operand types ('FName' and 'const TCHAR *')` or two texts of different length in a `?:` | The two sides are different types | `FName(TEXT("..."))` or `FString(TEXT("..."))` on both sides |
| `conditional expression is ambiguous` with `TObjectPtr` | A `TObjectPtr` and a plain pointer in one `?:` | `ToRawPtr(...)` or `.Get()` on the first |
| `member access into incomplete type` | An include that another header used to bring | Include it in the .cpp, and in the header only when the type is held by value |
| `private field ... is not used` | A leftover | Delete the field |
| `call to consteval function ... is not a constant expression` at `Printf` or `UE_LOG` | The format does not fit the value | `%d` for int32, `%lld` for int64, `static_cast<int32>` for an enum, `*Text` for an FString |
| `cannot initialize object parameter of type ... with const` | A function that is not const, called through a `const` pointer | Take the `const` off the pointer, not on to the interface |
| `Undefined symbols for architecture arm64`, a name of ours | It is used by another module and not exported, or .h and .cpp come from different commits | `BC<MODULE>_API` before the class or function. Otherwise look at `git log -2 -- <both files>` |
| `Undefined symbols`, a name of the engine | A module is missing in `Build.cs` | The reference page of the class names its module |
| `abstract class` or `allocating an object of abstract class type` | An interface has got a function without a body | Give it an empty body in the interface, as with `GetLastVoice` |
| `Unable to find 'class', 'delegate', 'enum' or 'struct' with name` | UnrealHeaderTool does not see the header | Include the header with the `USTRUCT` in the header that uses it |

## It compiles and then stops at the start
| Text in the log | Correction |
|---|---|
| `Ensure condition failed` or `Fatal error` with the name of a gameplay tag | The tag is missing in `Config/Tags` |
| `Failed to find object 'Class /Script/BC...'` | The module is not in the `.uproject`, or the class has another name than in `RegisterService` |
| `LogPython: Error` in the import | Nothing is lost: the step counts as failed, the others go on, and the next start does only that step again. Send the lines from `build_all:` to the end of the traceback |
| `<name> does not compile` for a master material | `python3 bc/check_hlsl.py` in `Content/Python` checks the shader text on any computer (`pip install slangpy`; without a graphics card `BC_SLANG_CPU=1`). All 22 passed on 31 December |
