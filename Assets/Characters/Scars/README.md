# Raven facial marks Â· isolated study

Original hand-authored variable-width paths for the right side of the Fit12 face. The player supplied three images as visual references. No image pixels, licensed textures, mesh data or eye effects are embedded. The shared Dock07 surfaces do not cover facial marks. The existing private Raven layer contains only the original left scar with the white eye. Leave that option and the clean state unchanged.

Run `python -B Assets/Characters/Scars/fields.py` with NumPy, OpenCV and SciPy to regenerate the two fields. Paths are measured in texels, using a top-left origin in the 2560 Ã— 2048 window beginning at (1024, 1152) of the 8192 Ã— 4096 atlas. Larger local Y values run toward the forehead.

Read PNG channels as independent linear data without premultiplication. Red gives pale tissue, green gives pink pigmentation, blue stores signed relief with 128 neutral, alpha controls roughness reduction. Neutral RGBA is (0, 0, 128, 0). Preserve the clean skin tone and pores when applying pigment, derive the normal from height, and retain the other material channels. Neither field selects the eye material. Keep the existing scar hidden for both studies.

The local geometry check in `output/raven-scars-study/art/check.py` uses data of the retired body, kept on one PC, to test right-side coverage and exclusion of the heart and original scar. It also reports overlap with the padded make-up domain. The player approved these marks. See the [Wardrobe record](../Models/Street/README.md#raven-scars) for how they are in the game.
