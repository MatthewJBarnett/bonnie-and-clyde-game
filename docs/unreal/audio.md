# BCAudio: sound, music, radio, voice chat
Written, not compiled. The C++ passed a syntax check against hand-made stand-ins for the engine headers, which finds typing errors but not wrong engine signatures. Nobody has listened to the sounds yet: they were checked by measurement only (level, clipping, loop seams, spectrum).

## Parts
| Where | What |
|---|---|
| `assets-src/audio` | The synthesiser, in Node without packages. `render.mjs` makes everything, `check.mjs` measures it |
| `unreal/BonnieClyde/SourceArt/audio` | 787 WAV files, 48 kHz 16 bit, 426 sounds, about 470 MB, and `manifest.json` |
| `Content/Python/bc/audio.py` | Imports them; makes classes, falloffs, reverbs, mixes, `MS_Engine` and the bank `/Game/Generated/Audio/DA_AudioBank` |
| `Source/BCAudio` | Playing it all |
| `BCCore/Public/Interfaces/BCAudioInterface.h` | What other modules may call |

`node assets-src/audio/render.mjs` takes about 3 minutes and gives the same sounds every time; add name beginnings (`gun_ step_`) to do only those. **If 470 MB is too much for the repository, leave the WAV files out and render them on each computer.** Music is 222 MB of it, beds 116 MB.

## Sounds
- **Guns**: seven, each near, 60 to 450 m (`mid_`) and far (`far_`), crossfaded by distance, plus the echo of the place (`tail_` open, town, woods, hills, room, hall), pump, bolt and falling brass. Rifle bullets crack, slow ones hiss. All arrive at 343 m/s.
- **Engines**: tee four six v8 eight twin tractor truck, each at four speeds with the throttle open and shut, built from single cylinder pulses with uneven firing. Tyres on eight surfaces, wet road, skids, horns, siren, starter, crank, backfire, gears, rattle, boiling, cooling metal.
- **Beds**: 38 in stereo, 6 to 24 s each, from two different takes per side. Chosen from place, building, hour, season, temperature, wind, rain, dust, people nearby and running water. Strays (dogs, trains, owls, coyotes, shutters) come from random directions.
- **Where music comes from** (31 December, not compiled): contributor 2 wants it from real places only. Phonographs in cafes while they are open and sets in living rooms from 6 to 10 p.m. (markers `radio`, `FBCAudioRadio::UpdateRooms`), car radios, bands. Fourteen records `mus_rec_*`, eight of them blues; list: `RECORDS` in `radio.mjs`. Nothing plays by itself (`UBCAudioSettings::bScore`), except on the first page and in scenes.
- **Music**: the prototype's score, all ours except "Amazing Grace" (1829), played offline by a sampler of modelled period instruments. `chase`, `shootout` and `tension` exist twice, held back and all out, the same bars; the game fades between them by heat and gunfire.
- **Radio**: three fictional stations, scripts in `radio.mjs`, spoken by the ElevenLabs recordings in `assets-src/audio/recordings`, made by contributor 2 (terms and an open licence question: `docs/ASSETS.md`). A line without a recording is spoken by our own formant synthesiser, a machine voice. A file `recordings/<name>.wav` (48 kHz, 16 bit) replaces the sound of that name, whatever it is, as it stands: give it its final level. **After changing a script in `radio.mjs`, its recording and caption no longer match.**
- **Programmes**: six stations with 156 texts from `radio.json` (`BCRadioProgramme`). The server chooses what follows, by date, hour, weekday, weather and finished missions, and replicates only names and start times (`OnAir`), so everybody hears the same second. In between: music, the old recordings, and what the crew did. Weak stations hiss far from their mast. Texts without recordings are murmured with subtitles.
- **Dialogue of the story**: all lines are recorded, see "Recorded story" below. Whoever has no recording for a line does not say it; nobody murmurs any more.

## How it works in the game
`UBCAudioSubsystem` exists only on machines with a player. It listens to the FX events (`CombatFX CharacterFX VehicleFX InteractionFX MissionFX Weather Train`), reads vehicle readouts, weather, buildings, map, law, missions and crew, and sends nothing. Settings `audio.*` of the interface module are read twice a second. `audio.mono` places every source straight ahead.

| Need | Call |
|---|---|
| One sound in the world or in the ears | `UBCAudioServiceBase::Get(this)->PlayAt / PlayFlat` (null on a dedicated server) |
| A loop on something | `StartLoop`, `SetLoop`, `StopLoop` |
| Somebody speaks | `Speak(Actor, Line, Id)`; also moves the mouth |
| Title or minigame music | `SetMusic`, `PlaySting` |
| Safe dial, eavesdropping | `SetMixState(EBCMixState::Focus, Source, true)` |
| Alarm, record player, radio in a house (server) | `IBCAudioWorldInterface::Get(this)->StartWorldSound(Id, "station:dallas", ...)` |
| Breaking news (server) | `PostBulletin(robbery chase help quiet blizzard)` |

Occlusion is the engine's own (a trace on Visibility). Reverb follows the building plans, or ten rays when there are none. Faders and ducking are class overrides on `SM_faders`; `SM_menu cutscene focus underwater concussed` add filters.

**Cars**: `MS_Engine` blends eight loops in one voice, controlled by `GainOn0..3 GainOff0..3 Pitch0..3` (semitones). If the MetaSound cannot be built, the game plays the loops as separate voices, up to four audible per car, and nothing else changes.

**Crashes** (`FBCAudioCars::UpdateBlow`, `Crash`): heard by the change of speed of every car near, on every machine, never by the damage. Less than about 1 m/s beyond what brakes do is no blow; a landing, being put somewhere and the first second do not count. One line of loudness through `crash_light`, `crash_medium`, `crash_heavy` (half at 10 km/h against a wall, full at 40, one and a half at 70), with the matter it met, debris from 6 m/s, and for one's own car a jolt of the picture. Two cars that meet are one crash. A wall along the side is `scrape_metal`. Somebody hit by a car: `ABCNPCCharacter::OnRep_Knock`. Check: `check_next.sh sound`, part 8.

## Recorded story
Written 31 December 2026, not compiled, not heard in the game.

**From take to game**
1. Takes: `vo_<8 hex>.wav`, named after the exact text (`line-id.mjs`), on the branch `voices`, never on `main`.
2. `node assets-src/audio/voices.mjs <folder of the takes> <SourceArt/audio/voices>`: silence at the ends cut, one loudness (-19 dB, a whisper stays a little softer), 32 kHz because the takes hold nothing above 16, the radio announcer and the newsreel through a radio. 541 MB become 352. Also writes `Content/Data/voices.json`: length and loudness of each line, 25 values a second. **That file belongs in git, the wav files go with the art.**
3. Step `audio` of `build_all.py` imports them to `/Game/Generated/Audio/Voices`, streamed, quality 55: an estimated 35 to 45 MB in the app. They are not in the bank. A mission loads the heads of its own lines in the background when it starts and lets go when it is over.
4. **After any change to the text of the story: `node assets-src/audio/voices-check.mjs`.** It names the lines whose recording no longer fits. A scene with one such line murmurs as a whole.

**Line by line.** The server gives each line the length of its recording. A line without one is only written: no sound, no moving mouth. `tools/voice-check.mjs --must` fails when a line of the small game has none.

**Time.** `ABCMissionRun` takes the length from `BCVoiceLines::Find`, so subtitles, shots, answers and the end of a scene follow the recording, also on a server without sound. Lines wait for each other in one queue. A scene or conversation that begins lets the sentence of the moment end first (at most 8 s, 3 s before a jump to another place). Skipping sends an empty line and stops the voice within 0.06 s. With friends each line is announced 0.15 s ahead with its start in server time; who hears of it late, or joins, starts in the middle.

**Place.** At the head of the speaker, following them. In a scene the microphone is near the actors (at most 4.5 m), in the same car beside you, otherwise where they are but never further than 22 m. No speaker in the world (Bonnie telling, letters, telegrams, the radio): in the ears, and Bonnie's telling on a class of its own without room or ringing ears. No scene of the story has somebody speaking through a telephone; if one comes, treat it like `RADIO` in `voices.mjs`. Under a recorded voice guns and engines go down by half, music and wind by a quarter.

**Mouths.** `UBCAudioServiceBase::GetVoiceLevel(Speaker)`: 0 to 1, negative without a recording. Players and cast get the same number through `SetVoiceLevel`, townspeople ask for it.

**To check first**: is a line in a car at 60 km/h loud enough; does a line start at once (`PRIME_ON_LOAD`); does seeking work for somebody who joins (`Play(StartTime)` of a streamed wave).

## Network
- `UBCAudioWorldComponent` on the game state replicates ongoing sounds (fast array, at most 96) and the current bulletin, each with its start in server time. A late joiner gets them all and is at the same second. Car radios are entries anchored to the car; they fall away with it.
- Stations, bands in bars and church music follow the server clock and need no traffic.
- The only request is `ServerNextStation` on `UBCAudioPlayerComponent`: the server checks that the player is seated in front in a car with a radio, four turns a second at most.
- The mission's music is read from `IBCMissionsInterface::GetMissionView`, so joining midway works.
- Bandwidth: nothing while nothing changes, about 40 bytes per change per player. Below 0.05 KB/s on average.
- Strays differ between machines; nothing depends on them.

**Voice chat**: `BCOnline` carries it. This module works out for each friend how loud they are here (full to 4 m, gone at 45 m, walls 45% down, same car always full, `ChatFloor` 0.35 for friends out of earshot) ten times a second. For that to have an effect **the class behind `UBCOnlineServiceBase` must also implement `IBCVoiceTransport`** (in `BCAudioInterface.h`); with EOS that is the per-player volume of the voice room. Until then only the crew's `bTalking` is used, for mouths and ducking. The key PushToTalk is bound by `BCUI`, which calls `UBCOnlineServiceBase::SetTalking`.

## Tuning
`UBCAudioSettings` in Project Settings or `[/Script/BCAudio.BCAudioSettings]`: cars with full sound and with engines, radio dial, news gap and delay, alarm length, chat distances, silence between pieces. Volume, range, priority and limits of each sound: `assets-src/audio/catalog.mjs`, then render and run `build_all.py`.

## Wanted from others
- `BCLaw`: leave `GunSound` empty; the shot is played from `BC.Event.Law.Shot`. If officers move to `UBCCombatComponent`, drop that event, or shots play twice.
- `BCAI`: `IBCAIPerson` could tell whether a person is a woman; the voice is guessed from the first name now.

## Check when compiling
- `UAudioComponent`: `SetObjectParameter`, `SetFloatParameter`, `SoundClassOverride`, `bOverridePriority`, `FadeIn(Duration, Level, StartTime)`; seeking in a streamed Bink wave.
- `UGameplayStatics::SetSoundMixClassOverride` and `ActivateReverbEffect` with the same tag replacing the old effect.
- `UTickableWorldSubsystem::IsTickable` override; an abstract subsystem class found by `GetSubsystem`.
- `FFastArraySerializer` with Iris and push model.
- `audio.py`: MetaSound builder names from Python (`create_source_builder` and its order of results, `connect_node_input_to_graph_input`, literals), node classes `UE.Wave Player.Mono`, `UE.Multiply.Audio by Float`, `UE.Add.Audio`, their pins `Wave Asset`, `Pitch Shift`, `PrimaryOperand`, `AdditionalOperands`. Attenuation names such as `d_b_attenuation_at_max`. Properties this version does not know are logged as warnings and skipped: read the log once. Epic's documentation site could not be reached from here, so these come from memory and search results.
- The low and high take of a piece start in the same frame. If they are heard apart, start both with Quartz.

## Test plan
1. Run `build_all.py`: bank with 426 sounds, no `audio:` warnings.
2. Alone: walk each surface, fire each gun at 5, 100, 300 and 800 m and indoors, drive through the gears, tunnel, rain in a car, bar at 21:00, church on Sunday at 10:00. `au.Debug.Sounds 1`: under 64 voices in a city gunfight.
3. Two clients, `Net PktLag=100 PktLoss=2`: both in one car, turn the dial; the same word at the same time within 0.1 s. A third joins during an alarm and a bulletin and hears both midway.
4. Six clients: everybody turns the dial as fast as possible for a minute; the server obeys at most four a second each, no other effect.
5. Leave the car, let it be cleaned up: its radio entry disappears. Disconnect while talking: the friend's level goes, no stuck ducking.
6. Dedicated server: no audio device and no bank loaded.
