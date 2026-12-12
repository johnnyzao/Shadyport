# Efeitos sonoros do Estaleiro 07

Sete efeitos originais do FUGA, concebidos e gerados por Codex com síntese de ruído filtrado, ressonâncias amortecidas e reflexões curtas. A geração usa apenas a biblioteca padrão do Python e dispensa amostras externas. Os ficheiros são WAV mono, PCM de 16 bits, a 48 kHz.

| Ficheiro | Carácter | Duração | Pico | RMS nos primeiros 80 ms |
| --- | --- | ---: | ---: | ---: |
| Vaga.wav | Ataque definido e corpo equilibrado | 296 ms | −4,4 dBFS | −15,8 dBFS |
| Brasa.wav | Estalido seco e final quente | 222 ms | −6,0 dBFS | −20,9 dBFS |
| Salina.wav | Sopro abafado e corpo oco | 335 ms | −4,8 dBFS | −16,5 dBFS |
| Falesia.wav | Ataque grave com um ressalto tardio | 480 ms | −3,2 dBFS | −12,8 dBFS |
| Duna.wav | Corpo denso e cauda com textura | 378 ms | −3,9 dBFS | −13,7 dBFS |
| Norte.wav | Ataque rápido e uma vibração curta | 248 ms | −5,3 dBFS | −19,1 dBFS |
| Basalto.wav | Pancada grave e cauda quente | 421 ms | −3,4 dBFS | −13,0 dBFS |

Para regenerar, executa `python -B Tools/estaleiro_audio.py` a partir da raiz do FUGA. Usa `--out <pasta>` para gerar uma cópia independente. Os picos deixam margem para a mistura. O RMS da janela de ataque documenta a diferença intencional de peso entre os modelos.
