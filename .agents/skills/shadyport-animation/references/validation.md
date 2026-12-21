# Validation

Follow [Animation](../../../../Docs/Rules/Animation.md) for limits and coverage and [Development](../../../../Docs/Rules/Development.md) for execution. Keep evidence in `output/<execução>/`. Pass tests that open Unreal through `Tools/RunTest.py` with the maximum number of simultaneous instances.

Choose the tests by what they measure. Confirm arguments, models, duration and frames actually captured before interpreting the result.

| Question | Tool and limit |
|---|---|
| Does the joint exceed its range or does the skin go through a surface? | `Tests/amplitudes.py` and `Tests/skin.py` use the compatible skin capture. Identify omitted joints, surfaces and vertices. |
| Does the gesture with a weapon keep the transition? | `Tests/plate_gesture.py` only for supported actions. Confirm the weapon is visible in Unreal. |
| Do the two clients agree? | `Tests/gesture_net.py` compares compatible logs. Also check the image of both clients in the TestZone. |
| Is there contact during the cash cycle? | `Tests/cadence_skin.py` uses the geometry of the bundle. For another shape, measure its own surface. |

If coverage is missing, add a specific measurement. An empty capture, a missing model or a partial sample leaves the case unverified.

Build a matrix by applicable action, body, equipment, state, shoulder and network role. Record per case the observed interval, the worst measurement, the frame, the result and the evidence. Review in motion and frame by frame, including transitions. Repeat failures after the fix. Keep the A/B performance comparison under the required conditions. Separate technically approved cases, failures and unverified cases.
