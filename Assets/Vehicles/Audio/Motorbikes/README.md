# Motorbike engines · 20 December 2026

Under review. The 14 layers were heard in isolation. Listening in the game and the player's approval are separate steps.

## Mechanical references

- Wind_RS follows the [BMW R 1300 RS](https://www.press.bmwgroup.com/global/article/attachment/T0449763EN/631225#page=32), a 1300 cm³ twin-cylinder boxer. Low pulse and present valves.
- Spark_600 follows the [Yamaha XJ6](https://global.yamaha-motor.com/news/2008/0909/xj6s.html), a 600 cm³ inline four. Tighter pulse and higher-pitched intake.

The sounds are interpretations generated in ElevenLabs Sound Effects v3. Four requests with automatic duration, influence of 30% and loop off. The balance went from 7218 to 6950 credits, a consumption of 268. The files in Originals preserve the first two variants of each request. The 8 s variants correspond to the start-up, the 5 s ones to the engine under load.

## Requests

Each request joins the description of the motorbike, an action and the recording phrase, separated by a space.

- BMW R 1300 RS sport touring motorcycle, 1300cc flat boxer twin, heavy distinct even exhaust pulses and dry rattling valve gear, deep throaty bark.
- Yamaha XJ6 street motorcycle, 600cc inline four, silky tightly spaced pulses, smooth bright high harmonic whine and clear raspy exhaust.

Actions

- Short electric starter whirr, engine catches immediately then idles steadily for four seconds.
- Stationary engine already running held at constant 4500 rpm under steady load for five seconds, fixed pitch throughout.

Recording

- Authentic close exhaust microphone recording, dry isolated motorcycle only, no wind, no traffic.

## Editing

WAV PCM 16 bit mono at 48 kHz. Start lasts 2.14 s and plays once. The six continuous layers per motorbike close with a constant power crossfade of 180 ms, except Shift with 120 ms.

- Start-up 2 in Start, Idle and Shift. The first variant already had the engine running. Shift uses the attack of the engine after it catches, to follow the torque cut.
- Load 1 in Torque and Exhaust with the same position and playback speed, with a 490 Hz low-pass on the exhaust. Bass isolates the lower pulse.
- Load 2 in Intake, with the intake filtered between 430 and 4900 Hz.
- The playback speed of Torque, Exhaust and Intake was multiplied by 1.55 on the Wind and 2.16 on the Spark before modulation by the game. The revs in the requests serve as artistic guidance and are not measurements of real engines.

## Integration and review in the TestZone

The 14 layers are imported in /Game/Shadyport/Audio/Engines. PCM check of the 14 assets PASS. In Development, solo in the TestZone, FleetEchoTest and FleetGearTest PASS.

When listening to the two 10.41 s passes of the Unreal mix, the Wind has a lower and more separated pulse. The Spark rises with a more continuous and higher-pitched sound. Both stand out over the ambience and lose intensity as they move away. The captures include ambience and start with a short attack. They do not allow the complete start-up or every gear change to be assessed from the driver's perspective.

The listening copies in output/bike-audio-1220/ are Wind_RS.wav and Spark_600.wav. The originals FleetEcho_8.wav and FleetEcho_9.wav have eight PCM channels at 48 kHz. The conversion assumes the usual 7.1 layout, keeps the fronts and adds the centre and the two surround channels of each side at −3 dB. The LFE channel is silent. A common gain of 0.68032 was applied to both mixes to avoid saturation. There were no cuts, compression or individual normalisation.

The review covers these two solo passes. The player's assessment and the network comparison are still missing for a global approval.
