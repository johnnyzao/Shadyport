# R880 · nova espingarda de bomba · entrega de estudo (18/12/2026)

Substitui o modelo da **R880** (id interno `R880`, design 2) pela espingarda de bomba do conceito `output/concepts/icon_pump_shotgun.jpg`. **Estado: Em revisão.** A 19/12/2026 passou para o Unreal com a malha HD original. Está integrada no jogo.

## Integração no jogo · malha original HD

Feita a 19/12/2026 a pedido do jogador, com a receita das outras armas. Substitui a secção «Integração no Unreal (proposta, não aplicada)».

**Recursos**

- `acabamento_R880_hd.py` parte do `R880_Tripo_Original.glb` e grava `HD/R880.blend` e `Unreal_HD/`, sem reduzir a malha: corpo com 821 515 triângulos e fuste com 150 242. O cano e o tubo do carregador foram fechados por trás do fuste, para não se ver o interior quando ele recua.
- `import_R880.py` importa três malhas com Nanite, o `M_R880`, as três texturas e os dois sons para `/Game/Shadyport/Equipamento/Armas/R880/`.
- Sons aprovados: disparo `disparo_02.wav` e disparo a vazio `vazio_01.wav`. A bombada e a recarga continuam a ser as da Direto 06.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Índice 2, `R880`/`R880`, acabamento «Walnut and steel» (Nogueira e aço), centro {0,0,0}, Tag {12,-3,2.5}, ganho do disparo 1. `BodyGrip` (7; -4,5; 1,5) cm e 3,8°. `StockGrip` (1,75; -4,75; 3,5) cm, com a mão inclinada 25°. |
| `ShadyportSupportGrip.h/.cpp` | Fuste {35.5, 20, 10, 0, -.2, 3.53, 3.2, 30}. `Stock` fecha a mão direita no punho da coronha. Parâmetros novos, todos a zero nas outras armas: recuo do fuste, saída por fora, rotação do braço e falta de alcance. |
| `ShadyportReloadView.h/.cpp` | `ShadyportPump`: o fuste recua 6,6 cm. O cartucho vermelho sai de (15, 3, 1,5). |
| `ShadyportBodyMesh.h/.cpp` | A mão de apoio faz a bombada nos dois ombros. Se o braço não chegar, a clavícula avança até 9° e a arma recua o que faltar. No fim da recarga a mão larga o fuste por fora, em 0,28 s. |
| `ShadyportRig.cpp` | A arma fica onde foi colocada enquanto a mão vai à coronha. |
| `ShadyportReloadBake.cpp` | Fuste {32,51,-3.6,3.2,19}. |
| `ShadyportAccessories.cpp` | {15,-14,-11,3.45,.38,.6}. |
| `ShadyportKillIcons.h` | Silhueta nova, gerada por `Tools/kill_icons.cjs`. |

Dano, cadência, abertura, preço e saque ficam iguais.

**Validação a 19/12/2026, na cópia isolada 3**

- `R880_IMPORT PASS`. Compilação sem erros na cópia.
- `-ShadyportPoseMotionTest -PoseWeapon=2`: PASS, nos dois ombros. Fotografias vistas na mira, na recarga, no porte e com os acessórios da opção 42.
- `Shadyport.TestDamageZones`: PASS, 174/174.
- `Tests/field_inventory.py --casings`: PASS com a versão da `origin/main`: as oito armas largam a cápsula e a rajada da KA47 conta bem. A primeira corrida falhou na rajada, com uma versão anterior do teste.
- `Walkthrough ViewTest -Render`: **FAIL no passo 9, o da AWX**. Falha no mesmo passo na raiz, sem a R880.
- Pele contra a malha HD no corpo de rua, penetração máxima em cm:

| Ação | Mão que segura | Mão de apoio | Tronco |
| --- | --- | --- | --- |
| Porte parado e agachado | 0,7 | — | — |
| Corrida | 0,4 | — | — |
| Mira parada | 0,9 | 0,9 | 2,7 |
| Recarga | 0,4 | 1,2 (polegar) | 3,0 |

**Fora dos limites:**

- Coronha no ombro: 2,7 cm ao apontar e 3,0 na recarga. O braço direito chega a 2,6 cm na recarga.
- Recarga: antebraço esquerdo com 112° de torção num instante (limite 95°), punho esquerdo com 32° de desvio e direito com 33° (limite 25°).

**Por verificar:** rede com dois clientes, FPS, corpos Lean e Slim, as outras opções de acessórios, o som ouvido dentro do jogo e o pacote Windows.

**Na raiz, a 19/12/2026:** compilação sem erros, `Tests/idiomas.py` com 0 problemas, poses e cápsulas PASS. As medidas da pele e o teste de dano são da cópia 3.

**Aprovada pelo jogador para a `main` a 19/12/2026**, com os limites acima em aberto.

## Ficheiros

| Ficheiro | Conteúdo |
| --- | --- |
| `R880_Tripo_Original.glb` | Tripo HD v3.1, modelo `01a2887e-7fb3-79de-ba72-51adbe612318`, 960 322 triângulos (meshopt) |
| `R880_Tripo_LowPoly16k.glb` | Smart Low Poly P-v4.0, modelo `01a2887f-eac7-77a2-a762-3d05f3f3e3a3`, 18 344 triângulos (meshopt) |
| `R880.blend` | Editável: `R880_Body` e `R880_ForeEnd` (guarda-mão separado), material `MI_R880` |
| `R880.glb` | Exportação final com texturas embutidas (8 MB) |
| `R880.fbx` | Para o Unreal: forward −Y, up Z. **As texturas não vão embutidas**, importa-as de `Textures/` |
| `Textures/` | `T_R880_BaseColor` (2048), `T_R880_Normal` (2048), `T_R880_MetallicRoughness` (1024, G = rugosidade, B = metálico) |
| `Audio/` | Tomadas ElevenLabs (WAV 48 kHz, 16 bits, mono), originais MP3 e `PROMPTS-E-CREDITOS.md` |
| `Animacao/anatomia-R880.json` | Resultado do verificador de anatomia (configuração e quatro poses) |

Preview com ações: [`.runtime/previews/shadyport-r880-01/index.html#R880`](../../../../.runtime/previews/shadyport-r880-01/index.html#R880).

## Geometria, escala e pivô

- **Triângulos:** 18 392 no total, dentro do orçamento de armas (8k–20k). O corpo tem 15 157, incluindo uma tampa de 48 triângulos no tubo do carregador; o guarda-mão tem 3 235.
- **Comprimento:** 97 cm, a escala real de uma 870 (a R880 mede 70,7 cm).
- **Limites em metros:** X −0,27..0,70, Y ±0,036, Z −0,140..0,070.
- **Orientação:** cano em +X, Z para cima.
- **Pivô:** ponto de pega no punho da coronha, centro do pulso da mão direita.
- **Guarda-mão:** o pivô fica no centro da sua caixa, a (+40,8; 0; −0,2) cm do pivô da arma. Mede 19,5 × 7,3 × 6,5 cm.
- **Materiais:** a rugosidade foi corrigida. A madeira fica em 0,55–0,72 com metálico 0 (média 0,59). O aço fica em 0,42–0,62 com metálico 0,5–0,7 (rugosidade média 0,47). A almofada de borracha tem rugosidade 0,86.

**Diferenças face à R880:** deixa de ser bullpup. Fica 26 cm mais comprida, o guarda-mão (a peça móvel) passa para 41 cm à frente da pega, contra 15–22 cm na R880, e a mira ou carril fica muito mais baixa.

## Integração no Unreal (proposta, não aplicada)

1. **Não apliques à R880 a rotação de 180° em Z de `Tools/export_estaleiro.py`.** Os GLB antigos tinham o cano em −X; este já está em +X.
2. **`Estaleiro::ModelGrip` (provisório):** Centre {0,0,0}, com a origem da malha no alvo `HandGrip_R`. Na R880 era {1,0,5}.
3. **Altura da mira:** o topo do carril fica a +6,7 cm e o eixo do cano a +3,5 cm acima da pega. Na R880 o carril estava a +14,6 cm e o carril de transporte a +19,3 cm. É preciso reafinar o Zoom 24 e o perfil `ViewHandling` {.5,−1.3,5.2,6,14,3.1,5.4} no motor.
4. **`FMovingIsland` (ReloadBake):** proposta {MinX 30, MaxX 52, MinZ −3,5, MaxZ 3, MaxLength 21}. O guarda-mão mede 19,5 cm, por isso o MaxLength de 16,3 da R880 não chega. Falta confirmar que mais nenhuma ilha do corpo cai dentro desta caixa.
5. **`ReloadView`, curso da peça:** usa **7 cm** e não os 10 da R880, porque a folga até à caixa da culatra é de cerca de 7,5 cm.
6. **SupportOffset do Grip (provisório):** (0; −4,6; −3,9) cm a partir do centro da caixa do guarda-mão. A mão esquerda pega por baixo, a z = −3,6 cm.
7. Regista o modelo na tabela canónica (`Estaleiro::Designs`) para continuar a aparecer no Menu de Administrador (`K`). O nome «R880» mantém-se, por isso não há texto novo a traduzir.

## Animação · especificação

- **Saque:** fica igual ao da R880 (pedido explícito), só com os novos alvos de pega.
- **Mão direita:** pega no pulso da coronha, cuja linha inferior desce cerca de 39° abaixo da horizontal. No verificador, com RAKE 51° e torção −40°, o punho fica em flexão 55° e desvio 5°, dentro dos limites.
- **Mão esquerda:** a R880 não serve de base, porque o guarda-mão está 41 cm à frente da pega. Precisa de um alvo de IK novo:
  - **Tronco:** rotação de −15° (posição de perfil) com a arma no ombro a (7,5; −5; 22) cm.
  - **Alvo:** centro do guarda-mão com a mão por baixo, a 40° no plano horizontal.
  - **Resultado em mira e nas duas fases da bomba:** 0 mm de erro no alvo, cotovelo entre 39° e 65°, punho com desvio de 6° a 20°, sem colisões e sem penetração do polegar.
- **Bomba:** usa a curva do ReloadView (paragens em T = 0,36 e 0,78) com **duração de 0,48 s**. As paragens atrás e à frente caem nos contactos f4 e f9 do Direto 06 (0,167 e 0,375 s a 24 fps). Com a duração de 0,55 s os contactos atrasam 30–55 ms.
- **Recarga a vazio:** usa o `04-R880-vazio.wav`, com contactos em f1 (carga), f4 e f9.

### Verificação anatómica (anatomia.js, tolerância de 12 mm)

| Pose | Limites | Colisões | Arma |
| --- | --- | --- | --- |
| mira | ok | nenhuma | **dedos da mão direita: indicador −30, médio −28, polegar −30 mm** |
| pronto | ok | nenhuma | dedos da mão direita −14 a −31 mm. A mão esquerda falha o alvo por 22 mm com o cotovelo esticado |
| bomba a meio (3,5 cm) | ok | nenhuma | dedos da mão direita (iguais aos da mira) |
| bomba atrás (7 cm) | ok | nenhuma | dedos da mão direita (iguais aos da mira) |

**Resultado: falha na mão direita.** O verificador do browser não encontra um fecho de dedos que abrace o pulso da coronha sem entrar na caixa da culatra: os dedos esticados já começam dentro da malha. Há que resolver a pose dos dedos no Unreal ou no Clay, partindo da mão da R880 e da tomada `HandGrip_R`, e voltar a medir. A mão esquerda e os ângulos de punho passam.

## Som

- **Disparo e vazio:** são novos, gerados no ElevenLabs. Há duas tomadas de cada; os prompts estão em `Audio/PROMPTS-E-CREDITOS.md`.
  - **Créditos:** 6 da conta do jogador, sem repetir nenhuma geração.
  - **Volume:** os disparos estão a cerca de −23 LUFS e o alvo em jogo é −13,5 LUFS. A masterização fica para a integração.
- **Bomba e recarga:** mantêm o Direto 06 amostra a amostra. Os SHA foram verificados (`03-R880.wav` a3122eb1…, `04-R880-vazio.wav` be2fd584…).
- **Preview:** compara cinco propostas por gesto e a versão anterior à parte.
  - **Disparo e vazio:** Direto, Cinema, Maré, Chumbo e Cais, todas misturas das tomadas.
  - **Bomba e recarga:** Direto 06 e quatro da seleção de recargas.
- **Contactos:** não há contactos de superfície, porque estas ações só se ouvem no ar. Os impactos dos chumbos ficam para um estudo próprio.
- **Estado:** o jogador aprovou o **Direto em todos os gestos** a 18/12/2026: disparo `Audio/disparo_02.wav`, vazio `Audio/vazio_01.wav`, bomba `03-R880.wav` e recarga a vazio `04-R880-vazio.wav` (Direto 06). Ainda não integrado: falta masterizar os disparos e ligá-los aos slots da R880 (`Lambda0_shot2_*`; o vazio não tem slot em jogo).

## Riscos e pendências

- **Renders provisórios:** os da preview saíram do Blender (EEVEE), não do Unreal. É preciso validar a luz da Baía, os LOD, a colisão e os materiais no motor.
- **Mão direita:** os dedos falham na verificação anatómica (ver acima).
- **Pose «pronto»:** a mão esquerda falha o alvo por 22 mm.
- **Mira:** a altura e o ViewHandling têm de ser reafinados.
- **Ilha móvel:** falta confirmar a `FMovingIsland` sem a abrir no motor.
- **FBX:** não leva as texturas embutidas.
- **Rotação de exportação:** o `export_estaleiro.py` não deve rodar este modelo.
- **Volume dos disparos:** estão cerca de 9,5 dB abaixo do alvo de masterização. O disparo a vazio aprovado não tem slot em jogo; a integração tem de o criar.
