// The seven newspapers themselves.
import {PAPERS} from './_kit.js';
export default Object.values(PAPERS).map(p=>({kind:'paper',...p}));
