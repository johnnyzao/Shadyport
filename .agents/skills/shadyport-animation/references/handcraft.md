# Hands and held objects

Use this for grips, throws, catches, spins and any object that moves inside the hand. [handcraft](https://github.com/kevintngo/handcraft) is a free library (MIT, plus the Three.js notice) with 64 hand motions at 60 fps. It is a study of **finger timing and order**, not a source of finished Shadyport clips. The body still follows GASP.

## Tools

- `python -B .agents/skills/shadyport-animation/scripts/handcraft.py` lists the motions. With names (`Toss Catch Cup`) it prints events, contacts and the bend of every joint. It downloads a pinned commit once to `.runtime/handcraft`, outside the repository. If a handcraft file ever ships with the game or enters the repository, keep `LICENSE` and `NOTICE` with it.
- `scripts/hand_contact.py` closes the real fingers on the real mesh and measures penetration without opening Unreal. Run it alone for a self-check. It needs numpy and scipy.
- Worked example: `.runtime/previews/shadyport-menu-02` (local only). `exporta.py` exports body and objects, `pegas.py` fits the grips, `poses.py` solves the scenes, `medir_corpo.py` measures them, `anima.py` films them.

## An object belongs in the palm

1. Export the skin in its **reference pose** with weights, and the reference transform of each bone. The mesh copied from a posed component has another vertex order and loses the body shapes. Prove the skinning against the engine before trusting any distance: the median error must be close to zero.
2. Seat first, close after. Push the object along the palm normal until the **palm** touches. A ball of 3.5 cm radius sits about 4.8 cm from the line between wrist and knuckles. At 7 cm or more it is on the fingertips and floats.
3. Then bend each joint until its own skin touches, and let the thumb find its side last. Fixed curls (`fist`, `ball`) never fit two different hands.
4. Weapon handles: middle finger right under the trigger guard, palm on the right **rear** of the handle with the web behind it, thumb round the left side, index straight on the frame. A palm on the front of the handle or a middle finger inside the guard is wrong even if every finger touches.
5. Repeat for every body. The grip of one body is not the grip of another.
6. Look at the drawing of the grip from the palm, the back and the thumb side. Numbers alone approved a middle finger inside the trigger guard.

## Throw and catch

Frames of handcraft's `Toss` (release at 58) and `Catch` (contact at 58 to 69):

| Moment | Fingers | Wrist and arm |
| --- | --- | --- |
| Wind up, −0.45 s | closed | the hand drops, fingertips low |
| Peel, −0.17 s | little and ring finger open | accelerating upwards |
| −0.08 s | middle finger opens | |
| Release, 0 | the index leaves last | hand speed close to the object's |
| Follow through, +0.15 s | open | still rising, then stops |
| Catch, 0 | little and ring finger close first | the hand already moves down |
| Absorb, +0.18 s | all closed, thumb last | gives way, then settles |

- The object leaves at `g × flight / 2`. The hand must reach roughly that speed at the release, so short flights look right (0.35 to 0.46 s). If the hand moves at 75 cm/s and the object at 265, the eye sees a trick.
- The thumb must be out of the way before the object leaves or arrives, and closes after it is home.
- To turn an object inside the hand, use strokes of a quarter turn with a pause. The fingers let go and hold again one after the other.
- A spin round a finger needs that finger through the guard, the object slid away from the palm and a clear thumb on the whole turn. The thumb opens on **its own side**, up and away. A search on clearance alone once sent it across the palm and out under the little finger. The other fingers stay loosely curled, never flat. The handle leaves as the fingers open, and the wrist drives the turn with a circle of about 1 cm.

## Natural arms

- The elbow is a hinge. Roll the upper arm into the plane of the arm and only bend the elbow round its own axis (local Z in our skeleton).
- Spread the forearm twist along `lowerarm_twist_02`, `lowerarm_twist_01` and the hand. Never put it on `lowerarm`.
- If a wrist passes its limit or a stock enters the forearm, the **object's direction or the elbow** is wrong. Search both together before moving fingers.
- The eyes lead (about 0.35 s), then the body (0.25 s), then the hand, and the elbow and the muzzle drag (0.15 s). Shorter offsets read as everything moving at once.
- A one-handed rifle, measured on the GASPALS overlay poses (`Pose_Rifle_Stand_Relax_Idle`, `Ready_Idle`): elbow bent 115 to 125 degrees and 28 to 34 away from the ribs, hand 15 cm below the shoulder and about 20 in front. An elbow at 0 degrees, pinned to the ribs, looks wrong even with a straight wrist.
- Add the small sway of a GASP idle (`M_Relaxed_Stand_Idle_Loop`, 10 s) as turns away from its own average, less when seated, with feet and contacts solved afterwards.

## Smooth like film

The user rejected motion that measured clean on contacts but stopped and started. Measure movement as well (`suave.py` in the example): peak speed, acceleration and the share of time each part stands still.

- Give a gesture time. A hand crossing 45 cm needs about 2.5 s and peaks near 30 to 50 cm/s. At 160 it snaps. Stretch the whole scene before cutting gestures.
- Round every key over about half a second. Keep short windows (0.05 to 0.10 s) only for contacts: a magazine seating, a tap, a release.
- Never ease a value twice. An ease inside an ease holds still, then jumps.
- Nothing held stays perfectly still. Add a slow wander of about 1 cm and 2 degrees that closes with the loop.
- Let the body take part in a throw: hips, shoulder and chest follow a slower, smaller copy of the hand's path.
- Use recorded weight shifts. GASP's `Idle_Break` clips start and end in the idle pose, so they add on top of the loop as turns from their first frame. Strength 0.3 to 0.55 with the arms solved afterwards.
- Judge smoothness at 60 fps. A 30 fps preview adds its own stutter.

## Before showing it

Measure each pair on every body along the whole loop: object and hand, object and body, arm and body, hand and support. The limit is the penetration tolerance in [Animation](../../../../Docs/Rules/Animation.md). Also check wrist, forearm and loop seam. Then watch it at speed.

Then prove that Unreal shows the solved pose: record every bone's position in the engine and compare it with the calculation (`confere.py` in the example). Unreal fits bone lengths to each body by itself, so a clip built by script keeps the **source animation's own translations** on every bone except the pelvis and only takes the solved rotations. Fitting them twice moved a hand 10 cm off the thigh and sank a foot into a chair, while the offline numbers were perfect.
