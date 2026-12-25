# Vehicle identity

On 22 December 2026 the Bica, Wharf, Thunder, Apex, Regent and Tidal GT left the game, with their meshes, sounds and exporters. The garage has the Auroch Sturm (called Lambo in the files and in the notes below), two motorcycles and nine modelled cars. The file name `auroch` belongs to the Auroch Koloss, the SUV. IDs 0 to 6 are retired and never reused. Dated entries below that name the old cars are the record of what was tested then.

## Fleet driving · 21 December 2026

The player selected Lambo B and requested the same driving model across the garage, including motorcycles. It is the default for all twelve driven vehicles on every map. The temporary End binding and A/B speedometer suffix have been retired. Use `Tools/Shadyport.ps1 Live -TestZone -DoorLineup` for the whole garage or the TestZone car catalogue for any model. `-DriveRamps` starts seated in the Lambo.

The geometry and response coefficients in `ShadyportRoadDynamics.h` are gameplay tuning. `ShadyportRoadStep.h` advances the speed-dependent steering, three forward gears, braking, combined tyre forces, load transfer, drag and rear lock at up to 1/240 s per step. The previous suspension sample supplies the support and compression of each wheel. Wind RS and Spark 600 use two contacts, the bike fork and bank geometry, a lateral demand limit and rear contact steering during a wheelie. Airborne input cannot redirect travel. Vehicle damage, occupancy, ejection and driverless coasting remain separate. The server owns movement, collision, contact, damage and occupancy. See the network section below for owner prediction.

| Vehicle | Nominal km/h | Handling |
| --- | ---: | --- |
| Auroch Sturm (Lambo) | 150 | Approved B calibration |
| Wind RS | 135 | Longer wheelbase and steadier steering |
| Spark 600 | 105 | Shorter wheelbase and faster steering |
| Auroch Koloss (Urus) | 110 | Sports SUV with its own load and torque distribution |
| Tartan Mulligan (Golf) | 105 | Hot hatch: the compact class on a 2.625 m wheelbase, front-led drive |
| Stern Kanzler (S-Class) | 120 | The sedan drivetrain on a 3.106 m wheelbase, lower centre of mass |
| Nightline Kaiju (R34) | 125 | Two doors and two seats, between the Stern Kanzler and the Rennard Blitz, 2.665 m wheelbase |
| Kouki Touge (S14) | 115 | Two doors and two seats, rear drive, light and short, between the Tartan Mulligan and the Stern Kanzler, 2.525 m wheelbase |
| Sopra Kaido (Supra) | 125 | Two doors and two seats, rear drive, the pace of the Nightline Kaiju with a softer launch, 2.55 m wheelbase |
| Rennard Blitz (Porsche 911) | 140 | Two doors and two seats, engine behind and luggage in the nose, all-wheel drive, between the Nightline Kaiju and the Lambo, 2.45 m wheelbase |
| Proxity Hauler (Proace City) | 75 | Panel van with two seats and a cargo room, front drive, 2.975 m wheelbase |
| Ironhorn Goliath (Ram 3500) | 90 | Crew cab pickup with three seats and an open bed for cargo only, 3.791 m wheelbase |

`FleetProfile` uses a relative mass of 1.0 for the Auroch Sturm (1,500 kg). The Nightline Kaiju, Sopra Kaido and Rennard Blitz use manufacturer reference masses of 1,560 kg, 1,585 kg and 1,640 kg respectively, divided by the same 1,500 kg base. [Nissan Skyline GT-R V-spec II](https://www.nissan-global.com/EN/HERITAGE_COLLECTION/280_skyline_gt-r_v-spec_ii.html), [Toyota Supra Turbo manual](https://media.toyota.co.uk/wp-content/uploads/sites/5/pdf/Supra-Gen4-UK-launch-pack-1993.pdf#page=10), [Porsche 911 Turbo S Coupé](https://pnr-prd2-pub1.newsroom.porsche.com/dam/jcr%3A17f739a0-1faf-49fc-a298-eb739bde18ac/PAG-911-Turbo-S_PM_EN.pdf#page=9).

On 22 December 2026 the ten cars switched to individual front and rear tyre coefficients. Steering inertia per unit mass uses the box width and length squared, summed and divided by twelve. The spring and tyre calculations share the static front load. Height is estimated from half the box height plus the vertical offset. Aerodynamic load per unit mass is linear in absolute forward speed. These are handling approximations. The motorcycles retain their previous model.

Development checks in TestZone include `Shadyport.TestRoadDynamics` (twelve models, left/straight/right at 30, 60 and 120 Hz, brake to rest, wheelie on the straight), `Shadyport.TestRamps`, `Shadyport.TestRollRecovery` and `Shadyport.TestRampThrottle`. For keyboard input on a network client use `python Tools/RunTest.py -n 2 -- Tests/Walkthrough.ps1 -Scenario Coast -Pair -Render -NoCapture -Extra "-RoadInput=8"` with the garage ID. FleetNet compares panel-specific damage on the host and replicated health and mesh hashes across peers.

Development DLL SHA-256 `68AFAB95349001844FE31F055288325FB99E84CE4621582B0DFAE2B92E4A46FA` passed 90 road cases, 98 ramp and obstacle cases, 294 recovery cases, 27 throttle cases, Drift and DriftExit. FleetNet matched all 100 ordered collision pairs. Local host/client acceleration and braking passed on Tidal GT, Wind RS and Spark 600. These checks do not measure handling under simulated packet loss or high latency.

## Driver prediction and reconciliation

The driving client sends numbered controls on the existing drive cadence. The host checks the active driver and vehicle, rejects older commands and applies the same input clamps and ignition rules. Only the owner receives the unreliable checkpoint at the boundary before the accepted command. No client position, speed, clock or integration step is trusted by the host. A later snapshot supersedes a lost reply.

The client retains up to 32 controls for at most 650 ms. It restores the matching chassis state including wheel loads, tyre speeds, steering lock, shift, spin and motorcycle lift. It replays the acknowledged held input and newer commands in timestamp order with the same B solver. The camera, visible chassis, bank and speed readout use the local result. Collision geometry, other players and exit rules keep their server state. Corrections smaller than 2.5 m decay with a 62.5 ms time constant, capped at 1.5 m and 12 degrees. Larger discrepancies reset that offset. A static sweep limits visual travel. The owner falls back to replicated movement on stale input, loss of support, significant impacts or invalid vehicle state. This is a planar driving forecast, not speculative collision or suspension simulation.

From the project root, run `python Tools/RunTest.py -n 2 -- Tests/Walkthrough.ps1 -Scenario Coast -Pair -NoCapture -Port 19621 -LagMs 150 -Extra "-RoadInput=7 -RoadLatency"`. Replace 7 with the garage ID. Lag is injected on both peers. Add `-Render` for an offscreen client. The walkthrough records the first local heading change above 0.5 degrees and the first speed drop above 0.2 m/s after pressing both pedals. It measures the game state, not display scanout. The correction metric is the distance between forecast states at reconciliation before smoothing, not visible displacement in a frame.

On 21 December 2026 the ten-model headless matrix measured median local steering and braking of 146 / 56 ms without added lag and 147.5 / 58.5 ms at 300 ms added round trip. Replicated responses in the latter run took 476.5 / 388.5 ms. The previous experiment only measured replication. The 90 B physics cases matched the earlier logs. The Lambo, Wind RS and Spark 600 also finished with packet lag variance and loss. Rendered forecasts varied under load, with a peak 2.42 m correction before smoothing. Test traces and methodology are in `output/roadPrediction21/Report.md` on the test machine.

## Landing of the WindShape RS and the Spark 600 · 21 December 2026

The suspension reacts to the contact of each wheel. The rider follows the compression of the fork and the rear shock absorber. During a wheelie, the rear wheel keeps the steering limited. In flight, no vehicle can change direction with A/D.

In Development 5858, the 36 BIKEAIR trials at 30, 60 and 120 Hz confirmed a single return to the ground and compression on both axles. The local test with server and client checked 266 frames of the rider. To test together, the server and all the clients need the same version of ServerDrive.

## Sides of the ramps and falling after recovery · 21 December 2026

In the TestZone, the bodywork meets a wall when entering from outside through the side of the ramps. The top is still resolved by the supports of the wheels and the bodywork. The recovery stops braking the rotation when the fall is already faster than the assistance, and releases the chassis at about 35° on flat ground.

Development 2465, `output/rampSolid5/patio.log`, 547 solo trials without rendering. SIDEWALL measures the clearance of the Lambo's collision boxes and the exit in the opposite direction on both ramps. SCRAPE includes 30 diagonal entries at 75 km/h without assistance, from 10° to 18°. The initial speed is set before the climb. These routes do not reproduce the exact inputs of the video.

## Dragging after a rollover · 21 December 2026

Bodywork in contact with the ground dissipates horizontal speed according to the load and the sliding speed. The additional resistance decreases near the stop and ends without support. The localised impulse still determines the rotation.

In the TestZone, Development 3570, 433 trials passed in `output/scrapeRamp4/patio.log`. The 42 SCRAPE cases of Shadyport.TestRollRecovery release the Lambo at 60, 80, 100, 110, 120, 130 and 140 km/h on both edges, at 30, 60 and 120 Hz, without pedals. The distance starts at the first impact recorded on a door or the roof and ends when the car stops or control returns to the wheels. Six passes did not record that impact. On the right edge at 60 Hz, the entry at 100 km/h gave 33.52 m to a stop, against 47.22 m in `output/scrapeRamp2/patio.log`.

## Reversing after contact · 24 December 2026

When a car starts a step overlapping another vehicle or an upright obstacle, `SweepDrive` checks the whole body after each separation and keeps motion away from or along the surface. The correction is limited to four passes and 40 cm total per step. If there is no clear position, the car waits for space. The ordinary impact and PIT rules still apply to new hits.

`Shadyport.TestContactRelease` starts with a 5 cm bumper overlap and a 27 cm overlap with a post in TestZone. The rear car reverses for two seconds. The lead car presses forward for half a second and reverses for one second. In Development at 30, 60 and 120 Hz, both cars were stuck in all 30 cases before the change. All 30 passed afterwards with 0.5 cm clearance under forward pressure. All 108 `Shadyport.TestRoadDynamics` rows matched. See `output/pole24/before` and `output/pole24/after`. The test seeds the overlap and drives each vehicle in turn. It does not recreate a live pursuit.

### Two-driver pole contact in TestZone · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/Walkthrough.ps1 -Scenario Coast -Pair -NoCapture -Extra "-NoShadyportBooking -PoleChase -PostFirst"`. Omit `-PostFirst` for PIT before the post. Add `-Render -LagMs 75` for an offscreen client with 150 ms added round trip. The host drives a Tartan Mulligan, the client a Proxity Hauler. The test sets approach speeds once, checks server contact order, brakes both vehicles to rest and uses simulated driving keys to reverse the rear vehicle first. Check the host's nonzero pit marker to confirm activation after a post-first collision.

Both orders passed locally. With the post first and lag enabled, the server recorded post, bumper, PIT, followed by 11.35 m of reverse travel for the van and 5.80 m for the lead car. Final replicated positions agreed within 1 cm. See `output/poleNet24/post2`, `pit2` and `renderLag2`. This covers a narrow box post on the test straight and sequential release, without a public server or manual driving.

### Simultaneous reverse at street lamps · 24 December 2026

Use the two-driver Coast command above with `-Extra "-NoShadyportBooking -PoleChase -PostFirst -StreetPost -PostX=5206 -PostY=38247"`. The coordinates are in centimetres. The test identifies an existing lamp within 1 m on each machine. Both drivers release the forward pedal against a shared clock while holding reverse for 1.45 seconds. The host logs when each reverse request takes effect.

Vehicle collision is permanent on both city maps. During normal city loading, `ShadyportPort::Build` attaches a 39 cm square base and 17 cm square stem to each street lamp batch using its instance transforms. The vehicle sweep sees both sections. The overhead light arm has no collision. The test only reads existing collision and marks the chosen lamp for impact telemetry. On both peers it checks the face distances at 45 and 115 cm above every base.

With permanent collision both peers confirmed 172/172 lamps in PortoGaia and 171/171 in Marina. Both cars stopped and reversed in all five Development pairs. The server recorded a PIT in each. See `output/streetPermanent24/results.csv` and the peer logs. Queue-time module hashes may precede a concurrent build. The earlier baseline in `output/streetNet24` found no blocking lamps and used temporary collision only at the selected post.

| Street | X | Y | Approach | Order and network |
| --- | ---: | ---: | ---: | --- |
| Marginal do Porto | 5206 | 38247 | 24° | Post first |
| Marginal de Gaia | 11110 | 58883 | 24° | Post first |
| Alameda nascente | 9318 | 121461 | 24° | Post first, add -MarinaPost |
| Rua das Caves | 6207 | 74733 | 33° | Post first, -Render -LagMs 75 |
| Avenida da Ponte | 3517 | 23870 | 18° | PIT first, omit -PostFirst |

Use `-PostAngle=33` or `-PostAngle=18` inside the extra switches for the last two cases. The scope is a Tartan Mulligan and a Proxity Hauler on the same PC. It does not cover every street or obstacle.

## Multiplayer fleet PIT release · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/Walkthrough.ps1 -Scenario Coast -Pair -Port 19840 -NoCapture -Extra "-NoShadyportBooking -PoleChase -StreetPost -PostX=5206 -PostY=38247 -PostAngle=24 -PitFleet=0 -LeadKmh=40 -RearKmh=65 -PitAngle=0"`. Offsets 0 through 9 cover all 100 ordered pairs of four-wheeled garage vehicles. Each offset runs ten pairs.

Across five sites on both maps, both peers recorded release for both cars on simultaneous reverse commands in 180 trials. Initial speeds ranged from 36–48 and 58–74 km/h, road angles from 18–33 degrees and relative headings from 0–9 degrees. Twenty trials used simulated latency. Of 139 confirmed PITs, 135 preceded the post hit, three followed a post-first crash and one followed bumper then post contact. The remaining 41 contacts did not trigger PIT. Aligned retries brought confirmed PIT coverage to all pairs. This does not cover every setting or impact order for each pair. Local evidence and per-run commands are in `output/fleetPitNet24/`.

## Pit and push in flight · 23 December 2026

At the player's request, a nose against the tail of a car ahead now turns it around. Damage, dents and collision sounds did not change. The rules are in `ShadyportPit.h`.

- **When.** Both cars have a driver, stand on their wheels and go the same way, within 40°. The contact is on the last third of the car ahead and on the front of the other. Their speeds add up to at least 79 km/h and they close at 6 km/h or more. Motorcycles, empty cars, centred pushes and touches on the door or the nose keep the ordinary collision.
- **What.** For 0.5 s the steering of the car ahead locks towards the side the hit turns it, and its rear tyres lose up to 60% of their side grip. In the next 0.5 s the player has the wheel back and the grip returns. The push goes into the speed, slip and spin that the tyres use, for both cars. A harder hit has more effect.
- **Network.** The server decides. While it lasts, the driver of the car ahead sees the server's movement instead of the local prediction.
- **In flight.** A push in the air no longer fades by itself, and the player has no control of a car in the air. Height and tilt follow the section below.

`Tests/FleetPit.cpp` runs outside Unreal with the game's own headers. It passed 2400 pits with the ten cars at 30, 60 and 120 Hz. With the throttle held and the Stern as the car behind, a tap at 60 km/h turns the car 51° to 109° and one at 110 km/h turns it 82° to 145°. It covers one contact and not the two bodies pressing on each other. The pit and the network were not tested in the game.

## Rigid body on four springs · 23 December 2026

At the player's request, height, pitch and roll of the ten cars now come from one rigid body on four springs, in `ShadyportBody.h`. Speed, slip and steering still come from the tyre model. Motorcycles did not change.

- **Springs.** Each car has its own stiffness, damping, travel, centre of mass and inertia. The tyres push below the centre of mass, so the car leans in bends and dives under braking by itself. The old visual lean of the cars was removed.
- **Gravity.** 10 m/s² for cars, on the springs, in flight and in a rollover. Characters and motorcycles keep the gravity of the world.
- **In flight.** The car leaves with the speeds it had and gravity acts on it while a wheel still touches. With a wheel off the ground the rotation loses 0.7 per second. The downforce also acts in the air.
- **Contact.** The lowest corners of the shell push and turn the car until its wheels are down. The hull sweep no longer holds the height of a car. Before this, a car that landed on a bumper or a sill stayed there without brakes or steering.
- **Rollover.** Past 32° of roll, or in the air with 12° of roll or 0.6 rad/s, the rollover calculation takes over with the same speeds.
- **Walls.** A corner that turned into a wall slides out along it instead of stopping the car dead. Damage, dents and collision sounds did not change.

`Tests/FleetBody.cpp` runs the same header outside Unreal, with 1280 cases of the ten cars: rest, drops, bends, braking, crests, ledges, side slopes, tilted landings, ramp sides and parking half over a step. After a tilted landing all four wheels were down for good in 0.33 s at most. It does not cover the engine traces, the hull sweep or the network, and the cars were not driven in the game with it.

## Control in flight and recovery on the move · 21 December 2026

On both motorcycles, Shift raises the front and Ctrl lowers the front in flight. Shift keeps the same force with or without W. The two tilt keys together cancel each other out. W and S act on the pedals and A/D only allows turning with support on the ground. When moving on the ground, Shift asks for a wheelie when the speed allows it. The inputs use the rebindable driving actions. The angular velocity responds progressively according to the mass and the wheelbase. The tilt is limited to 34° longitudinally and 30° to each side. The trajectory of the centre follows the jump. On contact with the ground, the tyres and the ends of the fairing count.

In the cars, the steering acts on the front wheels and the throttle moves the driven wheels even on their side or upside down. The free rotation is visual and gives no traction to the roof. Recovery can be requested while the car is already on its side or upside down, even when moving. The assistance needs contact with the ground. When there is sliding, the orientation of the vehicle can change and the direction of rotation is relative to the chassis.

Recovery with W and A/D applies slower rotation and progressively reduces the horizontal speed during the support. On tilted jumps, the loss of lateral support passes to the impact calculation even if the wheels have already left the edge. The additional damping only acts with tyres on both sides within reach of the suspension.

In the TestZone, Development 6924, 391 solo trials without rendering passed in `output/bikeFlight5/patio.log`. They include 36 flights of the two motorcycles, 96 recoveries and six landings of the Lambo from 104 km/h with 18° of tilt to each side at 30, 60 and 120 Hz. These six cases start in flight and check that driving resumes after two seconds. The inputs were simulated directly on the vehicles.

## Contact at the crest and load-based suspension · 21 December 2026

In a rollover, the contact of the corners is complemented by a sweep of the oriented boxes of the bodywork. This way, the join of two planes can support the middle part of a door or the roof. The mirrors remain outside the boxes.

The springs and the damping use the game tuning mass per support and the load distribution. The motorcycles have 16 cm of extension and 13 cm of compression at the wheels and keep the vertical speed when leaving the ramp. To climb a kerb they check the height of the top, the clearance above the chassis and the passage ahead.

In the TestZone, Development 9507 solo, 301 cases passed in `output/crestFleet3/patio.log`. They include 32 falls on the side up to the first contact at the crest, 60 head-on passes of the ten vehicles and six kerb tests. The Wind RS and the Spark 600 crossed 6 and 12 cm and stopped at 30 cm at about 23 km/h. The native capture `output/crestShot2/crest.png` shows the first contact of the Lambo on the high ramp. It does not cover all the angles, the city routes or replication.

## Starting at the wheel · 20 December 2026

The server blocks acceleration and reverse for 1.5 seconds whenever someone takes the wheel of a car, including when getting back in or changing seat. Steering and brakes remain available. The car keeps its inertia and, if the player keeps the throttle held down, it sets off without needing to press again. On the Wind RS and the Spark 600, the block lasts 1.2 seconds (`BikeIgnitionSeconds`) whenever the player takes over the driving. The recordings in `Assets/Vehicles/Audio/Motorbikes/*_KeyStart.wav` extend the cadence of each starter motor, keeping the original pitch, click and combustion. They are imported with `Tools/Audio/import_bike_key_start.py`.

In the cars, the engine catches after 1.5 seconds, when the server unlocks the throttle (`CarIgnitionSeconds`). The `*_KeyStart.wav` recordings in `Assets/Vehicles/Audio/Engines/` extend only the starter motor. The initial click and the transition to the running engine are heard once, at the original speed and pitch. If the wait changes, also adjust the WAVs and import them again with `Tools/Audio/import_key_start.py`.

## Volume of the vehicles · 24 December 2026

`ShadyportVehicleLevel` in `ShadyportMotorGears.h` lowers engine, ignition, road, skid and bare rims together, to 30% (−10.5 dB). Timbre and balance between the layers did not change. Doors, bonnet, burst tyres and collisions are outside it. In an offline simulation of the master compressor, with three cars, full throttle at top speed went from −8.3 to −12.6 dB and the ducking of the other sounds from 6.5 to 0.3 dB. The KA-47 shot sits at −11.3 dB on the same scale.

## Garage acceleration · 19 December 2026

In `FleetProfile`, the curve per variant already includes the intended effect of weight and traction. The braking keeps the previous calibration.

| Variant | 0–50 km/h | 0–100 km/h | Top speed |
|---|---:|---:|---:|
| Auroch Sturm (7) | 1.40 s | 3.59 s | 150 km/h |

Measurements of `Advance` at 120 Hz in a straight line, undamaged, flat out. For the garage, these values prevail over the class references below.

## Recovery by the driver · 20 December 2026

With the car working and on its side or on its roof, hold the throttle and the steering towards the side you want (W + A for left, W + D for right). If you were already holding the combination during the accident, release one of the inputs and press it again. The assistance starts after 0.05 s and applies rotation at the contacts with the ground. Releasing an input or braking cuts the assistance. Inertia and gravity continue to act. The rotation slows near the ground and the suspension resumes driving once settled. During the rollover the contact points only look for ground above up to the margin of 18 cm plus the displacement estimated in the substep. The visual driving tilt is no longer added to the rotation of the body in a rollover.

In `output/rollKeys3/patio.log`, `Shadyport.TestRollRecovery` passed 48 cases in the Yard solo without rendering. The trial drops each car on its roof onto flat ground, checks isolated inputs and a brief combination, applies the held combination in both directions at 30, 60 and 120 Hz and measures lateral displacement and settling. It uses the vehicle inputs directly. Validation with a keyboard, over the network and next to obstacles is missing.

## Support at the edge · 20 December 2026

Each wheel limits the reachable height from the previous contact. The high side also blocks entry in reverse. At low speed, from 19° of lateral tilt, the bodywork contacts take over the movement. The damping decreases when the vehicle is no longer supported between two levels.

In `output/ledgeDrive9860/patio.log` 185 solo cases without rendering passed. `Shadyport.TestRampLedge` covers the eight vehicles on both sides with a controlled approach at 23.4 km/h along the edge and at 39.6 km/h in reverse perpendicular to the high face. The suspension test measures the independent travel before the loss of support. Comparing manual driving with the video and validating over the network are missing.

## Suspension per wheel · 19 December 2026

When it loses asymmetric support on a side exit, the car transfers the speed and the rotation to the impact simulation, regardless of the predicted angle. In flight it conserves angular momentum. The trajectory can end on the wheels, on the side or on the roof depending on the impacts. Driving on the move resumes with both sides supported on the tyres and low residual rotation.

In `output/terrainRoll2/patio.log` 251 cases passed in the Yard solo without rendering (Development 8430). `Shadyport.TestRampThrottle` compares 27 routes of the Lambo from a standstill with throttle at 30, 60 and 120 Hz. In the centre, 3.5 m to each side and on the 2° diagonals with full support, it requires a landing on the wheels. On the edges and the 12° diagonals it measures the tilt and accepts contact or inversion. `Shadyport.TestRollover` separately assesses coming to rest after the fast rollover. `Shadyport.DriveRamps` starts aligned with the right edge.

The lateral height difference is measured in relation to the plane of the ground under the car. A continuous sloping surface can give different heights to the wheels without loss of support. With uneven support, the exit rotation depends on the difference in vertical speed and the track width. The tyre friction decreases when the contact moves to the sidewall. In a rollover, a strong oblique impact against a wall splits the impulse between translation and rotation by the lever arm. Isolating the wall trial and visually checking the driving and the network are missing.

In the eight vehicles with wheels on both sides, the difference in vertical speed between the supports can start a rollover above 21° of lateral tilt. The result depends on the track width and the estimated height of the centre of mass. The vehicle can return to its wheels or come to rest on its roof. The motorcycles keep the physics of two supports in line.

In the TestZone solo, `Shadyport.TestRollover` checks both edges of the high ramp with a controlled approach at about 130 km/h and steps of 1/30, 1/60 and 1/120 s. In Development, without rendering, the 48 rollover cases and the 84 suspension and jump cases passed. Visual and network assessment is missing.

Each wheel has a spring and a shock absorber. The travel in relation to the bodywork goes from 12 cm of extension to 10 cm of compression. The cars use four supports and the motorcycles use two in line. When the height difference exceeds the travel, the low wheel can lose contact. The tuning is still under assessment.

In the TestZone solo, `Shadyport.TestWheelTravel` measures both sides of each ramp in the eight cars at about 23 km/h, plus the in-line pass on the two motorcycles. `Shadyport.TestRamps` checks the centred passes of the cars at three speeds. The Development run of 19 December passed 36 and 48 cases, respectively, without rendering. Visual and network assessment is missing. To drive manually, `Shadyport.DriveRamps` places the player in the Lambo in front of the highest ramp.

**Arcade driving requested on 16 December 2026.** The reference is GTA V (FiveM). It replaces the realistic table of 14 December. Approved by the player on the same day.

| Class | Model | GTA V reference | Relative mass | 0–100 km/h | Top speed | Reverse | 60–0 km/h | 100–0 km/h |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Entry-level compact | Tartan Mulligan | Brioso | 0.73 | 4.2 s | 165 km/h | 48 km/h | 10.5 m | 28.7 m |
| Supercar | Auroch Sturm | Comet | 1.00 | 3.1 s | 194 km/h | 55 km/h | 7.9 m | 21.8 m |
| Sports SUV | Auroch Koloss | Toros | 1.40 | 3.3 s | 197 km/h | 56 km/h | 7.9 m | 21.8 m |
| Sports sedan | Stern Kanzler | Schafter V12 | 1.40 | 3.5 s | 196 km/h | 54 km/h | 6.7 m | 18.4 m |
| Van | Proxity Hauler | Speedo | 1.48 | 6.6 s | 169 km/h | 47 km/h | 10.6 m | 29.2 m |
| Pickup | Ironhorn Goliath | Dubsta 6x6 | 2.95 | 4.7 s | 152 km/h | 49 km/h | 10.5 m | 28.6 m |

Values calculated with the game model in a straight line, with steps of 1/120 s. The braking uses **S**, without reaction time. Mass only counts in collisions. This table is the class reference of December 16. The nominal speeds at the top of the page are the current ones.

<a id="comportamento"></a>
## Behaviour

- **Tyres.** The drive force, the drag, the grip, the peak angle, the steering lock and the inertia come from the `handling.meta` of each reference, published in [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps). The shape of the curves, the braking and the steering aids are ours, because the GTA V code is not public.
- **Cornering without the handbrake (under assessment).** In the garage cars with intact tyres, the steering comes in more slowly at high speed. If the rear steps out, keeping the throttle on and releasing the steering can leave the car spinning. A brief correction should stabilise by itself. After a demanding corner at high speed, the assistance returns progressively as you slow from 76% to 62% of top speed. Countersteer and undo the correction as the car straightens. Easing the throttle also helps, at the cost of speed. The motorcycles, the punctures and the drift with Space keep their own rules.
  - **Loss of grip under acceleration (20 December, under assessment).** In the normal profile, the rear loses more grip when you insist on the throttle in a fast corner. The additional loss depends on the model, the lateral load and the drift angle. It only grows above 40% steering and when the car is already rotating in the requested direction. Releasing the throttle or countersteering removes that additional loss. The experimental comparison profile keeps its tuning.
  - **Corner entry.** Brake in a straight line before a tight corner. At high speed each class has its own lateral limit, 2.10 g on the Lambo, and loses more grip towards its top speed. Even if the bodywork rotates, the trajectory opens. Braking with the steering already turned also limits the rotation. The help in manoeuvres returns progressively as speed drops.
  - In Development solo, use `Shadyport.FleetHandling 2` for the default integration, `1` for the previous experiment and `0` for the previous steering. The test `Tests/FleetCornering.cpp` measures the trajectory by the sum of the orientation and the slip on the Lambo.
  - **Fast corner exit.** The additional load starts to accumulate above 82% of top speed with more than 65% of steering and throttle. To affect the recovery you have to exceed about 85% of top speed and sustain the corner. When the steering is released, the car keeps part of the rotation even when the initial slip is small. Countersteering unloads the rear. To repeat in the TestZone, use `-Extra '-CornerSlip -BendExit'` in the following test. It releases A after 1.5 s of cornering and confirms that the Stern Kanzler straightens without countersteering.
  - To repeat in the TestZone, use `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra '-CornerSlip' -NoCapture`. The test puts the car at 125 km/h, turns with W+A until it exceeds 21° of drift, releases A for 0.65 s and presses D until it drops below 6°. It checks the recovery after 1.2 s. The test in `Tests/rules.cpp` compares holding the throttle, correcting and decelerating in both directions at 30, 60, 120 and 240 Hz.
  - In `Tests/rules.cpp`, the garage cars do one second of cornering flat out, at top speed and after braking to 55 km/h. The mean radius is measured by the distance covered and the change in direction of the velocity.
- **Normal drift (W + Space + A or D).** The throttle keeps the drift going. The opposite key takes the car to the other side.
- **Drift and drop (without W, Space + A or D).** The driver releases the throttle, locks the rear wheels and turns.
- **Tuning under assessment, 20 December.** In a normal corner, the Lambo changes trajectory faster. The test in `Tests/rules.cpp` separates the three manoeuvres at 95 km/h and compares high speed at the top speed of each model.
  - In the Yard, use `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra "-CurveModel=7 -CurveDrop" -NoCapture`. Use `-CurveDrift` to accelerate with the handbrake or only `-CurveModel=7` to turn. The number is the garage ID.
- **Space without W.** Locks the rear wheels. With steering, the car spins and stops. In a straight line, it brakes less than **S**.
- **S.** Brakes to a stop and continues into reverse.
- **Bodywork.** Lifts the front when accelerating, dives when braking and leans outwards in corners. The effect is visual.

## Punctured tyres

Each wheel counts its shots on the server. The tyre stays whole until the last shot and then bursts into strips of rubber and dust. Only the rim is left straight away, scraping and throwing sparks. There is no deflated tyre and no wear while rolling. Each shot spends at most one hit per tyre, whatever the weapon or the number of pellets, and the bodywork loses no health.

| Tyre | Bursts on the |
| --- | ---: |
| Normal | 4th shot |
| Armoured | 12th shot |

Armouring only increases the number of shots. The hub drops until the rim touches the ground and the bodywork leans to that side. The marks and the shots ignore the tyre that has already gone.

The car always moves, even with all its wheels on their rims. Measured on the GT chassis of December 2026, flat out.

| Wheels on rims | Deviation in one second, hands off, at 60 km/h | Turning in one second | Drifting on its own | Top speed |
| --- | ---: | ---: | ---: | ---: |
| None | 0° | 80° | — | 194 km/h |
| One front | 7.1° | 65° to the punctured side, 68° to the other | — | 174 km/h |
| One rear | 4.7° | 83° | — | 174 km/h |
| Two rear | 4.3° | 68° to 88° | Up to 6° | 154 km/h |
| Four | Varies | 44° to 71° | Up to 21° | 112 km/h |

- **Driving.** The punctured wheel drags, pulls the steering to its side and loses grip. With only one punctured tyre the car pulls away, but does not drift on its own.
- **Four punctures.** The rear lets go by itself, now to one side, now to the other. The maximum drift depends on the model. Whoever corrects the steering keeps the heading within 5°.
- **Drift with Space.** It stays between 42° and 44°. The pace drops from 53 to 39 km/h with all four on rims.
- **Sound.** A shot on a whole tyre gives only the thud on the rubber. The air only comes out in the burst. After that, shots on the rim sound like sheet metal. The bare rim is heard from the side that was punctured. In the recording of the game output, that side was 5 to 6.5 dB above the other between 1 and 9 kHz. With all four on rims, the sides differ by 0.1 dB. The [origin of the sound](../../Assets/Vehicles/Audio/Rim/README.md) is next to the file. The tyre squeal drops with each wheel lost. The burst comes from the position of the wheel and alternates between four variants.
- **Armouring.** It belongs to the car. It is fitted and removed in **K → Vehicles → Armored tires**, on the nearest car. Changing the tyre set restores all four. No car comes armoured from the factory.
- **Repair.** Assign the Estiva kit (Dockhand) to slot 3 or 4 of the quick bar. With the inventory closed, press the slot key while standing still with your feet on the ground. If you move, the repair is cancelled and you keep the kit. The repair takes 6 seconds and can be started from any side of the stopped car, up to 1.8 m from the limits of the bodywork. The bonnet opens automatically during the repair and returns to its previous position when it finishes or is interrupted. The kit restores the integrity to 100% and repairs windows, tyres, bodywork, engine and tank, keeping the armouring. It works even with integrity at zero, provided that the car has not exploded. Returning to the garage and changing model also restore the tyres. Returning to the garage keeps the armouring.
- **Repair over the network.** The other players see the bonnet open, the tool in the hand and the repair gesture. On 17/12/2026, `Tests/DamageNet.ps1 -Repair` passed in the TestZone with a Bica, a local dedicated server and two clients, also with `-LagMs 80`. The observer confirmed the closing of the bonnet and the end of the gesture both on cancelling by movement and on completing. The server only consumed the kit on completion.

**What comes from GTA V.** Each tyre has its own health. It counts as punctured below 1000 and as burst at 0 ([ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Entities/Vehicles/VehicleWheel.cs)). The game distinguishes the punctured tyre from the wheel on its rim ([SET_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyreBurst.md), [IS_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/IsVehicleTyreBurst.md)). Bulletproof tyres are a vehicle option ([SET_VEHICLE_TYRES_CAN_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyresCanBurst.md)). There are FiveM servers that use [a separate script](https://forum.cfx.re/t/free-release-tyre-damage-force-vehicle-to-stop-when-tyres-have-popped/4818319) to stop punctured cars. From that we concluded that, by default, they keep going. In Shadyport the intermediate state does not exist, by the player's decision.

**What is our estimate.** We did not find documentation on the number of shots or on the forces that GTA V applies to the punctured wheel. The 4 and 12 shots, the percentages and the deviation were tuned in our model. The drift with four punctures follows the player's description. Our armoured tyres end up giving way, because the request was for them to last longer.

The rules are in [ShadyportTyres.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportTyres.h). The network trial runs with `Tests/TyresNetwork.ps1` and the sound recording with `-ShadyportRimProbe -ShadyportAudioProbe=<pasta>`.

## Heights by category

Total height above the ground, in centimetres, with antennas and wings included. The game's bodies are wider than the real ones, so each target starts from the proportion of the reference and is adjusted to the size of the model.

The nine modelled cars keep the proportions of their own drawings. Their heights are in the `Measurements.md` of each folder in `Assets/Vehicles`. The six older bodies were raised by category. The GTA V measurements come from the model boxes in [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps).

The values are in [ShadyportFleetHeight.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportFleetHeight.h). For a car that asks for it, the same function raises the bodywork, the windows, the collisions, the dents and the heads of the occupants. The wheels, the sills and the low bumpers keep their position. The `.fvc` files keep the original measurements.

## Starting car

The starting car is the Tartan Mulligan (`AShadyportCar::DefaultCar`).

See the [garage and the controls](../OpenBay.md#garagem-da-base), the [driving profiles](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) and the [fleet catalogue](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).

### Personal vehicles · 24 December 2026

The Development 0.7.3 TestZone pair passed 15 interaction checks and the squad and outsider permission checks for all 12 garage models. The host set squad membership directly and exercised passenger entry, taking the wheel, steering, hatch access without a pick and removal after leaving the squad on a parked Tartan Mulligan. Local network, no added lag or loss. Logs in `output/lugares-rede-rsk5q69g`, module SHA-256 `52527874ec7b03519a61898b0da5395830eff4e0eb9713d7b5ab61fd8eb9e952`.

The owner and members of the owner's current party (the same nonzero squad in the room) may drive a personal vehicle, ride in any available passenger seat and use its storage without a lockpick. Sharing a guild, side or profession alone grants no access. This applies to every current or future vehicle type, including motorcycles. Every personal delivery must assign the player's controller as owner. The server checks boarding, seat changes, taking the wheel and driving input. When two players cease to share a squad, the former teammate loses shared access and leaves the vehicle. Ownership and replacement rights stay with the buyer.

Other players on foot must carry a lockpick to use a trunk or underseat storage, even if already open. The lockpick stays in the inventory and never grants a seat. The same check applies to mission cargo. Server vehicles without a player owner keep their existing rules.

**Owner disconnect.** Before removing the owner from the party, the server records the authorised teammates already aboard. These players keep driving, boarding and storage rights for the rest of their visit, even after parking. The exception belongs to the individual connections and cannot be shared with a new party. The vehicle stays private. Once the last of those players returns to base or disconnects, normal removal resumes when the vehicle is empty and no longer holds the mission case. The server must remain online. Leaving a party while the owner stays online still revokes access.

**Owner reconnect.** In multiplayer, wait for the [signed Shadyport account proof](../Guilds.md#identity-presence-and-privacy) before any personal delivery. Membership in a guild is optional. Pin the verified player ID to the server controller for the entire visit, including temporary presence outages. A second connection cannot claim the same active garage. Keep the account ID on a borrowed vehicle when its owner leaves. Resolve that vehicle before processing any new order in the same running room. Restore the original actor in place, including its driver, passengers, cargo, damage and paint. Ignore a different model requested at login. Preserve existing borrowers' access until they leave the session. Once the owner has returned, the vehicle stays with the owner when the borrower leaves.

All participants need the same trusted identity service. Recover the same account with the one-use recovery code after changing computers or losing local data. Creating a new account gives a different identity. Local garage files, network addresses, names and model choices have no authority. Standalone play is unchanged. This room-level check does not coordinate independent game servers.

Run `python Tools/RunTest.py -n 2 -- Tests/seats_network.py --garage-return` for PortoGaia and `--aim-pair --headless` for TestZone. Use an isolated identity service, rotate the guest credential through account recovery and rejoin from a clean user directory while a teammate holds the wheel. The city guest requests a Wind RS after leaving a Tartan Mulligan. Verify one original vehicle, continued steering at rest and cleanup after both leave.

Development, two local processes, no added latency or loss. Account recovery with a new credential and clean user directory passed in PortoGaia (4 checks, `output/lugares-rede-tt280x3p`) and TestZone (21 checks, `output/lugares-rede-f57vj2la`). Module SHA-256 `A1FD0A409A5F925FE7665B38F5F38FC88A89F3AE9C3EE95673856BD95C7A8FB4`.

**Future shared base.** If the owner disconnects, return the borrowed vehicle after five continuous minutes (300 seconds) empty. Start the countdown when the last occupant leaves, whether driver or passenger. Anyone boarding cancels the countdown. Start a fresh five minutes when the last occupant leaves again. This rule applies only to the future multiplayer base. The city, private base and TestZone keep their current rules.

Development 0.7.3 passed 19 interaction checks and the 12-model permission matrix on local TestZone peers. The guest owner travelled to Menu?Base. The host retained steering in a stationary Tartan Mulligan, dismounted, kept storage access, resisted reclamation, re-entered and called LeavePlay to verify removal. The server stayed online. Logs in `output/lugares-rede-i1mb505t`. A concurrent build replaced the module between launches. Both network checksums matched, but the DLLs differed (host SHA-256 `8811d9217c911f2382080791720ef8abeffdd2f493c0a485a94ded2986016af8`, guest `408a3596eead81d9141fccdbfe0ec0a8392a02058d1f21cdf0e97b3d1b06225c`).

Run `python Tools/RunTest.py -n 2 -- Tests/seats_network.py --aim-pair --headless` for ownership checks alongside spatial proximity selection. The guest returns to the base while the host drives the guest's vehicle. The host parks, re-enters and invokes the normal departure handler.

Development TestZone passed the ownership checks for all 12 garage models, including both motorcycles, and the 11 seat and interaction checks. Two local peers, no added latency or loss. The server exercised entry with a lockpick on every model. The client opened the Tartan Mulligan trunk and entered after ownership was cleared. Evidence in `output/lugares-rede-qm0iq842`, module SHA-256 `443AE20218AADFA4221C9B9BCAC8845DDF0198135BD983EB5D474429F5F434CA`.

## Seats and changing seat

When the driver gets out, the wheel is left empty and the passengers keep their seats. Inside the car, **Q** (the weapon toggle action, rebindable in **Keys**) opens a mini HUD with the car's seats. Free seats are chosen with **1**, **2** and **3** or with the mouse and a click. Q or Esc close it without changing. The server refuses occupied seats. If the driver changes seat while moving, the car keeps rolling without a driver.

The mini HUD follows the inventory: the same veil, the cards with the colour rising from the base and the keys in the footer. Green is free, gold is your seat and the occupied ones are dimmed with the name of whoever is in them. The images come from [model_seats.py](../../Assets/Interface/HUD/Seats/model_seats.py) and are imported with `Tools/import_seat_pictures.py`.

From outside, E takes the first free seat, starting with the wheel. Interactions in reach, such as the trunk, a revive or the bag, come first. Inside, a tap on E works the trunk and holding it leaves the car. The two actions can be split in **Keys**. The code is in [ShadyportSeats.cpp](../../Source/Shadyport/Gameplay/Vehicles/ShadyportSeats.cpp) and the network test runs with `python Tests/seats_network.py`.

### Supplies and reloading in a seat

Requested on 24 December 2026. Every seat, motorcycles included, can use the supplies, reload and change weapon, at any speed. The repair kit is the exception: it only works outside the car. There is no gesture: the hands stay on the wheel and hold nothing. The times, the sounds, the progress ring, the cooldowns, the interruption by damage and its effect on the bar are the ones used on foot. The hotbar numbers choose the weapon, cut a reload short and move the mark and the rounds on the bar. With the seat picker open (Q) the numbers choose a seat instead. The number of the current weapon does nothing. R reloads the chosen weapon, even with a grenade selected. There is no automatic reload in a seat. The syringe still needs a knocked player. The reload lives in `AShadyportCharacter::SeatTick` and the supply rule in `PaceAllowed` (`ShadyportTradeUse.cpp`).

Drivers and passengers can select equipped weapons from the hotbar and reload them in cars. The seat picker takes priority over the number keys while open. The server uses the same draw times, reload cycles and backpack ammunition as on foot. Occupants keep their seated pose and cannot fire. The car regression suite excludes motorcycles.

On 24 December 2026, `python Tools/RunTest.py -n 1 -- Tests/field_inventory.py --car-reload` passed in solo Development TestZone without rendering. The driver loaded seven rounds from empty. The passenger added four to one and exited with five. This test uses scripted boarding and does not check network replication.

On the same day, `python Tools/RunTest.py -n 2 -- Tests/car_reload_network.py` passed locally with default latency and with `--lag 80` on both peers. Development TestZone, module SHA-256 `9e2964d7a581e82cb2c3b5caaa7026c89f6ddc8b3dde55b08adff1030e79055e`. Both players used hotbar and reload keys together in a parked Tartan Mulligan, tried firing and exited. The listen server drove in the first round and the client drove in the second. Both owners and the server agreed on 12 loaded and 108 in reserve for the PX9-S, then 30 and 330 for the KA-47. Seats were assigned by the test. Rendering, moving vehicles and Internet play were outside this check.

### Reloading on the move · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/car_reload_network.py --moving` and repeat with `--lag 80`. In the Development TestZone both players selected and reloaded while accelerating along the straight in the Tartan Mulligan, tried firing, stopped and exited. They swapped seats for the second round. The server and both owners matched the parked results for both weapons in both runs. Server speed samples during the reloads covered 40.2–66.3 km/h without added lag and 40.4–69.6 km/h with 80 ms added per peer. Headless local tests with scripted seating.

The two peers matched within each run. Separate builds were used, so these results do not isolate the effect of lag. Logs under `output/car-reload-net-a0r4uzhn` (module SHA-256 `2c3b8067c99c08642a798969787f1d2cbbec70224cd9c8ff0162e80838d855c0`) and `output/car-reload-net-s0ey9usu` (`4b7f9eaa169f8e59a9171e49e55453d2d81db5a5c3c3742907dcc3c06ed1d2ce`).

### Reloading through bends · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/car_reload_network.py --corner` and repeat with `--lag 80`. Both runs passed on Development module SHA-256 `01b8d2234055d358fb1bb32b43f24467071fec0922c318e2daf6874508828a38`. The Tartan Mulligan turned left with the host driving and both occupants reloading the PX9-S, then right with the guest driving and both reloading the KA-47. For each occupant the server sampled only the active reload, checking heading change and measured speed gain under throttle followed by speed loss under braking while still steering. Across eight reloads the car gained 2.43–3.60 km/h and lost 17.04–19.26 km/h in these phases. Loaded rounds and reserves matched the parked tests after exit. Local headless TestZone logs are in `output/car-reload-net-vkzxq51t` and `output/car-reload-net-t6dr7gx5`, respectively.

### All firearms on the move · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/car_reload_network.py --corner --all-weapons` and repeat with `--lag 80`. In headless Development TestZone on local loopback, both peers used module SHA-256 `1756382d620744577e5559ea19159107d05d117f9d3180c03ac48b8140a04dab`. Each player drove and rode as passenger with each firearm in the Tartan Mulligan. The final runs passed 72 empty reloads at 31.7–52.0 km/h, with acceleration and braking in each bend. The R-880 took six cycles per reload. The other eight firearms took one. Both players matched server magazine and backpack counts after exit.

Logs are in `output/car-reload-net-1faq6m9o` (default) and `output/car-reload-net-0__f672s` (80 ms per peer). Earlier lagged runs fell below the 10.8 km/h test threshold during the R-880 and AWX reloads despite correct ammunition. The final test drives back towards the straight and reapplies throttle during long cycles. Gameplay was unchanged.

### Fleet reload regression · 24 December 2026

Run `python Tools/RunTest.py -n 2 -- Tests/car_reload_network.py --corner --fleet` and repeat with `--lag 80`. Use `--cars 11` in place of `--fleet` to repeat one model. In headless local TestZone, the listen server and guest each drove and rode as front passenger with each of the nine firearms in every four-wheeled garage model (7 and 10–18). The test assigns seats directly, selects the empty weapon by hotbar key, accelerates and brakes in a bend during reload, attempts a shot, stops and exits. Boarding permissions and rear seats are outside this test.

All 720 reloads passed, 180 per seat per delay setting. Server speed samples ranged from 22.2 to 72.8 km/h. Both peers agreed with the server on the magazine and remaining reserve. The 80 R-880 reloads each took six cycles. The other firearms took one. See `output/fleet-reload-24/results.csv` for the individual readings and log directories. Development module SHA-256 `c89979a91e424523d2e84044cc67f0a4626b0f26f240fd45859e3442df0fa594` covered 684 cases. The Tartan Mulligan without added delay was repeated after a startup failure on module `dbeab6b9a372a8798b5df340a5b3369befdace1dca1f743093944e966b87916f` for the remaining 36. Both peers matched within every accepted run.

### Three simultaneous reloads in moving cars (2026-12-24)

Run `python Tools/RunTest.py -n 3 -- Tests/car_reload_network.py --trio --corner --fleet` and repeat with `--lag 80` on all peers. Headless Development TestZone on loopback, module SHA-256 `21441380dd43bc8c371d672a0dfad6b286ba6961ccdbe683f98f6c3520fc81d0`. The listen host and two clients rotated through all three seats for each of nine weapons, using the same weapon per round in unowned server vehicles 10, 11, 12 and 18. The fixture scripted placement and driving, including acceleration, braking and steering.

All 216 rounds passed. The server measured continuous three-way reload overlap of 0.761–3.263 s covering 7.84–41.77 m. All 648 magazine and reserve checks matched on server and owner. This covers gameplay and replication only. Local evidence is in `output/trio-reload-24/results.csv` from batches `car-reload-net-3il9n4zz` and `car-reload-net-6ld6s22o`.

### Different weapons in all three seats (2026-12-24)

Run `python Tools/RunTest.py -n 3 -- Tests/car_reload_network.py --mixed --fleet` and repeat with `--lag 80`. Each player used each of the nine weapons in each seat across 27 distinct triples per car and network setting. All 216 moving rounds passed in headless Development TestZone on loopback with unowned cars 10, 11, 12 and 18. The server measured 0.760–1.303 s of simultaneous loading over 7.27–18.64 m during scripted driving. All 648 owner checks matched server ammunition after exit.

Local report `output/mixed-reload-24/results.csv` records full module hashes for batches `car-reload-net-1c2gqqkq` and `car-reload-net-9ch907mf`. Cars 10 and 11 without added lag used module 52527874ec7b. All other runs used 55f1a838fd7f. Each session required identical modules on all three peers.

## Trunks in the game

In the driver's seat, the E key opens and closes the trunk. Most boots open to 68°. The Proxity Hauler opens the two rear doors and the Ironhorn Goliath lowers the tailgate.

To test the boots in the Bay, create `output/fleet-boots` and start the game with `-ShadyportWalkthrough -ShadyportShoulderTest -FleetBootCheck`. Check one `FLEET_BOOT PASS` line per car and the closed, halfway and open captures.

## Driving posture · 18 December 2026

The approved proposal is **04 Desportiva**. In the garage GT, the original proposal moved the seat back 7 cm, lowered it 4 cm and raised the steering column 7.9 cm. The adjustment in Unreal now aligns the cushion with the pelvis and moves the backrest away from the torso. The driver's spine leans 12° more, with compensation in the neck. The [profile of each car](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDrivingPose.h) positions the head and the rim in relation to the chassis and the feet in relation to the pelvis. The passengers keep their seats. The modular backpack is hidden while driving.

The Lambo uses the flat-bottomed steering wheel of its own cabin. The rim, the red mark, the spokes and the controls turn together. The driver's seat follows the new alignment of the spine. The update of the driver's bones stays active when the bodywork covers the character, including on the client of a van.

When re-exporting the interiors, check the part ranges in ShadyportFleetMeshes.cpp, the lateral orientation of the steering wheel, the hands on the rim and the height of the eyes through the window. Test the studio GT and the garage one separately.

With the steering wheel centred, the hands sit 16° above the 9 and 3 o'clock positions. The arms, the palms and the fingers follow the rotation of the rim around the axis of the column. The visual range is 42° to each side. When moving it follows the simulated steering and, when stopped, it follows the driver's input. The tilt and the dimensions of the rim vary with the model. The steering wheel and the driver follow the same suspension. The car keeps the displayed angle until the end of the frame so that the hands use the same value, even when the bone calculation finishes after the physics.

To check in Unreal in game mode, get in as driver in the TestZone and bring the car to a stop. Run `Shadyport.TestSteering -1`, `Shadyport.TestSteering 0` and `Shadyport.TestSteering 1` separately. The test releases the steering key automatically. The `STEERING` lines measure the angle, the distances from the fingers to the grip and the proximity of the visible mesh to the rim. Also confirm the contact with the seat in profile. In the network trial, reset the Lambo during a corner with the measurement active. The test compares the rotation of the component with the angle stored for the current frame. After the reset, the value from the previous corner is no longer a reference.

### Passengers · Desportiva 04

Every car has a front right seat. In the Auroch, Tartan, Stern and Ironhorn a third occupant travels behind the front passenger. The others have two seats. The passengers follow the suspension of the cabin, put away the backpack and rest their hands next to their thighs. The angle of the legs depends on the room for the feet. Only the driver follows the steering wheel.

In the TestZone, the network trial uses two Unreal instances in game mode with `-RenderOffscreen`. After `Shadyport.TestSteering road N` on the host, use `Shadyport.TestPassenger 1` or `Shadyport.TestPassenger 2` on the host, wait for replication and start `Shadyport.TestPassenger sample` on both players. The client drives with `Shadyport.TestSteering road sample`. Check both corners, the attachment to the bodywork, the position of the hip, the height of the clothing in relation to the expected cushion and the angles of the knees and elbows. The trial assigns the seat directly and does not assess entry through the door.

### Driving off ledges · 19 December 2026

In the TestZone solo, `Shadyport.TestLedge` checks the fall, the landing, continuing on the road and stopping against a wall. The eight car models passed, including the Thunder, at 600 cm/s on steps of 35 and 120 cm (16/16, simulation at 60 Hz), and the 48 cases of `Shadyport.TestRamps` in Development without rendering. Validating replication is missing. The motorcycles are outside this trial.

In Bahia solo, in Development, Shadyport.TestNorthWall tries the Thunder on the 1 m ledge next to the North Wall objective. On 19 December 27 descents passed (9 paths at 14.4, 43.2 and 86.4 km/h) and 4 passes of 40 m along the road in both directions. The trial resets the speed in each frame on the ground and measures the result of each step. The capture of the extended route at X=5085 cm confirmed the contact with the facade at Y=-19600 cm. The exact position of the original image is approximate.

### Rollover in free flight · 19 December 2026

During the rollover, gravity acts on the centre of mass estimated from the height of each model. The actor's origin is 73 cm from the ground. The orientation is integrated with quaternions on all three axes. In free flight the angular momentum is conserved in world coordinates. The angular velocity can vary because the inertia is different on each axis.

The contacts with the ground use the tyre tread and the corners of the collision boxes of each model. The position and the speed of the contact point determine the impulse and the change in rotation. The roof, the door areas and the tyres have their own friction and bounce. The doors are approximated by the side faces of the cabin. The inertia, the exit impulse and the contact coefficients are estimates. Side obstacles still use the driving collision.

In the TestZone, `Shadyport.TestRollover` tries 30, 60 and 120 Hz on the eight cars, to both sides. At 120 Hz it requires consecutive samples of free flight, simultaneous rotation on all three axes and contact. It compares the displacement of the centre with gravity and checks the conservation of angular momentum. In the `ROLL_FREE` log, the contact mask adds wheel (1), door (2), roof (4), remaining bodywork (8) and side block (16). Visual and network assessment is missing.

In the trial of 19 December at 17h13 in Development solo without rendering, 138 cases passed, including the 48 rollovers. Of the 16 routes at 120 Hz, all recorded rotation on the three axes and impacts in the door area, 14 on the roof and 4 on the tyres. Each route can include several areas.

### Diagonal exit from the ramp · 19 December 2026

In the cars, the average climb under the wheels and the lateral tilt speed carry over into the flight when support is lost at the edge. The rotation slows in the air. The motorcycles keep their own behaviour.

In `output/rollKeys5/patio.log` (Development 8613, Yard solo without rendering) 217 cases passed. `Shadyport.TestEdgeFlight` launches the Lambo at an initial 97 and 110 km/h and 18° towards each edge. In the 12 cases at 30, 60 and 120 Hz it conserved the angular momentum in free flight and recorded contact in the door area. At 110 km/h the maximum tilt sampled in the air was 62.6° to 65.5°. The 42 recovery trials of models 1 to 7 also checked the blocking of the combination held since the fall and the start of the rotation within 100 ms of a new input. The Urus did not take part in these 42 trials. Confirming the visual presentation, the keyboard and the network is missing.

### North Wall with the full fleet · 19 December 2026

In Bahia, `Shadyport.TestNorthWall` now goes through the ten models, including the two motorcycles. The garage Tidal GT got stuck on the oblique ledge at 14.4 km/h. The descent checks the advance and the fall separately when the chassis touches the top. If the contact persists when moving away, it tests up to 1 cm of clearance above and ahead. The motorcycles use the fall on the steps and keep the reading of both axles on continuous ramps.

Development solo, without rendering, at 60 Hz. 270 descents and 40 passes on the road passed. The speed is reset on the ground at each frame and the trial requires each step to keep more than 80%, without damage, with the landing completed. In the TestZone 20 descents with a stop against a wall (ten models) and 48 ramp routes (eight cars) passed. Multiplayer and the remaining Bahia roads are still to be checked.
## Bahia roads and local network · 19 December 2026

The chassis tests the clearance at the asphalt joints before applying damage. The climb only goes ahead with room for the vehicle. In Bahia, `ShadyportRoads::JoinRoads` adjusts the Marina pieces and the accesses to the Cais and the Morro during the assembly of the world. It does not change the saved map. The supports and the connections to the terrain still have to be reviewed visually.

In Development without rendering, `Tests/bay_roads.py` covered 437 sections in both directions with ten models. Each section starts stationary at the initial position and receives 54 km/h at each step on the ground at 60 Hz. 8 556 of 8 740 attempts passed, against 5 794 before the adjustments. There remain 174 failures on the move or on arrival and ten starts without ground in Ribeira. There are overlaps with escarpments, terraces and buildings in Porto Este, Gaia Este, Transversal de Gaia, Ribeira and Morro. The test keeps these cases as failures.

With `--network`, a client drove connected to a local host. The ten models passed in North Wall, Ferro, Marina, Colina, Cais and Gaia. The validation compares the movement received by the client with the arrival on the host. These 60 cases do not cover the whole solo route or Internet latency.

On the Transversal de Gaia, 40 additional passes completed the 415 m in both directions at Y=759.55 m and Y=761.50 m. The second line is already off the asphalt. The axis at Y=754 m is still blocked. In Porto Este, the offsets at Y+3 m and Y+6 m kept the collisions. Starting one metre closer on each axis in Ribeira recovered the initial ground, but kept the collision. These trials do not replace the original route.

## Five Bahia zones · 20 December 2026

The pending items of 19 December are resolved on the routes tried. In the assembly of the world, ShadyportRoads adjusts the relief of Porto Este and Gaia Este, reduces the terraces of the Transversal, removes the buildings on the line of Ribeira and Morro and smooths the ramps. The initial reading of the wheels recognises the slope of the asphalt under the centre of the vehicle. The saved map remains intact. The visual review of the cut-outs and supports is pending.

Development without rendering, module 8536, ten vehicles. The 437 sections passed solo in both directions (8 740 attempts). On a local network, with a host and a client accelerating, 320 attempts passed in the five zones and 20 on the connection to the Gaia climb. The client sample closest to the server's arrival was less than 81 cm away in each case. This measurement does not describe the divergence during the route.

### PortoGaia · 21 December 2026

The PortoGaia plan replaced the Bay. The 17 earlier sections no longer serve to test this map. The generator reads `Assets/Mapas/PortoGaia/planta.json`. The `--five` option selects the Porto and Gaia waterfronts, the Rua dos Tanoeiros, the Subida da Ponte and the Rua das Caves. There are 30 sections, covered separately in both directions by each of the ten vehicles. Without `--five`, the test uses all the streets in the plan.

Use `python Tools/RunTest.py -n 1 -- Tests/bay_roads.py --five` solo and `python Tools/RunTest.py -n 2 -- Tests/bay_roads.py --five --network` on a local network. The test reads the garage models and checks contacts with the road before the network arrival, even when there is no damage.

With `--kerb` instead of `--five`, the test extends the last section of the two waterfronts up to the pavement. The 12 cm kerb hit the underside of the motorcycles. The game checks the clearance above and ahead before allowing the passage. The descent allows the rear to rest on the top of the same pavement.

The Spark 600 and the Wind RS lost support at sloping joints in the old Bay. When a wheel reading is missing over a sloping deck, the motorcycle uses the slope of the ground under the centre. The test on the flat streets of PortoGaia does not reproduce that slope. The extension of the GaiaSubida_005 bend was left out because the ramp no longer exists.
