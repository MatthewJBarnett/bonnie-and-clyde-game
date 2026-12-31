// The first twenty seconds of the small game of Grapevine (docs/unreal/V1.md). UBCMissionsComponent::UpdateOpening starts it once in a new game, after a character is chosen.
// It has no giver and is not auto, so the big map never offers it. quiet: no result page and no line in the journal; and only a quiet scene opens out of the dark, holds the partner,
// lights the faces softly and lets the camera go slowly (UBCMissionCinema, ABCMissionRun).
// Three pictures, one place, one moment: the street with the bank; the two at their Ford; Knuckles Doyle on the corner, who nods. He is seen past the shoulder of
// the player, from where the camera of the game will hang: then only the view opens, and one plays.
// The points are clear of the Ford, which ABCOnlineGameMode::ParkTestCars always puts at the same place, and of posts, bench and barrel; the sun of a quarter past nine is on all three faces.
// Whoever moves one of them looks at all three pictures again: docs/unreal/shots/art/intro_new.jpg.
// giver_bk_grapevine: the Knuckles who already waits there with that job, not a second one.
// The day is the one the small game begins on ([TownGame] FirstDay in DefaultGame.ini). If the calendar ever begins on another one the scene stays away: change both.
import {shot,cut,act} from './_story_kit.js';
const STREET='grapevine_bank',KNUCKLES='giver_bk_grapevine';
const BANK={x:-709.6,z:61.5},THEM={x:-676.6,z:72.15},CORNER={x:-694.7,z:76};
export default [{id:'gv_opening',title:'Grapevine, Texas',kind:'side',theme:'opening',date:'29 May 1933',giver:null,quiet:true,requires:{missions:[],flags:{},afterDay:454},
 blurb:'Knuckles Doyle has a job in Grapevine. He is waiting on Main Street.',
 stages:[
  cut('',[
   shot(BANK,[-13,2.6,8.8],BANK,5.5,undefined,{near:STREET,to:[3.5,-.4,-1.5],lookUp:4,fov:36}),
   shot(THEM,[-2.8,1.5,-.2],THEM,5,`clyde: How much do we have left?
     > any
    bonnie: Twelve dollars.
     > any`,{near:STREET,to:[.1,0,.1],lookUp:1.15,fov:24}),
   {...shot('@player',[-3.1,1.9,-1.2],'@'+KNUCKLES,4,`clyde: Then let's hear what Knuckles wants.
     > any`,{near:STREET,fov:5.9}),act:{key:KNUCKLES,clip:'nod'}}],
   {place:[act('player',{x:-676.9,z:71.7},{x:-673.9,z:71.4}),act('partner',{x:-676.25,z:72.4},{x:-673.35,z:71.67}),act(KNUCKLES,CORNER,'player','idle')]})],
 rewards:{money:0}}];
