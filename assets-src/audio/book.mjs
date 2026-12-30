// The recipe book: every mono sound by name. A recipe is [variants, unused, (r, h) => samples, flags]; flag l means loop.
// Everything is rendered at 48 kHz, whatever rate the browser prototype used for it.
import { createKit } from './lib/dsp.js';
import { createGunSfx } from './lib/synth-guns.js';
import { createWorldSfx } from './lib/synth-world.js';
import { createEngineSfx } from './lib/synth-engine.js';
import { createInstruments } from './lib/synth-instruments.js';
import { createExtra } from './extra.mjs';

export const SR = 48000;
export const kit = createKit();
export const h = kit.bind(SR);
export const recipes = {};
export let zones = {};
export let engineTypes = {};
for (const factory of [createGunSfx, createWorldSfx, createEngineSfx, createInstruments, createExtra]) {
  const book = factory(recipes);
  if (book.__zones) zones = book.__zones;
  if (book.__engines) engineTypes = book.__engines;
  delete book.__zones;
  delete book.__engines;
  Object.assign(recipes, book);
}

export const isLoop = name => !!recipes[name]?.[3]?.includes('l');

/** Raw samples of one variant, peak 1. The same name and variant always give the same sound. */
export function raw(name, variant = 0) {
  const recipe = recipes[name];
  if (!recipe) throw new Error('no recipe called ' + name);
  return h.norm(recipe[2](kit.rng(name + '#' + variant), h), 1);
}
