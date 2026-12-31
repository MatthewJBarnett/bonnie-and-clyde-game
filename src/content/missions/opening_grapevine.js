// The first half minute of the small game of Grapevine (docs/unreal/V1.md). UBCMissionsComponent::UpdateOpening starts it once in a new game, after a character is chosen.
// It has no giver and is not auto, so the big map never offers it. quiet: no result page and no line in the journal.
// Everything is told in the present: the day is the one the small game begins on ([TownGame] FirstDay in DefaultGame.ini),
// between st_18 (27 April) and st_19 (10 June) of the big story, and what each of the ten says is true on it there too.
// afterDay is that day. If the calendar ever begins on another one the scene stays away and does not name a wrong date: change both.
import {shot,cut,act} from './_story_kit.js';
const BANK='grapevine_bank';
// Who I am and why I need money. In the order of the cast; the first line belongs to one of the two, the second to the other.
const WHO={
 clyde:"I'm Clyde Barrow. In April we shot two policemen in Missouri, so now we have to hide.",
 bonnie:"I'm Bonnie Parker. I left my job as a waitress to be with Clyde, and now the police want us both.",
 buck:"I'm Buck Barrow. I came out of prison in March, but now the police want me again, like my brother.",
 blanche:"I'm Blanche Barrow. My husband Buck is wanted, and since April my picture is in the papers too.",
 dillinger:"I'm John Dillinger. I was in prison for nine years, and they let me out a week ago.",
 floyd:"I'm Charley Floyd. I grew up on a poor farm in Oklahoma, and I started to steal.",
 nelson:"I'm George Nelson. I escaped from prison last year, and now I want to make real money.",
 kelly:"People call me Machine Gun Kelly. I sold whiskey in Memphis, but banks pay better.",
 ma_barker:"I'm Kate Barker. The police are looking for my sons, and I need money to hide them.",
 st_clair:"I'm Stephanie St. Clair. I ran an illegal lottery in Harlem until gangsters took it from me."};
const say=(first,extra='')=>`${first}: ${WHO[first]}${extra}`+Object.entries(WHO).filter(([id])=>id!==first).map(([id,text])=>`\n > ${id}: ${text}`).join('');
export default [{id:'gv_opening',title:'Grapevine, Texas',kind:'side',theme:'opening',date:'29 May 1933',giver:null,quiet:true,requires:{missions:[],flags:{},afterDay:454},
 blurb:'Knuckles Doyle has a plan to rob the bank in Grapevine. He is waiting in front of the store.',
 stages:[
  cut('',[
   shot(BANK,[0,6,15],'grapevine_store',6,`Radio announcer: Good morning, everybody in Grapevine, Texas. It's Monday, May 29th, 1933. One in four American workers has no job.`,{to:[-5,-2,-2],lookUp:3,fov:46}),
   // Both of them, along the pavement, so that it does not matter which one speaks.
   shot('@player',[4.2,1.5,.6],'@player',4,say('clyde'),{near:BANK,to:[-.5,0,-.1],fov:46}),
   shot('@player',[3.6,1.65,-2.4],'@player',3,say('bonnie','\n > if party 2'),{near:BANK,to:[-.3,0,.4],fov:46}),
   shot(BANK,[-7,1.9,14],BANK,5,`clyde: That's the Home Bank of Grapevine. Knuckles Doyle has a plan to rob it, and he needs help.
     > any`,{to:[4,-.2,-4],lookUp:2,fov:40}),
   shot('grapevine_store',[-6,1.9,9],'grapevine_store',4,`bonnie: Knuckles is waiting for us in front of the store. Let's go and hear what he wants.
     > any`,{to:[3,-.2,-2],lookUp:1.6,fov:42})],
   {music:'town',place:[act('player',{spawn:'player'},{spawn:'player',dx:-5}),act('partner',{spawn:'player',dz:-.95},{spawn:'player',dx:-5})]})],
 rewards:{money:0}}];
