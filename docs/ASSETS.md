# Assets
## People: names, files and lighter versions (for both workshops)
Limits of triangles, materials and pictures for each distance: section 16 of `docs/unreal/performance.md`.

| | The ten (`assets-src/cast`) | Everybody else (`assets-src/characters`) |
|---|---|---|
| Near | `SourceArt/cast/<id>/body.glb`, hats beside it as `hat_<name>.glb` | `SourceArt/characters/<id>/body.glb` |
| Lighter | `SourceArt/cast_lod/<id>/lod1.glb` from 2.4 m, `lod2.glb` from 5 m, `lod3.glb` from 13 m; with only two: from 3 and 10 m (written by `assets-src/cast/finish.py`) | `SourceArt/characters_lod/<id>/lod1.glb` from 4 m, `lod2.glb` from 17 m, if wanted `lod3.glb` from 36 m |
| In the game | pieces, because clothes change | one mesh |

Rules for the lighter files:
1. **At least `lod1` and `lod2`, without a gap.** Otherwise the engine makes the levels as before. Making them again counts as a change of the person.
2. **The same names** of nodes and materials as in `body.glb`: `body`, `head`, `hair_<id>`, `outfit_<name>_<piece>`; numbers such as `.001` do not matter. Materials that only the lighter files have, such as `cloth_shell`, bring their plain colour. The same skeleton of 56 bones, and all of it in every file. No pictures.
3. **What is not seen is simply left out**: a piece, or a material inside of `head`. The order, first to go first: tongue and teeth, lashes, brows, gloss film of the eye; then thinner hair with wider strands; then coarser clothes; the shape of head and shoulders last. Before brows and lashes go, they have to be painted into the skin, and the scalp in the colour of the hair.
4. **Shapes** (face) in `lod1` and `lod2` of the ten and in `lod1` of the others, with the same names; none after that. Fewer than in the near file is allowed, others are not.
5. Each level has fewer points than the one before, in every piece.

All pieces of a person change together: the body decides, by its size on the screen.
**Materials without a picture** take the colour from the file: `hair_brow_lip` (a moustache, no strands cut into it), `cloth_shell`. `teeth`, `teeth_gum`, `tongue`, leather and metal stay as they are in the file. The first word of a name says what it is made of: `skin`, `eye`, `hair`, `cloth`, `felt`, `leather`, `teeth`.
**Shapes:** `blink smile frown brow_up brow_down eyes_wide jaw_open lips_round lips_wide brow_sad lids_narrow mouth_corner_l mouth_corner_r` for the ten; teeth, gums and tongue need only `jaw_open`.

With levels of their own the ten get no thinned hair from the import. If the engine refuses a level, the log says "the ready-made levels were not taken", and it makes them itself. **To check files before they are pushed**, without Unreal: `python3 unreal/BonnieClyde/Scripts/check_people.py <folder with cast and cast_lod>`. Tried on 31 December 2026 with today's Clyde, thinned by Blender to 61,000 / 25,000 / 12,000 triangles, and stand-ins for Unreal; not in the engine yet.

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
| Music: fourteen records `mus_rec_*` for phonographs and radios, and the title theme `mus_menu` | ElevenLabs Music, contributor 2's account, credits that are there already | As above; whether the plan's terms cover music in a game as they cover speech has to be read once before a release | Asked for by contributor 2, 31 December 2026: "better music, not all ragtime", "blues should be more prevalent". Original pieces in styles of the time, words by us; no artist or song is named or imitated |
| Dialogue of the main story: `vo_*`, as far as the credits go | ElevenLabs text to speech, contributor 2's account, credits that are there already | As above | Asked for by Matthew, 31 December 2026. List, voices and rules: `docs/VOICES.md` |

## Exception: lettering on posters and labels
47 font files of 45 free fonts under the SIL Open Font License in `assets-src/brands/print_fonts` (licence texts in `LICENSES.txt`), used only for posters, labels and small print. Approved by Matthew on 30 December 2026. To undo: redraw with our own lettering in `logos_type.py`. Signs and brand marks use our own letters.

## The page "About this game"
Words: `src/content/about/about.js`, exported to `Content/Data/about.json`. Who adds something that is not ours adds it there too; `node src/content/about/_check.mjs` compares the fonts and the notice of Unreal Engine.
The notice stands in Epic's license for the engine ("If a Product you develop under this Agreement has credits, you must place the following notices in the credits", with the current year), read on 31 December 2026 through search results of [a copy on Steam](https://store.steampowered.com/eula/3855380_eula_0) and [a copy of Epic's](https://cdn2.unrealengine.com/unreal-engine-end-user-license-agreement-d2812e10c642.pdf). The [license itself](https://www.unrealengine.com/eula/unreal) could not be opened from here: a person compares the wording once.

### For a person to decide (nothing here is legal advice)
1. **No license for this repository.** It is public and has no `LICENSE` file, so nobody but the authors may use it, and that is nowhere said. Choose one, or write "All rights reserved". Code and pictures may have different ones.
2. **Terms for players are missing.** Epic allows sharing a game only under an agreement with the player that excludes Epic's warranties and liability for the engine. Needed before the game goes to anybody outside.
3. **Engine's own notices.** Third-party notices of the engine lie in its folder `ThirdParty/Licenses`. Somebody who has the engine checks which must go with a packaged game.
4. **ElevenLabs.** The free plan forbids commercial use and wants "elevenlabs.io" in the title ([their page](https://elevenlabs.io/docs/help-center/legal/can-i-publish-the-content-i-generate-on-the-platform)). Was a paid plan active on the day of every recording? May the recordings lie in a public repository? The terms for library voices were not found.
5. **Fonts.** The files were converted to ttf. Some have reserved names, which a changed version may not carry. Keep them, or fetch the original ttf files.
6. **Lettering from the computer.** Some textures were drawn with FreeFont, Liberation, DejaVu, Carlito, Charter or Inter. The game has only pictures of them, no font files. Name them as thanks, or not?
7. **Names.** Who wants to be named under "Made by", and how? And does the page say that AI agents worked on the game? Some shops ask for that.

## Test: MetaHuman for Clyde's face
**Not now.** Matthew approved it on 30 December 2026; contributor 2 decided on 30 December 2026, 21:45 UTC: **we keep our own faces for now.** No MetaHuman, no test, no probe. It may come up again when they and Matthew want it; agents do not ask again. A test only, compared with our own Clyde on the same portrait stage. Nothing made by it is committed: this repository is public. Terms and facts: `docs/unreal/METAHUMAN.md`. Nobody signs in, creates an account or accepts terms on another person's behalf.

**People share a base, not a look** (contributor 2, 30 December 2026). Everyone may start from the same body, but nobody may look like a copy:
- Each named resident has their own face, build, age, skin, hair and clothes, matching the description in `src/content/residents`.
- Passers-by and police are varied in the same six ways, so that two people standing together never look like the same person. Police share a uniform, not a face.
- Nobody may be mistaken for one of the ten playable characters. Their faces, silhouettes and signature clothes are reserved.

Files taken (all from `makehuman/data` at commit `a8bc2d5`, all under the CC0 section): `3dobjs/base.obj`, `targets/**`, `rigs/default.mhskel`, `rigs/default_weights.mhw`. They are fetched by `assets-src/cast/base.py` and not kept in this repository.
