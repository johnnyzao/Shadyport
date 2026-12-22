# Shadyport · Damage by distance and time to kill

Decision of 19 December 2026. The Shadyport values below govern the [profiles by zone](../DamageByZone.md).

## How to read the balance

The first impact happens at 0 ms. For an integer damage D, the shots needed are (100 + vest) / D rounded up. The nominal TTK is the number of intervals between those shots multiplied by the fire interval in ms. With D equal to zero there is no kill. Armour absorbs point for point. The simulation adds up the contacts per target, limits the total of each shot and rounds only once. The effective loss never exceeds the health and vest that remain.

The reference of about 450 ms on the torso corresponds to four rifle shots. The important thresholds for 100 health are 25, 20 and 17 damage for four, five and six shots. The curve is continuous before rounding. The TTK changes in steps when a threshold is crossed. With a full vest there are more thresholds.

## Approved curves

Each pair gives head/upper body in points. The upper body joins torso and arms, and the tables below call it torso. Between columns the value is interpolated linearly from the end of the initial plateau. The legs follow the same proportion. After the last point the final damage is kept, within the range of the trace.

| Model | Initial plateau | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---|---|---|---|---|---|---|
| MK4-A | 35/30 up to 40 m | 35/30 | 35/30 | 32/26 | 29/23 | 26/21 | 23/18 |
| KA-47 | 35/28 up to 45 m | 35/28 | 35/28 | 32/26 | 30/24 | 28/22 | 25/19 |
| MX7 | 24/17 up to 15 m | 21/14 | 16/10 | 12/7 | 9/5 | 8/5 | 8/5 |
| VX-9 | 21/15 up to 12 m | 18/12 | 13/8 | 10/6 | 8/4 | 7/4 | 7/4 |

The MK4-A favours close combat. The KA-47 has less spread and at 150 m needs four head hits against five for the MK4-A. The MX7 saves ammunition and has the advantage on the torso at 35 m. The VX-9 recovers faster from a miss and kills with five head shots in 240 ms up close. At 35 m both already lose on the torso against the rifles.

## Shotguns

Since 22 December 2026, both fire eight pellets in a ring with an empty centre. From the hip, the ring is 0.041 rad on the axes and 0.024 rad on the diagonals, plus up to 0.02 rad at random on each axis. Aimed, it is 0.010, 0.0062 and 0.0049 rad. The server limits the trace of both to 20 m for players and bots. Damage per pellet drops linearly to zero at 20 m, including on the limbs. Rounding can cancel an impact shortly before the limit.

| Model | Head/torso per pellet | Full damage | Cap per target | 8 pellets at 5 m | 8 pellets at 12 m |
|---|---|---|---|---|---|
| R-880 | 15/14 | up to 8 m | 110 | 110/110 | 80/75 |
| GR-12 | 9/7 | up to 10 m | 65 | 65/56 | 58/45 |

Damage per pellet was lowered so that a full hit keeps the previous total. Six pellets on the torso deal 84 with the R-880 and 42 with the GR-12. All eight from the R-880 can eliminate without a vest. The GR-12 needs two shots with all eight pellets, or three if any miss. The full damage distance does not guarantee eight contacts. The pose, the movement, the position of the aim and the silhouette change the result. A full vest prevents elimination in a single shot.

## Secondary and precision

The semi-automatic PX9-S fires every 50 ms. Up to 18 m it deals 16 damage to the head, 12 to the torso and 9 to the legs. Damage decreases linearly up to 45 m, where it stays at 13.5/10/7.5 before rounding (14/10/8 per shot). The AWX keeps 150/95 over its whole range. One bullet to the head eliminates without a vest. The mandatory reload between shots lasts 2.8 s and rules out using the 820 ms interval as the real time of a second impact.

## Verification

The code lives in ShadyportRules.h, ShadyportFpsRules.h and ResolveAttempt. Tests/DamageBalance.cpp and Shadyport.TestDamageZones in the TestZone share the ShadyportFalloffTest.h matrix. It checks head and torso at the eight distances, kills with 0 and 100 of vest and monotonicity in the three zones up to 200 m. The trial in the TestZone includes server shots. The ideal calculation excludes misses, reload, latency and per-frame quantisation. The normal range is 200 m for players and 45 m for bots.

## Reference shots and TTK on the torso

R-880 and GR-12 require a new press per shot, as do the PX9-S and AWX. The GR-12 stays at 250 ms, the Desert Hawk at 225 ms and the PX9-S at 50 ms. The four automatic models repeat while the button is held down. Each cell gives shots / ms. The asterisk marks cases where the initial magazine is not enough and the nominal time underestimates the real time. A dash means that the shot no longer deals damage.

### 100 health

| Weapon | Interval | 5 m | 12 m | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MK4-A | 146 ms | 4 / 438 | 4 / 438 | 4 / 438 | 4 / 438 | 4 / 438 | 5 / 584 | 5 / 584 | 6 / 730 |
| PX9-S | 50 ms | 9 / 400 | 9 / 400 | 9 / 400 | 10 / 450 | 10 / 450 | 10 / 450 | 10 / 450 | 10 / 450 |
| R-880 | 720 ms | 1 / 0 | 2 / 720 | — | — | — | — | — | — |
| AWX | 820 ms | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ |
| KA-47 | 150 ms | 4 / 450 | 4 / 450 | 4 / 450 | 4 / 450 | 4 / 450 | 5 / 600 | 5 / 600 | 6 / 750 |
| MX7 | 70 ms | 6 / 350 | 6 / 350 | 8 / 490 | 10 / 630 | 15 / 980 | 20 / 1330 | 20 / 1330 | 20 / 1330 |
| GR-12 | 250 ms | 2 / 250 | 3 / 500 | — | — | — | — | — | — |
| Desert Hawk | 225 ms | 3 / 450 | 3 / 450 | 3 / 450 | 3 / 450 | 3 / 450 | 3 / 450 | 3 / 450 | 3 / 450 |
| VX-9 | 60 ms | 7 / 360 | 7 / 360 | 9 / 480 | 13 / 720 | 17 / 960 | 25 / 1440∗ | 25 / 1440∗ | 25 / 1440∗ |

### 100 health and 100 vest

| Weapon | Interval | 5 m | 12 m | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MK4-A | 146 ms | 7 / 876 | 7 / 876 | 7 / 876 | 7 / 876 | 8 / 1022 | 9 / 1168 | 10 / 1314 | 12 / 1606 |
| PX9-S | 50 ms | 17 / 800∗ | 17 / 800∗ | 17 / 800∗ | 19 / 900∗ | 20 / 950∗ | 20 / 950∗ | 20 / 950∗ | 20 / 950∗ |
| R-880 | 720 ms | 2 / 720 | 3 / 1440 | — | — | — | — | — | — |
| AWX | 820 ms | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ |
| KA-47 | 150 ms | 8 / 1050 | 8 / 1050 | 8 / 1050 | 8 / 1050 | 8 / 1050 | 9 / 1200 | 10 / 1350 | 11 / 1500 |
| MX7 | 70 ms | 12 / 770 | 12 / 770 | 15 / 980 | 20 / 1330 | 29 / 1960∗ | 40 / 2730∗ | 40 / 2730∗ | 40 / 2730∗ |
| GR-12 | 250 ms | 4 / 750 | 5 / 1000 | — | — | — | — | — | — |
| Desert Hawk | 225 ms | 5 / 900 | 5 / 900 | 5 / 900 | 5 / 900 | 5 / 900 | 5 / 900 | 6 / 1125 | 6 / 1125 |
| VX-9 | 60 ms | 14 / 780 | 14 / 780 | 17 / 960 | 25 / 1440∗ | 34 / 1980∗ | 50 / 2940∗ | 50 / 2940∗ | 50 / 2940∗ |

## Validation of 20 December 2026

- Development, Unreal 5.9, TestZone in standalone mode with NullRHI. The damage falloff matrix passed and the 184 damage checks matched the expected results. They include six server shots at 5, 12 and 21 m, with confirmation of ammunition use. The radii of the seven pellets were checked in the 16 rotations of each weapon.
- The global zone trial failed on the shoulder check. The aim saw the head of the distant target, the line from the eyes crossed another character and the distant target was left with 100 health instead of 73. The glass check recorded pass-through failures on models 6 (12/13), 7 (7/11) and 8 (13/14). The criteria were kept.
- The independent C++ test passed 224 combinations of zone and protection, the grouped contacts and the curves. The times in the tables are nominal. The trial does not measure the real reload time, the latency of a match or the hit rate against a moving character.
