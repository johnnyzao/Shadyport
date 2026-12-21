# Initial Shadyport graphics audit

Static survey of the local main tree on 20 December 2026, with local changes and 27 commits behind the origin/main reference available at the time. No synchronisation, engine change or billing query. Recount before planning a batch.

## What already exists

- In Assets there are 76 Blender files and 236 GLB. Equipamento contains 114 GLB, Ambientes 69, Veiculos 20, Armas 19, Granadas 11 and Wardrobe 3. In the GLB above 1 KiB, grouping by size and comparing SHA-256 revealed 21 groups of identical content. For example, azulejo and barra are repeated in Equipamento/Revisao-01 to 03, in the modelos folder. Preserve the history. These numbers do not identify paid generations.
- In Content/Shadyport there are 1 508 uasset files. By prefix, 184 SM_, 158 MI_, 113 M_ and 322 T_. These are search leads. Actual use requires confirming references and the level. Also search Content/Vehicles, Characters and Fuga.
- [WoodCrate](../Assets/Environments/Interiors/WoodCrate/README.md) already has a block of five boxes and 60 triangles. For a similar crate, check measurements and test materials before generating. Approval and integration are missing. In Content/Shadyport/Environments/Studies/KnollPolyHaven there are instances for wharf, concrete and iron to evaluate before creating new surfaces.
- [BlockScene](../Source/Shadyport/Visuals/ShadyportBlockScene.cpp) groups decoration in ISM and [Scenery](../Source/Shadyport/Visuals/ShadyportScenery.cpp) uses HISM. Reuse these patterns for repeated modules. [Caldera](../Source/Shadyport/Gameplay/Equipment/ShadyportCaldera.cpp) is an example of dynamic materials.

## Configuration and priorities

[DefaultEngine.ini](../Config/DefaultEngine.ini) sets bloom on, automatic exposure off, dynamic GI 0 and reflections 2 (SSR). [ShadyportVideo.cpp](../Source/Shadyport/Core/ShadyportVideo.cpp) offers Off, FXAA, TAA and TSR, with TSR by default. Configuration values do not prove the state of each map or profile. The Nanite route for static equipment is in AGENTS.md. Each uasset was not inspected, nor was the use of POM, precomputed GI or planar reflections at runtime checked.

Prioritise equipment variants by material, interiors by modules and repeated decoration by instances. To measure future savings, record real operations and credits per family, separating repeats, adaptations and new meshes. There is no basis for estimating historical credits or FPS gains in this audit.

[Mandatory procedure](../.agents/skills/shadyport-graphics/SKILL.md) · [Techniques and measurements](../.agents/skills/shadyport-graphics/references/techniques.md)
