# Reparação, cocaína e colete com a arma

Sons de 20 de dezembro de 2026 para os gestos que passaram a guardar e a sacar a arma dentro do mesmo tempo de uso. WAV mono, 48 kHz, 16 bits. Cada ficheiro é o gesto completo, tocado em 2D só para o jogador local.

Não há sons gerados de novo. `mix_weapon_gesture.py` volta a colocar os sons já aprovados de cada gesto (chave de fendas de `Screwdriver/`, fungadela de `Cocaine/`, colete de `Slice09/`) nos tempos de `HandProgress` em ShadyportConsume.cpp, e junta-lhes guardar e sacar do `PlateKit/`. A proveniência e os direitos estão nessas pastas.

## Instantes

- Reparação a 6,0 s: guardar 0,18 · cinco apertos entre 1,20 e 5,00 · sacar 5,94 s. A versão de 6,5 s segue o mesmo relógio.
- Cocaína, 3,2 s: guardar 0,26 (0,40 s no total, ao ritmo de uma troca de arma) · fungadela 1,20, como antes · sacar 3,14 s.
- Colete, 2,0 s: guardar 0,18 · pegar 0,36 · vestir 0,88 · apertar 1,57 · sacar 1,94 s.

Se `HandProgress` mudar, corre `python mix_weapon_gesture.py` e reimporta com Tools/Audio/import_support.py e `-ShadyportGestoArma`. Com `-ShadyportVerifySupport` só verifica.
