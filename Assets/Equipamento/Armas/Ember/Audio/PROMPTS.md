# Ember · som (ElevenLabs)

**Escolha do jogador (18-12-2026): Direto em tudo.** Ficheiros finais em `Aprovado/`: `Ember_Disparo.wav` (tomada B), `Ember_DisparoVazio.wav` (síntese Direto) e `Ember_Recarga.wav` (Direto 06, bytes originais).

Fluxo ElevenLabs: `4MutU5ZovBXOTCMgKqhO` · modelo `eleven_text_to_sound_v3` · 0,5 s · prompt_influence 0,6 · loop desligado.
Referência ouvida antes de gerar: `02-brasa.wav` do Direto 06 (recarga) e o Estalo `shot1_0` da Brasa (disparo atual).

## Disparo silenciado · 18-12-2026 · 2 tomadas (2 créditos)

> Single suppressed pistol shot, close to the listener, first-person. A muffled, dry thump with a clear short attack, followed by the crisp mechanical clack of the slide cycling about 20 ms later. Short body, natural tail fading out fully within 250 milliseconds. No echo, no reverb room, no music, no ringing metallic tone, no second shot.

| Tomada | Geração | Original | WAV (48 kHz, 16 bits, mono, pico −6 dBFS, ataque a 1 ms) | Leitura |
| --- | --- | --- | --- | --- |
| A | `KTntsVZRCyT7QLF6CngQ` | `Originais/Ember_Disparo_EL_A.mp3` | `Ember_Disparo_EL_A.wav` (480 ms, −25,5 LUFS) | Estalido inicial, abafo 20–40 ms, ferrolho 50–70 ms. Corpo grave longo, −38 dB aos 230 ms. |
| B | `Owh6I0ZgNXvYhODbWkKn` | `Originais/Ember_Disparo_EL_B.mp3` | `Ember_Disparo_EL_B.wav` (464 ms, −26,6 LUFS) | Mais seca: ataque 10 ms, abafo 20–30 ms, ferrolho 50–60 ms, abaixo de −45 dB aos 150 ms. Tique solto aos ~120 ms (cortado nas propostas). |

O ferrolho chega aos ~50 ms em ambas, e não aos 20 ms pedidos. Na animação, a corrediça recua com o clique, aos 50 ms.

A primeira tentativa (no mesmo dia, mais cedo) devolveu «Free generations are busy… Nothing was charged» e não foi repetida nesse turno. Repetiu-se depois de o jogador subir a subscrição.

## Disparo a vazio · aprovada a síntese Direto (sem tomada do ElevenLabs)

> Pistol dry fire on an empty chamber, close to the listener: a single short trigger pull ending in one small, firm hammer click of polymer and steel. Clear attack, very short body, silence after. No gunshot, no echo, no reverb, no rattling, no repeated clicks, no high pitched ringing.

O jogador aprovou a síntese Direto (`Aprovado/Ember_DisparoVazio.wav`, clique do martelo aos 45 ms). O prompt fica para uma tomada futura, só se for pedida.

## Recarga

Mantém o Direto 06 (`02-brasa.wav`, marcas aos 208 e 667 ms). Não se gera.

## Propostas da preview

`gerar_som_preview.py` (corre a partir da raiz do Shadyport) escreve `.runtime/previews/shadyport-ember-01/som/`:
Direto = B seca; Cinema = A com reflexões curtas; Polpa = B com graves; Trinco = B com o metal do ferrolho; Camurça = A suave e curta.
`Provisorio/` guarda as sínteses antigas do disparo, só para histórico. Ainda nada está integrado no jogo. A integração cabe ao orquestrador.
