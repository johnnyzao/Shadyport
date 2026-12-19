# Crag · estudo 01 · entrega para integração

Estado: **no jogo e aprovada pelo jogador a 19-12-2026**. Ver [Integração no jogo](#integração-no-jogo--malha-original-hd--19-12-2026), no fim. O som está aprovado (Direto). As secções até lá descrevem a versão leve de 18-12-2026, com o ferrolho à esquerda, e ficam como registo.
Substitui o modelo da Crag (id interno `Falesia`, `Estaleiro::Designs[3]`, precisão) pela sniper de ferrolho com luneta do conceito `output/concepts/icon_awp.jpg`.
Preview com ações: `.runtime/previews/shadyport-crag-01/index.html`. Abre com duplo clique (`file://`) no Chrome de desktop: o modelo e os sons vão embutidos em `offline/*.js` e o código em `crag.bundle.js`. A fonte é o `crag.js`, empacotado com esbuild (`--bundle --format=iife --alias:three=./three.module.min.js`).

## Ficheiros

| Ficheiro | Conteúdo |
| --- | --- |
| `Tripo/Crag_Tripo_Original.glb` | Image-to-3D HD v3.1 com PBR (task `01a2887e-c8ec-71b8-98cb-ff61a1780920`). Usa EXT_meshopt, por isso o Blender 4.5 não o lê |
| `Tripo/Crag_Tripo_LowPoly18k.glb` / `.fbx` | Smart Low Poly com 17 398 triângulos e texturas 2048 (model `01a28881-bc7f-768d-b63a-1ab9cd9825c1`). O FBX foi a fonte do acabamento |
| `Crag.blend` | Editável com os objetos `Crag_Body`, `Crag_Magazine` e `Crag_Bolt`. As texturas estão em `Textures/` com caminhos relativos |
| `Crag.glb` | Três nós com pivôs próprios, usado pela preview |
| `Crag.fbx` | Malha única com a origem no punho |
| `Crag_Parts.fbx` | Três objetos separados (corpo, carregador e ferrolho) |
| **`Crag_EstaleiroFrame.fbx`** | **Malha única no referencial da Falésia, transladada (−22, 0, −6) cm. O `Centre {22,0,6}` continua válido. Recomendo este para importar** |
| `Textures/T_Crag_*.png` | Basecolor, Normal, Roughness (remapeado) e Metallic, todas a 2048 |
| `Crag_Spec.json` | Todas as medidas abaixo, em formato legível por máquina |
| `Audio/` | Disparo do ElevenLabs (tomadas A e B, MP3 original e WAV 48 kHz) e `Crag_Disparo_EL.txt` com o prompt e os créditos. Inclui também `banco_som.py`, a receita do banco da preview |
| `Anatomia.md` + `Anatomia/` | Relatório e banco reproduzível da anatomia e das colisões (os GLB não vão incluídos; ver `Anatomia/LEIA.txt`) |
| `Audio/Aprovado/` | WAV do Direto aprovados para os quatro gestos |

## Geometria

- **Triângulos:** 18 372 no total, dentro do orçamento de armas de 8k a 20k. O corpo tem 17 118, o carregador 818 e o ferrolho 436.
- **Escala:** 118 cm de comprimento real, contra 111 cm da Falésia antiga, depois de aplicar o fator 1,1823 à saída do Tripo. Os limites, no referencial do punho, vão de [−32,8, −5,81, −8,89] a [85,2, 7,52, 20,89] cm.
- **Orientação:** a frente fica em +X. No Blender, Y aponta para a esquerda da arma e Z para cima. No Unreal a malha fica em (X, −Y, Z), porque o FBX sai com `axis_forward='-Y'`, `axis_up='Z'`, como no `Tools/export_estaleiro.py`.
- **Pivô:** fica no ponto `HandGrip_R` do punho, 3,9 cm atrás da face do gatilho (na antiga eram 3,65 cm). No `Crag_EstaleiroFrame.fbx` o pivô é o da Falésia, por isso o `Centre {22,0,6}`, a `Tag`, o `Layout[3]` dos acessórios e os `Pins[3]` mantêm o significado.
- **Materiais:**
  - `M_Crag_Body` usa as texturas do Tripo, com a roughness remapeada por máscara: o verde fica entre 0,62 e 0,80, o metal entre 0,32 e 0,50 e o resto entre 0,55 e 0,85.
  - `M_Crag_Lens` cobre 131 faces da lente, com base quase preta, roughness 0,05 e clear coat 1.
  - `M_Crag_Steel` (metal 1, roughness 0,38) cobre o ferrolho e as tampas do corte do carregador.
- **Limpeza:** fundiram-se 143 vértices duplicados com tolerância de 0,2 mm. Não havia ilhas soltas com menos de 12 faces.

## Pegas e offsets, no referencial do punho em cm (no Unreal, inverter Y)

| Ponto | Crag | Falésia antiga | Δ |
| --- | --- | --- | --- |
| Eixo da luneta (Z) | 15,70 (Y −0,02, raio do tubo 1,96) | 13,55 | **+2,15** |
| Ocular, traseira (X) | −3,94 | 0,10 | **−4,04** (mais perto do olho) |
| Objetiva, frente (X) | 37,63 | — | — |
| Boca do cano | X 85,2, alma a Z ≈ 9,0 | — | — |
| Centro do carregador | [15,76, 0,08, −1,48] | [16,35, 0, −1,55] | [−0,59, 0,08, 0,07] |
| Contacto do ferrolho | bola a [7,48, 6,52, 6,52], r 1,0 | proxy a [16,6, 2,6, 9,4] | [−9,12, 3,92, −2,88] |
| Gatilho | [3,9, 0, 0] | [3,65, 0, −0,1] | +0,25 X |
| Guarda-mão (x 21–50) | face inferior a Z 3,34, meia-largura 3,12 | ~3,4 / 2,9 | +0,2 cm de cada lado |

### Propostas de ajuste no código (por aplicar)

1. **ADS e mira:** o eixo da luneta subiu 2,15 cm em relação ao punho. Em vez de mexer na mão, proponho somar 2,15 ao termo `(bCompact?5:11)+ShadyportAccessories::Top(...)` do `ViewOffset` em `ShadyportRig.cpp`, só para o design 3. Na preview, a câmara a Z 15,7 vê a ocular centrada (vista **Mira**). O overlay da lente com raio 136 mantém-se.
2. **Ocular 4 cm mais perto:** é preciso confirmar no Unreal que o near clip não corta a ocular em primeira pessoa. Se cortar, recuar a câmara cerca de 4 cm em X ao apontar.
3. **Carregador (`ShadyportReloadBake.cpp`, Moving da Falésia `{-8.5,-2.7,-12.,-6.8,10.}`):**
   - O centro quase não mudou, por isso as curvas da recarga servem tal como estão.
   - A peça mede 12,6 cm de comprimento porque inclui a alavanca de retenção. No referencial legado, o `MaxLength` tem de passar a pelo menos 13.
   - No referencial do punho, a caixa equivalente é cerca de `{13.5, 19.3, -6, -0.8, 13}`.
4. **Ferrolho (`ShadyportReloadView.cpp`):**
   - O ferrolho ficou do lado esquerdo para reaproveitar o gesto aprovado da mão esquerda.
   - O puxador está 9,1 cm mais atrás e 3,9 cm mais por fora do que o proxy antigo. A animação reaproveitada só funciona se o `Centre` do proxy `Insert` passar de `(-5.4, -2.6, 3.4)` para `(-14.5, -6.5, 0.5)` no referencial legado do Unreal, mantendo o mesmo `Sweep`.
   - O curso do ferrolho é de 9 cm (era 6,7 no proxy) e a alavanca sobe 65° antes de recuar.
   - O `SidePalm` acompanha o novo contacto. Confirmar as folgas com o `Anatomia.md`.
5. **Sacar:** fica igual, como pedido. O pivô do punho não muda de significado.
6. **`ViewHandling` (`{.3,-1.8,5.7,5,15,2.8,5.1}`) e o `Grip`/`Rest` do `ModelGrip`:** ficam iguais, porque o punho e o gatilho quase não se mexeram.

## Marcas de contacto (24 fps, 2 000 amostras por fotograma)

| Gesto | Marcas | Na preview |
| --- | --- | --- |
| Recarga (Direto 06 `05-falesia.wav`, 78 240 amostras, 1,63 s) | fotogramas 8 · 25 · 29 · 33 | 0,333 · 1,042 · 1,208 · 1,375 s (animação de 1,49 s) |
| Ferrolho (recorte a partir do fotograma 26,5) | 29 · 33 | 0,104 s (abre e recua) · 0,271 s (fecha) |
| Disparo | 0 | pico da tomada A aos 27 ms |
| Disparo a vazio | 0 | toque do fecho recortado (provisório) |

## Sons

**Aprovação do jogador (18/12/2026): proposta Direto aprovada em todos os gestos.** Os WAV aprovados (PCM 16 bits, mono, 48 kHz) estão em `Audio/Aprovado/`:

| Ficheiro | Origem | Duração | SHA-256 do PCM (12 primeiros dígitos) |
| --- | --- | --- | --- |
| `Crag_Disparo.wav` | Tomada A do ElevenLabs, normalizada a −1 dBFS, com fade de 2 ms | 0,62 s | 9d1e13d82c1b |
| `Crag_Vazio.wav` | Toque do fecho do Direto 06 (marca 33), recortado e afinado | 0,22 s | f8a98a08ed0e |
| `Crag_Ferrolho.wav` | Direto 06 `05-falesia.wav` a partir do fotograma 26,5 (marcas 29 e 33) | 0,526 s | 9f78aabdfb62 |
| `Crag_Recarga.wav` | **Igual amostra a amostra** ao `05-falesia.wav` do Direto 06 (78 240 amostras) | 1,63 s | 7dfe0e61cf61 |

Ao integrar, confirmar a correspondência amostra a amostra com estes ficheiros. O detalhe das fontes está abaixo.

- **Disparo:** gerado no ElevenLabs SFX v3 (18/12/2026, 2 tomadas a 8,33 créditos cada, prompt em `Audio/Crag_Disparo_EL.txt`).
  - A **tomada A** é a fonte do Direto e das alternativas, normalizada a −1 dBFS. Tem 0,6 s, ataque aos 27 ms e cauda a −82 dB.
  - A **tomada B** fica arquivada, porque o pico só chega aos 82 ms.
- **Ferrolho e recarga:** mantêm o Direto 06 (`05-falesia.wav`), porque os contactos são os mesmos.
- **Disparo a vazio:** provisório, feito a partir do toque do fecho do Direto 06. A tomada do ElevenLabs ainda não foi gerada.
- **Propostas na preview:**
  - **Direto:** a fonte, sem processamento.
  - **Cinema:** graves e primeiras reflexões.
  - **Rochedo:** mais grave, com um impulso a 62 Hz.
  - **Maresia:** mais escuro, com ataque macio.
  - **Aço:** com mais presença e cauda curta.
  - **Anterior** (fora das cinco): o disparo atual do jogo, Estalo `shot3_0`.
  - A preview inclui também igualação de volume, silêncio e as formas de onda.
- **Contactos:**
  - Ar, Personagem, Parede, Metal, Madeira e Vidro usam o Estalo aprovado. Cabeça e Corpo usam a Polpa aprovada.
  - Proteção, Pedra, Desconhecido, Chapa, Janela, Pneu e Farol são **derivados não aprovados**.

## Anatomia (banco de browser, sem Unreal)

O detalhe está em `Anatomia.md`. O banco reproduzível está em `Anatomia/`; vê o `LEIA.txt` para repor os GLB. Foi feito com o `anatomia.js`, as amplitudes do `AGENTS.md` e a tolerância de 1,2 cm.
**Resultado: nenhuma pose passa sem correções.** O que bloqueia a integração:

| # | Problema | Medição | Proposta |
| --- | --- | --- | --- |
| 1 | Punho esquerdo na recarga | prono-supinação até −114° (limite ±95) e desvio até 58° (limite ±25) | Reposicionar a pega da mão esquerda no carregador. A variante B (roll 30°, pega a Z −2,5) resolve a prono-supinação, mas o desvio continua entre 24 e 65°. É precisa uma pega nova |
| 2 | Indicador no gatilho | fica a 1,24 cm, com o polegar a entrar −1,77 cm | Avançar o contacto da mão direita 2 cm, para (1,4, 0, −1,5). O indicador fica a 0,1 cm e o polegar a −1,17 cm |
| 3 | Cara na coronha | olho no eixo (erro de 0,02 cm), mas a cara fica +3,46 cm acima da crista | Acrescentar à malha uma *cheek riser* de +3,0 a 3,5 cm |
| 4 | Coronha no tronco | entra −1,3 cm em mira, −1,95 em pronto, −2,07 na recarga e −3,45 na anca | Afastar o talão 0,5 a 2,5 cm do peito, consoante a pose |
| 5 | Mão esquerda no guarda-mão | em mira os dedos entram −1,65 a −2,85 cm; em pronto faltam 10 a 17 cm | O alcance máximo é X30 em mira e X18 em pronto, por isso a pega tem de vir para trás. Além disso, o `SupportOffset` não é chamado e a `FSupportGrip` só cobre o design 0 |
| 6 | Polegar e carregador na recarga | −1,9 cm em repouso e −1,65 a −2,55 cm no carregador, com o pior no encaixe, T 0,729 | Ver o ponto 1 |
| 7 | Mão no ferrolho | o anelar entra −1,35 a −1,97 cm na ocular (T 0,854–0,896) e os dedos atravessam a caixa (−2,85 cm) em T 0,81–0,83 e 0,92–0,94 | Deslocar o alvo e usar um arco de 5 cm desce para −0,67 a −1,0 cm. As transições ainda precisam de trabalho |

O que passa: o ferrolho não colide com a arma (a bola fica a 1,13 cm e a haste a 0,39 cm). Em mira, o olho fica no eixo a 6,6 cm da ocular.
Não foi verificado: o Unreal, a primeira pessoa, a clavícula e os corpos Lean e Slim, porque os GLB do banco não têm morphs. A divisão de 45 % do Sweep do ferrolho entre levantar e recuar é uma suposição do banco.

## Diferenças em relação ao modelo atual (`Assets/Armas/Estaleiro/Modelos/Falesia.glb`)

- A coronha passa de madeira e aço a polímero verde-oliva e aço, com coronha ergonómica de polegar, bipé e luneta de tubo grosso.
- A arma fica 7 cm mais comprida (118 contra 111 cm) e a luneta fica mais alta e mais recuada.
- O carregador passa a ser uma peça separada com pivô próprio.
- O ferrolho passa a ser uma peça modelada com alavanca e bola, em vez de proxy.

## Riscos e limitações

- O **ferrolho do lado esquerdo** não é realista para uma sniper de ferrolho destra. Foi uma escolha para manter o gesto aprovado. Pô-lo à direita obriga a animação nova com a mão direita.
- A **tampa de corte do carregador** é plana e irregular, porque o carregador do Tripo vinha fundido no corpo. Só se nota com o carregador fora.
- O cano tem uma ligeira queda de cerca de 1 cm ao longo do comprimento, herdada do Tripo.
- O bipé é fixo e está fundido no corpo.
- A alavanca de retenção faz parte da peça do carregador.
- A roughness foi remapeada por máscara de cor e convém validá-la à luz real da Baía.
- A **preview é provisória**: é Three.js, sem render no Unreal. Faltam a importação, a colisão, os LOD, a validação dos materiais na Baía e o registo no Menu de Administrador (`K`).
- O disparo a vazio aprovado é o recorte do Direto 06. Se for preciso, ainda se pode gerar uma tomada própria no ElevenLabs.

## Integração no Unreal 5.9 (para quem integrar)

1. Importar o `Crag_EstaleiroFrame.fbx` em `Content/Shadyport/` no lugar da malha da Falésia, com Combine Meshes, sem escala adicional e com a frente em X, ou usar o `Crag_Parts.fbx` se o carregador e o ferrolho tiverem de ser malhas próprias.
2. Criar os materiais a partir de `Textures/`, com Normal em DirectX: a normal do Tripo segue a convenção glTF (OpenGL), por isso deve ser preciso ativar *Flip Green Channel*. Confirmar visualmente. Dar à lente um material próprio.
3. Colisão simples (*box* ou *convex*) e LOD automáticos.
4. Aplicar as propostas 1 a 4 acima e verificar a mira, a recarga e o ferrolho em primeira e terceira pessoa com `Tools/Shadyport.ps1 Live -Patio`.
5. Importar os WAV aprovados de `Audio/Aprovado/` e verificá-los amostra a amostra.

## Integração no jogo · malha original HD · 19-12-2026

O jogador pediu a rota da M4: «Faz o que fizemos com a m4, mantem as texturas, originais». A malha do Tripo não foi reduzida e as texturas são as originais, de 2K.

**Passos para refazer**
1. `blender -b --factory-startup -P acabamento_crag_hd.py -- Tripo/Crag_Tripo_Original.fbx` (as texturas saem do `Tripo/Crag_Tripo_Original.glb`) → `HD/Crag.blend` e `Unreal_HD/`. O FBX foi exportado do Tripo porque o GLB usa EXT_meshopt.
2. `import_crag.py` por commandlet → `Content/Shadyport/Equipamento/Armas/Crag/`, com Nanite nas quatro malhas e os dois sons em PCM inline.

**Peças:** corpo com 956 760 triângulos, carregador com 24 386 e ferrolho com 1 400. O original só trazia o ferrolho em relevo, por isso a alavanca é nova, à direita, e usa o aço da própria textura. O carregador foi cortado por baixo da coronha e os dois lados levam tampa.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Slot 3: Centre {0,0,0}, Tag {12,-3.3,5}, malha, disparo a ganho 1 e disparo a vazio da Crag. Acabamento «Olive green» / «Verde-oliva». |
| `ShadyportEstaleiro.h`, `BodyGrip` | (4,4; -2,25; 3,85) cm, medido no corpo de rua. |
| `ShadyportSupportGrip.cpp` | Na mira, a mão esquerda fecha no guarda-mão {33,20,10,0,6.6,3.1,3.3,30}. `Bolt` leva a mão direita à bola do ferrolho. |
| `ShadyportReloadView.cpp` | `ShadyportBolt`: levanta 50°, puxa 9 cm, fecha e baixa, entre 79 % e 96 % da recarga. |
| `ShadyportAccessories.cpp` | `Layout[3]` {16,16.1,-1,9,.38,8.1}. |
| `ShadyportReloadBake.cpp` | Ilha do carregador {9,23,-4.5,1.2,13}. |

**Validação**
- `CRAG_IMPORT PASS`: Nanite nas quatro malhas e PCM igual aos WAV aprovados (±1 passo).
- Build Development sem erros numa cópia isolada com a mesma `Source/`. `Tests/idiomas.py` com 0 problemas. Live Coding aplicado sem erros na janela do jogador (Menu).
- `-ShadyportPoseMotionTest` só com a Crag: PASS, com 11 ações nos dois ombros e a recarga fotografada. Também passou na Breaker, porque a partilha da torção do pulso foi extraída para uma função comum. `Walkthrough ViewTest -Render`: capturas completas.
- Acessórios vistos no jogo com o conjunto Boia, DobraCais e Concha: assentam no trilho, no carregador e na boca.
- Pele contra a malha da arma, medida em amostras de fotogramas com o corpo de rua (vértices a mais de 1,2 cm de profundidade):

| Mão que segura (direita) | Antes do ajuste | Depois |
| --- | --- | --- |
| Mira | 3,1 cm, 1 028 vértices | 2,1 cm, 352 vértices |
| Porte | 3,1 cm, 1 544 vértices | 2,1 cm, 192 vértices |

**Fora do limite**
- A mão direita continua acima de 1,2 cm (até 2,5 cm na recarga), a coronha entra 3,1 cm no ombro e a mão esquerda chega a 1,7 cm na mira. Os dedos seguem a pose partilhada. É preciso afiná-los por arma.
- O `Tests/amplitudes.py` falha nos punhos, tornozelos e ancas. Vem sobretudo das poses partilhadas. No gesto novo do ferrolho, o desvio do punho direito chega a 39° (limite de 25°).
- No ombro esquerdo, a mão de apoio usa a pose do clip e não fecha no guarda-mão (polegar até 2,9 cm).
- O carregador novo sobe por uma curva própria e não fica preso à mão, como nas outras armas.
- O poço do carregador mostra riscas de brilho enquanto o carregador está fora.

**Por verificar**
- O som, ouvido durante uma partida.
- Rede com dois clientes, FPS, corpos Lean e Slim e o pacote Windows.
- A preview `.runtime/previews/shadyport-crag-01` ainda mostra o ferrolho à esquerda.

## Luneta · 19-12-2026

Ao apontar, a Crag passa para a vista de luneta, descrita em [Câmara](../../../../Docs/Identidade/Camera.md#luneta-da-crag). `ViewTest -Render` confirmou a vista, a ampliação, o disparo e a saída. `ShoulderTest -Render` passou sem alterações nas outras vistas. Por testar: dois clientes em rede e FPS.

No mesmo dia entrou a **sensibilidade da luneta** (**Definições → Controlos**, 0,10 a 3,00, base 1,00), separada da do rato. A lente passou a acompanhar a altura da arma: agachado, o cano fica 33 cm abaixo dela (7 cm de pé) e o tracer já não sai de cima. `ViewTest -Render` verifica as duas coisas e guarda `CragScopeLow.png`.
