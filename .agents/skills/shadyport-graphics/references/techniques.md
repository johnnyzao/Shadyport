# Choice by effect and cost

| Need | First experiment in Shadyport | Limit to check |
|---|---|---|
| Metal, paint, wood | PBR with base color, roughness, metallic and normal. Share a master material and instance parameters for variants of a weapon. | Confirm in light and shadow. Many static variants increase shader permutations. |
| Rust, graffiti, damp | Masks, vertex painting for broad stains and local decals on the wharf. | Painting depends on vertex density. Measure decal overlap. |
| Stonework and mouldings | Trim sheets for repeated edges, atlas for small pieces. | Reserve margins in the mipmaps and confirm resolution up close. |
| Cobbled pavement | Normal or bump first. Compare POM only up close and at a grazing angle. | POM adds samples per pixel. Kerbs, silhouettes and steps need geometry. |
| Fences and vegetation | ISM/HISM for repeated modules. Compare LOD per object, HLOD for distant sets and Nanite on eligible meshes. | Measure visibility, memory and the cost of masked materials. Preserve interaction and the mandatory route of each family. |
| Indirect light | Compare precomputed GI for fixed spaces with Lumen if the lighting changes and the profile supports it. | Check static light support, bake time and lightmap memory or dynamic GPU cost. |
| Wet floor and mirrors | Adjust roughness and test SSR. Consider planar reflection on an important mirror when off-screen information is missing. | The extra capture can be expensive. Also test while rotating the camera. |
| Beams in mist | Localised volumetric lighting where there is a visible benefit. | Measure GPU and temporal trails in motion. Check visibility of opponents. |
| Contrast and lens | Compare HDR dynamic range, exposure, bloom and post-processing with the reference. Test grain or lens effects in isolation. | Avoid losing detail in the highlights, the HUD and the crosshair. Distinguish HDR processing from the monitor's HDR output. |
| Edges and resolution | Compare FXAA, TAA and TSR in the existing options. TAAU combines temporal reconstruction and upscaling. MSAA depends on a compatible rendering path. | Compare flicker, sharpness, trails and GPU time at equal output resolution. |

Test only what answers the problem. For integration, compare before and after in the TestZone with rendering active, same machine, profile, resolution, route, light and number of objects. After warm-up, repeat and record variation, FPS, CPU/GPU ms and VRAM where available. Check near, far, in motion and in use. For scenery also confirm at the destination. Distinguish missing measurements from positive results.
