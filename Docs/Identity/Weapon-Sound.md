# Shadyport · Sound identity of the weapons

**Direto 06 · Approved on 13 December 2026.** The match uses the nine WAVs of [Direto 06](WeaponSounds/Reloads-Direct.zip) in the Shipyard reloads. These files are the mandatory reference for the sound of the weapons. Before creating, reviewing or integrating audio, listen to the originals and consult the [full selection](WeaponSounds/Reloads-Selection.zip).

## What to preserve

1. **Proximity and weight.** The contact sounds close to the player. Use recordings of objects with a clear attack, a short body and a natural tail that dies away before the next gesture. The wet texture of Polpa gives occasional weight to the touch. Listen to the MK4-A.
2. **Silence between gestures.** Each sound has to correspond to a visible movement. Keep the space between contacts. Avoid continuous glove or fabric friction, running ratchets, scrapes and clicks without a gesture. Listen to the R-880 and the long pause of the AWX.
3. **The same material in both directions.** The removal and the insertion have to sound like two actions of the same object. Vary the order and the strength of the touches, keeping the body, the resonance and the length of the tail. On the KA-47, the approved insertion is the one from revision 04. Revision 06 preserves it sample by sample and gives the removal the same colour, with a lighter secondary touch 16 ms after the main one.
4. **Controlled highs.** The click has to be distinguishable without standing out as a tinkle. If a touch comes out shrill, isolate the recording responsible and correct that contact. On the MK4-A and the KA-47, the box closing replaced the sharp click. Keep the attacks and the dynamics of the other gestures.
5. **Rhythm and fidelity.** For the nine existing sounds, import the complete original WAV, in 16-bit PCM, mono, at 48 kHz. Keep the number of samples, the silences and the tail. Use unity pitch and gain in the resource and leave the playback volume to the game mix. Preserve the source dynamics and playback at 1×. The gallery's volume matching serves only to compare proposals.

For new sounds, listen to the equivalent gesture in the bank before choosing the takes. Compare the two sounds in isolation at the same perceived volume and then in the rhythm of the animation. Confirm the result in Unreal in first and third person. Check above all whether the contacts are synchronised, whether the transition between gestures is clean and whether repetition tires the ear. A new interpretation only replaces the reference after the player's approval.

## The nine files of the match

The marks indicate the contact frames of the Dock 07 capture at 24 frames per second, numbered from zero. The assembly is quantised at 48 kHz, with 2 000 samples per frame. The peaks of the recordings may fall a few milliseconds either side of the mark. The duration includes the final slack of 140 ms.

| File in the ZIP | Model and gesture | Marks | Duration | Samples |
| --- | --- | --- | ---: | ---: |
| `01-vaga.wav` | MK4-A | 6, 20 | 1.29 s | 61 920 |
| `02-brasa.wav` | PX9-S | 5, 16 | 1.06 s | 50 880 |
| `03-salina.wav` | R-880 · cycle | 4, 9 | 0.69 s | 33 120 |
| `04-salina-vazio.wav` | R-880 · empty entry | 1, 4, 9 | 0.69 s | 33 120 |
| `05-falesia.wav` | AWX | 8, 25, 29, 33 | 1.63 s | 78 240 |
| `06-duna.wav` | KA-47 | 7, 23 | 1.47 s | 70 560 |
| `07-norte.wav` | MX7 | 4, 14 | 0.95 s | 45 600 |
| `08-basalto.wav` | GR-12 · cycle | 6, 11 | 0.87 s | 41 760 |
| `09-basalto-vazio.wav` | GR-12 · empty entry | 1, 6, 11 | 0.87 s | 41 760 |

On the R-880 and the GR-12, the empty entry has an initial touch of its own. Use the file that matches the state of the game. The original listening session shared the same image capture between the two versions of each model.

The AWX also plays `Shipyard_AWX_BoltCycle` after each shot with rounds left (24 December 2026): the bolt back at 0.79 s and closed at 1.03 s after the shot, at the gain of the reload. It is the approved `AWX_Bolt.wav` with its two contacts moved to the gesture, which the player preferred over five new ElevenLabs takes.

Other players hear the standard reload take at the weapon user's position. Gain falls linearly from 0.75 to silence at 20 m, measured between pawns. Playback follows the replicated reload deadline and stops on interruption. The owner keeps the local mix and empty-magazine variants. Round counts remain private. Reloads do not add a visual sound indicator.

### Shots and dry fire

On 24 December 2026 the player chose the shot and the dry fire of the nine weapons. The sources are `Assets/Equipment/Weapons/<ID>/Audio/Chosen/<ID>_Shot.wav` and `<ID>_Empty.wav`, mono PCM16 at 48 kHz.

- **Dry fire:** a short bright click and a quieter second one. One sound per class (assault rifles, pistols, submachine guns, shotguns, sniper), all at the same level in the game mix.
- **Shot:** the previous shot with a deep body under the crack. MX7 and AWX have new ElevenLabs takes (`eleven_text_to_sound_v3`) instead. The KA-47 was redone the same day at the player's request: its earlier shot whole, with more depth under it and slightly softer highs. The MK4-A, R-880 and GR-12 then got the same treatment over their own earlier shots. The other five were compared with it and kept as they are.
- The files already compensate the gain of each weapon and the compressor of the mix. Do not normalise them.
- The player's own shot never drops when it hits or kills. That dip (5 dB on a hit, 12 dB on a kill) was removed at the player's request on 24 December 2026. Do not bring it back: if a confirmation gets covered, adjust the confirmation.
- Import only these with `Tools/Audio/import_weapon_shots.py`. Add `-ShotsVerify` to only compare the packages with the sources.

### Importing and checking in Unreal

The [reload importer](../../Assets/Weapons/Shipyard/Audio/Lambda/import_pulp.py) uses the Direto 06 ZIP and validates the nine names and their SHA-256 hashes. The internal names `Pulp_reload*` keep the links from the match and Dock 07 to the existing resources.

In the Shadyport root, with `UE_ROOT` set to the Unreal 5.9 installation, the following command **only checks** the installed resources. It reopens each SoundWave, compares the exported samples with the original PCM, checks direct loading into memory and confirms the pitch and volume of the resource at 1. The Unreal 5.9 exporter goes through floating point, so the export comparison allows one 16-bit quantisation step.

```powershell
$script = (Resolve-Path 'Assets/Weapons/Shipyard/Audio/Lambda/import_pulp.py').Path
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$script" -NullRHI -unattended -NoSound -NoLiveCoding -ShadyportVerifyWeaponAudio
```

To restore the nine reloads, run the same command without `-ShadyportVerifyWeaponAudio` and add `'-ini:Editor:[AudioImporter]:EnableUEWavComp=False'`. This parameter stores the source WAV in the resource without the editor's internal transformation and lets you compare its content with the WAV in the ZIP. Check again in a second run with `-ShadyportVerifyWeaponAudio`. The expected result is `SHADYPORT_DIRETO_PCM PASS 9 verify_only=True`. The check of the samples complements listening in a match.

## Identity selection

The [comparison archive](WeaponSounds/Reloads-Selection.zip) keeps the other four proposals and the previous version. Each folder contains the same nine names from the table. For a direct comparison, listen to the same file in each folder. **Only Direto 06 is approved for the reloads in a match.**

| Mix | What you hear |
| --- | --- |
| Direto 06 | Close contact, with little sustain and clear pauses. It is the production standard. |
| Cinema | More low-end weight and a brief room reflection. |
| Polpa | Wet compression in the foreground and a muffled tail. |
| Trinco | Ratchet and more prominent clicks. |
| Camurça | Fabric in the foreground and a damped closing. |
| Anterior | The reload that preceded the selection, kept apart from the five proposals. |

The shots and the contacts with wall, metal, wood and glass keep **Estalo**. For head and body impacts, the choice is **Polpa** from [Impacts 02](Impacts02/index.html#vaga). That approval applies to the impacts. The reload archive also has an interpretation called Polpa, kept for comparison. Consult the [Lambda sources](../../Assets/Weapons/Shipyard/Audio/Lambda/README.md) and the [impact credits](Impacts02/credits.txt).

## Checking and reproduction

- [Direto 06 · SHA-256 per WAV](WeaponSounds/Direct-06.sha256) contains the checksum of the complete file, including the header. The approved ZIP has SHA-256 `d250e931fffa20016a1a74a7ada6a8d493997119cc4955b80c17b7d19a126781`. To check an import that rewrites the header, compare the PCM data and the format with the extracted WAV.
- [Selection · 45 WAVs](WeaponSounds/Reloads-Selection.zip) includes `Selecao.sha256`, the credits and the generation parameters. The samples are those of the original listening session, with no volume matching baked in.
- [Sources and assembly](WeaponSounds/Sources.zip) preserves the recordings, the five locally generated foley originals, the recipes, the scripts and the project dependencies used in the assembly. [Credits and licences](WeaponSounds/credits.txt) document the study phase. The later approval of Direto 06 is recorded on this page.

The production combined buckle, ratchet, fabric, objects and fruit with local takes from Stable Audio 3 Small-SFX Base on the RTX 3060 Ti. The descriptions, the seeds and the model revision are in `FoleyCUDA/generation.json`. To reproduce the selection, use the WAVs already archived in `FoleyCUDA/`. The assembly needs neither the graphics card nor a new generation.

1. Extract `Sources.zip` to an isolated folder inside `output/` in the Shadyport root. Work in the extracted folder, next to `LEIA-ME.txt`.
2. Use Python with NumPy, SciPy, PyAV and pyloudnorm. The reproduction was verified with Python 3.13.15, NumPy 2.4.4, SciPy 1.18.1, PyAV 17.1.0 and pyloudnorm 0.2.0.
3. Run `python -B Assets/Weapons/Shipyard/Audio/Lambda/reloads_preview.py --out output/recargas`. The five ZIPs and the listening bank are placed in `output/recargas/` inside the copy. The bank also contains the Anterior version.
4. Check the SHA-256 hashes of the WAVs against the manifests. The original bank `banco.js` of Direto 06 on Windows has SHA-256 `25bbd9fb52196bf595e1087780cd91e4d5ddde227a7e2a35fe38ca28d1048472`. The rebuilt ZIPs may have different internal dates. Preserve the approved archive and clean up the temporary files of the check.
