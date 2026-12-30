# BCCore, configuration, art import, materials
Written, not compiled. (This page is being written; names below are final.)

## Names other modules use
- Input: `UBCInputSubsystem::Get(this)->GetAction(BCInput::Sprint)`, `SetContextActive(LocalPlayer, BCInput::ContextVehicle, true)`. All actions and keys are in `BCInputSubsystem.h/.cpp`; rebinding and saving are done there.
- Collision: channels and profile names in `BCCollision.h`, surfaces in `BCSurface` (same header).
- Clock: `ABCGameState::Hour/Day/TimeScale` are read only and smooth everywhere. The server changes them with `SetClock` and `SetTimeScale`; the core advances the clock.
- Money: `ABCPlayerState::AddMoney(cents)` on the server. Character: `ABCGameMode::RequestCast`.
- Service component on the game state: `ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLaw.BCLawComponent"))))` in `StartupModule`.
- Models: `/Game/Generated/Art/<area>/DA_<model>` (`UBCModelAsset`: parts, sockets, tags) and `SM_<model>`, moving parts `SM_<model>_<part>`. People: `/Game/Generated/Characters/SK_<name>`, skeleton `SKEL_BC_Human`.
- Tileable surfaces: `/Game/Generated/Surfaces/MI_<area>_<name>`, textures `T_<area>_<name>_BC`, `_N`, `_ORM`, `_H`. Area is the SourceArt folder.
- Master materials: `/Game/Generated/Materials/M_BC_*`. Weather for all of them: `/Game/Generated/Materials/MPC_BC_World`, scalars `Wetness` `Puddles` `Rain` `Dust` `Wind` `WindGust` `Night` `Season`, vectors `WindDirection` `DustColor`.
- Physical materials: `/Game/Generated/Materials/Physical/PM_<surface>`.
