# Contacts and IK

- Define on the visible surface the point, the normal and the interval of each contact. Measure separation, penetration and tangential sliding separately. The penetration tolerance of the anatomy rule does not prove that there was a touch.
- Define who drives each phase. If the hand carries the object, derive the other hand's targets from it. If the object is fixed, drive the hand to it. In changes of possession preserve the world transform at the instant of the swap. Avoid circular dependencies between characters.
- Check separately the palm, the supporting fingers and the finger that operates the part. Follow the moving target along the whole travel. A stable grip can hide a finger that never reaches the control.
- Resolve reach with support, pelvis, torso and clavicle before forcing the wrist. Keep the direction of the elbow or knee continuous near extension. Inspect the twist bones and the skin after the final blend.
- On the feet, measure displacement relative to the support during the planted phase, even on moving surfaces. Release the target when leaving the support. Check heel and toe separately.
- On failure, record the first frame, the pair of surfaces and the maximum distance. Also inspect the frames immediately before and after. Confirm alerts from geometric approximations on the real mesh.
- Seat a held object against the palm before closing the fingers, and close them on the real mesh. Finger order, throws and tools are in [Hands and held objects](handcraft.md).
