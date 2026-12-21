# FUGA · Lambda

## Impacts 02 · Rutura

[HTML gallery](../../../../../Docs/Identity/Impacts02/index.html#MK4A) · [Credits](../../../../../Docs/Identity/Impacts02/credits.txt)

Open the HTML file in Chrome from the repository. **Ouvir 25 s** presents head and body in isolation, repeats both with the MK4A and ends with body followed by head in the second take. In **Ouvir par**, the selectors let you combine proposals with any weapon. **Comparar 5** goes through the same zone in the five versions. **Anterior** keeps the Seco pair for comparison only. The previous versions are not part of the choice.

| Start | Pair | Head | Body |
| --- | --- | --- | --- |
| 0 s | Rutura | Snap and short projection | Compression and fabric |
| 5 s | Pressão | Longer low burst | Deep thump |
| 10 s | Rasgo | Quick break with fibres | Fabric tearing |
| 15 s | Polpa | Splashes and longer drops | Wet, muffled impact |
| 20 s | Bruto | Two snaps close together | Heavy thump with a tear |

## Integration and sources

The game uses Estalo for the shots of the seven weapons and for the four materials. Polpa was approved for head and body. The reloads use the nine approved WAVs of Direto 06, with mechanical recordings and occasional Polpa texture. The reload keeps the original speed of the WAV and adjusts the start to the duration of the animation. The [sound identity of the weapons](../../../../../Docs/Identity/Weapon-Sound.md) holds the complete selection and the sources.

Run `import_pulp.py` with the Unreal `pythonscript` commandlet to import the reloads from the identity archive. The importer confirms the SHA-256 of the WAVs, imports in PCM and compares the samples exported by Unreal. Use `-FugaVerifyWeaponAudio` to verify the saved assets. The option `-FugaIncludePolpaImpacts` adds the four impact WAVs from `Docs/Identity/Impacts02/bank.js`. The script `pulp_reload.py` produces the historical version that serves as a reference in the selection.

The practice bank and the gallery bank have different formats. The practice imports 200 assets through `Assets/Weapons/Shipyard/Audio/Lambda/import_ue.py` from the bank created by `Assets/Weapons/Shipyard/Audio/Lambda/studio.py`. The gallery shares the Estalo tracks between the five proposals and changes only the two takes of each zone. The files in `Assets/Weapons/Shipyard/Audio/Lambda/Gallery/` are production templates.

## Verification

From the Shadyport root, use Python 3.11 or later with NumPy and SciPy. The browser test requires Playwright and Google Chrome.

```powershell
python -B Tests/test_lambda_audio.py
python -B Tests/test_impacts.py
node Tests/echoes_preview.cjs Docs/Identity/Impacts02
```

The [reproduction instructions](../../../../../Docs/Identity/Impacts02/how-to-run.txt) explain how to repeat the Dock 07 capture and generate the audio in a working folder. The 56 Unreal sequences are in `seq/` and the index in `frames.js`.

## Mastered (13 December 2026)

`Mastered/` holds the shots (`Lambda0_shot*`), the surface impacts (`Lambda0_wall/metal/glass/wood`) and the Polpa impacts (`Pulp_body/head`) that are imported in `/Game/Shadyport/Audio`. They were exported from Unreal and mastered with `Tools/Audio/master_loudness.py`: gain, limiter with look-ahead at -1 dBFS and at most 12 dB of peak reduction. The momentary loudness targets (BS.1770, mono in the centre, unity gain) are -13.5 LUFS for the shots, -21.5 LUFS for the surface impacts and -19.5 LUFS for the Polpa impacts. The playback gain depends on the sound and the distance. In Unreal, the fixed input gain is ×2. The compressor and the limiter at −1.5 dBFS act before the **Master volume** control.
