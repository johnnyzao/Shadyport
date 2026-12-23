# Weapon swap

Tecla proposal, chosen by the user on 23 December 2026: one low, muted key click that stays in the background. Four takes, `Swap_Key_1` to `Swap_Key_4`, WAV mono, 48 kHz, 16 bit, 160 ms, with the click at 12 ms. The same takes play on every floor.

- In the game: `Equip` in ShadyportFootAudio.cpp, gain 0.17, only for the local player. After the calculated game mix it sits at −33 dB, the level of a running footstep. The previous sound sat at −15 to −17 dB.
- It never ducks other sounds: do not add `Swap_Key_` to ShadyportLighthouse.cpp.
- Origin: ElevenLabs `eleven_text_to_sound_v3`, 0.5 s, `prompt_influence` 0.5, flow Tw90Q6Gqgvgt3QdQW7V8, generated on the user's account. Prompt: «Mechanical keyboard switch pressed once, soft low muted tactile click, close-mic, dry». The takes are in `raw/`.
- Edit: one take per variation, cut 10 ms before and 80 ms after the peak, high-pass at 90 Hz, pitch 0, −0.4, +0.4 and −0.2 semitones, all at the same loudness. Rebuild with `python Assets/Shared/Audio/WeaponSwap/build.py`.
- Import: Tools/Audio/import_support.py with `-ShadyportWeaponSwap`. Add `-ShadyportVerifySupport` to only verify.
