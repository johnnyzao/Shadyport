# Phase 1 · In production · 14 December 2026

[Original](../thief_front.png) · [Rejected sheet](rotation-7.png) · [Prompts and reproduction](generate.py)

FLUX.1-schnell, Apache 2.0, Space black-forest-labs/FLUX.1-schnell via gradio_client 2.7.2, /infer, 4 steps, randomize_seed=False. Run python generate.py in this folder. The script reads the base prompt from the original record and skips existing PNGs.

Sheet 2048 × 832, seed 7. Rejections from left to right.

1. Front with a mask separate from the scarf, long jacket and no strap.
2. Profile with the mouth uncovered, hand in pocket and long sleeves.
3. The head is missing and the bag moved to the front.
4. Repeated front with the mouth uncovered and no strap.
5. Rear three-quarter without a visible knot and without the volume of the bag.
6. Open jacket, incomplete stripe and low scarf.

The opposite profile and the straight back view are missing. No view eligible for cropping or 3D. In the next series, reinforce the waistband at the waist, the continuous mask and the strap on the left shoulder.

The anonymous ZeroGPU quota blocked the head (1536 × 768, seed 7) and sheet 41. Heads 7, 41 and 113 and sheets 41 and 113 are still to be generated. Comparison and approval pending.

## Second series · Phase 1 partly reviewed

The player chose the profile and the rear three-quarter of the first sheet (figures 2 and 5) as visual references. Use the high quiff with a dark fade, the short bomber jacket, the cobalt stripe, the triangular emblem and the single strap. The scarf around the neck is a working hypothesis.

With authentication, the same Space produced five images before exhausting the ZeroGPU quota. See series.py for the exact prompts, 4 steps, randomize_seed=False. Portraits 1536 × 704 and bodies 2048 × 768. crops.py extracts the PNGs without resampling.

- retrato-7 shows the volume of the quiff and the pattern. Two profiles, no nape.
- retrato-41 shows the knot and the glasses frame. The first view is oblique and the scarf disappears from the front and the side.
- retrato-113 separates the mask from the knot and cuts off the hair. Rejected.
- estudo-7 turns the bomber jacket into a trench coat. Rejected.
- estudo-41 has the best silhouette continuity in this series. The seven cropped views serve only for comparison. All of them lose the stripe and lengthen the jacket. Views 3 and 4 repeat the angle and the strap disappears at the back.

The request estudo-113 was blocked. Seeds 82 and 309 were not run. Next attempt prepared in bomber.py (2048 × 832, 4 steps, seeds 7, 23 and 58), not rendered yet. No approved set for 3D.
## Direction chosen by the player · Phase 1

This decision prevails over the earlier hypotheses.

- Use [face B](portrait-41.png) for the shape of the face, jaw, nose and glasses. Replace only the hair with [hair A](portrait-7.png), with a high coppery quiff, separate curved locks and dark faded sides.
- Keep the clothing of the [profile](rotation-7-profile-chosen.png) and the [rear three-quarter](rotation-7-back-chosen.png). Waist-length mustard bomber jacket, long sleeves, cobalt stripe, triangular emblem, plain back with a black diagonal strap over the left shoulder, black watch, navy cargo trousers down to the ankles and white sneakers. Do not adopt the long jacket of study 41.
- The same patterned teal scarf sits around the neck at rest and rises to cover the lower part of the face during the heist. Preserve the knot at the nape and the position of the glasses in both states.

[Combination generator](direction-ba.py) with seeds 7, 23 and 58, 4 steps, no randomisation, 1536 × 704 and 2048 × 832. The Space receives textual descriptions. Check each result against the four PNGs. The first authenticated request was refused because the ZeroGPU quota was exhausted. The combined renders, the comparison of the views and the player's approval are missing before 3D.

## Local generation on the RTX 3060 Ti

The [local series](LOCAL.md) continues the study without depending on the Space quota. The chosen references stand. Approval for 3D is still pending.

## Six views under review

[Approved face, narrow stripe and six angles](six-views/README.md). The player has not yet approved the move to 3D.
