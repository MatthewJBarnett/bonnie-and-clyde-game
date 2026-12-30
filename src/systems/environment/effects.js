// How weather changes play. All from the blended parameters, so effects build up with what you see.
import {clamp,smooth} from './climate.js';
export const hazeDensity=p=>p.fog+p.dust*p.dust*.028+p.rain*.0011+p.snow*.002+p.mist*.004;
export const sightMeters=p=>clamp(3/hazeDensity(p),45,4000);              // where things melt into the haze
export const visibility=p=>clamp(Math.pow(sightMeters(p)/900,.6),.18,1)*(1-.2*p.rain)*(1-.15*p.snow);  // multiplies AI sight; darkness is separate (isNight)
export const grip=(p,wet,snow)=>clamp(1-.2*smooth(0,.7,wet)-.08*p.rain-.38*snow-.07*p.dust,.45,1);
export const hearing=p=>clamp(1-.35*p.rain-.2*p.storm-.55*p.dust*p.dust-.15*clamp((p.wind-6)/12),.3,1); // multiplies how far noise carries
