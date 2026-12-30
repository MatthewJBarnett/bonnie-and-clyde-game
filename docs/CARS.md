# Cars: plan
Lead: contributor 2. **Written before the move to Unreal: the line-up and goals stand, the systems named below are now `BCVehicles` and `BCAI` (`docs/UNREAL.md`).** Goal: a street full of 1920s cars that drive by, stand parked, and can all be stolen, with believable getting in and out.

## Take over, do not restart
Matthew's agents have a nearly finished vehicle system on `swarm-wip`: driving, damage, stealing, hot-wiring, seats, getting in and out, and AI drivers. We ask for it to be
merged as it is and handed over, and build on it. The `traffic` system (cars driving by and parked) stays with the agent who is writing it, using our cars.

## The 1920s line-up
In 1932-34 most cars on the road were several years old, so these are the everyday cars. New models get new ids; missions already use the old ids, so none is removed.

| Id | Car | Where you see it |
|---|---|---|
| `ford_model_t` | 1924 Ford Model T Touring (exists) | Farms and small towns, everywhere |
| `ford_tt_truck` | 1925 Ford TT farm truck | Farms, markets |
| `dodge_touring` | 1925 Dodge Brothers touring | Country roads |
| `chevrolet_superior` | 1926 Chevrolet Superior coupe | Small towns |
| `essex_coach` | 1926 Essex Six coach | Working families in the city |
| `mack_ac` | 1926 Mack AC "Bulldog" truck | Docks, rail yard, building sites |
| `lincoln_l_police` | 1927 Lincoln Model L police flyer | City police: the car that can keep up |
| `studebaker_commander` | 1928 Studebaker Commander sedan | Doctors, lawyers, bankers |
| `cadillac_341` | 1928 Cadillac 341 town sedan | Gangsters and bankers. Rare, heavy, strong |
| `ford_model_a` | 1929 Ford Model A Tudor (exists) | Everywhere |
| `packard_roadster` | 1929 Packard Eight roadster | The rich end of Dallas. Fast, noticed at once |
| `duesenberg_j` | 1929 Duesenberg Model J | One in the whole world. Fastest car in the game |

The existing 1930s models stay as the newest and scarcest cars: the 1932 Ford V8 was Clyde's favourite getaway car.

## What good looks like
- **Models** in Blender, to `docs/BLENDER.md`: doors, bonnet, wheels, steering wheel and glass as separate parts; interiors you can sit in; paint, wood, leather and nickel that age.
- **Getting in**: walk to the nearest free door, hand on the handle, open, step on the running board, sit, close. Different for a low roadster and a tall truck, from both sides.
- **Stealing**: parked (try the door, break the window, hot-wire), or occupied (pull the driver out). Slower and noisier for some, twice as fast for Nelson.
- **Each car drives differently**: top speed, weight, brakes, grip in mud. A Model T tops out near 70 km/h; a Duesenberg near 185.
- **Co-op**: up to six players share the same cars. Whoever drives, their computer moves the car for everyone; passengers can shoot.

## Order of work
1. Take over the vehicle system; cars shared in co-op, with several players in one car.
2. Getting in, getting out and stealing, polished with the finished playable cast.
3. The ten new models, two at a time, commonest first.
