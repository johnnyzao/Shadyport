# Rebite · generic car

Three mono 16-bit PCM loops at 48 kHz. From the FUGA root, run `python -B Tools/Audio/render_rivet.py` with Python, NumPy and SciPy. The assembly reads only the sources in Assets and prints the SHA-256 of each WAV, the level, the peak estimated at 4× and the difference between the last sample and the first. It does not require the gallery or the test folder.

| File | Duration | RMS (dBFS) | Peak 4× (dBTP) | Join (PCM units) |
| --- | ---: | ---: | ---: | ---: |
| Engine.wav | 8.00 s | −20.61 | −9.92 | 21 |
| Road.wav | 5.77 s | −24.46 | −12.23 | 124 |
| Slip.wav | 6.00 s | −20.69 | −7.55 | 86 |

## Assembly and credits

Sound direction Rebite, FUGA study Mundo 12. Adaptation and synthesis by Codex. Local sources from the [Support V2](../../../Shared/Audio/SupportV2/) bank and [original takes](../../../Shared/Audio/SupportV2Sources/README.md). The bank documents the origin of the Stable Audio 3 Small-SFX Base takes in [foley.json](../../../Shared/Audio/SupportV2Sources/foley.json). The conditions of use of the original sources are preserved.

- **Engine** combines EngineLoop.wav with the grain of ApoioV2Fontes/engine.wav at 0.93× and a 43 Hz pulse with harmonics and modulation at a quarter of the frequency. The pulse closes a whole number of periods. The mix fixes the balance of the two takes close to the medium engine speed and lets load and pace control the whole.
- **Road** combines noise filtered at 130–930 Hz and 410–5200 Hz. The air has a fixed intermediate proportion in this loop. Local seed 1284.
- **Slip** adds an independent realisation of the road noise to GT_Skid.wav at 1.13× with amplitude modulation at 38 rad/s. The grain runs at a fixed speed within the loop.

The constant power transitions are inside the files. There are no timed road joints, ElevenLabs takes, collisions, projectile impacts or ambience in these three loops.

## Mix reference

With normalised absolute speed `v`, load `l` and slip `s` between 0 and 1, before distance and global volume, use the following parameters as a starting point.

| Loop | Linear gain | Frequency multiplier |
| --- | --- | --- |
| Engine | `(.35 + .30*v)*(.77 + .52*l)` | `.97 + 1.07*v + .48*l + .21*frac(3*v)` |
| Road | `.25*sqrt(v)` | `.32 + 1.5*v` |
| Slip | `.33*s` | `1` |

The check of the sources included two assemblies with identical hashes, PCM read-back and listening to two seconds before and after each join. A local 15-second simulation with acceleration, drift and return to idle measured −25.76 dBFS RMS and −11.25 dBTP. No clicks were heard at the joins. These values describe the WAVs and the reference simulation. The components, the attenuation and the final mix depend on the execution in Unreal.
