# MetaHuman: a test with Clyde
**NOT NOW.** Contributor 2 decided on 30 December 2026, 21:45 UTC: **we keep our own faces for now.** No MetaHuman, no test, no probe. It may come up again when they and Matthew want it; agents do not ask again.
Approved as a free test by Matthew and by contributor 2's side (30 December 2026); which face is used is for the two of them to decide. **State: script written, never run in Unreal.** Script: `Content/Python/bc/metahuman.py`.

**Hard limits.** Nobody, person or agent, signs in, creates an account, accepts terms, enters or reads credentials, clicks through a licence, installs from a store or spends money for this test. If a window asks for one of these: leave it, stop, report one line. No way round authentication. Nothing MetaHuman makes goes into Git, pictures included, until both leads agree.

**How sure is this?** Epic's sites cannot be opened from the cloud computer. Everything below was read through a search engine that quotes Epic's pages, on 30 December 2026.
**E** = the search quoted Epic's page. **S** = second hand or older text. **?** = not found, or our own conclusion. Before a decision, a person should open the pages.

## What works without a sign-in
| Step | Where it runs | Sure | Source |
|---|---|---|---|
| Plugin "MetaHuman Creator" on macOS | here, from 5.7 on | S (Epic's forum) | forums 2544725, 2682565 |
| Core Data: starting faces, hair, texture models | must be ticked in the Epic launcher, engine options. **A person does that** | E | [getting started][1] |
| Python for the Creator, 5.8 | here; needs `try_add_object_to_edit` first | E | [Python][2] |
| Sculpt face (landmarks) and body, skin, eyes, hair | here, as far as the texts say; nobody says "works offline" | ? | [Python][2] |
| Preview with textures of 512 and 1K, `spawn_meta_human_actor` | here; whether it shows him without a rig: probable | E, ? | [materials][3], [spawn][4] |
| High textures (2K, 4K, 8K) and face rig | **Epic's cloud, sign-in needed**; the first `request_auto_rigging` starts the sign-in | E | [Python][2] |
| Assembly, any quality | needs rig **and** high textures, starting faces have no rig either. **So never without the cloud** | E | [assembly][5], [creating][6] |
| Is somebody signed in? | `IsLoggedInToService` of MetaHuman Identity: looks for a stored session, sends nothing, cannot say if it is still valid | E | [node][7] |
| Our head through "From Template" | no: wants MetaHuman's own points or UV layout; ours is MakeHuman's | E | [template][8] |
| Our head through "From Custom Mesh" | any mesh, plus a portrait picture that is tracked. Fields for the head are not documented; the probe prints them. Second round | E, ? | [custom mesh][9], [Python][2] |

Other facts. **E:** in 5.8 on macOS the editor crashes when a preset is loaded while hardware ray tracing is on; Epic's cure is `r.HairStrands.Raytracing 0`, which the script sets ([known issues][10]). Recommended: 32 GB memory and a graphics chip like an M2 Ultra; strands from M2 on ([hardware][11]). One table lists the Mac with hair cards only and without ray tracing ([platforms][12]); that does not fit the page before, so look at the hair.
**S:** users report timeouts of the rig service and a consent page that blocks requests until a person accepts it (forum).

## Terms: what the texts say (no legal advice)
| Subject | Text | Sure |
|---|---|---|
| Which licence | From 5.6 on the Unreal Engine EULA, no separate MetaHuman licence ([MetaHuman][13]). Content comes under the Epic Content License | E |
| In our game | Allowed in Unreal products. Free under 1 million USD revenue; above it Unreal's standard terms: 5% of a product's revenue after the first million | E |
| Revenue limit for seats | Raised from 1 to 10 million USD by update 23, 10 December 2026 ([change log][14]). Whoever has not accepted it keeps the older terms | E |
| **Public repository** | Content License: "distribute" includes making a copy publicly available; end users get content only as an inseparable part of a project in object code; not on its own; MetaHuman content is "UE-Only" ([content][15]). No sentence about GitHub was found. **Our conclusion: commit no asset, texture, DNA, mesh, groom or export** | E, ? |
| Real people | The old Creator EULA (to 5.5) forbids uses that violate publicity or privacy rights. For 5.6 and later nothing was found, and nothing about people long dead. Clyde Barrow died in 1934; relatives and state laws are a question for a lawyer | S, ? |
| **AI: training** | Update 22 (30 October 2026) removed the ban on using MetaHumans to train or test AI, and on engine material as training or prompt input for generative AI, for all versions, **once the new EULA is accepted** ([Epic][16]). The MetaHuman FAQ still shows the ban ([FAQ][17]). Older text about prompts: said to count only where the program trains on them | E, S |
| **AI: agents** | Update 23 allows using the engine through AI agents; the licence holder answers for what they do. Older terms: nothing found | E, ? |

**Not known: which EULA contributor 2 has accepted.** With one older than 30 October, the AI passages are the first thing to read before agents look at MetaHuman pictures. Accepting a new one is for contributor 2 alone. ElevenLabs, MakeHuman and our own models are not touched by any of this.

## What the script does
| Command | Does | Limit |
|---|---|---|
| `probe` | One yes or NO a line: plugin, Core Data, functions, stored sign-in, our Clyde, stage. Makes nothing but its report | 20 min |
| `presets` | Portrait of every starting face, so that the closest can be chosen | 60 min |
| `clyde <name>` | Copies that face, body of 1.68 m, lean; face slightly uneven; dry skin; parted hair. Saves, then photographs ours and his | 60 min |
| `cloud` | Refuses without a stored sign-in. Else one request each for textures and full rig, assembly at cinematic quality, pictures | 90 min |
| `clean` | Deletes the assets | |

- The plugins are switched on by `-EnablePlugins` for that start only; the project file is unchanged. If the clock runs out, the script closes the Unreal it started and no other.
- Assets: `/Game/Generated/MetaHuman`, with a `.gitignore` that the script writes first and has Git confirm. Pictures and `result.txt`: `Saved/MetaHuman`, ignored too.
- **Not made yet:** thin lips, hollow cheeks and tired eyes. Which landmark is which is not documented; the first run writes them to `landmarks.json`, then `LIPS` can be filled. Until then the starting face decides the likeness.
- An expired session could make Epic's sign-in page open during `cloud`. Leave it alone; the clock ends it.
- Calls marked `[?]` in the script are guesses; missing ones become warnings.

**The stage.** `look.portraits` cannot show him, for two reasons in our code: `ABCGameMode::RequestCast` only accepts ids of `cast.json`, so any other id silently shows a cast member instead; and he hangs on another skeleton. So the script puts both Clydes on the same map **in the editor**, with place, sun, lens, distance and exposure of the three portrait views. Differences: editor quality instead of the game's, the pose in which the models were made, the aim at the eyes. **Compare these pictures with each other, not with older ones.**
Also found: the views ask for the hat `none`. In Unreal the name "none" is the empty name, and `UBCAppearanceComponent` then takes the default hat. So `look.portraits` probably photographs hats. Here nobody wears one.

**Fair judgement.** Score both with the columns of `GRAPHICS.md`. The preview has small textures and no finished hair: if it loses, only the preview has lost.

## If he wins
**Heads only.** Bodies, clothes, hats, skeleton and clips stay ours, as promised to contributor 2.
| Part | Work |
|---|---|
| Joining | `Head` in `UBCCharacterBody` follows by leader pose, which matches bone names; only `head` is shared and its axes may differ. New: an own animation instance for the head that copies neck and head from our body with a measured offset. Epic's head brings neck and collar bones: under collar and tie the seam is hidden. Open throats (Buck, Bonnie, Blanche, Ma Barker) need our neck skin fitted to his edge and one skin colour for the hands |
| Animation graph | `BCAnimGraph` stays as it is; the rig (RigLogic) runs only in the head's instance |
| Blinking, speech | `UBCFaceComponent` sets nine morph targets. It would set Epic's control curves instead: a table of nine rows, `SpeakLine` and `SetVoiceLevel` unchanged |
| Skin effects | Dirt, blood, wet, pallor and wounds are numbers for our materials. Epic's skin needs the same inputs added to a copy, or faces stay clean |
| Hats, masks, first person | Hats fit again per head, hair under the brim cut; bandana draped again |
| Distance | Epic: 8 levels for the head, 24,000 to 130 points, 4 for the body (E). Players: level 0 within about 2 m, strands only there, cards beyond; rig off from about 15 m |
| Repository | Assets cannot live in Git. Each build computer makes them again with a sign-in, or gets them privately. **A person decides how** |

| Cost, all **estimates** but the first row | |
|---|---|
| Ten of our people today, measured | 2.0 ms graphics card, 3 ms of the frame |
| Six MetaHuman heads near the camera, cards | 1 to 2 ms graphics card, 1 to 2 ms processor for the rigs; strands on one or two faces 1 to 3 ms more |
| Memory | Epic: a whole optimised character under 100 MB, a cinematic one 1 to 2 GB on average (E). So ten playable people optimised: below 1 GB |
| Joining heads and bodies, once | 1 to 2 days, mostly building and looking at pictures |
| Each playable character after that | 2 to 4 hours, mostly picture rounds and hat fitting; likeness is the uncertain part |

**Townspeople.** Keep ours. Epic's crowd system for 5.8 (MetaHuman Collections) is marked experimental; it swaps full characters for light instanced ones by distance (E). Try it only after the ten work: perhaps 12 to 20 heads for named residents who talk face to face, 1 hour each (estimate). Passers-by stay on our base.

## If it cannot be done unattended
Without a sign-in there is no rig, no high texture and no assembly: tonight gives a **still preview**, enough to judge face shape, eyes and skin, not movement. For the full test contributor 2 would, if willing: read the terms, tick Core Data in the launcher if the probe misses it, sign in inside of the editor, then start `cloud`.
If the answer is no, the way on is our own face: contributor 2's second pass (`sculpt.py`), judged in the same light, then skin colour and normal maps at 4K, real lid thickness, hair as strands. That costs nothing and can be public, but reaching a 4 in `GRAPHICS.md` is not certain. Bought or free head scans need a new decision (`ASSETS.md`).

## For the agent on the build computer
1. Pull; have our Clyde of the second pass imported and the test map built. `cd unreal/BonnieClyde`. Builds and tests come first.
2. `python3 Content/Python/bc/metahuman.py probe`. If plugin or Core Data say NO: stop, send that line. Install nothing.
3. `python3 Content/Python/bc/metahuman.py presets`. **Tonight it ends here.** Do not open the pictures of MetaHumans with an AI: which licence text contributor 2 has accepted is not known, and older ones restrict MetaHuman material as input for AI (table above).
4. In the morning contributor 2 says which terms he has accepted, opens `Saved/MetaHuman/presets.html` and names a face: slight young man, oval face, soft wide jaw, straight brows, thin upper lip, ears that stand out. Then `python3 Content/Python/bc/metahuman.py clyde <name>` and `Saved/MetaHuman/portraits.html`, judged by people; by an agent as well only if his terms allow it.
5. If he signs in himself: `python3 Content/Python/bc/metahuman.py cloud`. A window with sign-in or terms is his to answer.
6. Send back in `docs/CONTRIBUTOR2.md`: the lines of `Saved/MetaHuman/result.txt`, later the scores for both faces, and the first error of `Saved/Logs/bc_metahuman.log` if a step failed.
7. Commit no picture and no asset. The pictures stay in `Saved/MetaHuman` until contributor 2 shows them to Matthew.
8. To undo everything: `python3 Content/Python/bc/metahuman.py clean`.

[1]: https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine
[2]: https://dev.epicgames.com/documentation/metahuman/metahuman-creator-python-scripting-in-unreal-engine
[3]: https://dev.epicgames.com/documentation/metahuman/metahuman-creator-materials-tools
[4]: https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/MetaHuman/Actor/SpawnMetaHumanActor
[5]: https://dev.epicgames.com/documentation/metahuman/assembly
[6]: https://dev.epicgames.com/documentation/metahuman/creating-a-metahuman-character-in-unreal-engine
[7]: https://dev.epicgames.com/documentation/en-us/unreal-engine/BlueprintAPI/MetaHuman/AutoRigging/IsLoggedintoService
[8]: https://dev.epicgames.com/documentation/metahuman/from-template-mesh
[9]: https://dev.epicgames.com/documentation/metahuman/metahuman-creator-from-custom-mesh-tool-in-unreal-engine
[10]: https://dev.epicgames.com/documentation/metahuman/metahuman-known-issues-5-8-in-unreal-engine
[11]: https://dev.epicgames.com/documentation/metahuman/hardware-requirements
[12]: https://dev.epicgames.com/documentation/metahuman/platform-support-and-lod-specifications-for-metahumans
[13]: https://www.metahuman.com/license
[14]: https://www.unrealengine.com/eula-change-log/unreal
[15]: https://www.unrealengine.com/eula/content
[16]: https://www.unrealengine.com/ue-devs-can-now-choose-to-train-ai-models-on-their-projects
[17]: https://www.metahuman.com/ai-info
