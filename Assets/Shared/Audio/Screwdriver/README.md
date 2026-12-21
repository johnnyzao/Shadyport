# Estiva · repair

The ElevenLabs Sound Effects MCP generated three groups with the model eleven_text_to_sound_v2, influence 0.5 and no looping. Each group returned four alternatives by default. The service stated 64 credits in total. The MP3s in Originais are the files as received, without conversion.

> Close-up dry foley of a small ratcheting screwdriver tightening a metal bolt inside a car engine bay, crisp metallic click on engagement, short tight ratchet clicks under torque, subtle steel thread friction, dry garage acoustics, no background noise, no music, realistic game SFX

| Original | Generation ID | Requested duration (s) | Credits |
| --- | --- | ---: | ---: |
| 01.mp3 | dHOynZGa1xsnCoYim9id | 3.0 | 5 |
| 02.mp3 | ZRwvAtXIOxfMgFOQvRYl | 3.0 | 5 |
| 03.mp3 | xYtdivJHv6kFP7FOnT4F | 3.0 | 5 |
| 04.mp3 | 1GZ2FoRHQFC66XXdYm8p | 3.2 | 5 |
| 05.mp3 | iQ1ZIBNEONxr0W5tvTgF | 3.2 | 5 |
| 06.mp3 | gKjrZm2V228tLTRFVlJg | 3.4 | 6 |
| 07.mp3 | SMuDBRXz8N30BCSTCDVj | 3.4 | 6 |
| 08.mp3 | 3zfFjMDS4U2hl3abDdsL | 3.0 | 5 |
| 09.mp3 | i7yQTvaGmu42AOsORji9 | 3.2 | 5 |
| 10.mp3 | Hbc3t1RWGCa7qQojh38Q | 3.2 | 5 |
| 11.mp3 | 0iexvUEoCEuKu5IxC0UL | 3.4 | 6 |
| 12.mp3 | 23ueWmMCy1e1UmMcJEbG | 3.4 | 6 |

## Assembly

From the root, run `python Tools/Audio/render_screwdriver.py` with NumPy, SciPy and SoundFile with MP3 support. The script uses the attacks and the tooth sequences of 01, 04, 05 and 11. Each variant combines five excerpts in different orders. The 130 Hz high-pass filter reduces low noise and the gradual ins and outs avoid abrupt cuts. The intervals between gestures are left free for the ambience of the match.

The windows at 6 s are 0.96–1.28, 1.45–1.78, 3.00–3.33, 3.92–4.25 and 4.88–5.17 s. The Mareta extends each excerpt and the respective times by the factor 13/12. The RMS target of 0.044 before soft limiting and the ceiling of 0.86 are kept. Rereading each WAV checks format, duration, energy, start and continuity of the five gestures and silence outside them. The technical validation does not replace listening in a match.
