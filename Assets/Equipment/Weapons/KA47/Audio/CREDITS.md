# KA47 · sound · prompts and credits

Generated with the ElevenLabs sound effects generator (MCP `elevenlabs`) on 18/12/2026 for Shadyport.
Model `eleven_text_to_sound_v3`, prompt influence 0.3, no loop, flow `Vqhml2uEySX0yWxKR2Co`.
The originals (MP3 44.1 kHz) are in `Originals/`. The masters, in WAV PCM 16 bit, mono and 48 kHz, come from `process_audio_KA47.py`.

| File | Generation | Credits | Notes |
| --- | --- | --- | --- |
| `Originals/KA47_Shot_ElevenLabs_SBZ7K4xJ1XczaCn9LkUZ.mp3` | SBZ7K4xJ1XczaCn9LkUZ (take A) | 50 | **Approved**: base of the master `KA47_Shot.wav`, with the Fundição processing |
| `Originals/KA47_Shot_ElevenLabs_6CoR6fMbug5b48LiepGe.mp3` | 6CoR6fMbug5b48LiepGe (take B) | 8 | Alternative: decays without a second hit and reaches −20 dB at 122 ms |
| `Originals/KA47_Shot_ElevenLabs_v1aoXnqInT242tJlfRZw.mp3` | v1aoXnqInT242tJlfRZw (take C) | 8 | Second hit at 60–80 ms (sounds like a double shot), not recommended |
| `Originals/KA47_Empty_ElevenLabs_Z7TEsoCjf27kpl6d5olO.mp3` | Z7TEsoCjf27kpl6d5olO | 50 | **Approved**: base of the master `KA47_Empty.wav`, with the Fundição processing |

Takes B and C were generated at the player's request, after they upgraded the subscription. The MCP charged 8 credits per take, with the 50 % launch discount for sound effects stated by the service.

## Prompts (literal)

**Shot** (all three takes):
> Single gunshot from a 7.62 wooden-stock assault rifle, close first-person perspective, dry outdoor recording. Sharp clear crack attack, dense punchy mid-low body with a slight wooden-steel rattle, short natural tail that fades out within 0.3 seconds. One shot only, no echo, no music, no shell casing, no ringing.

**Empty shot**:
> Dry fire of an empty assault rifle: trigger pull and the hammer snapping forward on an empty chamber. A single close, short, dull metallic click with a little wooden body, clean attack, very short tail under 0.15 seconds. No gunshot, no ringing, no echo, no handling noise.

## Approved masters (by the player on 18/12/2026)

| File | Origin | Duration | Peak | RMS 80 ms | SHA-256 (start) |
| --- | --- | --- | --- | --- | --- |
| `KA47_Shot.wav` | Take A with Fundição: 380–950 Hz band saturated and tail of 0.32 s | 0.32 s (15 360 samples) | −3.9 dBFS | −12.8 dBFS | 199eb92a2772606d |
| `KA47_Empty.wav` | Empty with Fundição | 0.16 s (7 680 samples) | −6.0 dBFS | −19.8 dBFS | 02982a403678e4e8 |

The two masters are identical, byte for byte, to `disparo-fundicao-a.wav` and `vazio-fundicao.wav` in the preview, which were the ones heard and approved. They are in WAV PCM 16 bit, mono and 48 kHz and come from `process_audio_KA47.py`.
**Reload:** the `06-KA47.wav` from Direto 06 stays, without being regenerated. The SHA-256 matches `Docs/Identity/WeaponSounds/Direct-06.sha256`.
