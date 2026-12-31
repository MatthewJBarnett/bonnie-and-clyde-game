// The first half minute of the small game of Grapevine (docs/unreal/V1.md). UBCMissionsComponent::UpdateOpening starts it once in a new game, after a character is chosen.
// It has no giver and is not auto, so the big map never offers it. quiet: no result page and no line in the journal.
// Everything is told in the present: the day is the one the small game begins on (BeginPlay of UBCMissionsComponent: the first Monday on which all its jobs can be had).
// afterDay is that day. If the calendar ever begins on another one the scene stays away and does not name a wrong date: change both.
import {shot,cut,act} from './_story_kit.js';
const BANK='grapevine_bank';
// Who I am and why I need money. In the order of the cast; the first line belongs to one of the two, the second to the other.
const WHO={
 clyde:"I'm Clyde Barrow. The police in Dallas arrest me every time I find a job, so now I rob stores.",
 bonnie:"I'm Bonnie Parker. I was a waitress until the cafe closed. Now I rob stores to make a living.",
 buck:"I'm Buck Barrow. I've been in prison for stealing, so nobody in Texas will hire me.",
 blanche:"I'm Blanche Barrow. My husband Buck is a thief, and the police are looking for me too.",
 dillinger:"I'm John Dillinger. I was in prison for nine years because I robbed a grocery store.",
 floyd:"I'm Charley Floyd. My family lost its farm in Oklahoma, so I started to steal.",
 nelson:"I'm George Nelson. I've stolen cars since I was a boy. Now I want to make real money.",
 kelly:"People call me Machine Gun Kelly. I sold whiskey in Memphis, but banks pay better.",
 ma_barker:"I'm Kate Barker. The police are looking for my sons, and I need money to hide them.",
 st_clair:"I'm Stephanie St. Clair. I ran an illegal lottery in Harlem until gangsters took it from me."};
const say=(first,extra='')=>`${first}: ${WHO[first]}${extra}`+Object.entries(WHO).filter(([id])=>id!==first).map(([id,text])=>`\n > ${id}: ${text}`).join('');
export default [{id:'gv_opening',title:'Grapevine, Texas',kind:'side',theme:'opening',date:'27 November 1933',giver:null,quiet:true,requires:{missions:[],flags:{},afterDay:636},
 blurb:'Knuckles Doyle in Dallas has a plan to rob the bank in Grapevine.',
 setup:{limp:['bonnie']},
 stages:[
  cut('',[
   shot(BANK,[0,6,15],'grapevine_store',6,`Radio announcer: Good morning, Texas. It's Monday, November 27th, 1933. One in four American workers has no job.`,{to:[-5,-2,-2],lookUp:3,fov:46}),
   // Both of them, along the pavement, so that it does not matter which one speaks.
   shot('@player',[4.2,1.5,.6],'@player',4,say('clyde'),{near:BANK,to:[-.5,0,-.1],fov:46}),
   shot('@player',[3.6,1.65,-2.4],'@player',3,say('bonnie','\n > if party 2'),{near:BANK,to:[-.3,0,.4],fov:46}),
   shot(BANK,[-7,1.9,14],BANK,5,`clyde: That's the Home Bank of Grapevine. Knuckles Doyle has a plan to rob it, and he needs help.
     > any`,{to:[4,-.2,-4],lookUp:2,fov:40}),
   shot('dallas_boxing',[-7,2.2,13],'dallas_boxing',4,`bonnie: Knuckles runs a boxing gym in Dallas. Let's take the Ford and go and see him.
     > any`,{to:[4,-.2,-3],lookUp:2,fov:42})],
   {music:'town',place:[act('player',{spawn:'player'},{spawn:'player',dx:-5}),act('partner',{spawn:'player',dz:-.95},{spawn:'player',dx:-5})]})],
 rewards:{money:0}}];
