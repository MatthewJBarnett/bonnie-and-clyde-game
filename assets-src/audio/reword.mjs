// Recorded lines of the story which sound British, in the words an American would use. The text in the game may only change together with its recording, because the file
// name comes from the text and a scene with one missing line is murmured. So: node assets-src/audio/reword.mjs shows old and new with the file to record;
// with `apply` the text changes for those whose new recording lies in recordings/. After that: export-data.mjs, story-lines.mjs, voices.mjs, voices-check.mjs.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url'; import { lineId } from './line-id.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), MISSIONS = path.join(here, '../../src/content/missions');
/** [who, now, then] */
export const REWORD = [
  ['emma', "Don't turn round, Bonnie. There are fourteen policemen around our house. They think Clyde will come to see you today.", "Don't turn around, Bonnie. There are fourteen policemen around our house. They think Clyde will come to see you today."],
  ['clyde', "No, you won't! Nobody else gets shot tonight! I'll drive round his wagon.", "No, you won't! Nobody else gets shot tonight! I'll drive around his wagon."],
  ['bonnie', "You've been driving there at night, Clyde. You go down that road, and before you reach the gate you always turn round. Why?", "You've been driving out there at night, Clyde. You go down that road, and you always turn around before you get to the gate. Why?"],
  ['clyde', "There's a baby's rattle under the seat, with a ribbon round it. It was a Christmas present.", "There's a baby's rattle under the seat, with a ribbon around it. It was a Christmas present."],
  ['clyde', "I want to ask Nell if there's any news of Raymond. Bonnie, drive round the block with W.D., and pick me up here in five minutes.", "I want to ask Nell if there's any news of Raymond. Bonnie, drive around the block with W.D., and pick me up here in five minutes."],
  ['wd_jones', 'Clyde told us to keep driving round the block!', 'Clyde told us to keep driving around the block!'],
  ['clyde', 'One of the policemen came round the house towards me. I thought he had a gun in his hand, and I shot him. It was only his hat.', 'One of the policemen came around the house toward me. I thought he had a gun in his hand, and I shot him. It was only his hat.'],
  ['slim', "Don't turn round, miss. He's a policeman. He asked me about you, and about your car.", "Don't turn around, miss. He's a policeman. He asked me about you, and about your car."],
  ['clyde', "I know, W.D. Put a bandage round it, so that Blanche doesn't have to see it.", "I know, W.D. Put a bandage around it, so Blanche doesn't have to see it."],
  ['farm_dog_man', "They're in the woods now, all round your camp. If you've got friends in there, get them out.", "They're in the woods now, all around your camp. If you've got friends in there, get them out."],
  ['clyde', "W.D., wake up, and be very quiet. There are about a hundred policemen all round us, and they're waiting until it gets light.", "W.D., wake up, and be very quiet. There are about a hundred policemen all around us, and they're waiting until it gets light."],
  ['bonnie', 'Then turn round!', 'Then turn around!'],
  ['bonnie', 'Please turn round, Mama. Go home, quickly.', 'Please turn around, Mama. Go home, quickly.'],
  ['clyde', "There's a police car. I'll drive round the block, and then we'll pick Henry up.", "There's a police car. I'll drive around the block, and then we'll pick Henry up."],
  ['Newspaper, page nine', "Mrs. Ava Methvin told the court that she had gone to Bonnie and Clyde's house on Monday night, but had turned round at the gate.", "Mrs. Ava Methvin told the court that she had gone to Bonnie and Clyde's house on Monday night, but had turned around at the gate."],
  ['clyde', "Don't turn round, Bonnie.", "Don't turn around, Bonnie."],
];
if (process.argv[1] && import.meta.url === new URL('file://' + path.resolve(process.argv[1])).href) {
  const apply = process.argv[2] === 'apply', files = fs.readdirSync(MISSIONS).filter(f => /^story_\d.*\.js$/.test(f)), src = new Map(files.map(f => [f, fs.readFileSync(path.join(MISSIONS, f), 'utf8')])); let done = 0;
  for (const [who, now, then] of REWORD) {
    const file = lineId(then) + '.wav', there = fs.existsSync(path.join(here, 'recordings', file)), old = [...src].filter(([, s]) => s.includes(now)).map(([f]) => f);
    console.log(`${file}  ${who}: ${then}${old.length ? there ? '  (recorded, not applied)' : '' : '  (in the game)'}`);
    if (!old.length && ![...src.values()].some(s => s.includes(then))) { console.log('  not found in the story: ' + now); process.exitCode = 1; }
    if (apply && there) for (const f of old) { src.set(f, src.get(f).replaceAll(now, then)); done++; }
  }
  if (apply) { for (const [f, s] of src) fs.writeFileSync(path.join(MISSIONS, f), s); console.log(done, 'changed'); }
}
