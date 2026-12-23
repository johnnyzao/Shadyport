# Typography · Contentor

Approved by the player on 16 December 2026, in [entry study 02](../../.runtime/previews/shadyport-entrada-02/index.html). It replaces Bricolage Grotesque and Roboto in the menus and in the HUD.

| Role | Font | Where |
| --- | --- | --- |
| Title | Archivo Black | Page and panel name. Never on buttons or values. |
| Label | Barlow Condensed Bold | Buttons, tabs, names, prices, ammunition, distances and keys. |
| Text | Barlow Medium | Sentences, descriptions, notices and help. |
| Typewriter | Courier Prime Bold | Only what the police typed in the [Police File](Menu.md#police-file). |

- The roles are in [ShadyportFonts.h](../../Source/Shadyport/UI/ShadyportFonts.h), in the `ShadyportType` namespace. In the panels use `Label`, `Title` and `Note` or, in the Haze HUD, `Say`, `SayTitle` and `SayNote`. In the menus, `Bold`, `Black` and `Regular` give Label, Title and Text.
- All the digits have the same width, so that the ammunition and the prices do not dance.
- For capitals use `ShadyportType::Upper`. Unreal's `ToUpper` leaves accented letters in lower case.
- The originals and the SIL OFL licence are in `Assets/Interface/Fonts`. `python Tools/build_fonts.py` regenerates the files in `Content/Slate/Fonts`, with the fixed-width digits and the arrows.

The Ubuntu digits of the hits, approved separately, and the 3D signs in the scenery are left out.
