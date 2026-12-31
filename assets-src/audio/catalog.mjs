// How each sound is played in the game. The first rule gives the family, later matching rules refine it.
// v volume, r metres at full level, m metres to silence, p pitch spread, pr priority 0 to 10, lim at once, cd seconds between two,
// b bus, delay = arrives at the speed of sound, duck = how much it pushes the rest of the mix down
const BASE = { v: .5, r: 4, m: 90, p: .04, pr: 3, b: 'effects', lim: 6, cd: .012, delay: 0, duck: 0 };
const RULES = [
  [/^gun_(rifle|bar)$/, { v: 1.15, r: 16, m: 900, p: .03, pr: 10, lim: 8, cd: .02, delay: 1, duck: .35 }], [/^gun_(shotgun|sawed_off)$/, { v: 1.2, r: 16, m: 900, p: .03, pr: 10, lim: 8, cd: .02, delay: 1, duck: .38 }],
  [/^gun_(revolver|colt45|thompson)$/, { v: .95, r: 13, m: 900, p: .035, pr: 10, lim: 8, cd: .02, delay: 1, duck: .28 }], [/^mid_/, { v: 1, r: 60, m: 900, p: .05, pr: 8, lim: 6, cd: .03, delay: 1 }],
  [/^far_/, { v: .8, r: 60, m: 2600, p: .08, pr: 6, lim: 5, cd: .05, delay: 1 }], [/^tail_/, { v: .32, r: 18, m: 350, p: .06, pr: 5, lim: 5, cd: .04, delay: 1 }], [/^bullet_crack/, { v: .7, r: 4, m: 60, p: .08, pr: 8, lim: 4, cd: .03 }],
  [/^gun_(dry|cock)/, { v: .4, r: 2.5, m: 25, pr: 5 }], [/^(reload|pump|bolt|weapon_draw)/, { v: .4, r: 2.5, m: 30, pr: 5 }], [/^shell_casing/, { v: .16, r: 2, m: 25, pr: 1, p: .1, lim: 4 }],
  [/^ricochet/, { v: .34, r: 7, m: 130, p: .15, pr: 5, lim: 4, cd: .05 }], [/^bullet_whiz/, { v: .6, r: 4, m: 60, p: .12, pr: 7, lim: 3, cd: .05 }], [/^impact_/, { v: .42, r: 4, m: 60, p: .1, pr: 4, lim: 8 }], [/^(glass_break|bottle_break|crate_break)/, { v: .6, r: 7, m: 130, p: .08, pr: 6, lim: 4 }],
  [/^explosion_far/, { v: .95, r: 100, m: 2600, pr: 8, delay: 1, lim: 3 }], [/^explosion/, { v: 1.6, r: 26, m: 900, pr: 10, lim: 3, delay: 1, duck: .75 }], [/^debris/, { v: .4, r: 7, m: 130 }], [/^fire_whoosh/, { v: .8, r: 7, m: 130, pr: 6 }], [/^fuse/, { v: .35, r: 2.5, m: 25 }], [/^gas_hiss/, { v: .4, r: 4, m: 60 }],
  [/^step_/, { v: .2, r: 2.2, m: 25, p: .08, pr: 2, lim: 12 }], [/^(spur|scuff)/, { v: .1, r: 2, m: 25, pr: 1 }], [/^land/, { v: .4, r: 3, m: 60 }], [/^splash/, { v: .6, r: 7, m: 130 }], [/^(cloth|whoosh)/, { v: .2, r: 2.5, m: 25, pr: 2 }], [/^(punch|bat_hit|stab|body_fall)/, { v: .55, r: 3.5, m: 60, pr: 5 }],
  [/^crash_heavy/, { v: 1.2, r: 14, m: 350, pr: 9, lim: 3, cd: .12, duck: .4 }], [/^crash_medium/, { v: .9, r: 12, m: 350, pr: 8, lim: 4, cd: .1 }], [/^crash_light/, { v: .55, r: 7, m: 130, pr: 5, lim: 4, cd: .08 }], [/^scrape/, { v: .4, r: 5, m: 130, pr: 6 }], [/^(tyre_pop|backfire)/, { v: .9, r: 12, m: 350, pr: 7, delay: 1 }], [/^gravel_spray/, { v: .3, r: 4, m: 60 }],
  // Doors of cars and tyres sliding on dirt lay 5 to 8 dB under a voice; rolling is what one hears of a car when the foot is off.
  [/^(door_|car_|no_start|hand_crank)/, { v: .5, r: 4, m: 60, pr: 5 }], [/^door_(open|close)$/, { v: .9 }], [/^horn_/, { v: .62, r: 12, m: 350, p: .012, pr: 6, lim: 4, cd: .08 }], [/^skid_/, { v: .42, r: 7, m: 130, pr: 6 }], [/^skid_dirt/, { v: .8 }], [/^tyre_/, { v: .5, r: 5, m: 60, pr: 4 }], [/^tyre_pop/, { v: .9, r: 12, m: 350, pr: 7 }], [/^wind_rush/, { v: .3 }], [/^(flat_flap|rattle|engine_hiss|engine_tick)/, { v: .35, r: 4, m: 60 }],
  [/^eng_/, { v: .5, r: 7, m: 350, p: 0, pr: 8 }], [/^siren/, { v: .62, r: 18, m: 900, p: .02, pr: 8, lim: 4 }], [/^police_bell/, { v: .4, r: 12, m: 350, pr: 7 }], [/^police_whistle/, { v: .45, r: 7, m: 350, pr: 7 }],
  [/^(train_|steam$|crossing)/, { v: .8, r: 18, m: 350, p: .01, pr: 7 }], [/^train_whistle/, { v: 1, r: 50, m: 2600, p: .03, pr: 9, delay: 1, lim: 2, cd: 2 }], [/^freight_couple/, { v: .5, r: 18, m: 900 }], [/^plane/, { v: .7, r: 40, m: 2600, pr: 7, p: 0 }],
  [/^church_bell/, { v: .55, r: 50, m: 2600, p: 0, pr: 6, lim: 13, cd: 0, delay: 1 }], [/^(telephone|alarm_bell)/, { v: .4, r: 5, m: 130, p: 0, pr: 6 }], [/^alarm_bell/, { v: .6, r: 12, m: 350, pr: 7 }], [/^(cash_register|till_open|coins|money|bag_|shop_bell|safe_|lock|camera|paper|pickup|typewriter|phone_|wire|handcuffs|drawer|telegraph|gavel|stamp|drill)/, { v: .42, r: 3, m: 60, pr: 5 }], [/^(safe_open|jail_door)/, { v: .7, r: 5, m: 130 }],
  [/^(wood_door|window_slide|screen_door|chair)/, { v: .45, r: 4, m: 60, pr: 4 }], [/^door_kick/, { v: .9, r: 7, m: 130 }], [/^clock/, { v: .16, r: 2, m: 25, pr: 1 }], [/^(elevator|film_projector)/, { v: .3, r: 4, m: 60 }],
  [/^(hurt|effort|gasp|laugh)_/, { v: .4, r: 4, m: 60, pr: 6, b: 'voice', lim: 4, cd: .06 }], [/^(die|scream|shout)_/, { v: .52, r: 7, m: 130, pr: 7, b: 'voice', lim: 5, cd: .06 }], [/^syl_/, { v: .3, r: 4, m: 60, p: 0, pr: 3, b: 'voice', lim: 16, cd: 0 }], [/^vo_/, { v: .8, r: 4, m: 60, p: 0, pr: 8, b: 'voice', lim: 1, cd: 0 }], [/^whistle_call/, { v: .4, r: 7, m: 350 }],
  [/^(dog_bark|crow|rooster|cow|horse$|horse_snort|pig|duck|chicken|cat$)/, { v: .5, r: 8, m: 350, p: .07 }], [/^coyote/, { v: .5, r: 40, m: 2600 }], [/^owl/, { v: .35, r: 18, m: 350 }], [/^(hoof|gallop)/, { v: .35, r: 5, m: 130, p: .06 }], [/^rattlesnake/, { v: .35, r: 3, m: 25, pr: 6 }],
  [/^(dog_far|hammer_far|steam_far|whistle_far|windmill|shutter_bang|flag_flap)/, { v: .3, b: 'ambience', r: 18, m: 900, p: .06 }],
  [/^amb_/, { v: .5, b: 'ambience', r: 12, m: 130, p: 0, pr: 7 }], [/^applause/, { v: .4, b: 'ambience', r: 12, m: 130 }], [/^thunder/, { v: 1.3, b: 'ambience', r: 400, m: 9000, pr: 9 }], [/^thunder_far/, { v: .8, pr: 7 }], [/^tornado/, { v: 1.2, b: 'ambience', r: 60, m: 900, pr: 9 }],
  [/^ui_/, { v: .32, b: 'interface', p: .02, pr: 9, cd: .03, m: 0 }], [/^ui_hover/, { v: .12 }], [/^ui_star/, { v: .5 }], [/^(radio_|record_)/, { v: .16, r: 3, m: 25, b: 'radio' }], [/^say_/, { v: .8, r: 3, m: 25, p: 0, b: 'radio', pr: 7 }],
  [/^heartbeat/, { v: .55, p: 0, m: 0, pr: 8 }], [/^breath$/, { v: .3, r: 3, m: 25 }], [/^focus_/, { v: .5, m: 0, pr: 9 }], [/^tinnitus/, { v: .12, p: 0, m: 0, pr: 9 }], [/^mus_/, { v: .7, p: 0, pr: 10, b: 'music', m: 0, cd: 0 }], [/^sting_/, { v: .75, p: 0, pr: 10, b: 'music', m: 0, cd: .5 }],
  [/^wallet_drop/, { v: .32, r: 3, m: 60, p: .07, pr: 5, lim: 4 }], [/^gun_drop/, { v: .42, r: 3, m: 60, p: .07, pr: 5, lim: 4 }], [/^camera_press/, { v: .55, r: 4, m: 60, pr: 6, lim: 2 }],
];
/** Falloff shapes, metres. A sound uses the one whose range is nearest to its own; m 0 is not placed in the world at all. */
export const SHAPES = [
  { id: 'tiny', near: 2.5, far: 25 }, { id: 'small', near: 4, far: 60 }, { id: 'medium', near: 7, far: 130 }, { id: 'large', near: 13, far: 350 }, { id: 'huge', near: 20, far: 900 }, { id: 'vast', near: 60, far: 2600 }, { id: 'sky', near: 400, far: 9000 },
];
export function playback(name) {
  const o = { ...BASE }; for (const [re, add] of RULES) if (re.test(name)) Object.assign(o, add);
  let shape = 'none'; if (o.m) shape = SHAPES.reduce((a, b) => Math.abs(Math.log(b.far / o.m)) < Math.abs(Math.log(a.far / o.m)) ? b : a).id;
  return { bus: o.b, shape, volume: o.v, pitch: o.p, priority: o.pr, limit: o.lim, gap: o.cd, delayed: !!o.delay, duck: o.duck };
}
