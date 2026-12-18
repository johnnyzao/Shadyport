# Northwind · tomadas de som (ElevenLabs)

Modelo: `eleven_text_to_sound_v3`, uma tomada por pedido (`generations_count: 1`), `duration_seconds: 1`.
Flow: `ln9CKAQemsFvqWvVFXAj` («Shadyport · Northwind · disparos 1218»). Converte cada mp3 com
`python -I converter.py originais/<nome>.mp3 <nome>.wav --max <s>` (passa-altos 45 Hz, PCM 16 bits, mono, 48 kHz, pico −1 dBFS).
Disparos `--max 0.3`, Cais `--max 0.4`, vazio `--max 0.15`. Os mp3 originais estão em `originais/`.

A arma nova tem silenciador, por isso as cinco propostas partem de um disparo silenciado.
A recarga **mantém o Direto 06 (`07-norte.wav`)**: o carregador sai e volta pelo mesmo caminho, com os mesmos contactos.

| Ficheiro | Proposta | Prompt | Estado |
| --- | --- | --- | --- |
| `disparo_direto.wav` | Direto | Single suppressed submachine gun shot, close-mic, dry, tight muffled pop with crisp mechanical bolt clack, short tail, no echo | gerado · `x1KzIfX1F112BZd2cIWP` · 0,30 s |
| `disparo_cinema.wav` | Cinema | Single suppressed submachine gun shot, close-mic, deep low-end thump under a muffled pop, brief small room reflection, short tail | gerado · `IiaRcmndTKi7fgMplml5` · 0,30 s |
| `disparo_ferrolho.wav` | Ferrolho | Single suppressed SMG shot dominated by a fast metallic bolt cycling clack, soft muffled puff, close-mic, dry | gerado · `0cj21eNAxwb3AchkQIgj` · 0,30 s |
| `disparo_cais.wav` | Cais | Single suppressed submachine gun shot outdoors by a concrete harbour wall, muffled pop with a short slapback echo | gerado · `nUCkaKNUGVsRHTxxqBL0` · 0,40 s |
| `disparo_pressao.wav` | Pressão | Single subsonic suppressed gunshot, soft pneumatic thud with a short air puff, no crack, close-mic, very short | gerado · `7OnEtdoWdM1apJsgZjIL` · 0,30 s |
| `vazio_direto.wav` | Disparo a vazio (comum) | Empty submachine gun dry fire, single crisp trigger click with a light hammer snap, close-mic, dry, no shot | gerado · `eM8wfardJBMmLgvtnQvA` · 0,15 s |

**Créditos:** gerados para o Shadyport com a conta ElevenLabs do jogador. Confirma a licença comercial do plano antes de integrar no jogo.

**Registo:** 18/12/2026 09:4x — a primeira geração (Direto) foi recusada com «Free generations are busy right now»; nada foi cobrado.
A ferramenta pediu para não tentar de novo no mesmo turno, por isso nenhuma tomada foi gerada nesta sessão.

18/12/2026 10:12 — depois do aumento da subscrição, as seis tomadas foram geradas à primeira (1,67 créditos cada, ≈10 no total). Nenhuma repetição.
18/12/2026 — **Aprovação do jogador:** disparo **Ferrolho** (`disparo_ferrolho.wav`) e recarga **Direto 06** (`07-norte.wav`). As outras quatro propostas ficam como arquivo.
18/12/2026 — Confirmado pelo jogador («Podes avançar»): Ferrolho no disparo, `vazio_direto.wav` no disparo a vazio e Direto 06 na recarga.
