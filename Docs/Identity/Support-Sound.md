# Shadyport · Support sound V2

Under review in Unreal 5.9, on 14 December 2026. The [inventory by package](Audio-Inventory.csv) includes the path, the function, the duration of the new WAVs, the loops and the SHA-256 of each package. There are 359 unique packages after the integration, including the MetaSound. The 16 earlier files identified as archive remain available in the technical catalogue. The match and the showroom objects use the new versions.

| Group | Bank resources | Behaviour |
| --- | --- | --- |
| Movement | Step1–4, Jump, Land | Cadence follows speed, without repeating the previous take. Quieter steps when crouching and suspended in the air. The intensity of the landing depends on the fall. |
| Character | Equip | Swap independent of Latch. Damage taken uses [three sounds of its own](../../Assets/Shared/Audio/HitTaken/README.md) since 24 December 2026; the four `Hurt` packages stay archived. Dock 07 uses Equip in normal mode. The A/B studies keep the historical takes. |
| Fleet · [Rebite](../../Assets/Vehicles/Audio/Rivet/README.md) | Engine, Road, Slip | Shared provisional engine, with replicated throttle load. Rolling and skidding follow the speed and the drift angle, even when getting out while moving. Range of 32 m. |
| Tidal GT · Support V2 | GT_Crash, GT_Glass, GT_Wreck | Collisions, scenery glass and destruction, all three replaced on 24 December 2026. Materials 11 keeps the separate treatment of projectile impacts. EngineLoop and GT_Skid remain as earlier sources. GT_Landing and GT_Metal have no confirmed driving trigger. |
| Ambience and objectives | SFX_Harbour, Siren, Horn | Removed from the game on 24 December 2026. The packages stay archived and nothing plays them. |
| Bag | CatchBag, SFX_CaseThrow, SFX_CaseCatch, SFX_CaseBounce | Throw, catch and bounce are silent since 24 December 2026. The packages stay archived. |
| Interface and training | SFX_MenuMove, SFX_MenuConfirm, Tap, Ping, Chime | Navigation outside the basement, purchase confirmation and MS_Pulse input. The vault drill no longer plays Ping and Chime. |

Takeoff stays local. After a jump or a fall without jumping, the server sends one impact to other players when the vertical drop is at least 15 cm, measured from the ledge or jump apex to the landing surface. Shorter drops produce no remote audio or visual cue. Local playback still uses the original speed threshold. The existing landing sample carries up to 18 m and the steps indicator up to 12 m, even for a stationary or crouched landing. Since 24 December 2026 only the player walking crouched hears their own steps. Other players receive neither audio nor a visual cue, even at point-blank range. Standing footsteps carry up to 12 m below 540 cm/s and 18 m at or above that speed, measured between bodies. The HUD uses 8 m and 12 m respectively. Dock 07 simulates footsteps. The Bay uses the character's movement. The one-shot effects use direct PCM. The engine, the harbour and the skid use loops. The WAVs add up to 3.37 MiB. This value measures the source files, not the consumption at runtime.

## Production and validation

The [sources, credits and assembly instructions](../../Assets/Shared/Audio/SupportV2Sources/README.md) accompany the [28 WAVs](../../Assets/Shared/Audio/SupportV2). The import uses a closed list of names and checks the PCM re-exported by the engine, with a tolerance of one quantisation level per sample. The Tap entry keeps the original path to preserve the MetaSound connection.

In the project root, with UE_ROOT pointing to Unreal 5.9, run in PowerShell. To import changes remove only the argument -ShadyportVerifySupport. The check below does not save packages.

```powershell
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/Audio/import_support.py" -NullRHI -NoSound -NoLiveCoding -unattended -nop4 -ShadyportVerifySupport
python -B Tests/test_support_audio.py
```

The mix trial uses the arguments -ShadyportInventory -ShadyportAudioProbeSupport and -ShadyportAudioProbe=<pasta isolada em output>. It records eight seconds of the main output and ends the test session. The sequence covers confirmation, swap, two footsteps, collision and engine. Listening to the sequence does not cover all the conditions of a match.
