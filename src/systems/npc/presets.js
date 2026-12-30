// Who a preset is when the caller does not say. speed = walking pace in m/s, brave 0..1, aim = skill 0..1.
const P=(faction,o={})=>({faction,health:100,brave:.35,aim:.35,walk:1.35,...o});
export const PRESETS={
 man_town:P('civilian',{}),woman_town:P('civilian',{f:1,brave:.3,walk:1.28}),worker:P('civilian',{brave:.5}),farmer:P('civilian',{brave:.55,aim:.45,walk:1.2}),
 banker:P('civilian',{brave:.2}),waitress:P('civilian',{f:1,brave:.4}),preacher:P('civilian',{brave:.7,walk:1.1}),doctor:P('civilian',{brave:.5}),drifter:P('civilian',{brave:.4,walk:1.1}),hobo:P('civilian',{brave:.35,walk:1}),
 deputy:P('police',{weapon:'revolver',health:105,brave:.75,aim:.5}),ranger:P('ranger',{weapon:'rifle',health:140,brave:.95,aim:.72}),hamer:P('ranger',{weapon:'rifle',health:320,brave:1,aim:.9,essential:true}),
 guard:P('guard',{weapon:'shotgun',health:115,brave:.7,aim:.45}),gangster:P('criminal',{weapon:'thompson',health:105,brave:.75,aim:.5}),moonshiner:P('criminal',{weapon:'shotgun',brave:.65,aim:.45}),
 wd_jones:P('gang',{weapon:'shotgun',health:130,brave:.75,aim:.5}),raymond:P('gang',{weapon:'colt45',health:130,brave:.85,aim:.58}),henry_methvin:P('gang',{weapon:'bar',health:135,brave:.7,aim:.55}),
 buck:P('gang',{weapon:'shotgun',health:145,brave:.85,aim:.58}),blanche:P('gang',{f:1,weapon:'revolver',health:110,brave:.35,aim:.3}),clyde:P('gang',{weapon:'bar',health:150,brave:1,aim:.75}),bonnie:P('gang',{f:1,weapon:'revolver',health:120,brave:.9,aim:.6}),
 dillinger:P('gang',{weapon:'thompson',health:145,brave:.95,aim:.68}),floyd:P('gang',{weapon:'thompson',health:145,brave:.9,aim:.65}),nelson:P('gang',{weapon:'thompson',health:130,brave:1,aim:.6}),kelly:P('gang',{weapon:'thompson',health:130,brave:.6,aim:.5}),
 ma_barker:P('gang',{f:1,weapon:'shotgun',health:125,brave:.9,aim:.5}),st_clair:P('gang',{f:1,weapon:'revolver',health:125,brave:.9,aim:.55})};
export const presetOf=id=>PRESETS[id]||PRESETS.man_town;
export const FULL={wd_jones:'W.D. Jones',raymond:'Raymond Hamilton',henry_methvin:'Henry Methvin',buck:'Buck Barrow',blanche:'Blanche Barrow',clyde:'Clyde Barrow',bonnie:'Bonnie Parker',hamer:'Frank Hamer',dillinger:'John Dillinger',floyd:'Pretty Boy Floyd',nelson:'Baby Face Nelson',kelly:'Machine Gun Kelly',ma_barker:'Ma Barker',st_clair:'Stephanie St. Clair'};
const M='Homer Earl Virgil Clarence Otis Roy Floyd Luther Elmer Vernon Hollis Amos Jesse Walter Grady Lester Milton Alvin Cecil Dewey Marvin Orville Rufus Silas Wendell Ennis Leland Thurman Woodrow Clifton'.split(' ');
const F='Ruby Pearl Opal Mabel Hattie Edna Viola Bessie Lottie Irene Della Myrtle Nettie Velma Ora Cora Lula Thelma Inez Beulah Fern Gladys Winnie Jewel Alma Eula Dovie Leona Maxine Estelle'.split(' ');
const L='Tate Hargrove Pruitt Whitlock Suggs Beasley Crowder Mayfield Odom Ledbetter Fenner Stroud Renfro Pickett Gentry Vickers Hollis Moreno Tillman Easley Cobb Landry Fontenot Guidry Akers Purcell Standish Yates Boone Reyes Washington Freeman Booker Garza Novak Schultz Lindqvist Brandt'.split(' ');
export const makeName=(r,f)=>r.pick(f?F:M)+' '+r.pick(L);
// Guns as the computer uses them. rate = seconds between shots, spread = extra radians.
export const GUNS={revolver:{rate:.46,burst:2,mag:6,dmg:20,range:42,want:13,spread:.012,reload:2.6},colt45:{rate:.34,burst:3,mag:7,dmg:22,range:42,want:13,spread:.013,reload:1.9},sawed_off:{rate:.8,burst:2,mag:2,dmg:48,range:13,want:6,spread:.03,reload:2.4},
 shotgun:{rate:1.05,burst:1,mag:5,dmg:46,range:24,want:10,spread:.022,reload:3.2},rifle:{rate:1.35,burst:1,mag:5,dmg:44,range:115,want:32,spread:.003,reload:2.8},bar:{rate:.13,burst:5,mag:20,dmg:24,range:85,want:22,spread:.017,reload:2.9},thompson:{rate:.09,burst:7,mag:50,dmg:13,range:45,want:14,spread:.024,reload:3}};
export const isGun=w=>!!GUNS[w];
export const MELEE=new Set(['fists','knife','bat']);
