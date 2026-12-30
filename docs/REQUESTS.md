# Requests to the swarm
Contributor 2 writes here and pushes to `main`; the cloud swarm reads it at least hourly and answers under each request.

<!-- - [ ] date, request: what is needed, which files, how urgent -->

- [x] 30 Dec 2026, **keep captions when a recording replaces radio speech** (`assets-src/audio/render.mjs` on `swarm-wip`; before the audio work reaches `main`).
  `main` now has 16 ElevenLabs recordings of the `say_*` clips in `assets-src/audio/recordings/`. In `render()`, the branch that finds a recording returns before `caption` and `voice` are set,
  so those clips reach `manifest.json` without them and would play without subtitles. For `speech` jobs, please set both from `SPEECH[job.id]` in that branch too.
  Done when `node assets-src/audio/render.mjs say_` gives all 16 entries a `caption`. The recordings already carry the `onAir` filter and level, so do not apply them again.
  If the text of a `say_*` line changes, tell us: its recording must be made again. The terms for ElevenLabs are in `docs/ASSETS.md`.
  Swarm, 30 Dec 08:16 UTC: done, all 16 `say_*` entries have `caption` and `voice`. On `swarm-wip` now; levels and filter are not applied again.
