# Riptide · áudio (estudo, não integrado)

Todos os WAV: PCM 16 bits, mono, 48 kHz.

## Aprovado pelo jogador (18/12/2026): «Ferrolho em tudo»

| Gesto | Ficheiro a integrar |
| --- | --- |
| Disparo | `Propostas/Riptide_Disparo_03_Ferrolho.wav` (tomada B, 320 ms) |
| Disparo a vazio | `Riptide_Vazio.wav` (vazio B, 120 ms; comum a todas as propostas) |
| Recarga | `Propostas/Riptide_Recarga_03_Carregador.wav` (Direto 06 com +3,5 dB abaixo de 220 Hz a partir do encaixe; marcas f4 e f14 intactas) |

Na integração, importar estes WAV e verificar a correspondência amostra a amostra.

## Gerado no ElevenLabs (18/12/2026)

Modelo `eleven_text_to_sound_v3`, influência do prompt 0,3, sem loop. Fluxo `eEwJBswTZfH3Bq6oVRhO`. 2 tomadas por gesto, 8 créditos cada (32 no total). Nenhuma geração foi repetida. Os MP3 originais estão em `Originais/`, com a conversão WAV ao lado (PyAV, 48 kHz mono).

| Ficheiro | Gesto | Prompt |
| --- | --- | --- |
| `shot_a.mp3` → `Riptide_Disparo_TomadaA.wav` | disparo | *Single shot from a suppressed 9mm submachine gun, close to the listener, first-person. Tight muffled thump with a sharp mechanical bolt clack, short dry body, no echo, no reverb, tail fades out within 0.25 seconds. One shot only, isolated, no music.* |
| `shot_b.mp3` → `Riptide_Disparo_TomadaB.wav` | disparo | o mesmo |
| `dry_a.mp3` → `Riptide_Vazio_TomadaA.wav` | disparo a vazio | *Dry fire click of an empty submachine gun, close to the listener, first-person: a single crisp trigger and hammer click with a small metallic body, no shot, no echo, no reverb, tail under 0.15 seconds. One click only, isolated.* |
| `dry_b.mp3` → `Riptide_Vazio_TomadaB.wav` | disparo a vazio | o mesmo |

Medições (pico, atividade a −40 dB, centróide espectral):

- **Disparo A**: −7,4 dBFS, 0–297 ms, 4,8 kHz. Um ataque só, abafado, como pede o silenciador do conceito.
- **Disparo B**: −2,2 dBFS, 0–308 ms, 5,6 kHz. Disparo e clack do ferrolho 50 ms depois.
- **Vazio A**: −22 dBFS, com ruído até 403 ms. **Rejeitado.**
- **Vazio B**: −2 dBFS, 0–95 ms. **Proposto:** `Riptide_Vazio.wav`, cortado a 120 ms.
- Referência fora das cinco: o disparo **Ferrolho aprovado da Northwind** (preview `shadyport-northwind-01`), com 5,75 kHz e 283 ms. Pelo centróide, Direto (4,8 kHz) e Abafado (2,3 kHz) são as propostas mais afastadas. Ferrolho (5,6 kHz) e Cobalto (7,1 kHz) ficam perto da Northwind: convém comparar em rajada antes de escolher.

## Propostas (`Propostas/`)

Derivadas por DSP local (`numpy`/`scipy`), sem novas gerações. O ganho de origem mantém-se: a igualação de volume é só da preview.

| Disparo | Como se fez |
| --- | --- |
| 01 Direto | Tomada A cortada a 320 ms (fade de 40 ms) |
| 02 Cinema | Tomada A, +4 dB abaixo de 180 Hz e reflexões a 11, 23 e 41 ms (−13, −17 e −22 dB), 420 ms |
| 03 Ferrolho | Tomada B (com o clack do ferrolho), 320 ms |
| 04 Abafado | Tomada A com passa-baixo a 2,6 kHz, 200 ms (o mais curto, para cadência alta) |
| 05 Cobalto | Corpo da A (passa-baixo a 3 kHz) com os primeiros 30 ms da B em passa-alto (2,5 kHz), 300 ms |
| Referência fora das cinco | Ferrolho aprovado da Northwind (a outra SMG), só na preview |

| Recarga | Como se fez |
| --- | --- |
| 01 Direto | `07-norte.wav` do Direto 06, **byte a byte** (SHA-256 `b81573b8…85a1`, igual ao do manifesto aprovado) |
| 02 Cinema | `Cinema/07-norte.wav` da seleção, byte a byte |
| 03 Carregador | Direto com +3,5 dB abaixo de 220 Hz a partir da marca 14 (encaixe), para um carregador AR maior |
| 04 Seco | Direto com as caudas apagadas a −9 dB 140 ms depois de cada marca |
| 05 Doca | Direto com um eco curto a 9 ms (−11 dB, 300 Hz a 5 kHz) |

As marcas de contacto do Direto mantêm-se nos fotogramas 4 e 14 a 24 fps (167 e 583 ms), como na Norte. A recarga reaproveita o gesto da Norte, por isso **não se geraram tomadas novas de recarga**. Só se justificam se o puxar da manivela entrar na recarga a vazio (ver `HANDOFF.md`).
