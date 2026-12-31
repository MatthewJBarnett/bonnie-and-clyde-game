// Sounds the browser prototype did not have. Same form as the books in lib: name: [variants, rate, (r, h) => samples, flags].
export function createExtra(base) {
  const TAU = Math.PI * 2, R = {};
  const make = (name, r, h) => h.norm(base[name][2](r, h), 1);
  const click = (h, r, f, a = 1, t = .01) => h.g(h.modal(.1, [[f * r.range(.95, 1.05), t, 1], [f * 1.53, t * .7, .8], [f * 2.41, t * .5, .6], [f * 3.9, t * .3, .4]]), a);
  const thunk = (h, r, f, a = 1, t = .02) => h.g(h.mix(h.ex(h.lp(h.wn(.3, r), f * 5), t * .8), h.ex(h.osc(.3, f), t * 1.4), .9), a);
  const seq = (h, d, list) => { const o = h.z(d); for (const [t, b, g] of list) h.mix(o, b, g ?? 1, t); return h.fade(o, 0, .02); };
  const hiss = (h, r, d, f, q, shape) => h.env(h.bp(h.wn(d, r), f, q), shape);
  // Slow movement that ends where it began, so loops do not jump
  const sway = (h, r, b, depth, speeds = [1, 2, 3]) => {
    const d = b.length / h.sr, p = speeds.map(k => [k, r() * TAU]);
    return h.g(b, t => { let v = 0; for (const [k, a] of p) v += Math.sin(a + TAU * k * t / d); return 1 - depth * (.5 - .5 * v / p.length); });
  };

  // ---- guns at 80 to 350 m: the ground has eaten the crack, the first echoes have joined the shot
  const mids = { revolver: [2600, .07, 1.05], colt45: [2200, .075, .95], shotgun: [1700, .13, .7], sawed_off: [1900, .14, .72], rifle: [3000, .11, .9], bar: [2500, .09, .8], thompson: [2000, .06, 1] };
  for (const [gun, [cut, len, pitch]] of Object.entries(mids)) {
    R['mid_' + gun] = [4, 0, (r, h) => {
      const near = make('gun_' + gun, r, h), o = h.pad(h.lp(near, cut, .6), 1.9);
      h.mix(o, h.ex(h.osc(.5, t => (48 + 60 * Math.exp(-t / .03)) * pitch), len, .003), .5);
      let t = .018;
      for (let i = 0; i < 26; i++) { t += r.range(.012, .075); if (t > 1.2) break; h.mix(o, h.ex(h.lp(h.wn(.22, r), cut * .75 * Math.exp(-t * 1.6)), .03 + t * .04, .002), .55 * Math.exp(-t * 3.6) * r.range(.4, 1.1), t); }
      return h.fade(o, 0, .4);
    }];
  }
  // The bow wave of a rifle bullet: short, dry, above the muzzle report
  R.bullet_crack = [4, 0, (r, h) => { const o = h.ex(h.hp(h.wn(.12, r), 1800), .0016, .00004); h.mix(o, h.ex(h.bp(h.wn(.12, r), 3800, .8), .006), .5); h.mix(o, h.ex(h.lp(h.wn(.12, r), 900), .012), .4, .002); return h.fade(o); }];
  R.tail_woods = [3, 0, (r, h) => { const d = 2.2, o = h.z(d); for (let i = 0; i < 90; i++) { const t = .015 + Math.pow(r(), 1.5) * 1.5; h.mix(o, h.ex(h.bp(h.wn(.06, r), r.range(500, 2600) * Math.exp(-t * .8), .7), .012, .001), .6 * Math.exp(-t * 3.2) * r.range(.3, 1), t); } h.mix(o, h.ex(h.lp(h.pn(d, r), 900), .35, .02), .35); return h.fade(o, .003, .4); }];
  R.tail_hall = [3, 0, (r, h) => { const o = h.ex(h.lp(h.wn(2.4, r), t => 700 + 3800 * Math.exp(-t / .4)), .42, .006); for (const t of [.021, .037, .052, .078, .11]) h.mix(o, h.ex(h.bp(h.wn(.05, r), 1800, .6), .008), .9 * Math.exp(-t * 6), t); return h.fade(o, 0, .3); }];
  R.tail_hills = [3, 0, (r, h) => { const d = 4.2, o = h.z(d); let t = .25; for (let i = 0; i < 11; i++) { const b = h.env(h.lp(h.wn(.6, r), 1100 * Math.exp(-t * .5)), [[0, 0], [.05, 1], [.6, 0]]); h.mix(o, b, .8 * Math.exp(-t * 1.05) * r.range(.5, 1.2), t); t += r.range(.16, .42); } h.mix(o, h.ex(h.lp(h.pn(d, r), 420), .9, .08), .45); return h.fade(o, .01, .8); }];

  // ---- cars
  const hornLoop = (freqs, len) => (r, h) => {
    // Whole cycles only: the loop is found by rounding every reed to a multiple of 1 / len
    const o = h.z(len);
    for (const f of freqs) { const k = Math.round(f * len) / len, s = h.osc(len * 2, k, 'pulse', .32); h.mix(o, s.slice(o.length, o.length * 2), .6); }
    const two = new Float32Array(o.length * 2); two.set(o); two.set(o, o.length);
    h.pk(two, 1300, 2, 9); h.pk(two, 2600, 2.5, 8); h.lp(two, 4600, .6); h.hp(two, 200);
    return two.slice(o.length);
  };
  R.horn_v8_loop = [1, 0, hornLoop([322, 405], 2), 'l'];
  R.horn_deep_loop = [1, 0, hornLoop([230, 291], 2), 'l'];
  R.horn_truck_loop = [1, 0, hornLoop([172, 216], 2), 'l'];
  R.horn_beep_loop = [1, 0, hornLoop([440, 443], 2), 'l'];
  R.tyre_brick = [1, 0, (r, h) => { const d = 3, b = h.g(h.bp(h.wn(d, r), 700, .5), .5); h.mix(b, h.lp(h.bn(d, r), 160), 1); for (let i = 0; i < 66; i++) h.mix(b, h.mix(thunk(h, r, r.range(80, 105), 1, .012), h.modal(.06, [[r.range(420, 620), .008, .5]]), 1), r.range(.35, .9), i * d / 66 * .985); return h.loop(b, .3); }, 'l'];
  R.tyre_wet = [1, 0, (r, h) => { const b = h.bp(h.wn(4, r), 4200, .45); h.mix(b, h.bp(h.wn(4, r), 1600, .7), .5); return h.loop(sway(h, r, b, .25), .6); }, 'l'];
  R.gravel_spray = [3, 0, (r, h) => h.fade(h.scatter(.9, 190, r, t => h.g(h.ex(h.bp(h.wn(.02, r), r.range(1500, 5500), 2), .003), (1 - t) * r.range(.2, 1)), h.z(1.1)), 0, .1)];
  // Nine turns, enough for a sick Model T: the game cuts them off when it catches
  R.hand_crank = [2, 0, (r, h) => { const o = h.z(3.4); for (let i = 0; i < 9; i++) { h.mix(o, hiss(h, r, .3, 700, 1, [[0, 0], [.15, .5], [.3, 0]]), 1, i * .36); h.mix(o, thunk(h, r, 95, .9, .04), 1, i * .36 + .22); h.mix(o, click(h, r, 1100, .5), 1, i * .36 + .25); } return h.fade(o); }];
  R.wipe_glass = [2, 0, (r, h) => { const b = h.bp(h.osc(.5, t => 700 + 260 * Math.sin(t * 19), 'saw'), 1900, 3); return h.env(b, [[0, 0], [.1, .6], [.4, .4], [.5, 0]]); }];
  R.engine_tick = [1, 0, (r, h) => { const o = h.z(6); let t = .1, gap = .16; while (t < 5.7) { h.mix(o, h.modal(.08, [[r.range(2600, 3600), .012, 1], [r.range(4600, 6200), .007, .5]]), r.range(.3, 1) * Math.exp(-t * .28), t); t += gap * r.range(.6, 1.6); gap *= 1.07; } return h.fade(o, 0, .2); }];

  // ---- feet
  const heelToe = (h, r, a, b) => { const o = h.z(.4); h.mix(o, a(), 1); h.mix(o, b(), r.range(.4, .6), r.range(.075, .11)); return h.fade(o, .0005, .04); };
  const low = (h, r, f, t) => h.ex(h.osc(.12, q => f * (1 + 1.2 * Math.exp(-q / .008))), t);
  R.step_hay = [5, 0, (r, h) => heelToe(h, r, () => { const o = h.scatter(.2, 260, r, t => h.g(h.ex(h.bp(h.wn(.012, r), r.range(2600, 7000), 1.6), .0018), (1 - t) * r.range(.2, .9))); return h.mix(o, low(h, r, 70, .018), .45); }, () => hiss(h, r, .16, 3600, .7, [[0, 0], [.04, .5], [.16, 0]]))];
  R.step_leaves = [5, 0, (r, h) => heelToe(h, r, () => { const o = h.scatter(.24, 150, r, t => h.g(h.ex(h.bp(h.wn(.02, r), r.range(1400, 5200), 1.8), .0035), (1 - t) * r.range(.2, 1))); return h.mix(o, low(h, r, 75, .02), .6); }, () => h.scatter(.14, 170, r, () => h.g(h.ex(h.bp(h.wn(.02, r), r.range(2000, 6000), 2), .003), .5)))];
  R.step_tile = [5, 0, (r, h) => heelToe(h, r, () => { const o = h.ex(h.bp(h.wn(.05, r), r.range(2600, 3500), .9), .004); h.mix(o, h.modal(.08, [[r.range(1300, 1700), .007, .8], [r.range(3000, 3900), .004, .5]]), 1); return h.mix(o, low(h, r, 115, .012), .8); }, () => h.ex(h.bp(h.wn(.05, r), 1900, .8), .006))];
  R.step_porch = [5, 0, (r, h) => heelToe(h, r, () => { const f = r.range(82, 118), o = h.modal(.35, [[f, .07, 1.4], [f * 2.05, .04, .7], [f * 3.4, .02, .4]]); h.mix(o, h.ex(h.bp(h.wn(.04, r), 1900, .8), .005), .5); return o; }, () => h.mix(h.ex(h.bp(h.wn(.05, r), 1500, .8), .006), hiss(h, r, .12, 1300, 5, [[0, 0], [.05, .1], [.12, 0]]), 1))];
  R.spur = [2, 0, (r, h) => h.modal(.18, [[r.range(4200, 5200), .02, 1], [r.range(6400, 7800), .013, .7]])];
  R.scuff = [4, 0, (r, h) => hiss(h, r, .22, r.range(900, 1700), .7, [[0, 0], [.06, 1], [.22, 0]])];

  // ---- hands, doors, rooms
  R.bag_drop = [3, 0, (r, h) => { const o = h.ex(h.lp(h.wn(.5, r), 520), .05, .004); h.mix(o, low(h, r, 52, .05), 1.1); h.mix(o, h.scatter(.25, 90, r, t => h.g(h.modal(.08, [[r.range(3000, 6500), .012, 1]]), .22 * (1 - t))), 1, .02); return h.fade(o); }];
  R.bag_grab = [3, 0, (r, h) => { const o = hiss(h, r, .35, 1300, .6, [[0, 0], [.08, 1], [.35, 0]]); h.mix(o, h.scatter(.2, 60, r, () => h.g(h.modal(.08, [[r.range(3000, 6000), .012, 1]]), .15)), 1, .05); return h.fade(o); }];
  R.handcuffs = [2, 0, (r, h) => seq(h, .9, [0, .035, .065, .09, .11, .5, .53, .555].map(t => [t, h.modal(.12, [[r.range(2400, 3000), .013, 1], [r.range(4400, 5600), .009, .8]]), r.range(.6, 1)]))];
  R.jail_door = [2, 0, (r, h) => { const o = h.z(3.2); let w = 0; const s = h.osc(1.5, t => { w += ((r() - .5) * .3 - w) * .02; return 95 + 25 * Math.sin(t * 3) + 60 * w; }, 'saw'); h.mix(o, h.env(h.bp(s, 800, 2.5), [[0, 0], [.2, .4], [1.3, .3], [1.5, 0]]), 1); h.mix(o, h.modal(1.5, [[96, .22, 1.4], [247, .3, .8], [611, .2, .6], [1190, .13, .5], [2230, .07, .3]]), 1.3, 1.45); h.mix(o, click(h, r, 900, 1.2, .03), 1, 1.9); return h.fade(h.rv(o, 1.4, .3, 2600), 0, .3); }];
  R.window_slide = [2, 0, (r, h) => { const o = hiss(h, r, .55, 1000, 1.5, [[0, 0], [.1, .7], [.45, .8], [.55, 0]]); h.g(o, t => .75 + .25 * Math.sin(t * 130)); return h.fade(h.mix(h.pad(o, .8), thunk(h, r, 160, 1), 1, .53)); }];
  R.drawer = [3, 0, (r, h) => seq(h, .6, [[0, hiss(h, r, .3, 1100, 1.1, [[0, 0], [.1, .6], [.3, .2]])], [.27, thunk(h, r, 170, .8)], [.29, h.scatter(.2, 50, r, t => click(h, r, r.range(1300, 3000), .2 * (1 - t), .006))]])];
  R.screen_door = [2, 0, (r, h) => { const o = h.z(1.6), s = h.osc(.7, t => 420 + 160 * Math.sin(t * 6), 'pulse', .07); h.mix(o, h.env(h.bp(s, 2100, 3), [[0, 0], [.2, .3], [.7, 0]]), 1); for (const [t, g] of [[.8, 1], [.93, .5], [1.02, .25]]) { h.mix(o, thunk(h, r, 130, g, .02), 1, t); h.mix(o, click(h, r, 1500, g * .5, .01), 1, t); } return h.fade(o); }];
  R.chair = [3, 0, (r, h) => { const o = h.z(.7); let w = 0; const s = h.osc(.35, t => { w += ((r() - .5) - w) * .05; return 160 + 90 * w + 60 * t; }, 'pulse', .1); h.mix(o, h.env(h.bp(s, 1000, 2), [[0, 0], [.08, .5], [.35, 0]])); h.mix(o, thunk(h, r, 140, .7), 1, .36); return h.fade(o); }];
  R.elevator = [1, 0, (r, h) => { const d = 4, o = h.g(h.lp(h.bn(d, r), 240), .7); for (const f of [60, 120, 180, 300]) h.mix(o, h.osc(d, f, 'tri'), .16); h.mix(o, h.bp(h.wn(d, r), 1500, 1), .06); return h.loop(o, .5); }, 'l'];
  R.film_projector = [1, 0, (r, h) => { const o = h.z(2); for (let i = 0; i < 48; i++) h.mix(o, h.mix(click(h, r, 1500, .5, .004), h.ex(h.bp(h.wn(.02, r), 3200, 1), .003), .7), i % 2 ? .7 : 1, i / 24); h.mix(o, h.lp(h.wn(2, r), 700), .05); return o; }, 'l'];
  R.drill = [1, 0, (r, h) => { const d = 3, o = h.z(d); for (const f of [128, 256, 390, 512, 1024]) h.mix(o, h.osc(d, f, 'saw'), 60 / f); h.lp(o, 3200); h.mix(o, h.bp(h.wn(d, r), 3600, 2), .5); return h.loop(sway(h, r, o, .3, [2, 5, 7]), .4); }, 'l'];
  R.till_open = [2, 0, (r, h) => h.fade(make('cash_register', r, h).slice(0, Math.round(1.1 * h.sr)), 0, .15)];
  R.telegraph = [2, 0, (r, h) => { const o = h.z(2.4); let t = .05; while (t < 2.2) { const dash = r() < .4 ? .17 : .06; h.mix(o, click(h, r, 2300, .9, .005), 1, t); h.mix(o, click(h, r, 1700, .7, .006), 1, t + dash); t += dash + (r() < .3 ? .2 : .07); } return h.fade(o); }];
  R.flag_flap = [3, 0, (r, h) => { const o = h.z(1.4); for (let i = 0; i < 5; i++) h.mix(o, hiss(h, r, .16, r.range(500, 900), .8, [[0, 0], [.02, 1], [.16, 0]]), r.range(.4, 1), i * r.range(.2, .28)); return h.fade(o); }];
  R.shutter_bang = [3, 0, (r, h) => { const o = h.z(1.2); for (const [t, g] of [[0, 1], [.19, .55], [.33, .3]]) h.mix(o, h.mix(thunk(h, r, 125, 1, .03), h.modal(.12, [[410, .02, .7], [890, .012, .4]]), 1), g, t); return h.fade(o); }];
  R.windmill = [3, 0, (r, h) => { let w = 0; const s = h.osc(1.7, t => { w += ((r() - .5) * .5 - w) * .02; return 520 + 180 * Math.sin(t * 3.7) + 260 * w; }, 'pulse', .06); return h.env(h.bp(s, 1500, 4), [[0, 0], [.3, .7], [.9, .3], [1.3, .8], [1.7, 0]]); }];
  R.hammer_far = [3, 0, (r, h) => { const o = h.z(2.6); for (let i = 0; i < 4; i++) h.mix(o, h.modal(.3, [[r.range(900, 1100), .03, 1], [2100, .018, .5], [240, .03, .6]]), r.range(.6, 1), i * r.range(.5, .58)); return h.fade(h.rv(h.lp(o, 2600), 1, .35, 1800), 0, .2); }];
  R.freight_couple = [3, 0, (r, h) => { const o = h.z(3.4); for (let i = 0; i < 7; i++) h.mix(o, h.mix(thunk(h, r, 74, 1, .05), h.modal(.7, [[230, .09, .8], [610, .07, .5], [1450, .04, .4]]), 1), .9 - i * .1, i * r.range(.16, .22)); return h.fade(h.rv(o, 1.8, .4, 1800), 0, .4); }];
  R.steam_far = [2, 0, (r, h) => h.rv(h.lp(make('steam', r, h), 1500), 1.6, .4, 1500)];
  R.whistle_far = [2, 0, (r, h) => h.fade(h.rv(h.lp(h.pad(make('train_whistle', r, h), 6.5), 1100), 2.8, .7, 1200), .02, .8)];
  R.dog_far = [3, 0, (r, h) => h.fade(h.rv(h.lp(h.pad(make('dog_bark', r, h), 2.6), 1300), 1.7, .5, 1300), 0, .3)];
  R.plane = [1, 0, (r, h) => { const d = 6, o = h.z(d); for (const [f, a] of [[78, 1], [156, .7], [234, .5], [312, .35], [97, .3]]) h.mix(o, h.osc(d, Math.round(f * d) / d, 'saw'), a * .3); h.lp(o, 1300); h.mix(o, h.bp(h.wn(d, r), 700, .6), .3); return h.loop(sway(h, r, o, .35), .8); }, 'l'];
  R.train_wheels = [1, 0, (r, h) => { const d = 2, hush = h.loop(h.mix(h.g(h.lp(h.bn(d + .5, r), 220), .7), h.bp(h.wn(d + .5, r), 1300, .7), .13), .5), o = h.z(d); h.mix(o, hush); for (const t of [0, .14, .72, .86, 1, 1.14, 1.72, 1.86]) for (const back of [0, d]) { const at = t - back + .02, hit = h.mix(h.modal(.25, [[180, .03, 1], [640, .02, .7], [1480, .014, .5], [2600, .008, .3]]), thunk(h, r, 62, .8, .03)); if (at >= 0) h.mix(o, hit, 1, at); else h.mix(o, hit.subarray(Math.min(hit.length, Math.round(-at * h.sr)))); } return o; }, 'l'];

  // ---- what falls, and the press camera
  // A curtain shutter, and a pan of flash powder: a soft thump of air, then the glitter that burns out.
  R.camera_press = [2, 0, (r, h) => { const o = h.z(1.2); h.mix(o, click(h, r, 1900, .7, .006), 1); h.mix(o, click(h, r, 2600, .5, .005), 1, .013); const puff = h.ex(h.lp(h.wn(.9, r), t => 260 + 2400 * Math.exp(-t / .03)), .075, .006); h.mix(o, puff, 1.5, .02); h.mix(o, h.ex(h.osc(.5, t => 58 + 70 * Math.exp(-t / .03)), .06, .004), .9, .02); h.mix(o, h.ex(h.bp(h.wn(.9, r), 5200, .6), .13, .01), .16, .03); h.mix(o, click(h, r, 1100, .3, .01), 1, .55); return h.fade(o, 0, .15); }];
  // Leather on the ground: a slap, the flap after it, and the coins inside.
  R.wallet_drop = [3, 0, (r, h) => { const o = h.z(.5); h.mix(o, h.ex(h.bp(h.wn(.1, r), r.range(700, 950), .7), .014), 1.1); h.mix(o, low(h, r, 105, .02), .8); h.mix(o, h.ex(h.bp(h.wn(.08, r), r.range(1100, 1500), .8), .009), .45, r.range(.06, .09)); for (let i = 0; i < 4; i++) h.mix(o, h.modal(.12, [[r.range(3600, 5600), .02, 1], [r.range(6200, 8000), .012, .6]]), r.range(.04, .11), r.range(.004, .1)); return h.fade(o, 0, .08); }];
  // Two pounds of steel with a wooden grip: a knock that rings for a moment, and two smaller ones.
  R.gun_drop = [3, 0, (r, h) => { const o = h.z(.7); let t = 0; for (const g of [1, .5, .22]) { const f = r.range(.93, 1.07); h.mix(o, h.modal(.2, [[1130 * f, .022, .8], [2210 * f, .03, .7], [3470 * f, .02, .5], [5240 * f, .012, .35]]), g, t); h.mix(o, thunk(h, r, 135, .8, .016), g, t); t += r.range(.1, .15) * (g + .3); } return h.fade(o, 0, .1); }];
  // The hollow floor under a body: the hips, then the shoulders and an arm.
  R.body_fall_wood = [3, 0, (r, h) => { const o = h.z(.9); let t = 0; for (const g of [1, .6, .25]) { const f = r.range(78, 96); h.mix(o, h.modal(.5, [[f, .08, 1.4], [f * 2.1, .045, .8], [f * 3.6, .022, .45]]), g, t); h.mix(o, h.ex(h.lp(h.wn(.2, r), 1100), .02), .7 * g, t); t += r.range(.09, .16); } h.mix(o, hiss(h, r, .35, 1400, .6, [[0, 0], [.05, .5], [.35, 0]]), .25); h.scatter(.3, 26, r, k => h.g(h.modal(.05, [[r.range(380, 760), .01, 1]]), .12 * (1 - k)), o); return h.fade(o, 0, .12); }];

  // ---- beds, one side of the stereo picture each
  const over = (h, r, d, name, gain = 1) => { const src = make(name, r, h), o = h.z(d); for (let i = 0; i < o.length; i++) o[i] = src[i % src.length] * gain; return o; };
  const sprinkle = (h, r, o, name, n, lo, hi, cut) => { const d = o.length / h.sr; for (let i = 0; i < n; i++) { let s = make(name, r, h); if (cut) s = h.lp(s, cut); h.mix(o, s, r.range(lo, hi), r() * Math.max(.1, d - 1.6 - s.length / h.sr)); } return o; };
  const bed = (d, fn) => [1, 0, (r, h) => h.loop(fn(r, h, d), 1.4), 'l'];
  R.amb_pines = bed(12, (r, h, d) => { const o = h.bp(h.wn(d, r), t => 1150 + 260 * Math.sin(TAU * t / 5.3), .55); h.mix(o, h.lp(h.pn(d, r), 380), .6); return sway(h, r, o, .75, [1, 2, 4]); });
  R.amb_prairie = bed(12, (r, h, d) => { const o = sway(h, r, h.bp(h.wn(d, r), 3300, .5), .8, [2, 3, 5]); h.g(o, .35); h.mix(o, sway(h, r, h.lp(h.pn(d, r), 330), .5), .9); return h.mix(o, sway(h, r, h.bp(h.pn(d, r), 640, 4), .8), .5); });
  R.amb_town = bed(14, (r, h, d) => { const o = h.g(h.lp(h.pn(d, r), 420), .35); sprinkle(h, r, o, 'hammer_far', 1, .05, .12); sprinkle(h, r, o, 'dog_far', 2, .05, .14); sprinkle(h, r, o, 'screen_door', 1, .04, .09, 1800); return h.mix(o, h.lp(over(h, r, d, 'amb_crowd'), 900), .12); });
  R.amb_city_night = bed(14, (r, h, d) => { const o = h.lp(over(h, r, d, 'amb_city', .5), 1400); h.mix(o, h.lp(h.pn(d, r), 210), .5); for (const f of [119.8, 239.7, 359.2]) h.mix(o, h.osc(d, f), .012); return sprinkle(h, r, o, 'dog_far', 1, .05, .1); });
  R.amb_market = bed(12, (r, h, d) => { const o = over(h, r, d, 'amb_crowd', .7); sprinkle(h, r, o, 'crate_break', 2, .03, .07, 1500); sprinkle(h, r, o, 'shout_m', 5, .12, .25, 2200); return sprinkle(h, r, o, 'hoof', 9, .08, .2); });
  R.amb_rail = bed(14, (r, h, d) => { const o = h.g(h.lp(h.bn(d, r), 260), .5); h.mix(o, h.bp(h.wn(d, r), 1900, .5), .05); sprinkle(h, r, o, 'freight_couple', 2, .12, .3); return sprinkle(h, r, o, 'steam_far', 2, .1, .22); });
  R.amb_cafe = bed(12, (r, h, d) => { const o = over(h, r, d, 'amb_crowd', .5); sprinkle(h, r, o, 'glass_clink', 9, .05, .16); return h.mix(o, h.bp(h.wn(d, r), 4200, 1), .012); });
  R.amb_office = bed(12, (r, h, d) => { const o = h.g(h.lp(h.pn(d, r), 300), .12); let t = .2; while (t < d - 1.5) { const n = r.int?.(4, 12) ?? 4 + Math.floor(r() * 9); for (let i = 0; i < n && t < d - 1.4; i++) { h.mix(o, h.lp(make('typewriter', r, h), 4200), r.range(.12, .3), t); t += r.range(.09, .21); } t += r.range(.3, 1.4); } return h.rv(o, .5, .25, 3000); });
  R.amb_bank = bed(12, (r, h, d) => { const o = h.g(h.lp(h.pn(d, r), 260), .1); h.mix(o, h.lp(over(h, r, d, 'amb_crowd'), 1100), .16); sprinkle(h, r, o, 'paper', 4, .05, .12); sprinkle(h, r, o, 'coins', 2, .04, .09); for (let i = 0; i < d; i++) h.mix(o, make('clock_tick', r, h), .05, i); return h.rv(o, 1.7, .5, 3200); });
  R.amb_church = bed(12, (r, h, d) => { const o = h.g(h.lp(h.pn(d, r), 240), .16); sprinkle(h, r, o, 'chair', 3, .04, .1); return h.rv(o, 2.6, .8, 2600); });
  R.amb_jail = bed(12, (r, h, d) => { const o = h.g(h.lp(h.bn(d, r), 200), .3); for (let i = 0; i < 5; i++) { const f = r.range(900, 1700); h.mix(o, h.ex(h.osc(.1, q => f * (1 + q * 3)), .025), r.range(.1, .25), r() * (d - 2)); } sprinkle(h, r, o, 'shout_m', 1, .06, .1, 900); return h.rv(o, 1.9, .6, 2000); });
  R.amb_house = bed(12, (r, h, d) => { const o = h.g(h.lp(h.pn(d, r), 320), .14); sprinkle(h, r, o, 'chair', 1, .04, .07, 1500); for (let i = 0; i < d; i++) h.mix(o, make('clock_tick', r, h), i % 2 ? .09 : .12, i); return o; });
  R.amb_forge = bed(10, (r, h, d) => { const o = h.g(h.lp(h.bn(d, r), 300), .8); h.mix(o, h.bp(h.wn(d, r), 800, .5), .2); for (let i = 0; i < 18; i++) h.mix(o, h.modal(.5, [[r.range(500, 700), .06, .7], [1700, .04, .4]]), r.range(.1, .3), i * d / 18); return h.rv(o, 1.2, .3, 2600); });
  R.amb_swamp = bed(13, (r, h, d) => { const o = over(h, r, d, 'amb_frogs', .7); h.mix(o, over(h, r, d, 'amb_crickets'), .3); for (let i = 0; i < 6; i++) { const f = r.range(260, 620); h.mix(o, h.ex(h.osc(.14, q => f * (1 + q * 5)), .03), r.range(.1, .3), r() * (d - 2)); } return o; });
  R.amb_dance = bed(12, (r, h, d) => { const o = over(h, r, d, 'amb_saloon', .8); for (let i = 0; i < 40; i++) h.mix(o, h.lp(make('step_porch', r, h), 900), r.range(.08, .2), r() * (d - 2)); return o; });
  R.amb_ground_blizzard = bed(12, (r, h, d) => { const o = over(h, r, d, 'amb_dust', .9); h.mix(o, sway(h, r, h.hp(h.wn(d, r), 5200), .8, [3, 5, 7]), .16); return h.mix(o, sway(h, r, h.lp(h.bn(d, r), 110), .5), 1.2); });
  R.amb_under_water = bed(9, (r, h, d) => { const o = h.lp(h.bn(d, r), 220); for (let i = 0; i < 50; i++) { const f = r.range(180, 700); h.mix(o, h.ex(h.osc(.1, q => f * (1 + q * 6)), .02), r.range(.05, .25), r() * (d - .2)); } return o; });
  return R;
}
