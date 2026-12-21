---
name: shadyport-ui
description: Use for Shadyport menus, settings, inventory, HUD, maps, icons and UI transitions. Reuse approved local references and Unreal components. Automatically consult both Game UI Database and OpenGame GUI for unresolved UI decisions.
---

# Game interface

Read the applicable AGENTS.md files and confirm the local state. The project names are search terms. Preserve the brand in use and the technical identifiers during the migration.

## Finding references

Run `python scripts/catalog.py inventario` from this folder. With no argument it lists the areas. Use several areas for composite screens. Open the relevant images and read the decisions in the documents before consulting the code. The catalogue points to the originals and flags absences. When a reference is missing, look for the new path in the documents. Always distinguish study, approved choice and running implementation.

For exploration, show up to three relevant existing images with their origin and explain which element you would reuse from each one. If the choice is already documented, follow it. To define or review art direction, or generate or update previews, if the request comes from Codex, first apply the rule of explicit authorisation and delegation to Astra 6.3 in the game's AGENTS.md. In authorised comparisons, keep content, state and resolution equal across the five proposals and separate the previous version. Follow the approved preview base, if there is one (the old Shipyard 07 was withdrawn), and the Unreal capture rules.

After the catalogue, automatically consult both libraries for every unresolved UI decision before proposing or implementing a solution. Follow the [Studio lookup](../../../Docs/Rules/Studio.md#referências-externas) and use only public search terms.

1. Search [Game UI Database](https://www.gameuidatabase.com/) by screen type or comparable PC game. Inspect the relevant states and actions.
2. Search [OpenGame GUI](https://opengame.io/gui) through the `opengame-gui` MCP with `search_screens` or `search_sets`. Use `get_screen` for details and `get_gameplay_video` when timing matters. Use the website if MCP is unavailable. Distinguish inspired examples from original game captures.

Compare how each example handles the same player task. Link the examples and state what they informed. If either library is inaccessible or has no relevant match, report the gap and continue with the other and a suitable public alternative. Keep approved Shadyport decisions intact. Also use Game Accessibility Guidelines for legibility and controls or Easings for transitions when applicable.

## Apply and check

- Identify the player's task, the real data, the main action and the ways out. Locate the code that draws the screen and the code that receives the input. Confirm that they are active before editing.
- Reuse the local styles, typefaces, icons and controls. Keep text, background and icons independent. Consult the current typography and palette decisions even when an old capture differs.
- For requested implementation, change the game code. Check in Unreal the game scale, keyboard, mouse, focus, back navigation and persistence when applicable. Test long text and the empty, unavailable and selected states if they exist. For icons check 16, 24 and 32 px.
- State the references used, changes and checks performed. Distinguish validation of the catalogue from validation in the engine. Record new decisions only after approval.
