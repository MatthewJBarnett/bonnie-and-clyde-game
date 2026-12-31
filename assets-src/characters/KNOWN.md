# Known faults of finished people
Third state, the 37 of Grapevine as published on 31 December (`publish_37_arms`). Corrected files are in `publish_fix22` (not published). There the throats are whole and `hamer`, `man_town`, `sheriff` measure clean at the tails. Smaller, not gone: `preacher` 39 running, 69 aiming, 131 in crouch_walk; `hobo` 57 running, 38 aiming, 77 climbing. The other coats were rebuilt but not measured again.

- **Holes in the throat** above the collar: `walt_dunning`, plainly visible from the front. The others at most a few points under the jaw.
- **Trousers come through the tails of the coat.** Measured with `tails.py`, in cm2 more than when standing still, walking / running / aiming:
  long coats: `preacher` 354 / 585 / 184, `musician` 173 / 421 / 128, `doctor` 169 / 351 / 133, `hobo` 135 / 354 / 241;
  jackets: `man_town` 84 / 124 / 44, `hamer` 78 / 131 / 41, `abner_hobbs` 67 / 107 / -, `well_off_man` 55 / 82 / -, `royce_caldwell` 55 / 86 / -, `sheriff` 52 / 83 / 32, `drifter` 50 / 80 / -, `banker` 48 / 86 / -, `gangster` 39 / 61 / -.
  Clean: `deputy`, `guard`, `police`, `walt_dunning`; `farmer` and `moonshiner` only when cowering.
- **A patch of skin under the arm** when aiming: `emma_parker`, `nell_ortega`, `nurse`, `well_off_woman`.
- **Aprons stand 12 cm in front of the skirt** and fly up like a board when sitting or running: `waitress`, `cora_pritchard`, `cumie_barrow`, `nurse`; `marco_bellini` a little. In `publish_fix22` the aprons of the women lie on the skirt, but the lower edge still curls up when sitting, and `cumie_barrow` shows a dark patch on the apron when running. `marco_bellini` still has the stiff edge when sitting.

Not mended, everybody: a dark gap in the armhole of a waistcoat when aiming; long coats are hollow in front when somebody sits; in `throw_wallet` the right forearm goes through a closed coat (that is the clip); collars open in the lightest level.

`publish_fix22` was built when the residents' texts had just gone over to American spelling, which `story.py` did not understand: `walt_dunning` has brown hair there instead of grey, `cumie_barrow` is 8 cm too tall, `marco_bellini` lost his moustache. Right again in `publish_fix3`. Since then people are made from `looks.json`, not from the game's texts.

Everybody in a coat: front and back share one area of the picture, so the edge of the front opening shows on the back as two thin dark lines (`opal_reeves`, plainest from close by). It needs a second area in the picture.

## Nobody may change from one version to the next
People are made from `looks.json`, the descriptions the published files were made from, not from the game's texts: those were shortened and respelled on 31 December, and 13 people would have changed. `python same.py` names everybody who would come out different from `looks_seal.json`; run it before every build. Three doctors and gentlemen (`COAT_AS_BEFORE` in `build.py`) keep the coat colour they had through an old mistake.

The 161 adults outside Grapevine (`publish_rest_1` to `_4`, 31 December, not published): `fern_ottley` hair comes through the top of the cap; the shoulder of a waistcoat lifts a little (`sparks_delgado`, `axel_larsen`, `hiram_stokes`); aprons still curl at the lower edge when sitting. Seen from the front in idle, talk, hands_up, walk and run, not in Unreal.
