// Kinds of voices for people in the street. A recording of a line of theirs is vo_<hash>_<kind>.wav. The game chooses by the same rule: GetVoiceKind in
// BCNPCCharacter.cpp, and who may lend a voice to whom: FindKind in BCVoiceLines.cpp.
/** kind: [who it is for, how it sounds]. One library voice each. */
export const KINDS = {
  man: ['men of 30 to 57', 'about 40, plain, friendly'],
  young_man: ['men under 30', '20 to 25, quick, light'],
  old_man: ['men from 58', 'about 68, slow, a little hoarse'],
  farmer: ['farmers and moonshiners', 'about 50, dry, slow'],
  worker: ['workers', 'about 35, rough, tired'],
  woman: ['women of 30 to 57', 'about 40, warm, busy'],
  young_woman: ['women under 30', '20 to 25, clear, lively'],
  old_woman: ['women from 58', 'about 68, soft, firm'],
  country_woman: ['women from the country', 'about 45, shy, low'],
  preacher: ['preachers', 'about 50, carries across a street'],
  hobo: ['men without a home', 'about 45, quiet, ashamed'],
  policeman: ['police under 42', 'about 30, correct, nervous when it gets loud'],
  deputy: ['police from 42', 'about 50, low, calm'],
};
export function kindOf({ age = 40, female, trade }) {
  if (age < 14) return 'child';
  if (female) return age >= 58 ? 'old_woman' : trade === 'woman_country' ? 'country_woman' : age < 30 ? 'young_woman' : 'woman';
  if (['deputy', 'police', 'ranger', 'hamer'].includes(trade)) return age >= 42 ? 'deputy' : 'policeman';
  if (trade === 'preacher') return 'preacher';
  if (trade === 'hobo' || trade === 'drifter') return 'hobo';
  if (trade === 'farmer' || trade === 'moonshiner') return 'farmer';
  return age >= 58 ? 'old_man' : trade === 'worker' ? 'worker' : age < 30 ? 'young_man' : 'man';
}
