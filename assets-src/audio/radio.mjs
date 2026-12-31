// What is on the air. Fictional stations, products and people; the events are ours, the weather and prices are of the time.
export const VOICES = {
  news: { f0: 122, rate: 1.12, swing: 1.1 }, farm: { f0: 98, rate: .95, scale: .96, swing: .8 }, border: { f0: 132, rate: 1.18, swing: 1.6, rasp: .015 },
  preacher: { f0: 108, rate: .9, swing: 1.7, rasp: .03, scale: .97 }, kitchen: { f0: 205, rate: 1.05, scale: 1.16, swing: 1.2, breath: .05 }, police: { f0: 112, rate: 1.22, swing: .5 }, drama: { f0: 92, rate: .85, scale: .94, swing: 1.3, breath: .05 },
};

/** name: [voice, text]. The text is also the caption. */
export const SPEECH = {
  say_news_weather: ['news', 'Good evening, friends. This is your Dallas station. Heavy dust is blowing over the panhandle, and the wind will come south by morning. Farmers, bring your cattle in. If you are driving west, stop and wait. Keep your light on and stay off the road.'],
  say_news_town: ['news', 'Now the news. Cotton is down again today, five cents a pound. The governor says there will be relief for poor people in every county. Three hundred men were at the door for work this morning. Ten were told to come back tomorrow.'],
  say_farm_prices: ['farm', 'Morning, neighbor. Here is the market. Cotton, five cents. Wheat, thirty was too good to last. Hogs, three dollars a hundred. Corn, twelve cents a bushel. My brother says it is worth more to keep warm by than to take to town.'],
  say_border_tonic: ['border', 'Friends, do your feet hurt? Is your head heavy? Are you up all night? The doctor has just what you need. One dollar, friends, one little dollar, will bring his tonic to your door. Do not wait. Do not think about it. This is the border station, and we never close!'],
  say_border_oil: ['border', 'A man came to me with holes in his shoes. He had two dollars. He put his two dollars in the ground, friends, and up came oil! Now, I may not say you will be rich. I will just say that he was poor, and he is not poor now.'],
  say_preacher: ['preacher', 'Brother, you know the road. You have been driving it all night long. You took what was not your own, and you told your mother you were well. She knew. Mothers always know. Now stop that car. Stop it, and go home.'],
  say_kitchen: ['kitchen', 'Good morning, friends. When there is no money for beef, a pound of beans will feed six. Keep the water you wash them in. Old bread is good bread. And if a neighbor will not say that they need help, just take a little over, and say you had more than enough.'],
  say_drama: ['drama', 'It was a dark night, and the rain came down hard. She heard steps on the road. One, two, three. Then they stopped. She knew who it was. The lightning came, and she saw his hands. Who was there with her in the house? Hear more tomorrow night, at eight o\'clock.'],
  say_station: ['news', 'You are listening to Dallas. It is good to have you with us. Now, more music.'],
  say_border_station: ['border', 'Broadcasting from the border with more power than the law will have at home. Here is some music, friends!'],
  // Read out after something happened. The server decides which
  say_bulletin_robbery: ['news', 'We stop the music for this report. Armed bandits have robbed a bank today. They went off in a fast car. Officers are out on every road. If you have seen them, do not stop them. Call your sheriff.'],
  say_bulletin_chase: ['news', 'Police report shots on the highway tonight. Officers are after a fast sedan with armed men and a woman inside. Stay home, friends, and stay off the roads.'],
  say_bulletin_help: ['news', 'Here is one to think about. Poor people in the county say that the bandits the law is after stopped at a small farm, and left money on the kitchen door. The sheriff says that he has heard no such report.'],
  say_bulletin_quiet: ['news', 'The officers have gone home, and the roads are quiet tonight. The bandits have not been seen. The sheriff says it will not be long. He said that last time, too.'],
  say_bulletin_blizzard: ['news', 'We have word from Boise City. A black storm is coming down from the north, and it is coming fast. Get in the house. Put wet sheets on every door. You will not see your own hands.'],
  say_police_call: ['police', 'Calling all cars. Calling all cars. Watch for a black Ford sedan, driving fast, going south. Armed. Wait for help before you stop them. Calling all cars.'],
};

/** Records of 1928 to 1932, eight blues among fourteen: contributor 2 finds that the blues fits this game best. Made for us with ElevenLabs Music, our own words. true: goes round without an end. */
export const RECORDS = {
  mus_rec_blues: false, mus_rec_blues_singer: false, mus_rec_blues_road: false, mus_rec_blues_piano: false, mus_rec_blues_train: false, mus_rec_blues_slide: false, mus_rec_blues_trio: false, mus_rec_boogie: false,
  mus_rec_stringband: false, mus_rec_hotjazz: false, mus_rec_foxtrot: false, mus_rec_gospel: false, mus_rec_waltz: false, mus_rec_conjunto: false,
  mus_menu: true, mus_speakeasy: true,
};

/** Stations a set can be tuned to. Items play in order, all day, by the server's clock, so everyone hears the same second. */
export const STATIONS = [
  { id: 'dallas', name: 'WDAL Dallas', items: ['say_station', 'mus_rec_blues_piano', 'say_news_weather', 'mus_rec_hotjazz', 'say_news_town', 'mus_rec_blues_singer', 'say_kitchen', 'mus_rec_foxtrot', 'say_drama', 'mus_rec_blues_trio'] },
  { id: 'border', name: 'XEBC, the border', items: ['say_border_station', 'mus_rec_blues_road', 'say_border_tonic', 'mus_rec_conjunto', 'say_border_oil', 'mus_rec_blues_slide', 'say_preacher', 'mus_rec_gospel', 'mus_rec_blues_train'] },
  { id: 'farm', name: 'KCOT Farm Hour', items: ['say_farm_prices', 'mus_rec_waltz', 'say_kitchen', 'mus_rec_blues', 'say_news_weather', 'mus_rec_stringband', 'say_preacher', 'mus_rec_blues_trio'] },
];
