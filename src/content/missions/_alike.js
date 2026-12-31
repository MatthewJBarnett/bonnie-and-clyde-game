// Missions that feel alike when they are played one after the other. For one day after one of them is done, the others of its group say "Come back tomorrow." (UBCMissionsComponent::IsTooAlike). Nothing is ever lost.
const GROUPS={
 // One line of story: Captain Teller of the Dallas police and the man he owes. See docs/unreal/missions.md.
 teller:'driving_01 bounty_receipts people_breadline law_prints moonshine_drain law_picture robbery_inventory people_hooverville gang_ray_marker driving_11',
 // A dust storm, a fence, and somebody who has to be found in it.
 storm:'dustbowl_serum people_cellar law_penny bounty_black_blizzard dustbowl_forty dustbowl_sky robbery_yoder gang_blanche_testimony',
 // Pretend to work there, and carry three things in.
 worker:'people_breadline moonshine_jake moonshine_dry moonshine_drain people_masks people_visiting law_prints robbery_coat gang_blanche_testimony',
 // It ends with a chase and a hold-up.
 // Somebody is dead or lost at the end. Not two of these in a row.
 sad:'people_general_delivery moonshine_jake dustbowl_forty people_widow people_visiting people_dust_card gang_henry_dove bounty_the_count driving_05',
 // Mostly shooting. Not two of these in a row.
 loud:'bounty_dead_only bounty_blue_cypress bounty_wrong_man_out bounty_paid_in_full bounty_last_supper bounty_black_blizzard bounty_nobody_down_there moonshine_lastcall',
 chase:'robbery_payday dustbowl_rain dustbowl_lion dustbowl_scarecrow law_alibi law_badge moonshine_lastcall people_strike robbery_express driving_10 bounty_blue_cypress'};
export const ALIKE={};
for(const [group,ids] of Object.entries(GROUPS))for(const id of ids.split(' '))(ALIKE['sm_'+id]||=[]).push(group);

// At most six side jobs are offered at once (UBCMissionSettings::MaxOffers). When more are open, these come first, in this order; then the others by the day on which they open. A job that is tied to a day always comes before them.
// The order goes from quiet to loud and from sad to funny, and brings something new each time. Shown by the quarter of an hour in docs/unreal/first-hour.md, checked by tools/first-hours.mjs.
const FIRST=`driving_01 dustbowl_lion robbery_yoder people_burial robbery_paste gang_letter bounty_dead_only gang_wheel gang_third_floor robbery_manna moonshine_corn dustbowl_sins
 driving_02 bk_grapevine law_alibi driving_04
 gang_ray_suit dustbowl_rain people_general_delivery bk_gibsland moonshine_jake
 law_file law_costs bounty_bayou_keeps dustbowl_scarecrow robbery_payday showbiz_five_dollars driving_03 mystery_pond bounty_blue_cypress
 moonshine_hearse bk_boise dustbowl_witch showbiz_picture mystery_limited bounty_receipts driving_05 moonshine_sugar mystery_vim people_breadline driving_06 showbiz_box law_prints gang_wd_nickel`;
export const TURN={};
FIRST.split(/\s+/).forEach((id,i)=>{TURN[id.startsWith('bk_')?id:'sm_'+id]=i+1});
