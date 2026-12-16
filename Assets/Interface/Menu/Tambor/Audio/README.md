# Sons da entrada Tambor

Mistura de 16 de dezembro de 2026, **aprovada pelo jogador**. São 17 WAV estéreo, PCM de 16 bits a 48 kHz, montados por Claude a partir de gravações já guardadas no projeto e de graves e ressonâncias sintetizados. Não há tomadas do ElevenLabs.

| Ficheiro | Momento |
| --- | --- |
| `Tambor_Abre` | O tambor chega ao ecrã. |
| `Tambor_Bala1` a `4` | Cada bala toca na câmara. O jogo sobe o tom de bala para bala. |
| `Tambor_Giro` | O tambor recua e acelera. |
| `Tambor_Tiro1` a `8` | Cada tiro e, 0,13 s depois, a letra que ele crava, do lado em que aparece. |
| `Tambor_Notas` | As notas saem a partir da primeira letra. |
| `Tambor_Moeda` | A moeda sai do tambor e roda. |
| `Tambor_Remate` | A moeda passa a ser o «O» e o nome fecha. Também toca ao saltar a entrada. |

## Menu, Definições e mapa

Mais 15 WAV da mesma oficina, **por aprovar**.

| Ficheiro | Momento |
| --- | --- |
| `Tambor_Vira1` a `4` | Mudar de linha: o tambor avança uma câmara. |
| `Tambor_Aba1` e `2` | Mudar de secção nas Definições. |
| `Tambor_Valor1` a `3` | Arrastar uma barra ou ampliar o mapa. |
| `Tambor_Liga1` e `2` | Alterar uma opção. |
| `Tambor_Volta` | Voltar atrás. |
| `Tambor_Destino` | Escolher um destino no mapa. |
| `Tambor_Dispara1` e `2` | Confirmar no menu e entrar num destino. |

## Origem

Todas as gravações de origem são CC0 1.0: [The Free Firearm Sound Library](../../../../Armas/Estaleiro/Audio/EstudosFPS/README.md), [Samples](../../../../Armas/Estaleiro/Audio/Lambda/Samples/README.md), [Impactos](../../../../Armas/Estaleiro/Audio/Lambda/Impactos/README.md) e [Foley](../../../../Armas/Estaleiro/Audio/Lambda/Foley/README.md).

Para voltar a montar, corre `python -B Tools/build_tambor_audio.py` (NumPy e SciPy). O argumento `--previa <ficheiro.wav>` junta tudo ao ritmo da animação. Para importar, corre `Tools/Audio/import_tambor.py` com o commandlet Python do Unreal. Os tempos têm de coincidir com os de `Source/Shadyport/UI/FugaIntro.cpp`.
