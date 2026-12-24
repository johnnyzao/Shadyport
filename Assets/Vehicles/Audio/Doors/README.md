# Closing of the side doors

On 18 December 2026, the player chose Direto 01 for the Tidal GT, Bica, Apex, Regent, Wharf and Thunder. The sound plays once when the door touches the bodywork, on entry and on exit. The player approved the integration in Unreal with an opening of 30°. The game plays Direto 01 in spatial audio on closing.

- `Direct01.wav` is the file approved in the preview, PCM 16 bit mono at 48 kHz, with the attack aligned to the contact.
- `ElevenLabs-01.wav` keeps the first original take in stereo. [Generation in ElevenLabs Sound Effects v3](https://elevenlabs.io/app/sound-effects/history?id=HEPujNcepDQ2aP7XSdcY), requested duration of 0.5 s, influence of 30%, no looping.
- SHA-256 of the approved file `7085ccd8cb201ea1626084156ed963969248b8b60fae9253e361868784062ed0`.

The game loads the PCM from `Content/Shadyport/Fleet/door-direct01.pcm`. The `Shadyport.TestSideDoors` trial in the TestZone checks the garage models and the restoration of the bodywork after closing. The six cars it was first chosen for left the game on 22 December 2026. The sound stays on the cars that replaced them. The Lambo keeps its own behaviour.

## Opening

On 24 December 2026 the player chose the opening sound: `Open01.wav`, ElevenLabs (`eleven_text_to_sound_v3`), PCM 16 bit mono at 48 kHz, loaded from `Content/Shadyport/Fleet/door-open01.pcm`. Every car now makes the same two sounds, one when a side door leaves the frame and one when it shuts. Until then only the Lambo had a sound.

## Original request

One modern car side door shutting firmly, exterior close microphone. Immediate solid low thump of the rubber seal and a distinct short mechanical latch clack together, brief natural body resonance fading to silence. Dry isolated realistic automotive Foley, no engine, no ambience, no music.
