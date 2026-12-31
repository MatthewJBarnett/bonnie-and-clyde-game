# Assets
All models, textures, rigs, animations and sounds are made by this project's contributors, in Blender or in code. The scripts in `assets-src/` are the source;
the files in `public/assets/` are their output. No outside assets are used, with the exceptions below. The only third-party code shipped in the game is three.js (MIT).

## Exception: base body of the people in the game
| Used for | Source | Licence | Limits |
|---|---|---|---|
| Base body mesh, face shapes, eyes, skeleton of all people in the game: the ten `cast` characters (approved by Matthew), townspeople, police and everyone else (approved by contributor 2, 30 December 2026) | MakeHuman, github.com/makehumancommunity/makehuman | CC0, `LICENSE.md` section C | No MakeHuman clothes, hair, skins, poses or animations, and no code. Check that each file taken is covered by the CC0 section, and list it here |

## Exception: ElevenLabs for audio that needs higher quality
Contributor 2 decided this on 30 December 2026. Sounds synthesised in code stay the default; ElevenLabs is for the items where quality matters most.
| Used for | Source | Licence | Limits |
|---|---|---|---|
| Radio speech: the 16 `say_*` clips | ElevenLabs text to speech, contributor 2's account | The account plan's terms, which allow commercial use (confirmed by contributor 2, 30 December 2026) | Original or library voices only: never clone or imitate a real person, historical or living. Chosen files go in `assets-src/audio/recordings/<sound name>.wav` (48 kHz, 16 bit), where they replace the synthesised sound; list voices and generation ids in `elevenlabs.json` there. Add a row here for each new use |
| Dialogue of the main story: `vo_*`, as far as the credits go | ElevenLabs text to speech, contributor 2's account, credits that are there already | As above | Asked for by Matthew, 31 December 2026. List, voices and rules: `docs/VOICES.md` |

## Exception: lettering on posters and labels
About 45 free fonts under the SIL Open Font License in `assets-src/brands/print_fonts` (licence texts in `LICENSES.txt`), used only for posters, labels and small print. Approved by Matthew on 30 December 2026. To undo: redraw with our own lettering in `logos_type.py`. Signs and brand marks use our own letters.

## Test: MetaHuman for Clyde's face
**Not now.** Matthew approved it on 30 December 2026; contributor 2 decided on 30 December 2026, 21:45 UTC: **we keep our own faces for now.** No MetaHuman, no test, no probe. It may come up again when they and Matthew want it; agents do not ask again. A test only, compared with our own Clyde on the same portrait stage. Nothing made by it is committed: this repository is public. Terms and facts: `docs/unreal/METAHUMAN.md`. Nobody signs in, creates an account or accepts terms on another person's behalf.

**People share a base, not a look** (contributor 2, 30 December 2026). Everyone may start from the same body, but nobody may look like a copy:
- Each named resident has their own face, build, age, skin, hair and clothes, matching the description in `src/content/residents`.
- Passers-by and police are varied in the same six ways, so that two people standing together never look like the same person. Police share a uniform, not a face.
- Nobody may be mistaken for one of the ten playable characters. Their faces, silhouettes and signature clothes are reserved.

Files taken (all from `makehuman/data` at commit `a8bc2d5`, all under the CC0 section): `3dobjs/base.obj`, `targets/**`, `rigs/default.mhskel`, `rigs/default_weights.mhw`. They are fetched by `assets-src/cast/base.py` and not kept in this repository.
