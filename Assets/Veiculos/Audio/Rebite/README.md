# Rebite · carro genérico

Três ciclos mono PCM de 16 bits a 48 kHz. A partir da raiz de FUGA, executar `python -B Tools/Audio/render_rebite.py` com Python, NumPy e SciPy. A montagem lê apenas as fontes em Assets e imprime o SHA-256 de cada WAV, o nível, o pico estimado a 4× e a diferença entre a última amostra e a primeira. Não requer a galeria ou a pasta de testes.

| Ficheiro | Duração | RMS (dBFS) | Pico 4× (dBTP) | Junção (unidades PCM) |
| --- | ---: | ---: | ---: | ---: |
| Engine.wav | 8,00 s | −20,61 | −9,92 | 21 |
| Road.wav | 5,77 s | −24,46 | −12,23 | 124 |
| Slip.wav | 6,00 s | −20,69 | −7,55 | 86 |

## Montagem e créditos

Direção sonora Rebite, estudo Mundo 12 do FUGA. Adaptação e síntese por Codex. Fontes locais do banco [Apoio V2](../../../Partilhados/Audio/ApoioV2/) e [tomadas originais](../../../Partilhados/Audio/ApoioV2Fontes/README.md). O banco documenta a origem das tomadas de Stable Audio 3 Small-SFX Base em [foley.json](../../../Partilhados/Audio/ApoioV2Fontes/foley.json). Preservam-se as condições de utilização das fontes de origem.

- **Engine** combina EngineLoop.wav com o grão de ApoioV2Fontes/engine.wav a 0,93× e uma pulsação de 43 Hz com harmónicos e modulação a um quarto da frequência. A pulsação fecha um número inteiro de períodos. A mistura fixa o equilíbrio das duas tomadas próximo do regime médio e deixa a carga e o andamento controlar o conjunto.
- **Road** combina ruído filtrado em 130–930 Hz e 410–5200 Hz. O ar tem uma proporção fixa intermédia neste ciclo. Semente local 1284.
- **Slip** junta uma realização independente do ruído de piso a GT_Skid.wav a 1,13× com modulação de amplitude a 38 rad/s. O grão corre a velocidade fixa dentro do ciclo.

As transições de potência constante ficam no interior dos ficheiros. Não há juntas de pista temporizadas, tomadas ElevenLabs, colisões, impactos de projéteis ou ambiente nestes três ciclos.

## Referência de mistura

Com velocidade absoluta normalizada `v`, carga `l` e derrapagem `s` entre 0 e 1, antes de distância e volume global, usar como ponto de partida os parâmetros seguintes.

| Ciclo | Ganho linear | Multiplicador de frequência |
| --- | --- | --- |
| Engine | `(.35 + .30*v)*(.77 + .52*l)` | `.97 + 1.07*v + .48*l + .21*frac(3*v)` |
| Road | `.25*sqrt(v)` | `.32 + 1.5*v` |
| Slip | `.33*s` | `1` |

A verificação das fontes incluiu duas montagens com hashes idênticos, leitura de retorno PCM e audição de dois segundos antes e depois de cada junção. Uma simulação local de 15 segundos com aceleração, derrapagem e regresso ao ralenti mediu −25,76 dBFS RMS e −11,25 dBTP. Não se ouviram estalidos nas junções. Estes valores descrevem os WAV e a simulação de referência. Os componentes, a atenuação e a mistura final dependem da execução no Unreal.
