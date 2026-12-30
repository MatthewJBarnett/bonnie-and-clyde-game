// grip: tyre friction scale, roll: rolling resistance (fraction of weight), rough: bump height in metres at speed, peak: slip angle of best grip (rad)
export const surfaces = {
  asphalt: { grip: 1, roll: .013, rough: .002, peak: .15 }, concrete: { grip: 1, roll: .013, rough: .002, peak: .15 }, wood: { grip: .86, roll: .018, rough: .008, peak: .16 }, metal: { grip: .8, roll: .013, rough: .003, peak: .15 },
  brick: { grip: .92, roll: .016, rough: .007, peak: .16 }, gravel: { grip: .74, roll: .024, rough: .014, peak: .24 }, dirt: { grip: .78, roll: .022, rough: .014, peak: .22 }, grass: { grip: .64, roll: .05, rough: .024, peak: .24 },
  crop: { grip: .58, roll: .1, rough: .03, peak: .26 }, mud: { grip: .46, roll: .13, rough: .02, peak: .3 }, sand: { grip: .54, roll: .14, rough: .016, peak: .3 }, rock: { grip: .82, roll: .035, rough: .035, peak: .18 }, water: { grip: .42, roll: .16, rough: .012, peak: .3 }, snow: { grip: .34, roll: .06, rough: .01, peak: .3 }, ice: { grip: .15, roll: .012, rough: 0, peak: .3 },
};
export const surf = n => surfaces[n] || surfaces.dirt;
