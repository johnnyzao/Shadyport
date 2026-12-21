# Layers and locomotion

1. Identify the source of the physical displacement and of the pose. For mocap follow the selection and origin record of Assets.md. Confirm scale, hierarchy, reference pose and axes after retargeting.
2. For the affected chain, note in order who writes each transform, in which space, with what weight and whether it adds or replaces. Include corrections after the animation, aim, equipment and IK.
3. When a strange rotation appears, compare the local and the accumulated transform before and after each layer at the same instant. Isolate the first one that introduces the error. Avoid cancelling it with an inverse rotation in another layer.
4. Preserve stride, supports and physical trajectory when overlaying the gesture. Check changes of speed, direction and shoulder during contact. Resolve grips on the composed pose and inspect again after any late adjustment.
5. Test zero, intermediate and full weights, as well as an interruption halfway through the blend. Look for position jumps, joint inversions and corrections that persist on the return to rest.
