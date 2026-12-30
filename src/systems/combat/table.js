// Every weapon in the game. Damage is per bullet (or pellet) against a 100-health person's torso.
// spread: degrees, half angle of the cone when standing and aiming (player.aim.spread multiplies it). pen: centimetres of pine the round goes through.
// falloff: [full damage until, half damage at] metres. kick: camera [up, sideways]. rate: seconds between shots.
const gun = o => ({ kind: 'gun', pellets: 1, spread: .8, bloom: .35, bloomMax: 3, falloff: [25, 90], range: 160, pen: 8, kick: [.02, .008], auto: false, hands: 2, loud: 1, noise: 220, speed: 320, shell: 'pistol', head: 3, limb: .55, ads: 1, push: 1, cost: 20, ...o });
export const weapons = {
  fists: { name: 'Fists', kind: 'melee', damage: 11, reach: 1.25, arc: .75, rate: .46, wind: .16, nonLethal: true, push: 1.5, stagger: .35, price: 0 },
  knife: { name: 'Bowie knife', kind: 'melee', damage: 34, reach: 1.35, arc: .6, rate: .52, wind: .15, push: .6, stagger: .45, hands: 1, price: 3 },
  bat: { name: 'Ash bat', kind: 'melee', damage: 30, reach: 1.7, arc: 1.05, rate: .78, wind: .27, nonLethal: true, push: 3.6, stagger: .85, hands: 2, price: 2 },
  revolver: gun({ name: '.38 revolver', damage: 36, rate: .36, mag: 6, ammo: '38', reload: 2.9, each: .36, reloadStyle: 'rounds', spread: .7, bloom: .8, falloff: [22, 75], range: 140, pen: 8, kick: [.03, .008], hands: 1, shell: null, price: 18, ammoPrice: .05, maxAmmo: 120, ai: { burst: [1, 3], pause: [.7, 1.5], range: 45 } }),
  colt45: gun({ name: 'Colt .45 automatic', damage: 40, rate: .19, mag: 7, ammo: '45', reload: 1.65, reloadStyle: 'mag', spread: .85, bloom: .95, falloff: [20, 70], range: 130, pen: 7, kick: [.036, .012], hands: 1, price: 32, ammoPrice: .06, maxAmmo: 140, ai: { burst: [2, 4], pause: [.7, 1.5], range: 45 } }),
  sawed_off: gun({ name: 'Sawed-off shotgun', damage: 13, pellets: 11, rate: .32, mag: 2, ammo: 'shell', reload: 1.9, reloadStyle: 'break', spread: 4.6, bloom: 1, falloff: [6, 17], range: 45, pen: 3, kick: [.075, .02], hands: 1, shell: null, push: 3.2, price: 22, ammoPrice: .08, maxAmmo: 60, noise: 260, ai: { burst: [1, 2], pause: [1, 1.8], range: 14 } }),
  shotgun: gun({ name: 'Pump shotgun', damage: 14, pellets: 9, rate: .82, mag: 5, ammo: 'shell', reload: 3.1, each: .54, reloadStyle: 'shells', cycle: 'pump', spread: 2.5, bloom: .8, falloff: [12, 34], range: 70, pen: 4, kick: [.062, .014], shell: 'shot', push: 2.8, price: 45, ammoPrice: .08, maxAmmo: 60, noise: 280, ai: { burst: [1, 2], pause: [1, 1.7], range: 26 } }),
  rifle: gun({ name: 'Springfield rifle', damage: 88, rate: 1.15, mag: 5, ammo: '3006', reload: 2.3, reloadStyle: 'clip', cycle: 'bolt', spread: .1, bloom: 1.6, bloomMax: 2.2, falloff: [140, 420], range: 500, pen: 62, kick: [.055, .012], shell: 'rifle', ads: 1.25, speed: 800, push: 2, price: 60, ammoPrice: .1, maxAmmo: 80, noise: 420, ai: { burst: [1, 1], pause: [1.3, 2.4], range: 120 } }),
  bar: gun({ name: 'Browning automatic rifle', damage: 46, rate: .115, mag: 20, ammo: '3006', reload: 2.4, reloadStyle: 'mag', auto: true, spread: .42, bloom: .34, bloomMax: 2.7, falloff: [90, 300], range: 450, pen: 52, kick: [.024, .012], shell: 'rifle', speed: 780, push: 1.3, price: 300, ammoPrice: .1, maxAmmo: 240, noise: 420, ai: { burst: [3, 6], pause: [.9, 1.8], range: 90 } }),
  thompson: gun({ name: 'Thompson sub-machine gun', damage: 21, rate: .08, mag: 50, ammo: '45', reload: 2.9, reloadStyle: 'drum', auto: true, spread: .95, bloom: .24, bloomMax: 3.4, falloff: [22, 75], range: 160, pen: 8, kick: [.0125, .01], price: 200, ammoPrice: .06, maxAmmo: 400, noise: 260, ai: { burst: [4, 9], pause: [.8, 1.6], range: 48 } }),
  dynamite: { name: 'Dynamite', kind: 'thrown', fuse: 4.2, radius: 8.5, damage: 260, throwSpeed: 15, bounce: .26, stack: true, price: 1.5, maxAmmo: 12, noise: 420 },
  molotov: { name: 'Bottle of petrol', kind: 'thrown', fuse: 0, impact: true, radius: 3.4, damage: 16, burn: 15, throwSpeed: 16, stack: true, price: .5, maxAmmo: 12, noise: 40 },
  tear_gas: { name: 'Tear gas bomb', kind: 'thrown', fuse: 1.7, radius: 6.5, damage: 0, burn: 17, throwSpeed: 16, bounce: .34, stack: true, price: 4, maxAmmo: 8, noise: 25 },
};
for (const k in weapons) weapons[k].id = k;
// Order used by next/previous and by the weapon wheel.
export const ORDER = ['fists', 'knife', 'bat', 'revolver', 'colt45', 'sawed_off', 'shotgun', 'rifle', 'bar', 'thompson', 'dynamite', 'molotov', 'tear_gas'];
export const ONE_HAND = new Set(['revolver', 'colt45', 'sawed_off', 'thompson']); // usable by a driver
const ALIAS = { gun: 'revolver', pistol: 'revolver', colt: 'colt45', '45': 'colt45', sawedoff: 'sawed_off', winchester: 'rifle', lever_rifle: 'rifle', springfield: 'rifle', tommy: 'thompson', tommygun: 'thompson', smg: 'thompson', brownie: 'bar', gas: 'tear_gas', teargas: 'tear_gas', grenade: 'dynamite', none: 'fists', unarmed: 'fists' };
export const idOf = w => { if (w && typeof w === 'object') w = w.id; if (!w) return 'fists'; w = String(w); return weapons[w] ? w : ALIAS[w.toLowerCase()] || null; };
// Resistance to bullets, per centimetre of thickness relative to pine; thin = assumed thickness (cm) when the far side cannot be found.
export const SOLID = { wood: [1, 4], wood_white: [1, 4], wood_dark: [1.2, 4], wood_plank: [1, 3], bark: [1.3, 30], hay: [.12, 60], crop: [.02, 10], foliage: [.02, 10], cloth: [.1, 1], paper: [.1, 1], leather: [.5, 1], plaster: [.7, 5], glass: [.3, 1], glass_lit: [.3, 1], roof_shingle: [1, 4], roof_tar: [1, 6], metal_corrugated: [14, .25], metal: [16, .4], metal_rust: [14, .35], chrome: [16, .3], rubber: [1.5, 6] };
// Extra upgrades a shop or a mission may fit. Kept in state.flags.combat.mods.
export const MODS = {
  bar_cutdown: { weapon: 'bar', name: 'Cut-down BAR', text: 'Barrel and stock shortened, three magazines welded into one', set: { mag: 56, spread: .62, reload: 2.9, kick: [.03, .017], carHands: true } },
  thompson_stick: { weapon: 'thompson', name: 'Stick magazine', text: 'Twenty rounds, but quick to change', set: { mag: 20, reload: 1.5, spread: .85 } },
  rifle_scope: { weapon: 'rifle', name: 'Telescopic sight', text: 'A Warner and Swasey glass', set: { ads: 2, spread: .05 } },
  shotgun_choke: { weapon: 'shotgun', name: 'Full choke', text: 'Tighter pattern at range', set: { spread: 1.6, falloff: [16, 44] } },
};
