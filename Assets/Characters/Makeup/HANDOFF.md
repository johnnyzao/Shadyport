# Raven cosmetics

## Wardrobe and match • approved revision 2

In the private Development installation, choose Raven → Makeup. Original and None preserve the two legacy states. Right and left cycle through them and seven styles. Select a style to show separate eyeshadow and lipstick palettes. The first swatch restores the approved neutral black for that channel. Saving stores the existing Makeup, Shadow and Lips fields with RavenPaintVersion=1 in Wardrobe. Older female profiles ignore the retired cosmetic indices and retain HideMakeup. The packet size and the male catalogue are unchanged.

The approved source is the local study in output/raven-makeup-study/revision2. UnrealPrepare.py pads each RGB mask to 4096 × 2048 without resampling. The channels are liner, shadow and lips. UnrealImport.py uses SHADYPORT_PAINT_SOURCE and an isolated private /FitLab mount with M_RavenFaceLayers. It creates M_RavenFacePaint and T_Paint_* only on an empty target. Reopen with -RavenPaintVerify to check the saved packages. Keep every generated texture and package private. The wardrobe falls back to the original toggle without the optional installation.

For regression testing use the queued Development Menu test with -ShadyportWardrobe -RavenShots=<absolute test folder in output> -RavenPaint -RavenModules. Check all seven masks, save and reload, undo, colours, clean skin, the original look and combinations with independent markings. The test profile is isolated.

## Original Blender study • revision 1

In review. No game asset, profile, clothing, mesh, groom or live instance changed. The scripts are the editable originals. Keep all generated images, masks and captures private under ignored output/raven-makeup-study. Do not distribute Humanoit derivatives. No external generation, tracing, uploads or spending. The shared material catalogue has no fitted cosmetic masks. The private Raven layers remove the original makeup but do not provide interchangeable designs.

## Reproduce from the Shadyport root

Run in PowerShell with Blender 4.5, OpenCV, Python, Pillow and NumPy.

    $fit = (Get-Item "$HOME/Humanoit/PrivateAssets/*-Fit10-Blender/Fit12/* Fit 12.blend").FullName
    python -B Assets/Characters/Makeup/Build.py
    blender -b $fit -t 6 -P Assets/Characters/Makeup/Render.py --
    blender -b $fit -t 6 -P Assets/Characters/Makeup/Render.py -- V26 Breakwater Marked
    python -B Assets/Characters/Makeup/Check.py
    python -B .agents/skills/shadyport-customization/scripts/appearance.py raven-makeup-study

The process opens the original read-only in a temporary Blender session and never saves it. Build reads cleaned native Fit12 region 7 or scar region 5 and reconstructs the heart from its own original support. A feathered outer transition joins the private PBR patch to the Blender skin. The native face window is x 1024–3583 and y 1152–3199 in the 8192 × 4096 atlas, top-down. Each 2560 × 2048 RGB mask stores linear coverage of fixed liner, adjustable shadow and adjustable lipstick. None is all zero. Apply to a fresh clean base, shadow first, then liner, then lips. The existing normal and roughness remain independent. Select the corresponding scar normal and roughness when needed. Use a separate iris material and preserve the linked scar/white eye option. Do not assign new saved indices from this study.

## Review

Collection.png shows the clean control, Switchblade (split wing), Quill (three tapered strokes), Breakwater (interlocking angular planes), Afterhours (one-sided smoke), Masquerade (pointed theatre silhouette), Solstice (copper arc and constellation) and Undertow (double lower wave). The first five reinterpret the supplied references in order. The last two are independent proposals. Angles.png shows the same portraits at −42°, 0° and +42°. Layers.png adds independent recolours, a synthetic darker tone, the scar and heart, and read-only V26 hair with 47,520 strands. All cameras use the same orthographic scale of 0.193 m, the Fit12 studio lights, six Cycles samples and denoising.

Visual check found continuous wings and aligned lip corners at all three angles. The opaque liner partly covers the scar where they cross. The checked clean map matches region 7 byte for byte. The two colour swaps affect disjoint supports. measurements.json and hashes.json identify masks and renders. records.json compares study identifiers only. HideMakeup=1 suppresses the built-in makeup before the new overlay. These records do not represent game profile or undo tests.

The studio uses source brows and the blue iris, not the current black gameplay defaults. No in-engine evidence, animation, compression, LOD, profile migration, multiplayer or performance claims. Wardrobe and TestZone validation, player approval and integration are pending.
