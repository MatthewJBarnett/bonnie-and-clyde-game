import {WORLD_SIZE} from '../../data/locations.js';
export const EDGE=WORLD_SIZE/2+200;
export const num=(v,lo,hi,d=0)=>Number.isFinite(v)?Math.min(hi,Math.max(lo,v)):d; // for numbers that came from another player
export const round=v=>Math.round(v*1000)/1000;
