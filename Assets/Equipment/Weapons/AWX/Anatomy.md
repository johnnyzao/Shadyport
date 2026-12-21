# AWX · anatomical check (18 Dec 2026)

This study was done on the browser bench and was not validated in Unreal. The poses were built by IK on SK_Thief with the Rua_M skin. They are not clips from the game.

## Method

- The bench is in `output/AWX-1218/anat/`. Open it with `index.html` (served over HTTP) and repeat it with `node run.mjs "index.html" relatorio.json`. It accepts the parameters `?so=cara` and `?so=recarga&roll=&gmz=&kno=&arc=`. It uses the reference checker `anatomy.js` (the same as in `knock-anim-1217`), the IK engine, the unchanged `AWX.glb` and the Rua_M skin.
- The collisions were measured on the visible mesh against a distance field per part (AWX_Body, AWX_Magazine and AWX_Bolt, 3 mm grid), with a skin tolerance of 1.2 cm. The sampling covered the palm, each finger, the arms, the torso and the head.
- The requested wrist is calculated before the engine *clamp* (flexion, deviation and pronation-supination from the reference pose). `anatomy.js` does not measure the wrist and the engine limits it, so the checker never reports violations.
- The reload reproduces the curves of design 3 in `ShadyportReloadView.cpp`, with T from 0 to 1 in steps of 1/48. The bolt lifts 65° (0–45 % of the Sweep) and moves back 9 cm (45–100 %). This split of the Sweep is an assumption.
- The positions are in cm in the grip reference frame: X forward (barrel), Y to the left and Z up. The origin is the HandGrip_R socket.

## Results per pose

| Pose | Angles | Largest penetration | State |
| --- | --- | --- | --- |
| Aim | Neck 30/15/10, spine 30/−10/0, elbow 87.7°. R wrist: flexion 33°, deviation −17°, pronation 81°. No limits exceeded | Left hand, ring finger −2.15 cm at (47.3, 0, 6.8) with X40 (middle −2.85 with X36). Stock in the torso −1.3 cm at (−31.4, 2.1, 6.9) | Fail |
| Ready | Elbow 71.7°. R wrist: flexion 53°, deviation −18°, pronation 80° | The left hand does not reach X36/40/44: 10.1/13.7/17.3 cm short. Stock in the torso −1.95 cm at (−30.7, 0.8, −4.4) | Fail |
| Hip | Elbow 104.8° | Stock in the torso −3.45 cm at (−28.2, 0.2, 1.2) and R arm −2.37 cm. The L hand is 3.9/7.5 cm short at X36/40 | Fail |
| Reload (game curves) | L elbow up to 110°. Requested L wrist: pronation-supination up to −114° (limit ±95) at T 0–0.04 and 0.958–1, deviation up to 58° (limit ±25) at T 0.08–0.79 | See failures 4 to 7 | Fail |

- **Eye and scope:** when aiming, the eye is on the axis (Z 15.7) with an error of 0.02 cm and a distance to the eyepiece of 6.6 cm. The head is +1.55 cm from the eyepiece, at (−5.1, 1.3, 19.6), without touching it.
- **Right hand and trigger:** with the contact moved to (1.4, 0, −1.5) (+2 cm in X), the index finger reaches the trigger at 0.1 cm with almost full closure. The thumb goes in −1.17 cm, the palm and the little finger −0.57 cm and the index finger −0.45 cm, all within tolerance. With the original contact (−0.6, 0, −1.5), the thumb went in −1.77 cm, the little finger −1.35 cm and the index finger was 1.24 cm from the trigger.
- **Bolt:** the ball is 1.13 cm from the weapon (minimum with the bolt lifted and not pulled back) and 1.37 cm when fully back. The handle is 0.39 cm away at (8, 2.9, 12.3). It does not hit the eyepiece or the stock.
- **Collisions with the own body:** none, in every pose and at every T.

## Reproducible failures and fixes

1. **Face without support on the stock (aim).** With the eye on the axis and the neck flexed 30°, the face is +3.46 cm above the comb, at (−12.5, 3.9, 12). With the head straight, the chin went −3.15 cm into the stock. The comb is 6.35 cm below the axis (Z 9.35). **Fix:** add a *cheek riser* of +3.0 to 3.5 cm (comb at Z ≈ 12.5) between X −30 and −14. The alternative is to accept the face without support, keeping the neck flexed 30°.
2. **Stock in the torso (aim, ready, hip and reload).** It goes in between −1.3 and −3.45 cm. **Fix:** move the butt away from the chest along the body's +Z, 0.5 cm when aiming, 1 cm when ready, 2 cm in the reload and 2.5 cm at the hip, or move it 2.5 cm outwards from the armpit.
3. **Left hand on the handguard.** When aiming, the hand reaches X36–40, but the fingers go in −1.65 to −2.85 cm, and at X44 it is 4.4 cm short. In ready and hip it does not reach X ≥ 36. The maximum measured reach is X30 when aiming, X18 when ready and X22 at the hip and in the reload. **Fix:** use X38–40 when aiming with the hand cupped sideways and the finger closure limited to ≤ 0.5, or lower the grip 1 cm in Z. In ready and hip, place the hand at X18–22.
4. **L thumb in the body at rest (reload, T 0–0.04 and 0.958–1).** It goes in −1.9 cm at (26.7, 1.2, 4.3) and asks for a pronation-supination of −114°. **Fix:** rotate the hand at rest 20° in supination and raise the thumb 1.5 cm.
5. **Magazine (T 0.06–0.23 and 0.44–0.77).** The requested wrist deviation is between 54 and 58° in the five orientations tested and the engine misses the target by up to 1.8 cm. The fingers go in −1.65 cm into the magazine and −2.25 cm into the body. At the insertion (T 0.729), the ring finger goes in −2.55 cm at (16.9, 0, 3.6). **Tested fix (variant B):** weapon roll of 30° instead of 12° and grip at Z −2.5 instead of −1. The pronation-supination becomes −94.7° (within the limit) and the penetrations drop to −1.65 cm. The deviation is still between 24 and 65°, so the hand target still needs rotating some 35° in radial deviation.
6. **Hand on the way to the bolt (T 0.81–0.83 and 0.92–0.94).** The little finger and the ring finger go through the receiver: −2.85 cm at (19.8, 0.1, 3.8), (11.7, −0.1, 6) and (16.6, 0, 7.5). Variant B does not solve it. **Fix (not tested):** open the fingers (closure 0) in these intervals and pass the hand 3 cm higher in Z.
7. **Ring finger in the eyepiece (T 0.854–0.896).** It goes in −1.35 to −1.97 cm at (−0.2 to 0.2, 0.5 to 1.1, 14.9 to 15.6). **Tested fix:** shift the ball target by (0, +1.2, −0.8) cm and add a 5 cm outward arc. The penetration drops to −0.67 to −1.0 cm, within tolerance.

## Limits

- Lean and Slim cannot be measured: `Rua_M.glb` and `Ladrao.glb` have no *morph targets*.
- In the game, `FShadyportReloadView::SupportOffset` is declared but not called, and the `FSupportGrip` table in ViewArms only has design 0. The left hand of the AWX does not follow the part in the engine, so phases 4 to 7 describe the target and not the current behaviour.
- The elevation and protraction of the clavicle were left unmeasured (the bench returns shoulder extension 0). First person was not checked. Unreal was not opened.
- The mesh has no slot for the bolt. The root of the handle at rest is inside the receiver and was excluded within a 4 cm radius.

Results: `report_A.json` (all poses), `report_B_reload.json` and `report_face.json`. The captures are in `capturas/A/` and `capturas/B_recarga/`.
