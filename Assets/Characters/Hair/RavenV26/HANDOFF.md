# Raven V26 • procedural silver bob

Approved Blender source for the fitted Tactical head. RavenHair.py is the generator. RavenV26.blend is a standalone hair-only scene including the control object, curves and generator text. The game has no Blender or Python dependency. The source does not load another hairstyle. The private body, material and reference controls are not included here.

## Edit or regenerate

Use Blender 4.5.15. For edits, append the curves and Raven Hair Controls into a copy of the approved rest scene with Fitted body in the original world frame, facing negative Y. Run RavenHair.py from the Text Editor. This replaces only the object tagged raven_generator=bob_v1. Keep seed 217, 880 locks, 54 fibres, 28 samples, part 0.49 cm, lift 1 and length 1 for the approved version. A different head requires new guides and scalp validation. Keep the hair-only file separate from the fitted scene. Regenerating roots requires the body. Exporting the stored curves does not.

## Rebuild on the Shadyport workstation

From the repository root run .\Assets\Characters\Hair\RavenV26\Export.ps1 -Run raven-v26-build with a fresh output name. Requires Blender 4.5.15, VS 2022 Build Tools and the Alembic and Imath SDKs bundled with UE 5.9. The writer emits linear, non-periodic curves with per-point diameter and groom_color. Direct Blender Alembic emitted an incompatible knot array on this workstation. Do not ignore importer ensures.

Export.py inverts the Tactical fit and writes (-Y,X,Z) in centimetres for the existing Groom_Raven_Wolfcut socket. It blends the front layer over the crown for Unreal, scales fibre diameter by 0.745 and retains 16 points per strand by maximum chord error. The source retains all 28. No authored root UV or simulation guides are required by the current shader. Verify new shaders independently.

Prepare a complete isolated FitLab copy next to the generated ABC, omitting Content/Groom_Raven_Wolfcut.uasset. Import only there. Run the copied Import.py through Tools/RunTest.py -n 1 with UnrealEditor-Cmd, the project, -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -PLUGIN=<absolute-path-to-copy>/FitLab.uplugin -EnablePlugins=FitLab,HairStrands,AlembicHairImporter -run=pythonscript -script=<absolute-path-to-copy-of-Import.py>. Check the mounted directory and empty destination first. The importer assigns M_RR12_Hair and RavenVersion=V26. Expect 47,520 curves, 4,752 generated guides and 807,840 engine curve vertices. Inspect front, profile and rear, then run the skill regression. Keep the private control outside tracked content and verify the installed hash in a fresh process. Groom_Raven_Wolfcut is a stable object path, not a version check.

## Local installation and verification • 2026-12-21

Historical installation record (the active path is now /FitLab/Groom_Raven_Wolfcut).

Installed in the private Tactical/Optimized/FitLab/Content/Rigid12.uasset slot. Backup in Optimized/Before-V26-Rigid12.uasset. Keep the optional layer and saved visibility unchanged. The bare Hero(1) preset hides hair, while the existing live profile shows it. No release package was built.

- V26 SHA-256 A4A9D2A1E2D6AC4B20B83A3410D63FB453A15EEB238A6CAFDBAEC42343E81E63, 12,009,239 bytes. Previous SHA-256 98629CD9C17BD3087EC19F77FD78B44E15BC32B100832DF1A8E568B00F64D8B8, 31,523,616 bytes.
- Source exports reproduced identical fibre buffers. Maximum polyline simplification deviation 1.305 mm before engine resampling. A fresh isolated import completed with zero errors. The material and socket are unchanged.
- Development Wardrobe at 1280 × 720, RTX 3060 Ti. See output/raven-live26 for six-block CSV tests. Original baseline/control2/control3 median frames 6.63/6.58/6.81 ms, V26 final/repeat 6.78/6.60 ms. With additional concurrent load, verifyLive V26 median/p95 34.98/38.07 ms and verifyOld original 43.49/61.23 ms. Both recorded 178 draw calls. Concurrent use varies. Do not extrapolate to multiplayer or isolated FPS.
- Installed profile probe PASS 9 steps, hair benchmark PASS 60 steps. Confirmed live Development Wardrobe mounted private FitLab and attached Rigid12. Saved choices, switching, packet round trip and visibility tested locally. No network session or distance performance claim.
