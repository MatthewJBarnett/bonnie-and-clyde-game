// Missions that feel alike when they are played one after the other. For one day after one of them is done, the others of its group say "Come back tomorrow." (UBCMissionsComponent::IsTooAlike). Nothing is ever lost.
const GROUPS={
 // One line of story: Captain Teller of the Dallas police and the man he owes. See docs/unreal/missions.md.
 teller:'driving_01 bounty_receipts people_breadline law_prints moonshine_drain law_picture robbery_inventory people_hooverville gang_ray_marker driving_11',
 // A dust storm, a fence, and somebody who has to be found in it.
 storm:'dustbowl_serum people_cellar law_penny bounty_black_blizzard dustbowl_forty dustbowl_sky robbery_yoder gang_blanche_testimony',
 // Pretend to work there, and carry three things in.
 worker:'people_breadline moonshine_jake moonshine_dry moonshine_drain people_masks people_visiting law_prints robbery_coat gang_blanche_testimony',
 // It ends with a chase and a hold-up.
 chase:'robbery_payday dustbowl_rain dustbowl_lion dustbowl_scarecrow law_alibi law_badge moonshine_lastcall people_strike robbery_express driving_10 bounty_blue_cypress'};
export const ALIKE={};
for(const [group,ids] of Object.entries(GROUPS))for(const id of ids.split(' '))(ALIKE['sm_'+id]||=[]).push(group);
