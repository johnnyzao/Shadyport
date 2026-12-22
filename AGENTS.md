# Shadyport

## Required reading per task

These pages are part of the project instructions for every agent. For queries that execute nothing, answer directly if the request is fully settled by the rules on this page and the data provided. This exemption does not apply to open decisions, approvals, changes, deliveries or validations. In all other cases, read the applicable pages in full before acting, including those for areas affected indirectly. Group independent reads into one call and reuse pages already read if they are still current. Combine the rules of all the areas involved. If a page is missing, recover it before the work that depends on it. Paths in code are relative to the project root.

- [Studio](Docs/Rules/Studio.md) before starting production, assigning responsibilities, reviewing or delivering work. Confirm decisions in the conversation and in the documentation of the area.
- When a decision is open, automatically apply the [external reference lookup](Docs/Rules/Studio.md#referências-externas) for the area before proposing or implementing a solution.
- For UI work, all agents automatically apply [shadyport-ui](.agents/skills/shadyport-ui/SKILL.md). Consult both Game UI Database and OpenGame GUI for every unresolved interface decision after checking approved local references.
- [Development and delivery](Docs/Rules/Development.md) before changing code or content, opening the game, compiling, testing, updating live or packaging. Use Development, the build queue and Tools/RunTest.py for Unreal tests. Preserve the open windows.
- [Interface, items and languages](Docs/Rules/Interface.md) for menus, HUD, map, icons, any playable item, vehicle or object, visible text or code folders. Maintain the K catalogue. Visible text in English, with the PT-PT translation in Source/Shadyport/Core/ShadyportPortuguese.inl in the same piece of work, preserving identifiers and the literal match of the keys. Run python Tests/languages.py at the end.
- [Game](Docs/Rules/Game.md) for modes, destinations, game tests, characters, weapons, vehicles, controls, settings, HUD, crosshair or camera. Third person only. Fixed FOV of 94°, and 85° when aiming over the shoulder with the right button. Firing alone preserves the view. Hold aim and right shoulder by default, N switches shoulder, with no automatic switching. Preserve the dot and the FUGA codes. Validate changes in Unreal.
- All agents and subagents must automatically read and apply the project copy of [shadyport-driving-tests](.agents/skills/shadyport-driving-tests/SKILL.md) before changing, tuning, reviewing or testing car or motorcycle driving. This includes shared vehicle physics, controls, handling, suspension, grip, braking, drift, motorcycle balance, prediction, reconciliation and input replay. Open the linked file directly even if the catalogue omits it or lists a personal copy. Validate changes in Unreal with the relevant scenarios and compare against the baseline under matching conditions.
- All agents and subagents automatically read and apply [shadyport-animation](.agents/skills/shadyport-animation/SKILL.md) and [Animation](Docs/Rules/Animation.md) when preparing, creating, fixing, integrating or evaluating animations, including poses, character movement, interactions, equipment in the hand, contacts, IK, mocap, studies and previews. Open the skill directly if it does not appear in the catalogue. Only use another animation as a model for the gesture when the player indicates it. Keep the technical mocap rules, the frame-by-frame anatomical validation and the [mandatory weapon transition](Docs/Rules/Animation.md#transição-obrigatória-entre-a-arma-e-a-animação).
- All agents and subagents read and apply [shadyport-sound](.agents/skills/shadyport-sound/SKILL.md) before creating, reviewing or integrating any sound. Sounds are clean by default: only the main actions, with silence between them, unless the player asks otherwise. For weapon audio, including reloads and studies, also read [Sound](Docs/Rules/Sound.md).

There is no approved base for previews: the old Shipyard 07 was withdrawn and deleted on 2026-12-21. Before creating or updating a preview, stop and tell the user that there is no template. When there is a base, work on one copy per delivery.

## Language of code and docs

- English is the universal language of the project. Write all code in English: folders, files, assets, classes, functions, variables, comments, command options, and log and test messages. Write documentation in English too, including `Docs/`, READMEs, skills and this file.
- Everything new is in English from the start. Older Portuguese pages stay valid until they are translated. When you translate a page, keep its old anchors while other pages link to them.
- Exceptions: the pt-PT translation in `Source/Shadyport/Core/ShadyportPortuguese.inl`, proper names, `FUGA` identifiers and saved or shared keys that would break profiles, commands or network play. Rename an existing identifier everywhere at once, never in a single file.
- Conversation with the player stays in pt-PT.

<a id="pipeline-de-assets-2d-e-3d"></a>
## Pipeline for 2D and 3D assets

Read [Assets](Docs/Rules/Assets.md) before working on 2D or 3D assets, Blender, GLB, Tripo, weapons, vehicles, sound, animation, mocap, video, trailers or cinematics. To decide whether to use Tripo, first apply the graphics and credits rule below.

## Material library

Before creating, generating or importing a PBR texture, all agents and subagents consult the [shared library](Assets/Shared/Materials/README.md) and the existing instances in Content. Search by surface and by function, even when the object is new. Reuse the base that suits the real scale. For differences in colour, gloss or wear, try parameters, masks or decals first. Only create a texture if coverage is missing, and record the concrete limitation. Archive new approved reusable sets in the library and update the catalogue with source, licence, scale, channels and recipe. Preserve existing versions.

<a id="gráficos-e-créditos-tripo"></a>
## Graphics and Tripo credits

For modular construction of the city, research into urban resources or scenery trials in the base Basement, start with the [resource index](RESOURCE_INDEX.md) and apply [shadyport-city](.agents/skills/shadyport-city/SKILL.md) together with shadyport-graphics.

For scenery finishes, follow the [Basement method](Docs/Rules/Assets.md#método-da-cave). First test PBR materials and lighting on the existing geometry. Validate in Unreal before applying the solution to other areas. Treat remodelling as separate work.

Before each Tripo operation that is paid or of uncertain cost, present the asset, operation, quantity and cost or uncertainty, and wait for the user's explicit authorisation for that operation. An asset request, an artistic approval or an earlier call does not authorise spending. Each repetition requires new authorisation. Never confirm on the user's behalf, change the block, or use Studio, the API, Blender or another route to get around it. If the control prevents execution, leave the submission to the user.

All agents and subagents must read and apply [shadyport-graphics](.agents/skills/shadyport-graphics/SKILL.md) before creating or adapting 3D assets, scenery, materials, lighting or graphical effects, and before each paid operation in Tripo. Open the file directly if the tool does not discover skills. Consult the [audit](Docs/Graphics-Audit.md) and confirm the local state.

### Choosing the 3D process before Tripo

For skins, patterns and finish variants of already approved parts, use [shadyport-skins](.agents/skills/shadyport-skins/SKILL.md) autonomously. Change only the surface and preserve the mould, the UVs and the rig.

To create, rebuild or repair cars and other bodied vehicles, including from a Tripo model, all agents and subagents read and apply [shadyport-vehicles](.agents/skills/shadyport-vehicles/SKILL.md) together with the concept process below.

To create, redesign or adjust modular clothing and wearable accessories on the Humanoits, use [shadyport-wardrobe](.agents/skills/shadyport-wardrobe/SKILL.md) autonomously.

To create, replace or put in the game any decoration piece, such as furniture, shop, bank or hospital equipment and street props, all agents and subagents read and apply [shadyport-decor](.agents/skills/shadyport-decor/SKILL.md). It follows the approved chest of drawers, with a Nano Banana image, and gives the gates the player opens.

To create, redesign or finish other ordinary elements of the map scenery, all agents and subagents use [blender-vtd-pbr](.agents/skills/blender-vtd-pbr/SKILL.md) by default, without Nano Banana. This includes facade modules, paving, fixed parts of buildings and finish studies on existing bases. Reuse or model in Blender and apply PBR materials with VibeTextureDesigner. Do not ask for a PNG to start. Adjust the detail to the camera distance, the function and the number of instances. Keep the rules for the city, the Basement, approval and validation in Unreal.

Classify by function. A decorative crate follows the decoration skill. A collectable kit, a weapon or a playable vehicle keeps its family's process even when it appears on the map. For a scenery piece with a Nano Banana concept requested or approved for that version, follow the concept process below.

For any other new or redesigned 3D asset, all agents and subagents, including Claude Code, must open and execute [nano-banana-blender-pbr](.agents/skills/nano-banana-blender-pbr/SKILL.md) even if the request only says «faz o kit de reparação». First search what exists, adapt a copy and make use of licensed materials, modules and libraries. Use the approved Nano Banana concept and produce a real version in Blender with UVs, PBR textures and details specific to the object. Without an image, prepare the reference and the prompt for the player. Keep the authorisations for art direction and previews. A one-off change or the integration of an already approved model does not require repeating the generation.

In the Nano Banana process, apply the three passes of skill 2.1, with an imperfection map of the PNG, regression comparison at normal scale, permanent references, control per component and autonomous correction before delivery. Require the finish level of the medic kit, bottle and syringe. Compare the details of the reference, up close and at game distance, fix faults and record evidence before declaring it ready.

In every process, only consider new 3D generation in Tripo after demonstrating a concrete limitation that persists after the attempt and correction in Blender. Presumed complexity or a request to use Tripo does not waive this assessment. Check requests in progress and keep the per-operation authorisation above.

## Git and deliveries

- Always work on `main`. Make authorised commits directly on `main` and push them to `origin/main`. Do not create or publish parallel branches.
- All agents and subagents must work without stashes across the whole repository. Do not use `git stash` or operations that create stashes automatically. Use `--no-autostash` in the operations that support it. Preserve local changes in the working directory and, if necessary, keep a backup in `output/` before integrating changes.
- Before pushing, update the remote references and integrate into `main` the work published by colleagues in the meantime. Preserve local changes and confirm on the remote that `main` contains the delivered commits. Never force a write to `main`.

The contact point for Shadyport is the leader's conversation in BitBuddies. Consult the conversation and the documentation of the area to recover decisions, deliveries and dependencies. Confirm the current state before resuming work and give precedence to the user's most recent instructions.

- The orchestrator receives requests and answers questions, changes of priority and status requests during execution. Keep the conversation available, delegate independent work in the background and gather the results here. Avoid asking the user to carry messages between agents.
- For small tasks, work directly. For independent tasks, choose specialists by need, normally one and at most two at the same time. Define the goal, the files of each one, the tests and the delivery. The agents return results and risks to the orchestrator and do not delegate again.
- Confirm whether another run is already handling the request. An open terminal does not prove activity and an interrupted state may be out of date. Cross-check the last message, recent activity and files. Avoid resuming a session in duplicate.
- Assign each shared file to a single owner at a time. Coordinate builds, packaging and performance measurements. Preserve the games the user has open and the archive of old copies.
- The orchestrator checks the combined result, distinguishes what is in the root from what exists only in a copy, and updates the record when a relevant decision, delivery or pending item changes. Do not mark a feature as integrated just because it passed isolated tests.

## Automatic Bulk mode

Before editing the game, integrating, compiling or updating live, read and follow [Bulk](Docs/Rules/Bulk.md). Register `python Tools/Bulk.py edit "task"` before writing and renew every 30 minutes, with --root in the copy. Check status and ready. Only the coordinator compiles. Validate in Unreal before closing. Queries, documentation and isolated tests are exempt from registration.

## Test folder

- In all Shadyport tests, including those of subagents, keep the generated files in `output/` next to `Shadyport.uproject`. Create one subfolder per run for temporary scripts, captures, videos, logs, reports and test previews.
- Resolve the path from the Shadyport root, even if the conversation starts in another folder. Pass that destination to the test and capture tools. Never use the dated folders in `Documentos\Codex` for these files.
- At the end, clean up only the temporary files of your own run. Preserve requested results and previews under review. Reusable regression tests stay in `Tests/`.

## Previews and art direction

Before any preview, art direction or sound, read [Previews and sound](Docs/Rules/Previews.md). In Codex, ask for and wait for explicit authorisation before creating or updating previews or defining or reviewing art direction. Astra 6.3 low is mandatory for these tasks, and Astra 6.3 for creating or reviewing sounds. If the model is not available, report the block. Previews only in desktop Chrome with full motion.

## Previews with actions

Follow the shared rule, with no approved base at the moment, as described in [Previews with actions](Docs/Rules/Previews.md#previews-com-ações).

<a id="lançar-versão-alpha-tester"></a>
## Launching an alpha tester version

When the user asks for «Lançar versão alpha tester», or something equivalent, follow the steps in [Launching a version](Docs/Installer.md#lançar-uma-versão). Deliver the game to the testers through the installer, with the message on Discord.

- Always launch the Alpha Tester in **Development**. Even with `-SkipPackage`, require Unreal's confirmation in the package test and the SHA-256 match of the executable in the ZIP.
- Launch only on the user's explicit order, when there is a reason for the testers to update and the game is stable. A commit, a tweak or a test package is not a reason to launch. Each version forces everyone to download the whole game and to have the same number.
- Start from `main` synchronised with `origin/main` and without uncommitted changes in `Source/`, `Content/` or `Config/`. If there is work from another session, stop and say whose it is or which files they are. Do not commit, stash or undo it in order to launch.
- Prepare and test first, without publishing. If a test fails, do not launch: explain the failure and what is missing for it to be stable.
- Before publishing, show the version, the notes, the tests and the limits, with the Discord text, and ask for a single yes. That yes covers the version commit, the GitHub publication and the message.
- Never replace a published version. Fix it and launch the next number.
