// What flags of the missions mean for the story, and what the other gang does. A story names what you really did: which way you went in, and who got the money.
const bank=(town,place)=>['door','con','dark'].map(how=>({flag:`bk_${town}_${how}`,place,how}));
const turns=[...bank('grapevine','grapevine_bank'),...bank('gibsland','gibsland_bank'),...bank('boise','boise_bank'),...bank('kilgore','kilgore_bank'),...bank('joplin','joplin_bank'),...bank('dallas','dallas_bank'),
 {flag:'kb_paid',place:'kilgore_bank',how:'wages'},
 // The banker's lie: he says that you took forty thousand dollars. There was not one. A letter can put that right.
 {flag:'bk_boise_done',place:'boise_bank',claim:4000000},
 // The rolls of film they left in Joplin. Whoever burned the negatives has a face that fades again.
 {flag:'st_joplin',photo:true,cast:['clyde','bonnie']},{flag:'st_burned_negatives',photo:false,cast:['clyde','bonnie']}].map(t=>({id:'turn_'+t.flag,kind:'turn',...t}));
// Purl Satterlee and his brothers, who do not exist. If your name is loud enough, people say that it was you. They never kill anybody: no death is ever put on somebody who did not do it.
const rivals=[['bank','kilgore_bank',61000],['store','state_line_store',2300],['store','fayetteville_store',1900],['bank','boise_bank',38000],['fire','cotton_gin',0],['store','huntsville_diner',1450],['escape','stringtown_jail',0],['store','platte_store',2700],['bank','gibsland_bank',44000],['store','boise_store',3100],['fire','kansas_grain',0],['store','grapevine_store',2050]].map(([group,place,cents],i)=>({id:'rival_'+(i+1),kind:'rival',group,place,cents}));
export default [...turns,...rivals];
