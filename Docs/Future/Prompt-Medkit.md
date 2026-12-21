# Prompt · Redo the medkit animation

Paste everything below the line into a new session, at the Shadyport root.

---

Redo from scratch the animation of using the medkit (`Posto`, "Medkit" in the game), in third person. The current one is bad and is no use as a base. I want to see a person patching themselves up in a hurry in the middle of an escape, without ever stopping moving. Anyone watching from outside has to realise in less than a second that that player is healing.

The work is the animation only. Do not touch the sound, the icon, the inventory, the HUD, the healing values or the camera. Follow `AGENTS.md`, above all the anatomy and the animation validation.

## What exists today

Confirm in the code before touching anything:

- `EGesture::Kit`, in `Source/Shadyport/Visuals/Characters/ShadyportConsume.cpp`, is a formula: it takes each hand between two points and adds oscillations. There are no authored poses, no fingers gripping and no recognisable beginning and end.
- `Dress()`, in the same file, shows the medkit as a red cube attached to the right hand. It never opens and nothing comes out of it.
- `BodySupply` is a single prop. The new gesture needs the kit in the left hand and the treatment item in the right.

So that the gesture has something to grip, make a simple kit in Blender, with a lid that opens, and a compress. Start from `Assets/Equipment/Revision-03/models/aid.glb`, which measures about 22 × 19 × 11 cm. It is a prop that supports the animation: do not use Tripo or spend credits.

## Game rules that stay the same

- The player heals on the move: they can walk, run, sprint and jump. They never kneel or put the kit down.
- Healing lasts 5 s, or 5.5 s with a heavily loaded Mareta backpack. Health only goes up at the end and the server is in charge.
- Taking damage interrupts and keeps the medkit.
- Firing returns the hands to the weapon for a moment, without stopping the clock. The gesture resumes at the right phase.
- The weapon stays stowed during use and is drawn again at the end.

## Use GASPALS

[GASPALS](https://github.com/PolygonHive/GASPALS) is the mandatory technical reference for laying the gesture over the locomotion. Study how it separates and blends the body layers and adapt the principle to Shadyport's animation system, in UE 5.9. Do not import the whole project or replace the current locomotion.

There are already two precedents in the project. Read them first:

- the layered repair, approved, in `Assets/Equipment/RepairKit/RepairGASP.md`;
- the A/B carry, still under evaluation, in `Docs/Identity/Gesture11.md` and `ShadyportCarryLayers.h`.

In the medkit, the layers work like this:

- **Legs, pelvis and root:** they always belong to the GASP locomotion. The gesture does not change the stride or the foot support.
- **Spine:** the gesture is added to the sway of the run, without erasing it. In a sprint, the torso is still that of someone sprinting.
- **Head and gaze:** they have their own curve. They drop to the kit when it opens and return to the front during the treatment.
- **Left arm:** holds the kit against the belly and follows the torso.
- **Right arm, hands and fingers:** follow the authored gesture, with weights independent of the left side.
- **Contacts:** they are resolved in the final pose, after all the blends, so that the hands do not slip with the stride.

GASPALS solves the blending, but does not bring the healing gesture. Look for usable mocap first. If there is none, author the upper part in Clay Graph from key poses. To record and read the clip, make use of the cocaine path: `BakeSniff.cjs` → `Sniff.bin` → `ShadyportSnortClip`.

## The gesture

The times are a starting point. Adjust them if the movement asks for it:

| Time | Moment | What is seen |
| --- | --- | --- |
| 0.0–0.6 s | Draw | The left hand brings the kit from behind the hip and rests it against the belly. |
| 0.6–1.2 s | Open | The right hand releases the latch and the lid opens. The eyes drop. |
| 1.2–1.9 s | Choose | The right hand goes into the kit and comes out with the compress. |
| 1.9–4.0 s | Treat | They tear the packet with their teeth, press the compress against the ribs and smooth it down. The body reacts. |
| 4.0–4.6 s | Close | The right hand closes the lid. The relief shows in the shoulders and the head. |
| 4.6–5.0 s | Stow | The kit goes behind the body and the hands move on to the weapon. |

What sets it apart from the current one:

- **Weight and intent:** each action has anticipation, contact and recovery, with varied rhythm. No looping oscillations pretending to be work.
- **Real contacts:** the fingers close over the grip, the latch and the compress. The kit does not float or clip through the belly.
- **Reading from behind:** the camera is behind the shoulder. The elbows, the torso and the kit have to tell the story from there.
- **Own identity:** it is distinct from the plate and the syringe even in silhouette.

## How to proceed

1. **First pass.** Show me in Chrome five interpretations of the treatment, in a preview with actions on the Shipyard 07 base. The one in the table is the first and the other four are yours. Show each one standing still, running and sprinting, with the current animation separately. Say which you would choose and **stop here** until I decide.
2. **Game.** Integrate the chosen one as an alternative to the current one, with an A/B switching script in the style of `Tools/Atelier/Repair.ps1`. It only becomes the default after I approve it in the game.

## Tests in the TestZone

- Standing still, walking, running, sprinting, jumping, crouched and sliding, with transitions between them halfway through healing.
- Right and left shoulder, and a shoulder switch halfway through.
- Damage in each of the six phases, with no props stuck to the hand.
- Shot halfway through and return to the gesture, at durations of 5.0 and 5.5 s.
- Male and female bodies, Lean and Slim, with and without backpack and vest.
- Two clients: the observer sees the same gesture, the same props and the same phase.

## It is ready when

- The legs, the pelvis and the feet match the same run without a medkit. Measure it the way `Tests/repair_layers.py` does for the repair.
- `Tests/amplitudes.py` and `Tests/skin.py` pass in every frame. If a medkit trial is missing, create it along the lines of `-PoseRepair`.
- The hands keep contact with the kit, the latch, the compress and the body in the planned phases, in a sprint too.
- You saw each phase in Unreal, through the game camera. Correct numbers do not save an ugly movement.
- You opened the TestZone in Development for me to compare A and B.

At the end, tell me what changed, how I switch between versions, what you tested, what is left to test and at which moments the current sound stopped matching the gesture. Do not commit unless I ask.
