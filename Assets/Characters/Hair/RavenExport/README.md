# Isolated Unreal 5.9 study

Run Assets/Characters/Hair/RavenExport/Export.ps1 on the development workstation. The writer uses the V26 linear curve format and Tactical conversion, preserves the first segment and endpoints, and retains additional samples until maximum chord error is at most 0.5 mm. Only Crest simplified, with a 0.402 mm maximum. The other four retained all points. Colour multipliers follow the Blender study.

The private output/raven-hair-styles/export folder contains the Alembic files, per-file JSON hashes, FitLab copy, Import.log and Verify.log. Keep it local. Test.ps1 expects an isolated plugin with no candidate packages. Verify.ps1 reopens saved assets in a fresh process. Both confirmed the copied V26 control. Installed Rigid12 SHA-256 remained A4A9D2A1E2D6AC4B20B83A3410D63FB453A15EEB238A6CAFDBAEC42343E81E63.

| Groom | Engine curve vertices | Package bytes |
|---|---:|---:|
| RavenBuzz | 576000 | 8251585 |
| RavenSweep | 1252800 | 19253019 |
| RavenCurtain | 1376920 | 20025129 |
| RavenKnot | 1672800 | 25121434 |
| RavenCrest | 1064000 | 15674933 |

All five reloaded with individual metadata, expected strand counts and M_RR12_Hair. NullRHI verifies data only. The live wardrobe loads Rigid12 explicitly. No selector, game changes or runtime measurements were made. Review the Blender captures before any integration. Test rendered tint, fit, motion and frame time independently before shipping.
