# Ember (id interno `Brasa`, Compact, Model==1) · entrega do estudo 01 · 18-12-2026

Estado: **integrada no jogo a 19-12-2026 com a malha original do Tripo (HD, Nanite)** e **aprovada pelo jogador no mesmo dia**. O que está no jogo é a secção «Integração no jogo», no fim. As secções anteriores descrevem o estudo com a versão leve.
Preview: `.runtime/previews/shadyport-ember-01/index.html` (Chrome desktop). O ensaio de pegas abre-se com `?ensaio=pegas`.

## Ficheiros

| Ficheiro | O quê |
| --- | --- |
| `Ember_Tripo_Original.glb` | Image-to-3D do Tripo (hd v3.1, PBR), cerca de 970k faces, meshopt. Tarefa `01a2887d-bafa-72bd-992b-0226f152841d`. |
| `Ember_Tripo_LowPoly.glb` | Smart Low Poly do Tripo, 13 990 faces, meshopt. Tarefa `01a28880-06f8-7a88-9e66-ef39c8537f97`. |
| `acabamento_ember.py` | Acabamento no Blender 4.5: escala, orientação, peças, buracos, roughness, pivot e exportação. |
| `Ember.blend` | Ficheiro editável. |
| `SM_Ember.glb` | Exportação final com as 4 peças e texturas JPEG embebidas (1,6 MB). |
| `SM_Ember.fbx` | Exportação para o Unreal (cano em +X). **Só embebe a base de cor**: liga à mão a normal e o ORM. |
| `T_Ember_BaseColor.png`, `T_Ember_Normal.png`, `T_Ember_ORM.png` | Texturas 2K. O ORM tem G = roughness e B = metal. |
| `Ember_Pecas.png` | Vista explodida das peças. |
| `Audio/` | Tomadas do ElevenLabs, prompts, sínteses provisórias e o gerador das propostas (ver `Audio/PROMPTS.md`). |

Os GLB do Tripo vêm com `EXT_meshopt_compression`, que o Blender 4.5 não lê. Para os descodificar, usa o gltf-transform com o MeshoptDecoder (`@gltf-transform/core`, `extensions` e `meshoptimizer`), lendo e escrevendo o documento. Depois corre:
`blender -b --factory-startup -P Assets/Equipamento/Armas/Ember/acabamento_ember.py -- <low descodificado> <saída>`

## Faces, escala e convenção

- **16 032 triângulos**, dentro do orçamento de 8k a 20k. Por peça: `SM_Ember_Body` 8 070, `SM_Ember_Slide` 4 780, `SM_Ember_Suppressor` 2 156 e `SM_Ember_Mag` 1 026 (a talão do carregador).
- A escala real é 0,37191 sobre o Tripo. Medidas: **37,0 × 17,4 × 4,6 cm** (Brasa: 44,2 × 21,9 × 5,5). O punho tem 6,2 cm de fundo e 3,6 de largura (Brasa: 5,5 × 5,2). A corrediça tem 4,0 cm de largura e o silenciador Ø 3,6.
- A convenção é a da Brasa.glb e da Breaker. No GLB/Blender o cano aponta a −X, com Z para cima e medidas em metros. No Unreal (FBX com 180° em Z, `axis_forward='-Y'`, `axis_up='Z'`, como em `Tools/export_estaleiro.py`) o cano aponta a +X, em cm.
- O roughness do Tripo tinha zonas a 0, que davam espelho. Foi remapeado com piso de 0,28 no metal e 0,45 no polímero: p5 passou de 0 para 0,40 e a média de 0,33 para 0,51.

Caixas no Unreal (cm, relativas ao pivot):

| Peça | X | Y | Z |
| --- | --- | --- | --- |
| Body | −2,66..19,8 | −2,54..1,96 | −6,8..7,54 |
| Slide | −2,51..18,8 | ±2,03 | 4,7..8,95 |
| Suppressor | 19,8..34,46 | ±2,03 | 4,45..8,3 |
| Mag (talão) | −2,66..4,02 | ±1,82 | −8,55..−6,8 |

## Pivot, pegas e offsets

- **O pivot é a palma, o equivalente do socket `HandGrip_R`.** No referencial da caixa centrada da Ember fica em (−15,9, 0, −0,2) cm.
- Foi escolhido no ensaio de pegas: partindo do ponto equivalente ao da Brasa, (−13,9, 0, −2,7), a **arma vai 2 cm à frente e 2,5 cm abaixo** em relação à mão. No modelo, a palma fica por isso 2 cm mais atrás e 2,5 cm mais acima. Testaram-se pitch {0, −5, −9,4°} × dx {0..2,5} × dz {−2,5..0}. Alinhar o ângulo do punho (−9,4°) não melhora (1,20–1,21 cm), por isso o pitch fica em 0.
- **`Designs[1].Centre` proposto: (15,9, 0, 0,2)**, em vez de {15, 0, 3}. É o vetor da palma ao centro da caixa, mantendo a convenção da Brasa (pivot do modelo no centro da caixa e `ModelGrip` com `Grip=FRotator(.97,2.88,-8.1)`, `Rest=FRotator(0,0,-1)`). Se o mesh for importado com o pivot na palma, como está no ficheiro, o Centre passa a (0,0,0). Escolhe uma das duas opções, não as duas.
- **Linha de mira:** as miras ficam 8,94 cm acima da palma (Brasa: 12,52), ou seja **3,6 cm mais baixas**. O eixo do cano fica a 6,36 cm (Brasa: 9,85). O `Centre` de mira compacto do Rig (`FVector(0,.53,3.10)`, em `ShadyportRig.cpp`) e o `ViewHandling` da Brasa (`{ .7f, 1.8f, 2.5f, 11.f, 7.f, 1.4f, 3.2f }`) têm de compensar cerca de 3,6 cm em Z para a mira continuar alinhada. **Valida no Unreal.**
- **Sacar:** fica igual, sem alterações.
- **Recarga, peças:** a talão da Ember (Mag) fica cerca de **4,7 cm à frente** da da Brasa (X −22..−16 na ilha do `ShadyportReloadBake.cpp`), à mesma altura. O bake da recarga tem de usar a caixa da Ember: no referencial da palma, X −2,66..4,02 e Z −8,55..−6,8.
- **Recarga, mão esquerda:** a partir de t ≥ 0,5 s, desloca o alvo da mão esquerda **+2 cm à frente e −1 cm de lado** (eixos do item: x à frente, y de lado, z para cima). Sem esta correção, os dedos entram 1,89 cm na frente do punho em 14 fotogramas (0,533, 0,55 e 0,867–1,05 s). Com ela, o máximo fica em 0,78 cm, em 0 de 34 fotogramas.
- **Corrediça:** é peça própria (`SM_Ember_Slide`). Na preview recua 2,4 cm no disparo. A Brasa só movia a talão.

## Ensaio de pegas e anatomia (preview, `?ensaio=pegas`)

O ensaio corre 95 fotogramas da captura UE 5.9 da pistola (Gesto 11: mira, baixa, sacar e recarga). Mede 5 222 vértices de pele das mãos do Ladrão, com o skinning aplicado, contra a malha visível da arma. A tolerância é 1,2 cm.

| Configuração | Mão direita (máx.) | Mão esquerda (máx.) | Contacto da palma <0,5 cm |
| --- | --- | --- | --- |
| Brasa atual (aprovada) | 1,51 cm | 1,32 cm | 346 |
| Ember com o ponto da Brasa | 1,62 cm | 1,56 cm | 251 |
| **Ember final (pivot acima)** | **1,19 cm em todos os fotogramas** | 0,78 cm com a correção da mão esquerda (1,89 sem ela) | 325 (94 % da Brasa) |

- `anatomia.js` (estudo do knockdown), sobre as mesmas poses: **sem colisões do corpo consigo próprio acima de 1,2 cm**. Acusa a **rotação da coluna a 52,6°**, acima do limite de ±40°. Vem da captura da pistola da Brasa, que a Ember reaproveita sem alterações; não é da Ember. Tem de ser revista na Animação antes de se integrar.
- Limites: o corpo é o do Ladrão, não o Lean/Slim competitivo. A correção da mão esquerda é um deslocamento rígido que aproxima um IK, não um IK verdadeiro. O `anatomia.js` mede o corpo, não o adereço. Confirma no Unreal.

## Marcas de contacto

| Gesto | Marcas |
| --- | --- |
| Disparo | Ataque aos 0–10 ms, abafo aos 20–40 ms, **ferrolho aos ~50 ms** nas duas tomadas. Sincroniza o recuo da corrediça com os 50 ms. |
| Disparo a vazio | Clique do martelo aos 45 ms (síntese provisória). |
| Recarga | Direto 06 `02-brasa.wav`: 208 e 667 ms (fotogramas 5 e 16 a 24 fps), 1,06 s. Na captura, o carregador assenta perto de 0,78 s, ~110 ms depois da marca dos 667 ms. É uma discrepância que já existia na Brasa e ainda não se corrigiu. |

## Sons

**Aprovado pelo jogador (18-12-2026): Direto em todos os gestos.** Ficheiros finais em `Audio/Aprovado/` (WAV PCM 16 bits, mono, 48 kHz), iguais amostra a amostra aos que ouviu na preview:

| Ficheiro | Origem | Amostras | SHA-256 (16) |
| --- | --- | --- | --- |
| `Ember_Disparo.wav` | Tomada B do ElevenLabs, cauda apagada 95–200 ms, pico −3 dBFS, −17,9 LUFS | 9 600 (200 ms) | `b2b171807ace3721` |
| `Ember_DisparoVazio.wav` | Síntese Direto (clique do martelo aos 45 ms), pico −6 dBFS | 10 560 (220 ms) | `e4e0bf2647dca4a3` |
| `Ember_Recarga.wav` | Direto 06 `02-brasa.wav`, bytes originais (marcas 208/667 ms) | 50 880 (1,06 s) | igual ao Direto 06 |

Ao importar, verifica de novo a correspondência amostra a amostra com estes WAV. O disparo a vazio aprovado é a síntese, e não uma tomada do ElevenLabs.

- **Disparo:** 2 tomadas do ElevenLabs (`Audio/Ember_Disparo_EL_A.wav` e `_B.wav`, WAV PCM 16 bits, mono, 48 kHz). Os originais MP3, os prompts e os ids estão em `Audio/PROMPTS.md`. Na preview há cinco propostas: Direto (B seca), Cinema (A com reflexões), Polpa, Trinco e Camurça. A Brasa atual (Estalo `shot1_0`) fica à parte como referência, e a preview tem igualação a −23 LUFS.
- **Disparo a vazio: provisório (síntese).** Falta gerar a tomada do ElevenLabs; o prompt está pronto.
- **Recarga:** Direto 06, sem mudança.
- **Impactos** na preview: Estalo (superfícies) e Polpa (Cabeça e Corpo), do banco aprovado. Proteção, Pedra, Desconhecido, Chapa, Janela, Pneu e Farol são aproximações.
- Proposta escolhida: **Direto** (ver acima). Pode integrar-se.

## Riscos e pendências

1. Miras 3,6 cm e cano 3,5 cm mais baixos, em relação à palma, do que na Brasa: corrigir a mira no Rig/ViewHandling e validar no Unreal.
2. Recarga: redirecionar a talão (+4,7 cm) e a mão esquerda (+2, −1 cm a partir de 0,5 s) no bake da recarga.
3. A rotação da coluna a 52,6° vem da captura da Brasa, e não da Ember.
4. O punho da Ember é ~9,4° mais vertical do que o da Brasa. Os `GripFingers` partilhados (`ShadyportBodyMesh.cpp`) servem as duas, mas convém olhar os dedos de perto no Unreal.
5. O FBX só embebe a base de cor. Liga `T_Ember_Normal` e `T_Ember_ORM` ao importar.
6. O disparo a vazio aprovado é sintético (escolha do jogador). O ferrolho do disparo cai aos ~50 ms, e o recuo da corrediça tem de coincidir.
7. Ensaio web com o corpo do Ladrão e deslocamento rígido: valida no Lean/Slim, em primeira e terceira pessoa.
8. Registo no Menu de Administrador: a Ember ocupa o id `Brasa`, por isso já aparece quando o modelo for substituído. Atualiza o nome visível e a tradução PT-PT, se for o caso.

## Integração no jogo · malha original HD · 19-12-2026

**Estado: no jogo e aprovada pelo jogador a 19-12-2026.** O jogador pediu a rota da M4: «segue o que fizemos com a m4! Ficheiro original dentro». Substitui a versão leve de 16 032 triângulos.

**Passos para refazer**
1. Descodificar o `Ember_Tripo_Original.glb` (`npx -y @gltf-transform/cli@4 copy <entrada> <saída>`).
2. `blender -b --factory-startup -P acabamento_ember_hd.py -- <descodificado>` → `HD/Ember.blend` e `Unreal_HD/` (três FBX e texturas `T_Ember_HD_*` de 2K, tal como vêm do Tripo).
3. `import_ember.py` por commandlet → `Content/Shadyport/Equipamento/Armas/Ember/`, com Nanite nas três malhas e os dois sons em PCM inline.

**Peças:** corpo com 919 274 triângulos (corrediça e silenciador incluídos) e talão do carregador com 54 166. A malha não foi reduzida. Só o talão está separado, porque é a única peça que o jogo move. Os dois cortes levam tampa. A corrediça não recua no disparo, como na Brasa.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Slot 1: Centre {0,0,0} (pivot na palma), Tag {6,-2.5,5}, malha, disparo a ganho 1 e disparo a vazio da Ember. Acabamento «Blackened steel» / «Aço enegrecido». |
| `ShadyportEstaleiro.h`, `BodyGrip` | A arma fica (0,8; -0,4; 1,6) cm deslocada na mão, medido no corpo de rua. Sem isto os dedos entravam no punho. |
| `ShadyportAccessories.cpp` | `Layout[1]` {7,1.6,-9,6.4,.31,1.25}: ótica na corrediça entre as miras, carregador no fundo do punho e boca na ponta do silenciador. |
| `ShadyportReloadBake.cpp` | Ilha do talão {-3,5,-9,-6.7,8}. |
| `ShadyportReloadView.cpp` | Corpo do carregador inclinado -12° (o ângulo do punho da Ember) e centrado nele. |

O disparo toca a ganho 1: o pico de 50 ms fica em -12,4 dBFS, entre a Breaker (-13,9 já com ganho) e a Brasa anterior (-10,7). O sacar não mudou. A primeira pessoa saiu do jogo, por isso a compensação de mira deste documento deixou de se aplicar.

**Validação, sem abrir janela do jogo**
- `EMBER_IMPORT PASS`: Nanite nas três malhas e PCM igual aos WAV aprovados (±1 passo). `Tools/Shadyport.ps1 Build` sem erros e `Tests/idiomas.py` com 0 problemas.
- `Walkthrough ViewTest -Render`: PASS, com a arma na mão em terceira pessoa. `-ShadyportPoseMotionTest`: PASS.
- Pele contra a malha (1606 fotogramas, 11 ações, os dois ombros, corpo de rua com a Mochila05). Foi usado o critério do `Tests/pele.py`, com a distância calculada por árvore BVH:

| Mão que segura | Antes do ajuste | Depois |
| --- | --- | --- |
| Mira | 1,8 cm, 32 vértices acima de 1,2 cm | 1,3 cm, 2 vértices |
| Porte | 1,9 cm, 70 vértices | 1,6 cm, 12 vértices |
| Recarga | 2,0 cm, 111 vértices | 1,9 cm, 70 vértices |

**Fora do limite**
- Porte e recarga continuam acima de 1,2 cm. É preciso afinar os dedos por arma.
- No porte para cima os dedos ficam abertos à volta do punho. A Breaker mostra o mesmo, porque a pose é partilhada.
- O `Tests/amplitudes.py` falha nos punhos, tornozelos, ancas e ombros. Vem das poses da pistola e do corpo, que a integração não alterou.
- Também vêm das poses as colisões do corpo consigo próprio e com a Mochila05 (até 8,6 cm na mira).

**Por verificar**
- Som, recarga e disparo a vazio, vistos e ouvidos no jogo pelo jogador.
- Acessórios montados: as posições só foram vistas no Blender.
- Rede com dois clientes, FPS, e os corpos Lean e Slim.
- Pacote Windows: só mostra a Ember nova depois de ser refeito.
