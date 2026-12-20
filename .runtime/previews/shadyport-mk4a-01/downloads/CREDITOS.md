# MK4-A · áudio · prompts e créditos

Estado: **aprovado pelo jogador a 18/12/2026** para o disparo, o disparo a vazio e a recarga. Nada daqui está integrado no jogo.

- **Disparo aprovado:** `MK4A_Disparo_EL04.wav` (ElevenLabs · Cheio). Na preview o jogador ouviu-a com a «tomada B» ativa, mas o Cheio só tem uma tomada: A e B tocam o mesmo EL04.
- **Disparo a vazio aprovado:** `MK4A_Vazio_EL01.wav` (ElevenLabs, única tomada).
- **Recarga aprovada:** Direto 06, `01-mk4a-anterior.wav` (SHA-256 `6badb3ef…540e`), sem alterações.
- Importar o WAV aprovado e verificar a correspondência amostra a amostra antes de o integrar.

## Tomadas geradas (ElevenLabs)

| Ficheiro | Gesto | Modelo | Prompt (literal) | Definições | Créditos | Data |
| --- | --- | --- | --- | --- | ---: | --- |
| `MK4A_Vazio_EL01.mp3` (original) · `MK4A_Vazio_EL01.wav` | Disparo a vazio | `eleven_text_to_sound_v3` (Sound Effects v3) | Rifle dry fire, single hammer click on an empty chamber, close-mic, short dull metallic snap, no ringing | prompt influence 0,3 · loop desligado · 1 variação | 50 | 18/12/2026 |
| `MK4A_Disparo_EL01…EL04.mp3` (originais) · `MK4A_Disparo_EL01…EL04.wav` | Disparo | `eleven_text_to_sound_v3` (Sound Effects v3) | Single 5.56 carbine rifle gunshot, close-mic, sharp clean crack with tight punchy body and a short natural tail that dies quickly, dry, no echo | prompt influence 0,3 · loop desligado · 4 variações (predefinição) | 33,3 (4 × 8,33) | 18/12/2026 |

- Fluxo ElevenLabs: «Shadyport MK4-A SFX 1218» (geração `SrwSSrIpMJJZhyPJ1Mk4`). Duração original 0,48 s.
- O WAV é PCM 16 bits, mono, 48 kHz, convertido do MP3 sem ganho nem normalização. Leva só o corte do silêncio inicial (2 ms de folga) e um fade de 8 ms no fim, com 0,301 s.
- O uso segue os termos da conta ElevenLabs do jogador.

- Disparo: mesmo fluxo, nó `IoY3a5z0i2MHEMeEn42m`, gerações `LH9U4FWGfi3EqAKEqUwN` (EL01), `sToyGYpv1hxXPbKZysBj` (EL02), `M6ZQmXkBd5MyPeeD2atN` (EL03) e `31E03Y0rVDzrgFoojGIn` (EL04). Gerado depois de o jogador aumentar a subscrição. Cada original tem 3 s.
- Os WAV do disparo são PCM 16 bits, mono, 48 kHz, sem ganho nem normalização. Levam o corte do silêncio inicial (2 ms de folga) e da cauda aos 470 ms, a duração do Estalo, com fade quadrático de 40 ms. Picos dos originais: EL01 −1,1 dBFS, EL02 −7,1, EL03 −1,3 e EL04 −5,4.

### Não geradas

A **troca de modo** foi recusada a 18/12 («Free generations are busy», sem custo) e ficou por gerar. Só faz sentido se o jogo tiver seletor de modo. Prompt preparado: `Rifle fire selector lever flicked, single crisp detent click, close-mic, very short, no ringing`

## Sons reaproveitados (aprovados, cópia exata)

- **Recarga · Direto 06:** `01-mk4a-anterior.wav` de `Docs/Identidade/SomArmas/FUGA-Recargas-Direto.zip`, com SHA-256 `6badb3ef…540e`, que confere com `Direto-06.sha256`. O mecanismo (sair e encaixar o carregador, marcas 6 e 20) mantém-se, por isso não há proposta nova de recarga.
- **Recarga · Cinema, Polpa, Trinco, Camurça e Anterior:** `01-mk4a-anterior.wav` de cada pasta de `FUGA-Recargas-Selecao.zip`, só para comparação.
- **Disparo · Estalo:** `shot0_0` e `shot0_1` de `Docs/Identidade/Impactos02/banco.js`.
- **Impactos:** Estalo (parede, metal, madeira, vidro, personagem) e Polpa (cabeça, corpo) do mesmo banco. Ver `Docs/Identidade/Impactos02/creditos.txt`.

## Misturas de comparação do disparo (preview)

`Cinema` é um processamento local do Estalo `shot0_0` (prateleira grave e reflexões curtas, em `preparar_audio.py`). As propostas 3 a 5 da preview são as tomadas ElevenLabs: Seco (EL01, com EL02 como tomada B), Duplo (EL03) e Cheio (EL04). As misturas Cais, Ferro e Compacto saíram da preview.
