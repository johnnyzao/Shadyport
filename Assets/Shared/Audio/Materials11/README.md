# Materials 11 · Impacts

All 20 takes were replaced on 24 December 2026 by the ones the player chose, generated in ElevenLabs (`eleven_text_to_sound_v3`): the hit comes first, with nothing before it, and the debris after. Metal now has three takes. The variations of each material are the same take less than 1.5 semitones apart. The text below describes the previous choice.

Choice approved in the Materials 11 gallery. Cinema for metal, vehicle sheet metal, wood, brick and stone. Direto 10 for headlights. Glass shared by windows and cars and the original tyre use the eight WAVs from PaineisV4. The Panel files from PaineisV4 and the Lamp files from FaroisV1 stay in the archive. Impacts with no match stay silent. The character audio is independent.

The manifest approved.csv identifies the 28 takes by the SHA256 of the PCM. sources.txt lists the CC0 sources of the study, including Kenney. No further sounds were generated in the integration.

To reimport the 20 WAVs into Unreal 5.9, run Tools/Audio/import_support.py with -run=pythonscript and -FugaMateriais11. Add -FugaVerifySupport to verify only. Run Tests/test_materials_audio.py to check sources and packages.

To hear the control sequence, open /Game/Shadyport/Maps/Menu in Development with -game -FugaWardrobe -FugaMaterialsProbe -FugaAudioProbe=<pasta>. The test uses components with materials from the palette and plays the eight groups in sequence. It does not check the coverage of each facade on the map. Classification as brick requires M_brick or the Brick tag.
In the check of 14/12/2026, Baia.umap showed no direct reference to M_brick. The placement in a match remains to be confirmed. The brick colour in the generator is not enough to classify a wall.
