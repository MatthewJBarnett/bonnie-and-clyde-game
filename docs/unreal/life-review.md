# BCLife: review by a second reader, 30 December 2026, 08:05 UTC
For the builder of BCLife and the integration round. Read, not compiled.
1. **Will not compile:** `BCWorldSave.cpp` calls `Life->ExportSave/ImportSave` and `BCBuildingSubsystem.cpp:431` calls `Life->RegisterSpot`; `IBCLifeInterface` has none of them. Saving goes through `IBCSaveable`: remove the calls in BCOnline; add `RegisterSpot` or drop its caller.
2. **False robberies:** `OnRobbery` accepts any `BC.Event.Robbery.*` with an amount, so casing a bank counts as robbing it. Accept only `Done`.
3. **Content gates ignored in `BCLifeData`:** `from`/`after` on rumours, secrets, favours and residents, all `later` lines, and `aliases`. Future history leaks early.
4. `build_all.py`: `ORDER` has no `life`.
5. News: use the papers and stories in `src/content/news`.
