// Every number of the word and of the legend. Of the legend three are felt by the player through people: name (0 to 100, how much they talk of you), heart (-100 butcher to 100 hero), face (0 to 100, how many would know you on sight).
// The gang has one legend; every member also has a line of their own in it. Strangers judge a member half by each (own).
// Changed something? node tools/legend-sim.mjs says whether word still travels as it should and whether the ways of playing still lead to different worlds.
export default {id:'legend_rules',kind:'rules',
 // THE WORD. Hours of the game's clock, on which a minute is an hour: a car at 25 m/s crosses the 2.4 km from Dallas to Joplin in under two of them.
 word:{call:.05,reporter:1,gossip:.5,
  // Long distance goes through an operator, and small exchanges sleep. night: offices that have somebody awake
  phone:.25,phoneFrom:7,phoneTo:22,telegram:.9,telegramFrom:7,telegramTo:21,teletype:.1,
  // Metres per second of a county car on county roads; road: how much longer a road is than a straight line
  car:12,carDelay:.3,road:1.25,mailLeaves:8,mailTakes:4,talk:.12,
  print:6,deadline:2,radio:[7,12,18,22],radioRadius:0,
  // Chance that a detail comes out wrong, for each step. overhear: that a party line has another ear on it
  error:{call:.05,phone:.08,telegram:.03,teletype:.02,car:.02,mail:.02,paper:.1,radio:.1,talk:.3,poster:.02},overhear:.3,
  // Stars from which an office wires all the others, and below which it keeps things to itself. stale: stars a file loses in a day. gone: days after which a paper is thrown out
  serious:2.5,small:1.5,stale:.1,gone:30,notes:40,
  // Bills on the wall: stars worth printing, hours to print, hours until the town has read one, and until a torn one is replaced
  poster:2,posterPrint:2,posterRead:8,posterAgain:48,
  // An unnamed report: chance that the office settles on a man who had nothing to do with it. link: a car or plate they have on file gives the right name
  wrongMan:.15,link:.8,
  // False calls and false papers: how much an office believes the first, and what each one found out costs
  tip:.75,caught:.5,tipHours:6,missing:30},
 // size: how much talk. warm: what ordinary people feel, -1 to 1
 deeds:{bank_robbery:{group:'bank',size:10,warm:.3},robbery:{group:'store',size:4,warm:-.3},mugging:{group:'store',size:2,warm:-.6},assault:{group:'store',size:2,warm:-.4},murder:{group:'killing',size:14,warm:-1},officer_killed:{group:'killing',size:16,warm:-.9},
  arson:{group:'fire',size:5,warm:-.6},explosion:{group:'fire',size:3,warm:-.2},run_over:{group:'killing',size:6,warm:-.8},hostage_taken:{group:'store',size:3,warm:-.4},hostage_freed:{group:'mercy',size:6,warm:.7},kindness:{group:'gift',size:5,warm:.9},favour:{group:'gift',size:2,warm:.6},escape:{group:'escape',size:5,warm:.25},arrest:{group:'arrest',size:5,warm:.05}},
 // How a job was done, when the story says so.
 hows:{door:-.05,con:.15,dark:.1,wages:.5,notes:.6},
 // A story: hours after the deed at which it is seen, printed, retold at the barber's, told a county further on, and sung. Only big ones are sung.
 stages:[1.5,18,72,192,480],talk:[.15,.35,.2,.15,.2],feel:[.2,.3,.25,.2,.15],amount:[1,1,1.5,2.5,4],more:[0,0,1,2,4],
 songSize:8,tales:18,
 // Stories bend towards what people believe already: chance of a kind or a cruel turn = bend + heart / lean. wrong: chance at stages 2 and 3 that away from home they have the how wrong
 bend:.2,lean:160,most:.7,turn:.35,wrong:.3,
 // The gang's part of a deed done by one member alone, while others were in the game: talk whole, feelings only this much
 alone:.4,own:.5,
 // Half-lives in days. A song keeps a name, a photograph keeps a face.
 fade:{name:60,heart:90,face:45,quiet:30},songFloor:20,photoFace:55,photoFloor:40,
 // Each of the dead lowers the best heart anybody can have, for good.
 deadCeiling:15,deadMost:6,
 face:{named:5,print:3,photoPrint:6,spotted:1.5,jailed:12},
 // From missions: rewards.fame and rewards.sympathy
 mission:{name:.4,heart:1},
 kinds:{name:25,hero:25,butcher:-30,famous:45,quiet:12},
 letters:{pause:72,verse:6,verseDays:20,verseBend:.2,claim:1,denyTrue:.8,denyLie:.35,denyFine:6,widowCents:2000,widow:3,farewellDays:30,farewell:3},
 clue:{works:[.9,.6,.3],days:60},
 rivals:{every:9,blameName:50,blame:.35},
 // What a legend does. prejudice: points of a stranger's opinion; hide: how much earlier a door opens; greed: pull of the reward; fear, calm and fight: people at a counter; price: per cent
 effect:{prejudice:45,hide:10,greed:.25,fear:26,calm:12,fight:.35,price:10},
 // Frank Hamer. He reads the files of the offices he visits and counts where, when, in what and which bed. forget: share kept with each new entry
 hamer:{forget:.88,day:.995,known:1,unknown:.35,spotted:.5,letter:.6,liars:.4,talkers:.6,evidence:2.5,sure:45,rest:7,home:14,wait:3,fooled:.7,sprung:.4,idle:.9,doubt:.5}
};
