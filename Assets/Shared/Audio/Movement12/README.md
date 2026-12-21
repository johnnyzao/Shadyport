# Movimento 12

Seleção aprovada em 14 de dezembro de 2026. A pasta contém 72 sinais locais mono PCM de 16 bits a 24 kHz. Cada gesto tem quatro variantes por piso. Hard significa piso duro e Sand, areia.

| Gesto | Tomada | Duração | Ganho do percurso |
| --- | --- | --- | --- |
| Walk | Lastro | 230 ms | 0,18 |
| Run | Lastro | 200 ms | 0,24 |
| Crouch | Lastro | 240 ms | 0,09 |
| Jump | Lastro | 340 ms | 0,44 |
| Land | Lastro | 440 ms | 0,52 a 0,72 |
| Slide | Lona | 630 ms | 0,57 |
| Equip | Mola limpa | 360 ms | 0,68 |
| Pack | Mola limpa | 330 ms | 0,27 |
| Stop | Mola limpa | 270 ms | 0,18 |

Os ganhos aplicam-se fora dos WAV. Em Equip, o recorte ocupa o intervalo 160–260 ms desde o disparo. Em Pack, começa aos 70 ms. Em Stop, o fecho antecede o apoio final aos 164 ms. A pré-rolagem do visor pertence apenas à demonstração.

## Origem e reprodução

O utilizador escolheu os gestos. A edição e a síntese locais foram feitas por Codex a partir de SupportV3/Sources.zip do FUGA, incluindo paving, dune, path e sole, e de camadas de síntese de atrito e ressonância. Os parâmetros de Stable Audio 3 Small SFX Base estão nos JSON de Sources.zip. A seleção exclui as tomadas rejeitadas do ElevenLabs, vozes, música e misturas de arquivo.

O ficheiro SHA256SUMS identifica os WAV finais. A partir da raiz do projeto, executar Python com Tools/Audio/import_movement12.py para conferir as assinaturas e o formato. Para reconstruir os WAV a partir do ZIP de revisão, acrescentar o argumento --build output/audio-movimento-12/selecao.zip. O ZIP só é necessário para a reconstrução a partir de camadas. O script valida a assinatura da seleção antes de somar, em inteiros, as camadas existentes de cada gesto sem igualação de volume, alteração de tempo ou recorte adicional.

| Origem | SHA-256 |
| --- | --- |
| SupportV3/Sources.zip | d526b4f2b9c6ebb1b08efad99cf21e491fcf44bf44c5baaaad11e3b3836aa60e |
| selecao.zip | 13c83b0958ea3736f35037691071374953c7f4d5eb8bcf9e0bd97bfd987f287d |
| selecao.wav | 38c8dab49e84a59f7fcc2dcf88b930e3816966d0a53093e3c23a6c3f2c972c9f |
| selecao.json | d2e9d3470dde5e44be7ce3e2f0620e1522d7011af0fbcfd6e9540a86dbef082d |

Para importar, executar o commandlet PythonScript do Unreal 5.9 com Shadyport.uproject, -run=pythonscript e -script apontado a Tools/Audio/import_movement12.py. Usar -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding. Numa nova execução acrescentar -FugaVerifyMovimento12 para ler e verificar apenas os recursos gravados. O destino é /Game/Shadyport/Audio/Movimento12. O importador exige PCM, FORCE_INLINE, volume e tom unitários e ausência de ciclo.

As 583 680 amostras da soma do banco da galeria coincidiram com os WAV de produção. Após importação e reabertura em Unreal 5.9.0, a exportação SoundExporterWAV teve uma diferença de uma unidade em 959 amostras, dentro da tolerância do importador de Apoio. As restantes coincidiram. Esta verificação cobre os recursos, sem medir a saída do misturador da partida.

## Reprodução em jogo

O jogador local ouve os apoios pelo contacto dos pés ou pela cadência de recurso. O agachamento tem prioridade sobre a velocidade. A corrida entra a 510 cm/s. A travagem exige um apoio recente e velocidade inferior a 45 cm/s, sem salto ou deslize. A mochila toca quando o equipamento visível muda para uma mochila após o início da marcha simulada. A troca conserva o canal de equipamento. Os restantes gestos usam Efeitos. Os bancos antigos ficam disponíveis para os testes históricos.

Para gravar os nove gestos por piso, abrir o mapa Menu no UnrealEditor em modo de jogo com renderização ativa e os argumentos `-FugaWardrobe -FugaAudioProbeMovement -FugaAudioProbeVolume=60 -FugaAudioProbe=<pasta> -abslog=<pasta>/render.log`. Usar uma pasta isolada dentro de output. Correr `python -B Tests/test_movement12_audio.py <pasta>/render.log <pasta>/FugaAudioProbe.wav`. Para observar os contactos em partida, usar `-FugaFootProbe -FugaAudioProbeMovement` sem indicar a pasta de gravação.
