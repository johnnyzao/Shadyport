# Vehicle identity

## Fleet driving · 21 December 2026

The player selected Lambo B and requested the same driving model across the garage, including motorcycles. It is the default for all ten driven vehicles on every map. The temporary End binding and A/B speedometer suffix have been retired. Use `Tools/Shadyport.ps1 Live -TestZone -DoorLineup` for the first nine vehicles or the TestZone car catalogue for any model. `-DriveRamps` starts seated in the Lambo.

The geometry and response coefficients in `ShadyportRoadDynamics.h` are gameplay tuning. `ShadyportRoadStep.h` advances the speed-dependent steering, three forward gears, braking, combined tyre forces, load transfer, drag and rear lock at up to 1/240 s per step. The previous suspension sample supplies the support and compression of each wheel. Thunder splits rear drive between tandem axles. Wind RS and Spark 600 use two contacts, the bike fork and bank geometry, a lateral demand limit and rear contact steering during a wheelie. Airborne input cannot redirect travel. Vehicle damage, occupancy, ejection and driverless coasting remain separate. The server owns movement, collision, contact, damage and occupancy. See the network section below for owner prediction.

| Vehicle | Nominal km/h | Handling |
| --- | ---: | --- |
| Bica | 65 | Short wheelbase and fast steering |
| Wharf | 75 | Rear drive and softer compression |
| Thunder | 90 | Six wheels, longer steering response |
| Apex | 110 | Front-biased static load |
| Regent | 120 | Rear drive and greater yaw inertia |
| Tidal GT | 130 | Rear drive and quick turn-in |
| Lambo | 150 | Approved B calibration |
| Wind RS | 135 | Longer wheelbase and steadier steering |
| Spark 600 | 105 | Shorter wheelbase and faster steering |
| Urus | 110 | Separate load and torque distribution from Apex |

Development checks in TestZone include `Shadyport.TestRoadDynamics` (ten models, left/straight/right at 30, 60 and 120 Hz, brake to rest, wheelie on the straight), `Shadyport.TestRamps`, `Shadyport.TestRollRecovery` and `Shadyport.TestRampThrottle`. For keyboard input on a network client use `python Tools/RunTest.py -n 2 -- Tests/Walkthrough.ps1 -Scenario Coast -Pair -Render -NoCapture -Extra "-RoadInput=8"` with the garage ID. FleetNet compares panel-specific damage on the host and replicated health and mesh hashes across peers.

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

## Control in flight and recovery on the move · 21 December 2026

On both motorcycles, Shift raises the front and Ctrl lowers the front in flight. Shift keeps the same force with or without W. The two tilt keys together cancel each other out. W and S act on the pedals and A/D only allows turning with support on the ground. When moving on the ground, Shift asks for a wheelie when the speed allows it. The inputs use the rebindable driving actions. The angular velocity responds progressively according to the mass and the wheelbase. The tilt is limited to 34° longitudinally and 30° to each side. The trajectory of the centre follows the jump. On contact with the ground, the tyres and the ends of the fairing count.

In the cars, the steering acts on the front wheels and the throttle moves the driven wheels even on their side or upside down. The free rotation is visual and gives no traction to the roof. Recovery can be requested while the car is already on its side or upside down, even when moving. The assistance needs contact with the ground. When there is sliding, the orientation of the vehicle can change and the direction of rotation is relative to the chassis.

Recovery with W and A/D applies slower rotation and progressively reduces the horizontal speed during the support. On tilted jumps, the loss of lateral support passes to the impact calculation even if the wheels have already left the edge. The additional damping only acts with tyres on both sides within reach of the suspension.

In the TestZone, Development 6924, 391 solo trials without rendering passed in `output/bikeFlight5/patio.log`. They include 36 flights of the two motorcycles, 96 recoveries and six landings of the Lambo from 104 km/h with 18° of tilt to each side at 30, 60 and 120 Hz. These six cases start in flight and check that driving resumes after two seconds. The inputs were simulated directly on the vehicles.

## Contact at the crest and load-based suspension · 21 December 2026

In a rollover, the contact of the corners is complemented by a sweep of the oriented boxes of the bodywork. This way, the join of two planes can support the middle part of a door or the roof. The mirrors remain outside the boxes.

The springs and the damping use the game tuning mass per support and the load distribution. The Thunder distributes the load over the three axles. The motorcycles have 16 cm of extension and 13 cm of compression at the wheels and keep the vertical speed when leaving the ramp. To climb a kerb they check the height of the top, the clearance above the chassis and the passage ahead.

In the TestZone, Development 9507 solo, 301 cases passed in `output/crestFleet3/patio.log`. They include 32 falls on the side up to the first contact at the crest, 60 head-on passes of the ten vehicles and six kerb tests. The Wind RS and the Spark 600 crossed 6 and 12 cm and stopped at 30 cm at about 23 km/h. The native capture `output/crestShot2/crest.png` shows the first contact of the Lambo on the high ramp. It does not cover all the angles, the city routes or replication.

## Starting at the wheel · 20 December 2026

The server blocks acceleration and reverse for 1.5 seconds whenever someone takes the wheel of a car, including when getting back in or changing seat. Steering and brakes remain available. The car keeps its inertia and, if the player keeps the throttle held down, it sets off without needing to press again. On the Wind RS and the Spark 600, the block lasts 1.2 seconds (`BikeIgnitionSeconds`) whenever the player takes over the driving. The recordings in `Assets/Vehicles/Audio/Motorbikes/*_KeyStart.wav` extend the cadence of each starter motor, keeping the original pitch, click and combustion. They are imported with `Tools/Audio/import_bike_key_start.py`.

In the seven cars, the engine catches after 1.5 seconds, when the server unlocks the throttle (`CarIgnitionSeconds`). The `*_KeyStart.wav` recordings in `Assets/Vehicles/Audio/Engines/` extend only the starter motor. The initial click and the transition to the running engine are heard once, at the original speed and pitch. If the wait changes, also adjust the WAVs and import them again with `Tools/Audio/import_key_start.py`.

## Garage acceleration · 19 December 2026

In `FleetProfile`, the curve per variant already includes the intended effect of weight and traction. The Apex and the Regent both weigh 1.40 times the GT. The Apex takes advantage of all-wheel drive off the line and loses strength earlier. The Regent, with rear-wheel drive, recovers better from 50 to 100. The three sports cars of relative mass 1.00 differ in engine power. The braking keeps the previous calibration.

| Variant | 0–50 km/h | 0–100 km/h | Top speed |
|---|---:|---:|---:|
| Original GT (0) | 1.88 s | 5.05 s | 130 km/h |
| Apex (4) | 2.00 s | 6.06 s | 110 km/h |
| Regent (5) | 2.04 s | 5.59 s | 120 km/h |
| Tidal GT (6) | 1.75 s | 4.67 s | 130 km/h |
| Lambo (7) | 1.40 s | 3.59 s | 150 km/h |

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

Each wheel has a spring and a shock absorber. The travel in relation to the bodywork goes from 12 cm of extension to 10 cm of compression. The Thunder uses six supports and the motorcycles use two in line. When the height difference exceeds the travel, the low wheel can lose contact. The tuning is still under assessment.

In the TestZone solo, `Shadyport.TestWheelTravel` measures both sides of each ramp in the eight cars at about 23 km/h, plus the in-line pass on the two motorcycles. `Shadyport.TestRamps` checks the centred passes of the cars at three speeds. The Development run of 19 December passed 36 and 48 cases, respectively, without rendering. Visual and network assessment is missing. To drive manually, `Shadyport.DriveRamps` places the player in the Lambo in front of the highest ramp.

**Arcade driving requested on 16 December 2026.** The reference is GTA V (FiveM). It replaces the realistic table of 14 December. Approved by the player on the same day.

| Class | Model | GTA V reference | Relative mass | 0–100 km/h | Top speed | Reverse | 60–0 km/h | 100–0 km/h |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Entry-level compact | Bica | Brioso | 0.73 | 4.2 s | 165 km/h | 48 km/h | 10.5 m | 28.7 m |
| Supercar | Tidal GT | Comet | 1.00 | 3.1 s | 194 km/h | 55 km/h | 7.9 m | 21.8 m |
| Sports SUV | Apex | Toros | 1.40 | 3.3 s | 197 km/h | 56 km/h | 7.9 m | 21.8 m |
| Sports sedan | Regent | Schafter V12 | 1.40 | 3.5 s | 196 km/h | 54 km/h | 6.7 m | 18.4 m |
| Van | Wharf | Speedo | 1.48 | 6.6 s | 169 km/h | 47 km/h | 10.6 m | 29.2 m |
| Jeep | Thunder | Dubsta 6x6 | 2.95 | 4.7 s | 152 km/h | 49 km/h | 10.5 m | 28.6 m |

Values calculated with the game model in a straight line, with steps of 1/120 s. The braking uses **S**, without reaction time. Mass only counts in collisions.

<a id="comportamento"></a>
## Behaviour

- **Tyres.** The drive force, the drag, the grip, the peak angle, the steering lock and the inertia come from the `handling.meta` of each reference, published in [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps). The shape of the curves, the braking and the steering aids are ours, because the GTA V code is not public.
- **Cornering without the handbrake (under assessment).** In the garage cars with intact tyres, the steering comes in more slowly at high speed. If the rear steps out, keeping the throttle on and releasing the steering can leave the car spinning. A brief correction should stabilise by itself. After a demanding corner at high speed, the assistance returns progressively as you slow from 76% to 62% of top speed. Countersteer and undo the correction as the car straightens. Easing the throttle also helps, at the cost of speed. The motorcycles, the punctures and the drift with Space keep their own rules.
  - **Loss of grip under acceleration (20 December, under assessment).** In the normal profile, the rear loses more grip when you insist on the throttle in a fast corner. The additional loss depends on the model, the lateral load and the drift angle. It only grows above 40% steering and when the car is already rotating in the requested direction. Releasing the throttle or countersteering removes that additional loss. The experimental comparison profile keeps its tuning.
  - **Corner entry.** Brake in a straight line before a tight corner. At high speed, the lateral limit in g is 1.35 on the Bica, 1.45 on the Wharf, 1.40 on the Thunder, 1.28 on the Apex, 1.55 on the Regent, 1.75 on the Tidal GT and 2.10 on the Lambo. The additional loss starts at 57% of top speed, or 68% on the Regent and the Tidal, and grows over 28 percentage points. Even if the bodywork rotates, the trajectory opens. Braking with the steering already turned also limits the rotation. The help in manoeuvres returns progressively as speed drops.
  - In Development solo, use `Shadyport.FleetHandling 2` for the default integration, `1` for the previous experiment and `0` for the previous steering. With `0`, use `Shadyport.BicaDrift 1` to compare with the approved drift of the Bica. The test `Tests/FleetCornering.cpp` measures the trajectory by the sum of the orientation and the slip on IDs 1 to 7.
  - **Fast corner exit.** The additional load starts to accumulate above 82% of top speed with more than 65% of steering and throttle. To affect the recovery you have to exceed about 85% of top speed and sustain the corner. When the steering is released, the car keeps part of the rotation even when the initial slip is small. Countersteering unloads the rear. To repeat the case of the Regent at 100 km/h in the TestZone, use `-Extra '-CornerSlip -BendExit'` in the following test. It releases A after 1.5 s of cornering and confirms that the Regent straightens without countersteering.
  - To repeat in the TestZone, use `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra '-CornerSlip' -NoCapture`. The test puts the car at 125 km/h, turns with W+A until it exceeds 21° of drift, releases A for 0.65 s and presses D until it drops below 6°. It checks the recovery after 1.2 s. The test in `Tests/rules.cpp` compares holding the throttle, correcting and decelerating in both directions at 30, 60, 120 and 240 Hz.
  - In `Tests/rules.cpp`, the eight cars do one second of cornering flat out, at top speed and after braking to 55 km/h. The mean radius is measured by the distance covered and the change in direction of the velocity.
- **Normal drift (W + Space + A or D).** The throttle keeps the drift going. On the garage Tidal GT (ID 6) and the Apex, the rear responds earlier and opens more. The opposite key takes the car to the other side.
- **Drift and drop (without W, Space + A or D).** The driver releases the throttle, locks the rear wheels and turns. On the Tidal GT the rear regains support as the angle increases. On the Apex the previous response stays.
- **Tuning under assessment, 20 December.** In a normal corner, the Regent releases the rear later in changes of direction, the Tidal GT keeps more speed under acceleration and the Lambo changes trajectory faster. The test in `Tests/rules.cpp` separates the three manoeuvres at 95 km/h and compares high speed at the top speed of each model.
  - In the Yard, use `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra "-CurveModel=6 -CurveDrop" -NoCapture`. Use `-CurveDrift` to accelerate with the handbrake or only `-CurveModel=6` to turn. IDs 4, 5, 6 and 7 correspond to Apex, Regent, Tidal GT and Lambo. The Regent reverses the steering after a third of a second in the normal corner.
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

The car always moves, even with all its wheels on their rims. Values for the Tidal GT, flat out.

| Wheels on rims | Deviation in one second, hands off, at 60 km/h | Turning in one second | Drifting on its own | Top speed |
| --- | ---: | ---: | ---: | ---: |
| None | 0° | 80° | — | 194 km/h |
| One front | 7.1° | 65° to the punctured side, 68° to the other | — | 174 km/h |
| One rear | 4.7° | 83° | — | 174 km/h |
| Two rear | 4.3° | 68° to 88° | Up to 6° | 154 km/h |
| Four | Varies | 44° to 71° | Up to 21° | 112 km/h |

- **Driving.** The punctured wheel drags, pulls the steering to its side and loses grip. With only one punctured tyre the car pulls away, but does not drift on its own.
- **Four punctures.** The rear lets go by itself, now to one side, now to the other. The maximum drift ranges from 11° on the Thunder to 29° on the Bica. Whoever corrects the steering keeps the heading within 5°.
- **Drift with Space.** It stays between 42° and 44°. The pace drops from 53 to 39 km/h with all four on rims.
- **Thunder.** The two rear wheels on each side share the effect.
- **Sound.** A shot on a whole tyre gives only the thud on the rubber. The air only comes out in the burst. After that, shots on the rim sound like sheet metal. The bare rim is heard from the side that was punctured. In the recording of the game output, that side was 5 to 6.5 dB above the other between 1 and 9 kHz. With all four on rims, the sides differ by 0.1 dB. The [origin of the sound](../../Assets/Vehicles/Audio/Rim/README.md) is next to the file. The tyre squeal drops with each wheel lost. The burst comes from the position of the wheel and alternates between four variants.
- **Armouring.** It belongs to the car. It is fitted and removed in **K → Vehicles → Armored tires**, on the nearest car. Changing the tyre set restores all four. No car comes armoured from the factory.
- **Repair.** Assign the Estiva kit (Dockhand) to slot 3 or 4 of the quick bar. With the inventory closed, press the slot key while standing still with your feet on the ground. If you move, the repair is cancelled and you keep the kit. The repair takes 6 seconds and can be started from any side of the stopped car, up to 1.8 m from the limits of the bodywork. The bonnet opens automatically during the repair and returns to its previous position when it finishes or is interrupted. The kit restores the integrity to 100% and repairs windows, tyres, bodywork, engine and tank, keeping the armouring. It works even with integrity at zero, provided that the car has not exploded. Returning to the garage and changing model also restore the tyres. Returning to the garage keeps the armouring.
- **Repair over the network.** The other players see the bonnet open, the tool in the hand and the repair gesture. On 17/12/2026, `Tests/DamageNet.ps1 -Repair` passed in the TestZone with a Bica, a local dedicated server and two clients, also with `-LagMs 80`. The observer confirmed the closing of the bonnet and the end of the gesture both on cancelling by movement and on completing. The server only consumed the kit on completion.

**What comes from GTA V.** Each tyre has its own health. It counts as punctured below 1000 and as burst at 0 ([ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Entities/Vehicles/VehicleWheel.cs)). The game distinguishes the punctured tyre from the wheel on its rim ([SET_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyreBurst.md), [IS_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/IsVehicleTyreBurst.md)). Bulletproof tyres are a vehicle option ([SET_VEHICLE_TYRES_CAN_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyresCanBurst.md)). There are FiveM servers that use [a separate script](https://forum.cfx.re/t/free-release-tyre-damage-force-vehicle-to-stop-when-tyres-have-popped/4818319) to stop punctured cars. From that we concluded that, by default, they keep going. In Shadyport the intermediate state does not exist, by the player's decision.

**What is our estimate.** We did not find documentation on the number of shots or on the forces that GTA V applies to the punctured wheel. The 4 and 12 shots, the percentages and the deviation were tuned in our model. The drift with four punctures follows the player's description. Our armoured tyres end up giving way, because the request was for them to last longer.

The rules are in [ShadyportTyres.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportTyres.h). The network trial runs with `Tests/TyresNetwork.ps1` and the sound recording with `-ShadyportRimProbe -ShadyportAudioProbe=<pasta>`.

## Heights by category

Total height above the ground, in centimetres, with antennas and wings included. The game's bodies are wider than the real ones, so each target starts from the proportion of the reference and is adjusted to the size of the model.

| Class | Model | Before | Now | Real reference | GTA V / FiveM |
| --- | --- | ---: | ---: | --- | --- |
| Supercar | Tidal GT | 135 | 145 | Porsche 911 Turbo S, 131 | Comet 134, Zentorno 124 |
| Entry-level compact | Bica | 142 | 156 | Volkswagen up!, 150, and Fiat 500, 153 | Brioso 155, Blista 147 |
| Van | Wharf | 205 | 228 | Ford Transit Custom, 200 to 237 | Speedo 218, Burrito 213 |
| 6x6 jeep | Thunder | 271 | 300 | Mercedes G 63 AMG 6x6, 221 | Dubsta 6x6 231 |
| Sports SUV | Apex | 175 | 198 | Lamborghini Urus, 164 | Toros 185, Baller 187 |
| Sports sedan | Regent | 165 | 188 | Mercedes-AMG S 63, 152 | Schafter 154 |

The Regent and the Apex exceed the references on purpose. The player is 182 cm tall and, in third person, sees from 181 to 194 cm above the ground depending on the tilt of the view. Below that the cars look low. Around 204 cm visible gaps open over the Apex's wheels. The GTA V measurements come from the model boxes in [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps).

The values are in [ShadyportFleetHeight.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportFleetHeight.h). The same function raises the bodywork, the windows, the collisions, the dents and the heads of the occupants. The wheels, the sills and the low bumpers keep their position. The `.fvc` files keep the original measurements.

## Tidal GT · Maré GT

The base garage and the Bay use identifier 6 for the approved Tidal GT. The Bica keeps identifier 1 and is still the starting car. The original studio model keeps index 0. In the Admin menu, choose the garage entry to use the new version.

The Tidal uses the `Supercar` driving class, with a 2.92 m wheelbase. The front and rear tracks measure 1.74 m and 1.86 m. The height profile keeps the original scale. The cabin windows are divided into four independent panels.

To generate `tide.fvc` and `tideBay.fvc`, run `node Tools/export_tidal.mjs` in the root. The exporter reads `tide.glb` and `motor.json` from `Assets/Vehicles/Models/Tide/`. An optional argument gives a destination folder to compare the files without replacing the fleet's.

With `UE_ROOT` set and the Development editor compiled, `python Tests/fleet_network.py --development --tidal` tests the Tidal and the Bica entering the same local server.

## Regent

The Regent has a wheelbase of 3.164 m. The garage and the Bay use identifier 5. The Bica is still the starting car.

See the [garage and the controls](../OpenBay.md#garagem-da-base), the [driving profiles](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) and the [fleet catalogue](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).

## Seats and changing seat

When the driver gets out, the wheel is left empty and the passengers keep their seats. Inside the car, **Q** (the weapon toggle action, rebindable in **Keys**) opens a mini HUD with the car's seats. Free seats are chosen with **1**, **2** and **3** or with the mouse and a click. Q or Esc close it without changing. The server refuses occupied seats. If the driver changes seat while moving, the car keeps rolling without a driver.

The mini HUD follows the inventory: the same veil, the cards with the colour rising from the base and the keys in the footer. Green is free, gold is your seat and the occupied ones are dimmed with the name of whoever is in them. The images come from [model_seats.py](../../Assets/Interface/HUD/Seats/model_seats.py) and are imported with `Tools/import_seat_pictures.py`.

From outside, E takes the first free seat, starting with the wheel. Interactions in reach, such as the trunk, a revive or the bag, come first. Inside, a tap on E works the trunk and holding it leaves the car. The two actions can be split in **Keys**. The code is in [ShadyportSeats.cpp](../../Source/Shadyport/Gameplay/Vehicles/ShadyportSeats.cpp) and the network test runs with `python Tests/seats_network.py`.

## Trunks in the game

In the driver's seat, the E key opens and closes the trunk. The Bica, the Apex and the Regent open to 40° and the Tidal GT to 35°. The Wharf opens the two side doors at the rear and the Thunder lowers the tailgate of the box.

To regenerate the panels of the five models other than the Tidal, run `node Tools/export_fleet_panels.mjs`. The Tidal keeps its own exporter. To test the six models in the Bay, create `output/fleet-boots` and start the game with `-ShadyportWalkthrough -ShadyportShoulderTest -FleetBootCheck`. Check the six `FLEET_BOOT PASS` lines and the closed, halfway and open captures.

## Driving posture · 18 December 2026

The approved proposal is **04 Desportiva**. In the garage GT, the original proposal moved the seat back 7 cm, lowered it 4 cm and raised the steering column 7.9 cm. The adjustment in Unreal now aligns the cushion with the pelvis and moves the backrest away from the torso. The driver's spine leans 12° more, with compensation in the neck. The [profile of each car](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDrivingPose.h) positions the head and the rim in relation to the chassis and the feet in relation to the pelvis. The passengers keep their seats. The modular backpack is hidden while driving.

The Lambo uses the flat-bottomed steering wheel of its own cabin. The rim, the red mark, the spokes and the controls turn together. The driver's seat follows the new alignment of the spine. The update of the driver's bones stays active when the bodywork covers the character, including on the Wharf's client.

When re-exporting the interiors, check the part ranges in ShadyportFleetMeshes.cpp, the lateral orientation of the steering wheel, the hands on the rim and the height of the eyes through the window. Test the studio GT and the garage one separately.

With the steering wheel centred, the hands sit 16° above the 9 and 3 o'clock positions. The arms, the palms and the fingers follow the rotation of the rim around the axis of the column. The visual range is 42° to each side. When moving it follows the simulated steering and, when stopped, it follows the driver's input. The tilt and the dimensions of the rim vary with the model. The steering wheel and the driver follow the same suspension. The car keeps the displayed angle until the end of the frame so that the hands use the same value, even when the bone calculation finishes after the physics.

To check in Unreal in game mode, get in as driver in the TestZone and bring the car to a stop. Run `Shadyport.TestSteering -1`, `Shadyport.TestSteering 0` and `Shadyport.TestSteering 1` separately. The test releases the steering key automatically. The `STEERING` lines measure the angle, the distances from the fingers to the grip and the proximity of the visible mesh to the rim. Also confirm the contact with the seat in profile. In the network trial, reset the Lambo during a corner with the measurement active. The test compares the rotation of the component with the angle stored for the current frame. After the reset, the value from the previous corner is no longer a reference.

### Passengers · Desportiva 04

The eight cars have a front right seat. The third occupant travels behind the front passenger, in the right side seat, in both GTs, the Bica, the Wharf, the Thunder, the Apex and the Regent. The Lambo has two seats. The passengers follow the suspension of the cabin, put away the backpack and rest their hands next to their thighs. The angle of the legs depends on the room for the feet. Only the driver follows the steering wheel.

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
