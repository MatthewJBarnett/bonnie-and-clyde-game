// The rule of the doors (docs/unreal/PLAYTEST.md, point 26), for every house of Grapevine: node tools/doors-check.mjs
// A house that can be entered has a door that opens, or a reason why not (hours, boards). One without rooms has only a door that is locked: the game lets people knock there.
// The prompt is the same for all: Open (docs/unreal/ui.md, "Buttons at things"). What a house is stands on its sign.
import { readFileSync } from 'node:fs';

const game = new URL('../unreal/BonnieClyde/', import.meta.url);
const houses = JSON.parse(readFileSync(new URL('Content/Data/buildings.json', game)));
const places = new Map(JSON.parse(readFileSync(new URL('Content/Data/locations.json', game))).map(p => [p.id, p.name]));
const errors = [];

let entered = 0, walls = 0, boarded = 0;
for (const house of houses) {
	const inTown = house.town === 'grapevine';
	const say = text => errors.push(`${house.id}: ${text}`);
	const outside = (house.doors ?? []).filter(d => d.a === 'out' || d.b === 'out');
	if (!house.enter) {
		if (inTown) walls++;
		if (outside.some(d => !d.lock)) say('has no rooms, but a door that is not locked');
		continue;
	}
	// Outside of Grapevine only what would mislead everywhere is looked at.
	if (!inTown) continue;
	entered++;
	const main = outside.find(d => d.main);
	if (!main) { say('can be entered, but has no main door that leads outdoors'); continue; }
	if (house.boarded) {
		boarded++;
		if (outside.some(d => !d.lock)) say('has boards at the windows, but a door that opens');
		continue;
	}
	if (main.lock) say('the main door is always locked, and nothing says why');
	const [open, close] = house.hours ?? [];
	if (house.hours && (open === close || !(open >= 0 && open < 24))) say(`no sense in the hours ${house.hours}`);
	if (house.use !== 'home' && !house.boarded && !house.hours && !['jail', 'police', 'church'].includes(house.use)) say('a business without hours');
	if (house.name === house.id && !places.get(house.loc)) say('has an id for a name');
}
for (const e of errors) console.log(e);
console.log(`Grapevine: ${entered} houses one can enter (${boarded} of them boarded up and locked), ${walls} one cannot. ${errors.length} against the rule`);
process.exit(errors.length ? 1 : 0);
