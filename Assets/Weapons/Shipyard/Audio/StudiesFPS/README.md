# Shipyard 07 · sound studies A and B

**Under review in Unreal.** 40 effects were imported for Dock 07. The artistic choice is still pending. MK4A and R880 are fictional identifiers. The selection of sounds does not determine the game classes.

## Provenance and distribution rights

| Recording | Author and origin | Licence and attribution | Use |
| --- | --- | --- | --- |
| [The Free Firearm Sound Library · Prepared SFX Library](https://opengameart.org/content/the-free-firearm-sound-library) | Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Credits optional. | Twelve field takes for the actions, with the origin identified in the [record per file](measurement.csv). |
| [Tools Ratchet](https://commons.wikimedia.org/wiki/File:Tools_Ratchet.ogg) | CapsLok, via Freesound | CC0 1.0. Credits optional. | Recording of a ratchet tool in a garage. |
| [Buckling on seatbelt clattering](https://commons.wikimedia.org/wiki/File:Buckling_on_seatbelt_clattering.ogg) | natalie, PDSounds.org | Dedication to the public domain by the author. Credits optional. | Recording of a seat belt buckle. |

The three sources allow copying, editing and redistribution, including incorporation into commercial games, with no payment or mandatory attribution. We kept the credits, the originals used and the identification sheet of the library in [Sources](Sources). There is no material extracted from games or videos.

## Listening in Dock 07

Select **1** or **3**. **F8** cycles through the synthesised reference, A and B. **L** lets you hear an isolated action. **F7** repeats the sequence of swap, aim, action and reload. Compare first in the same environment and with the same perspective.

- **A** uses three takes per model. The ratchet accompanies the reload and the buckle marks the swap.
- **B** uses three other takes per model. The buckle accompanies the reload and the ratchet marks the swap.
- **F9** switches between short filtered interior reflections and the original exterior tail. They are two treatments of the recordings. The practice room keeps the same geometry and there is no continuous ambience track.
- **F10** switches between local playback and a simulated source at a distance. The Bay network test keeps the existing sounds.

The seven original references remain available. The proposals only move on to the remaining models after the player's choice.

## Preparation and levels

In [Exports](Exports) there are 24 actions, eight reloads and eight swaps. The WAVs are stereo 16-bit PCM at 48 kHz. The duration is 1.25 s for an action, 0.55 s for a reload and 0.28 s for a swap. The generator checks for a dominant attack, applies short fades and avoids hard cuts.

The 24 actions start from −23.50 LUFS in windows of 1.25 s. Twelve takes needed soft peak limiting. The peaks of the files ended up between −4.43 and −1.11 dBFS. The synthesised reference was measured with silence filling the window.

What matters for the comparison is the playback level. In the first pass, the exterior MK4A B differed by 2.93 LU from A. Part of the tail fell below the BS.1770 measurement threshold after the mix. I checked the waveform against the original and adjusted the decay between 55 and 650 ms in five MK4A takes, with a gradual rise of 0.5 to 2 dB. I kept the attack and the playback gain shared. The simulation of the local gain of 0.38 predicts between −31.93 and −31.85 LUFS. Before the gain, the maximum difference from the initial target is now 1.71 LU. The manifest distinguishes these two levels. The proof in the game uses the Unreal output, including the engine processing.

The [manifest](measurement.csv) records origin, position of the attack, treatment, level and peak of each output. To regenerate use `python -B Tools/shipyard_audio_studies.py` with PyAV, NumPy and pyloudnorm. The Unreal Python runs `Tools/import_shipyard_studies.py` to create the SoundWave assets in `/Game/Shadyport/Audio`. The names follow `Shipyard_<A|B>_<MK4A|R880>_<In|Out>_<Shot1|Shot2|Shot3|Reload|Equip>`.
