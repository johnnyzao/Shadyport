# FUGA · Support V2 sources

The thirteen mono 24-bit PCM takes at 44.1 kHz in this folder are the assembly sources. The output for the game is in the sibling folder `ApoioV2`, with 28 mono 16-bit PCM WAVs at 48 kHz. Only `EngineLoop`, `GT_Skid` and `SFX_Harbour` use continuous playback.

## Assemble again

At the FUGA root, run `python -B Tools/Audio/render_support.py`. To compare with the published bank, add `--out output/apoio-verificacao` and compare the SHA-256 of the WAVs with those in the `ApoioV2` folder. The assembly uses Python, NumPy and SciPy, the K-weighting filter of `Tools/Audio/master_loudness.py` and the [CC0 recordings of objects and fabric](../../../Weapons/Shipyard/Audio/Lambda/Foley/README.md) by Brian MacIntosh and Iochi Glaucus. The wind generation uses the fixed seed 987.

Each effect has a maximum momentary loudness target in a 400 ms window. The generator shows that value, the peak estimated by 4× oversampling and the start of the SHA-256. Short effects include padding silence in the measurement. The render does not add that silence to the WAV. The three loops are joined with a constant power overlap inside the clip.

## Generation of the takes

`foley.json` and `porto.json` hold the descriptions, seeds per take, weights revision, GPU and parameters of Stable Audio 3 Small-SFX Base. The first session also generated a car horn, discarded because the Horn event marks the ferry. The file used is `ferry.wav` from the second session. To regenerate the sessions, follow the [installation and the licence conditions](../../../../Tools/Audio/README.md) and run in PowerShell at the FUGA root.

```powershell
.runtime/audio/.venv/Scripts/python.exe -B Tools/Audio/generate_foley.py Tools/Audio/support_prompts.json --out output/apoio-verificacao/foley --seconds 4 --steps 32 --seed 4180
.runtime/audio/.venv/Scripts/python.exe -B Tools/Audio/generate_foley.py Tools/Audio/support_porto.json --out output/apoio-verificacao/porto --seconds 4 --steps 32 --seed 4305
```

Inference can vary between CUDA environments. Use the archived takes to rebuild the original bank. The generator keeps the weapon sounds, reloads, eliminations and ballistic impacts. `Equip` and `Hurt` are independent of `Latch`. The vehicle contacts use `GT_Glass` and `GT_Metal`. Destruction uses `GT_Wreck` and landing uses `GT_Landing`.
