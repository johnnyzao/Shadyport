# Shadyport skills

Choose the folder according to the work. Each one contains the instructions, scripts and resources of its skill.

| What for | Skill |
| --- | --- |
| Prepare, create, fix and validate animations, poses, contacts and IK | [Animation](shadyport-animation/SKILL.md) |
| Create or rebuild a 3D object from an image | [Nano Banana → Blender PBR](nano-banana-blender-pbr/SKILL.md) |
| Model clothing, adjust accessories and test on the Humanoits | [Wardrobe](shadyport-wardrobe/SKILL.md) |
| Change only the surface of an approved piece | [Skins](shadyport-skins/SKILL.md) |
| Search for resources, define materials and assess graphics costs | [Graphics](shadyport-graphics/SKILL.md) |
| Build modular streets, facades and interiors | [City](shadyport-city/SKILL.md) |
| Consult patterns for menus, inventory, HUD and map | [Interface](shadyport-ui/SKILL.md) |

## Use

1. Open the project in the folder that contains Shadyport.uproject. Ask the agent to follow the chosen SKILL.md. For example, "Use Skills/shadyport-wardrobe/SKILL.md to check the fit of this mask on the two Humanoits".
2. For automatic discovery in Codex, copy the complete skill folder to .agents/skills/ in the project root. If it already exists, compare the versions before replacing files. You can install only the one you need.
3. Run the examples in the project root, unless stated otherwise. If you install only in .agents/skills/, use that prefix in the commands and add one ../ level to the relative links to AGENTS.md, RESOURCE_INDEX.md and Docs/.

To build the city, also consult Graphics. For 3D creation, Graphics routes to Wardrobe or Nano Banana depending on the piece.

The external tools and the licensed Humanoit models are installed separately. The clothing tests need the local data listed in the [proof sheet](shadyport-wardrobe/references/proof.md). For surface treatment consult the [material rules](../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner).

These folders are independent copies. When updating a skill, also review the shared version and check the relative paths.
