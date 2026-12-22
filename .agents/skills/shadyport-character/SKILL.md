---
name: shadyport-character
description: Create or integrate a complete playable character in Shadyport, male or female, from the local references and the Humanoit base to Blender, Wardrobe and matches in Unreal. For independent options on an existing character use shadyport-customization.
---

# Shadyport characters

Start in the root with Shadyport.uproject. Read AGENTS.md, the rules of the areas involved and Assets/Characters/Models/Street/README.md. Consult EvelynMercer.json as an identity example. Distinguish creation, revision of a copy and integration of an approved model. Resume at the first missing phase. Respect the last approval, the scope and the open windows.

## Prepare the run

First look for the existing identity, references and versions. Use the civil name, the nickname and a persistent ID independent of the appearance. Keep unknown fields of an existing identity. Do not invent a story. For a new character also check collisions in the catalogue. Run from the root with Python and Pillow. Example for a male base, replacing the values with those of the task.

~~~powershell
$tools = '.agents/skills/shadyport-character/scripts'
python "$tools/character.py" init male-01 --id TestMale --name "Test Male" --rig M --refs $refs
~~~

Use F or M according to the destination skeleton and add --alias if applicable. The reference folder must contain only the images for the comparison, one per view, with distinct names. Omitting --refs allows the conversion to be tested without comparison. The record output/male-01/job.json stores the hashes, the dimensions and the local availability of the rig. Fill in approvals and evidence only with real decisions and proof. Keep permanent versions in authorised private storage. Do not publish local records with personal paths.

## Produce and compare

1. Before creating or adapting 3D apply shadyport-graphics and the route in Assets.md. Use nano-banana-blender-pbr for the concept and the three passes when applicable. For authorisation of art direction and preview follow Previews.md, including Astra 6.3 low and desktop Chrome. Do not submit references to suppliers or spend credits on your own initiative. Apply the Tripo confirmation to each operation.
2. In the Humanoit MCP read humanoit://guide. If necessary pair transiently without storing the code. Call humanoit_inspect before humanoit_wizard_poll with the wizardId of the current session and read humanoit://wizard. Confirm the editor, the profile and the seven views by the function shown in the wizard. Do not confuse seven files with seven correct angles. Preserve the wizard's approvals. Work on a copy, by body, head and hair. Keep clothing and equipment separate.
3. Open the original images and the corresponding captures side by side. With the same view names run the check below. Read pairs.json and inspect each pair at normal scale and in detail. The command detects missing views, altered originals and identical copies. It does not measure artistic likeness. Repeat in a new run for each revision, preserving the previous one.
4. Use [shadyport-hair](../shadyport-hair/SKILL.md) for hairstyles, Groom fitting, Hair Cards and LOD tests. Consult [the Raven recipe](references/raven.md) for materials, export and engine proofs. Apply only the details compatible with the current concept. For removable options pass ID, clean base, UVs and approved appearance to [shadyport-customization](../shadyport-customization/SKILL.md). For clothing and accessories use [shadyport-wardrobe](../shadyport-wardrobe/SKILL.md).

~~~powershell
python "$tools/character.py" compare male-01 $capturas
~~~

## Integrate when requested

Follow Bulk before writing to the game. Keep the identity separate from the sex field, preserve the existing IDs, profiles, bots, replication and substitution when resources are missing. Test the portrait, the face view, the save and reopen cycle and the same selection in a match. Confirm the equipment in motion. Check languages, catalogue and tests of the area. If the delivery is only a model, record what is missing for integration.

Report separately the observed proofs, the visual approval, the local availability and the possibility of distribution. The private assembly of Raven in the Editor does not authorise packaging derivatives. Do not publish private assets in the repository.
