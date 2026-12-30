// Calendar and sun. Day 0 = 1 March 1932. Pure functions, no three.
const EPOCH=Date.UTC(1932,2,1),DAY=864e5;
export const MONTHS=['January','February','March','April','May','June','July','August','September','October','November','December'];
export const WEEKDAYS=['Sunday','Monday','Tuesday','Wednesday','Thursday','Friday','Saturday'];
export function calendar(day){const d=new Date(EPOCH+Math.floor(day)*DAY),y=d.getUTCFullYear();return{year:y,month:d.getUTCMonth(),date:d.getUTCDate(),weekday:d.getUTCDay(),yday:Math.round((Date.UTC(y,d.getUTCMonth(),d.getUTCDate())-Date.UTC(y,0,1))/DAY)}}
export function dayOf(date){const m=/^(\d{4})-(\d\d?)-(\d\d?)$/.exec(String(date));if(!m)return null;const t=Date.UTC(+m[1],m[2]-1,+m[3]);return Number.isFinite(t)?Math.max(0,Math.round((t-EPOCH)/DAY)):null}
export const seasonOf=month=>month<2||month===11?'winter':month<5?'spring':month<8?'summer':'autumn';
// 0 new, .5 full. Anchored on the new moon of 7 March 1932.
export const moonPhase=(day,hour=0)=>{const p=((day+hour/24-6.3)/29.530589)%1;return p<0?p+1:p};
const LAT=36*Math.PI/180,SL=Math.sin(LAT),CL=Math.cos(LAT);export const NOON=12.4; // sundials run late this far west in Central time
export const declination=yday=>-.4091*Math.cos(6.283185*(yday+10)/365.25);
// Direction to the sun in world axes: +x east, -z north, +y up. Goes below the horizon at night.
export function sunDirection(hour,decl,out){const H=(hour-NOON)*.2617994,sd=Math.sin(decl),cd=Math.cos(decl),ch=Math.cos(H);out.x=-cd*Math.sin(H);out.y=SL*sd+CL*cd*ch;out.z=-(CL*sd-SL*cd*ch);return out}
export function sunTimes(decl){const c=(-.0145-SL*Math.sin(decl))/(CL*Math.cos(decl)),h=Math.acos(Math.max(-1,Math.min(1,c)))/.2617994;return{rise:NOON-h,set:NOON+h}}
export function clockText(h){const m=Math.floor(h*60+1e-6)%1440,H=Math.floor(m/60);return(H%12||12)+':'+String(m%60).padStart(2,'0')+(H<12?' am':' pm')}
