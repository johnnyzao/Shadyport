# Prompt · Opening cinematic: the arrival in the city

Paste into a new session, in the Shadyport root, everything below the line.

---

Change the first entry into Shadyport. Today the player lands in a police station, writes the name on a plate and is already a criminal. It becomes this:

1. **They create the character.** It is the first thing they see.
2. **They see that character in the cinematic.** A fictional body in the scene receives the look they have just created.
3. **They enter the world.**

The cinematic tells the arrival of a person in the city: plane, airport, passport, photograph for the identity card and exit to the street. It is someone arriving, not a crook. It has the same strength as the prison scene, but without the prison. I want something out of the box, with serious directing, and not a sequence of still shots.

Follow `AGENTS.md`. Use the skills we already have, when they help: `cinema` for shots, light and rhythm, `clay-graph-animation` for gestures and hands, `gaming-motion` for impacts and transitions, `shadyport-ui` (in `.agents/skills/`) for the interface and `game-playtest` to test the journey. Read each one before the phase in which you use it.

## What exists today

Confirm in the code before touching anything:

- `Source/Shadyport/UI/ShadyportBooking.h/.cpp` is the current cinematic. It plays an already rendered film, `Content/Movies/Booking.mp4`, and so **it cannot receive the player's character**. The new one has to be in 3D, in real time in Unreal.
- The name is in `Saved/Booking.ini` and is read with `StoredName()`, used in `ShadyportGuild.cpp` and `ShadyportGuildPage.cpp`. The rule is 3 to 10 characters: letters, numbers, `_` or `-`.
- `AShadyportGallery::SwitchView` decides whether the Booking runs and `StartOpening()` opens the Drum. `ShadyportGalleryUI.cpp` routes the painting, the keys and the mouse.
- The character editor is the Wardrobe: `OpenWardrobe()`, in `ShadyportGalleryInspect.cpp`, and `ShadyportGalleryStreet.cpp`. It saves in `Saved/Street.ini`.
- `ShadyportStreet::Wear(Corpo, Look)` dresses the player's look over the `SK_Model_F` skeleton. That is how the body in the scene receives it.
- The Duffel bag (`ShadyportWearPack`) can serve as luggage. `UShadyportDuffelPart::Dress` only needs the body.
- The characters have no bones or morphs for facial expression. They cannot smile: the ending lives from the gesture, the head and the gaze.
- The lobby does not exist yet.

## Player journey

- **First entry:** it opens the character creation straight away, with the Wardrobe we already have. No «Back», Esc does not exit and the button becomes «Continue». On continuing, it saves the look and starts the cinematic.
- **Name:** it is written during the cinematic, inside the passport itself.
- **End:** it passes to the menu through a single function, to open the lobby later on. The lobby does not appear in the cinematic.
- **Old profiles:** whoever has already been through the first entry repeats nothing and keeps the name.
- **Esc:** before the signature it jumps to the name, which is mandatory. After the signature it ends the cinematic.
- **Booking:** it stops running on the first entry. Keep the code and the files, accessible with `-ShadyportBooking`.
- **Existing tests:** those that use `-NoShadyportBooking` also have to skip the creation and the arrival.

## Starting script

About 30 seconds, plus the time the player takes to write. Improve it freely, as long as you keep the order and the moments.

| Time | Moment | What is seen |
| --- | --- | --- |
| 0–6 s | Landing | Late afternoon. The plane touches the runway, smoke comes off the tyres and the city appears in the background. |
| 6–10 s | Airport | Cut to the feet and the bag, then the character from the front, walking to the control. |
| 10–14 s | Counter | They hand the passport to the officer. They exchange a look and a short line. |
| 14–18 s | Passport | Close-up of the page. The scene waits while the player writes and each letter appears on the paper. They sign, the stamp falls and the ink stays. |
| 18–22 s | Photograph | Booth seen through the camera viewfinder, with countdown and flash. |
| 22–25 s | Identity card | It comes out of the printer with the player's photograph and name. |
| 25–30 s | City | The doors open, the light comes in and the character walks out. The camera moves in on the face and they make the final gesture. |

Three things cannot be faked:

- **The name** is really written in the passport and on the card, and saved in the profile.
- **The photograph** is taken of the player's character, in the booth, at that instant.
- **The character** is the one they created in every shot: body, face, hair, beard, marks and tattoos.

**Final gesture:** I really liked the zoom on the crook's face and want to keep that idea, without the mean face. My suggestion is two fingers to the forehead, in a relaxed salute to the camera, with a nod. Propose another if it is better.

## Directing

- **Camera:** each shot has a reason and a movement. Use depth of field in close shots and cuts linked by the action, such as the stamp or the flash.
- **Body:** walking and stopping start from the GASP mocap. `Content/Shadyport/Motion/LocomotionGASP.bin` already has the idle and the walk. The hand gestures go on top and respect the ranges of `AGENTS.md`.
- **Contacts:** the hand really holds the passport and the officer really holds the stamp. Nothing floats or goes through anything.
- **Light:** automatic exposure is off and there is no Lumen. The interiors need lights of their own. Restore the menu sun at the end.
- **Interface:** Salt & Cobalt and the house typefaces. The title Shadyport stands alone, without slogans. Texts in English in the code, with translation in `ShadyportPortuguese.inl`.
- **City name:** use «Bahia» on the signs and documents.
- **Sound:** start with the project's sounds. Do not spend credits in ElevenLabs or Tripo without my authorisation.

## Material already started

Another session left a base. You can use it, correct it or throw it away:

- **Provisional models made in Blender:** plane, runway with city, arrivals hall, booth, passport, stamp, card, printer and exit. The meshes are in `Assets/Interface/Arrival/` and the imported ones in `Content/Shadyport/Art/Arrival/`. They are generated with `Tools/Arrival/models.py` and imported with `Tools/Arrival/import_arrival.py`. Nobody has seen them lit in Unreal yet.
- **C++ draft:** it is in `output/chegada-1219/rascunho/`, with a body that mixes GASP with right-arm gestures. It is incomplete and was never compiled.
- **Skeleton measurements:** `output/chegada-1219/medidas.json`.

## Coordination

`Docs/Future/Prompt-Lobby-Shop-BlackMarket.md` describes a swarm of sessions that may be running. The opening cinematic is outside it and is version A. Front D6 makes a version B only for comparison: do not touch it. Confirm who is active and let them know that you take `ShadyportBooking.*`, `ShadyportGallery.*`, `ShadyportGalleryUI.cpp`, `ShadyportGalleryStreet.cpp` and the new arrival files. The choice of the mask in the editor belongs to front B3. The swarm already reserves these files for the cinematic session. The changes that B3 and C2 need in them stay in `output/enxame-1219/cinematica/` and are only applied after I say that the cinematic is finished. The translations in `ShadyportPortuguese.inl` are agreed with front D4.

## How to proceed

1. **Script in images.** Assemble the shots in Unreal, with light and camera, and show me a capture of each one with the character. Say what you would change in the script and **stop here** until I approve.
2. **Complete cinematic.** Do the movement, the passport, the photograph, the card, the sound and the connection to the character creation.
3. **Tuning.** Watch it from beginning to end in the game, fix what is wrong and open it for me to see.

## It is ready when

- A new profile goes through the creation, the cinematic and the menu, without dead screens or jumps.
- You tested man and woman, Lean and Slim bodies and very different looks. The face is always well framed and the hands are in place.
- You tested names of 3 and of 10 characters, invalid names, deleting letters and Esc before and after the signature.
- The name and the photograph appear correctly in the passport and on the card, and the name is still there after restarting.
- An old profile enters the menu directly, with the name intact.
- You saw all the shots in Unreal, in 16:9 and in ultrawide, in English and in Portuguese.
- `python Tests/languages.py` passes and you updated `Docs/Identity/Entry.md`.

At the end, tell me how to see the cinematic again without deleting my profile, what you tested, what is still provisional and which models or sounds would be worth redoing with credits. Do not commit unless I ask.
