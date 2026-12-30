// Everything here is plain JSON and is what gets saved.
export const newState=()=>({version:1,
 player:{active:'clyde',pos:{x:-720,y:0,z:1195},heading:0,outfit:{clyde:'default',bonnie:'default'},health:{clyde:100,bonnie:100},stats:{clyde:{driving:3,shooting:3,stealth:1,charm:1,stamina:2},bonnie:{driving:1,shooting:2,stealth:3,charm:3,stamina:2}}},
 money:12, bounty:0, fame:0, sympathy:50, // sympathy 0..100: how much ordinary people side with you
 time:{day:0,hour:9,scale:60}, // day 0 = 1932-03-01; scale = game seconds per real second
 weather:'clear', inventory:{weapons:{revolver:{ammo:36,mag:6}},items:{},valuables:{}}, equipped:'revolver',
 missions:{completed:{},failed:{},active:null,choices:{}}, flags:{}, stats:{}, collectibles:{}, safehouses:['barrow_station'], garage:[], gang:{}, settings:{}, achievements:{}, news:[]});
