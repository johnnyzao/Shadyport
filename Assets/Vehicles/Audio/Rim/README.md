# Sounds of the punctured tyres

## Bare rim on asphalt

Loop heard when the tyre falls apart and the wheel runs on the metal. The game plays it on each side of the car with wheels on the rim.

| File | Content |
| --- | --- |
| [RimRoll-ElevenLabs.mp3](RimRoll-ElevenLabs.mp3) | Original take, 5 s |
| [RimRoll.wav](RimRoll.wav) | Game loop, mono, 48 kHz, 16 bit, 4.65 s, −20 dBFS RMS |

- **Origin.** Generated on 16 December 2026 in ElevenLabs with `eleven_text_to_sound_v3`, at the player's request. It is the second of four takes, generation `mkdsezKBQDExiIz8QGmg`.
- **Request.** «Bare steel car wheel rim rolling and grinding on rough asphalt at steady speed, harsh metallic scraping with a fast rhythmic clatter, gritty, dry, close-mic, mono, no engine, no music»
- **Choice.** It was made by measurement, because it had the most stable level and more energy between 1 and 4 kHz. The player approved the sound on 16 December 2026.
- **Editing.** Conversion to mono, cut below 70 Hz, boost above 2.6 kHz, smoothed level and crossfade of 350 ms.

## Burst

It plays once when the tyre goes from good to punctured, at the position of the wheel. The four variants alternate.

| Game file | Burst | Air |
| --- | --- | --- |
| [TyreBurst1.wav](TyreBurst1.wav) | [burst3](TyreBurst-ElevenLabs-burst3.mp3) | [air1](TyreBurst-ElevenLabs-ar1.mp3) |
| [TyreBurst2.wav](TyreBurst2.wav) | [burst1](TyreBurst-ElevenLabs-burst1.mp3) | [air3](TyreBurst-ElevenLabs-ar3.mp3) |
| [TyreBurst3.wav](TyreBurst3.wav) | [burst2](TyreBurst-ElevenLabs-burst2.mp3) | [air2](TyreBurst-ElevenLabs-ar2.mp3) |
| [TyreBurst4.wav](TyreBurst4.wav) | [burst4](TyreBurst-ElevenLabs-burst4.mp3) | [air4](TyreBurst-ElevenLabs-ar4.mp3) |

- **Origin.** Generated on 16 December 2026 in ElevenLabs with `eleven_text_to_sound_v3`. The player asked for it to be done with Opus instead of Astra 6.3.
- **Burst request.** «Single car tire blowout: one sharp explosive rubber bang with a deep punchy body, immediately followed by a fast burst of pressurized air rushing out and a short flapping of torn rubber, then silence. Starts instantly, dry, close-mic, outdoors, no gunshot, no engine, no skid, no music»
- **Air request.** «Loud violent rush of pressurized air escaping from a torn car tire, strong broadband hiss at full force from the first instant, quickly losing pressure and fading over one second, with loose rubber flapping fast in the airflow. Dry, close-mic, no bang, no explosion, no engine, no music»
- **Editing.** The air comes in 18 ms after the burst and loses strength and treble. The flapping of the rubber is a volume variation that slows down from 32 to 6 times per second. Mono, 48 kHz, 16 bit, 1.35 s, peak at −1.5 dB.
- **Listening.** The assembly was checked by measurement. The player approved the sound on 16 December 2026.

## Shot on an intact tyre

Replaced on 24 December 2026 by the ElevenLabs take the player chose (`eleven_text_to_sound_v3`), in four variations of 0.4 s. Import only these with `-only=TyreHit`.

Until then, `TyreHit1` to `TyreHit4` were the first 80 ms of the impacts approved in [PaineisV4](../PanelsV4), `Tyre1` to `Tyre4`. Only the hit on the rubber remains, with no change of volume or timbre. The cut falls in silence, before the puncture and the air release. The originals stay in the archive. The origin of these four is that of the PaineisV4 bank, not ElevenLabs.

## Licence of the ElevenLabs sounds

The account was on the free plan when the sounds were generated. The [sound effects terms](https://elevenlabs.io/sound-effects-terms) only allow commercial use if the plan includes it, and the [price table](https://elevenlabs.io/pricing) shows the commercial licence from Starter upwards. Before selling or monetising the game, the rights must be confirmed with ElevenLabs or the sounds generated again on a paid plan. It is not confirmed whether changing plan covers sounds already generated.

The import to `/Game/Shadyport/Audio/Rim` is done with [import_rim.py](../../../../Tools/Audio/import_rim.py).
