# Basalt · HANDOFF

## Integração no jogo · malha original HD

Feita a 19/12/2026 a pedido do jogador, com a receita da Breaker, Ember, Crag, Dune, Riptide e Northwind. Substitui os valores propostos para a integração, a geometria e a anatomia do estudo, escritos mais abaixo.

**Recursos**

- `acabamento_basalt_hd.py` parte do `Basalt_Tripo_Original.glb` e grava `HD/Basalt.blend` e `Unreal_HD/`. A malha não é reduzida: corpo com 762 956 triângulos, tambor com 216 040 e manivela com 11 366, os três fechados, com 0 arestas abertas.
- Escala de 0,86, com o pivot na palma. Mede 84,2 × 19,6 × 33,0 cm.
- `separar_basalt_hd.py` acha o tambor e a manivela por corte mínimo: o contorno segue os vincos da malha, sem dentes. Os cortes estão tapados no preto do polímero.
- O tambor mantém a forma redonda do Tripo, com 19,6 cm. No estudo tinha sido achatado para 11,8 cm, o que o deformava.
- A coronha está recolhida 1,8 cm sobre o tubo, até ao anel. Ficam 25,9 cm atrás da mão (a Breaker tem 25,3).
- `import_basalt.py` importa quatro malhas com Nanite, o `M_Basalt`, as três texturas e os quatro sons Direto para `/Game/Shadyport/Equipamento/Armas/Basalt/`. O Tripo deu metal (0,84) também ao polímero: o material limita-o a 0,65.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Índice 6, acabamento «Light alloy and black», Tag {6,-3.1,7.5}. Campo novo `ReloadEmpty`, para uma arma ter outro som na recarga a vazio. |
| `BodyGrip` | (1,7; -1,6; 2,8) cm e 3,8° para alinhar o cano com a mira, como na Dune. |
| `ShadyportSupportGrip.cpp` | {36, 20, 60, 0, 11.45, 3.4, 5, 0}: a mão de apoio segura o guarda-mão de lado. Por baixo, o antebraço atravessava o tambor 3,8 cm. |
| `ShadyportBodyMesh.cpp` | `ClearCheek`: só na Basalt e só a apontar, a cabeça sobe 10° e inclina 11° para longe da coronha, que é mais alta e larga do que as outras. |
| `ShadyportReloadBake.cpp`, `ShadyportReloadView.cpp` | Tambor {14,24,-5,0,13}. Sai e volta por baixo. A vazio, a manivela recua 5,7 cm e volta nos toques do som. `ShadyportDrum` guarda os tempos e o caminho do tambor. |
| Mão de apoio na recarga | O clip partilhado foi feito para um carregador estreito e a mão atravessava o tambor 4 cm. Passa a ter uma pega no tambor {19, 0, 80, 0, -2.75, 10.1, 9.9, 20, 2} e outra na manivela {32, 0, 90, -4, 14, 2.2, 1.2, 40}: tira o tambor, larga-o, volta com o novo e, a vazio, puxa a manivela. `-DrumGrip` e `-HandleGrip` trocam os valores nos testes. |
| `EaseFist` | O punho da arma é mais grosso do que o gesto partilhado: os dedos da mão forte abrem 45% na recarga e 50% na mira. |
| `ShadyportRig.cpp`, `ShadyportWeaponAudio.h` | A recarga usa os sons da Basalt em vez dos da bomba antiga. |
| `ShadyportAccessories.cpp` | {11, 20, -11.6, 10.8, .38, 4}. |
| `ShadyportKillIcons.h` | Silhueta gerada por `Tools/kill_icons.cjs` a partir de `SM_Basalt_Silhueta.glb`. |

A munição só é conhecida pelo próprio jogador. Por isso os outros veem sempre a recarga parcial, sem a manivela.

**Validação a 19/12/2026, na cópia isolada 2**

- `BASALT_IMPORT PASS`, com o PCM dos quatro sons igual aos WAV aprovados (±1 passo). Compilação sem erros. `Tests/idiomas.py`: 0 problemas.
- `-ShadyportPoseMotionTest -PoseWeapon=6`: PASS nos dois ombros, com e sem acessórios. Fotografias vistas em repouso, sprint, mira e recarga. A mira, a ponteira e a base assentam no sítio.
- `Shadyport.TestDamageZones`: PASS, 174/174. `Tests/field_inventory.py --casings`: PASS nas oito armas.
- `Walkthrough ViewTest -Render`: **FAIL no passo 9, o da Crag**, como já estava registado no HANDOFF da Brine.
- Pele do corpo de rua contra a malha HD, maior penetração:

| Ação | Ombro direito | Ombro esquerdo |
| --- | --- | --- |
| Repouso e agachado | 1,1 cm | 1,1 cm |
| Corrida | 1,4 (antebraço na coronha) | 1,0 |
| Sprint | 1,5 (antebraço na coronha) | 1,2 |
| Mira | 1,2 | 1,3 |
| Recarga parcial | 1,3 | 1,3 |
| Recarga a vazio | 1,3, com um instante a 2,5 | 1,3 |

**Limitações**

- O limite é 1,2 cm. Ficam acima o antebraço em corrida e sprint, o indicador na mira e o polegar no tambor. Na recarga a vazio, o antebraço roça 2,5 cm no tambor, no instante em que a mão vai para a manivela.
- `Tests/amplitudes.py` não passa, e a Breaker também não, na mesma versão: são as poses partilhadas. Em repouso o punho desvia 64° na Basalt e 64° na Breaker (o limite é 25°). Na recarga a Basalt chega a 110° de rotação, a entrar no tambor, e a Breaker a 101° (o limite é 95°). Na mira o punho da Basalt cumpre e o da Breaker não.
- Com a arma no ombro esquerdo, a manivela recua sozinha, porque está do outro lado da arma.

**Por verificar:** rede com dois clientes, FPS, corpos Lean e Slim, as outras opções de acessórios, o som ouvido dentro do jogo e o pacote Windows.

**Na raiz, a 19/12/2026:** compilação sem erros, `Tests/idiomas.py` com 0 problemas e poses PASS. As medidas da pele e os testes de dano e de cápsulas são da cópia 2. O jogador aprovou a arma no jogo.
## Estudo de 18 de dezembro de 2026

Slot 6, id interno `Basalto`, nome visível **Basalt**. Estudo de 18 de dezembro de 2026, na altura **não integrado**: não toquei em `Source/`, `Config/` nem `Content/`, não abri o Unreal e não fiz commits.
Conceito: `output/concepts/icon_drum_shotgun.jpg`. Preview: `.runtime/previews/shadyport-basalt-01/index.html` (provisória, sem render no Unreal). Abre com duplo clique (`file://`): scripts clássicos, com modelos e som em `dados/*.js`. O visor usa um GLB leve com texturas de 1024 px; os downloads são os ficheiros completos. Fonte editável em `app.js` e `recarga.js`; o `app.bundle.js` é gerado com `npx esbuild app.js --bundle --format=iife --alias:three=./lib/three.module.min.js --minify --outfile=app.bundle.js`.

## Ficheiros

| Ficheiro | O que é |
| --- | --- |
| `Basalt_Tripo_Original.glb` | Tripo HD v3.1 Image-to-3D com PBR. Tarefa `01a2887d-9b3c-75fc-b02e-de0ec1ef8d90`, 992 042 triângulos, meshopt. |
| `Basalt_Tripo_LowPoly.glb` | Tripo Smart Low Poly P-v4.0 com 16k e bake. Tarefa `01a2887f-2e9c-7c14-b424-db508bcb49ca`, 19 409 triângulos, meshopt. |
| `Basalt.blend` | Editável: cano em +X, Y para o lado esquerdo da arma (o lado do conceito), Z para cima, origem no punho. Texturas empacotadas. |
| `Basalt.fbx` | Os mesmos eixos do `.blend`. Três malhas: `Basalt_Body`, `Basalt_Drum` e `Basalt_ChargingHandle`. |
| `Basalt.glb` | Eixos do Estaleiro: o GLB tem o cano em −X do Blender, que dá +X no UE. Hierarquia: `Basalt_Body` como pai do tambor e da manivela. |
| `Basalt_Centrado.glb` | Malha única centrada na bbox, nos eixos do `Basalto.glb` antigo. **Substitui diretamente `SM_Basalto`.** |
| `Textures/T_Basalt_{BaseColor,Normal,ORM}.png` | ORM: oclusão, roughness e metálico. |
| `basalt_report.json` | Medições da limpeza, das peças e da comparação com o legado. |
| `Scripts/basalt_finish.py` | Acabamento no Blender 4.5 sem interface, reproduzível. |
| `Scripts/basalt_som.py` | Montagem das propostas de som. |
| `Audio/` | Tomadas originais, cinco propostas, `prompts.json` e `creditos.txt`. |

## Geometria, escala e pivot

- **Triângulos: 19 606** depois de triangular, contados na reimportação (no Blender: Body 17 822, Drum 1 521, ChargingHandle 268, com 5 polígonos de enchimento ainda não triangulados). Dentro do orçamento de armas (8k–20k).
- **Escala real:** 94,0 cm de comprimento. O Basalto antigo media 91,3 × 6,7 × 17,6 cm; a Basalt mede 94,0 × 13,1 × 36,3 cm.
- **Pivot no punho**, à altura da palma direita, calculado na pega do Tripo.
  - Bounds a partir do pivot: X −32,9..61,1, Z −9,6..26,7 cm.
- **Peças móveis separadas:**
  - **Tambor:** origem no assento, topo-centro, em (18,03; 0; 10,8) cm. Bounds X 11,4..24,6, Y −5,8..6,0, Z −9,6..10,8.
  - **Manivela:** origem na raiz da frente, em (34,08; 3,74; 19,28) cm, com curso de 6,2 cm para trás.
- **Limpeza:**
  - 3 faces degeneradas removidas.
  - Cortes fechados com 123 + 60 + 22 faces de enchimento.
  - O Tripo deu ao tambor 21,6 cm de largura, mais largo do que a caixa. Comprimi-o para **11,8 cm** para condizer com o conceito.
- **Material:**
  - Roughness média: 0,34 → **0,63**.
  - Metálico médio: 0,80 → **0,28**, com só 9,8 % da superfície em metal.
  - Ambos foram remapeados a partir da luminância da base color. O polímero fica mate e o aço fica acetinado.

### Diferenças face a `Assets/Armas/Estaleiro/Modelos/Basalto.glb`

| | Basalto antigo | Basalt nova |
| --- | --- | --- |
| Tipo | Bomba com fore-end deslizante | Semiautomática de tambor com manivela |
| Triângulos | 7 696 | 19 606 |
| Materiais | 11 slots planos (rub, steel, wood…) | 1 material PBR (BaseColor/Normal/ORM) |
| Altura | 17,6 cm | 36,3 cm (tambor por baixo, mira e manivela por cima) |
| Peça móvel | Fore-end, ilha `{14,32,-.05,2,22}` | Tambor, mais a manivela só a vazio |

## Valores para a integração (por aplicar, a cargo do orquestrador)

Distâncias em cm do UE com os eixos do Estaleiro: X para o cano e Z para cima. O UE tem Y para a direita, por isso o lado esquerdo da arma corresponde a −Y no UE.

1. **`Estaleiro::Designs[6].Centre`**: `{18,0,5}` passa a **`{14.1, 0.4, 8.5}`** (centro da bbox em relação ao punho, medido no `Basalt_Centrado`).
   - `Tag` (`{-10,-3.2,1}`) não foi recalculado: verifica no Unreal se o autocolante continua na coronha.
2. **`ShadyportReloadBake.cpp` · `Moving[6]`**: `{14.,32.,-.05,2.,22.}` passa a **`{-3.5,11.5,-19.,-.5,14.5}`**.
   - Validei com uma simulação Python da `Partition` (mesma soldadura a 1e-4 cm e mesmo teste de centro e comprimento).
   - No `Basalt_Centrado` move-se **uma ilha, o tambor** (1 519 faces, centro (3,9; −7,9), 13,2 cm). Fica tudo o resto.
   - A simulação no Basalto antigo reproduz o fore-end da bomba (centro 22,6 cm, 20,8 cm), o que confirma o mapeamento de eixos.
3. **`ShadyportReloadView.cpp` · Design 6** deixa de ser `Slide` (bomba com varrimento de −8 cm) e passa a **troca de carregador ao estilo Vaga**.
   - O tambor desce 8 cm e abre 3 cm para a esquerda, rodando −4° de pitch e 6° de roll. Some em `Release` e volta de baixo, 22 cm abaixo, a subir até `Seat`.
   - Tempos da recarga normal (fase T da ReloadView, iguais aos da Vaga):

     | Puxar | Release | Reaparece | Subida | Seat |
     | --- | --- | --- | --- | --- |
     | .10–.23 | **.23** | .43 | .46–.71 | **.71** |

   - Tempos da recarga a vazio:

     | Puxar | Release | Reaparece | Subida | Seat | Manivela atrás | Manivela à frente |
     | --- | --- | --- | --- | --- | --- | --- |
     | .08–.20 | **.20** | .38 | .40–.62 | **.62** | .69–.75 | **.86** |

   - A manivela, com 6,2 cm de curso, só se move na recarga a vazio. **No `Basalt_Centrado` a manivela fica soldada ao corpo.** Para a animar no jogo, a ReloadBake precisa de uma segunda ilha (no referencial centrado a manivela ocupa X 16,3..20,0 e Z 9,7..11,8 cm, ou seja `{15.5,21.,9.,12.5,5.}`, num GLB com a manivela como ilha própria) ou usa-se o `Basalt.glb` hierárquico. Até essa decisão, a vazio só se mexe o tambor.
   - Coreografia completa e reutilizável: `.runtime/previews/shadyport-basalt-01/recarga.js` (metros, origem no punho, X cano, Y esquerda, Z cima).
4. **Pega de suporte da mão esquerda** (no lugar da pega da bomba `(3.5,-3.3,-3.7)`):
   - No tambor, relativa ao assento: palma em (0,5; −7,8; −12,5) cm UE, dedos para baixo e para dentro, fecho 0,42.
   - Em repouso a mão fica no guarda-mão, em (33; 0; 9,2) cm UE, com fecho 0,7.
   - Afastamentos que o banco de anatomia exigiu, já embutidos no `recarga.js` como curvas suaves pela normal da palma:
     - Na chegada ao tambor, 2,6 cm.
     - No fim da subida do tambor novo, até 5 cm (fase .585–.66 a subir; desce depois de a mão largar o tambor).
   - Entre o guarda-mão e o tambor, a mão contorna a caixa num arco de 7,5 cm para a esquerda e 3 cm para baixo. Em linha reta atravessava a caixa.
   - A mão direita fica no punho a (−0,4; 4,6; 0) cm UE da palma, 0,6 cm mais para fora do que o primeiro ensaio.
5. **`ShadyportViewHandling.h` · `Profiles[6]`**: mantém `{.9,-2.1,6.1,5,16,3.4,5.2}` como ponto de partida. O `SlideRoll` de 16° era da bomba; para a troca de tambor sugiro ~11°, como a Vaga. A confirmar em primeira pessoa no Unreal.
6. **Regras de tiro:** `Patterns[6]={Tap,.93,7,0}` já é shotgun Tap de 7 bagos. Passar a semiautomática exige baixar o intervalo de 0,93 s, um valor de design que **depende da aprovação do jogador**. `Primary{24,1.32}` mantém-se: a troca do tambor cabe em 1,15 s ativos dentro dos 1,32 s.
7. **O sacar fica igual.**
8. **Menu de Administrador (`K`):** o slot 6 já está registado em `Estaleiro::Designs`, por isso a troca da malha mantém-no visível. Não há texto novo para o jogador; o nome "Basalt" já existe.

## Marcas de contacto (som ↔ animação)

24 fps sobre 1,15 s ativos, mais 0,14 s de folga (1,29 s, como a Vaga). Segundos a partir do início da recarga.

**Recarga normal:**

| Contacto | Fase | Segundos |
| --- | --- | --- |
| Tambor sai | .23 | 0,2645 |
| Tambor encaixa | .71 | 0,8165 |

**Recarga a vazio:**

| Contacto | Fase | Segundos |
| --- | --- | --- |
| Toque | .03 | 0,035 |
| Tambor sai | .20 | 0,230 |
| Tambor encaixa | .62 | 0,713 |
| Manivela atrás | .75 | 0,8625 |
| Manivela à frente | .86 | 0,989 |

Os vales de silêncio entre gestos ficam entre −47 e −90 dB (o encaixe apaga-se antes da manivela). Entre a manivela atrás e à frente fica um vale de ~−30 dB, porque é um único gesto rápido.

## Som

Tomadas no ElevenLabs (`eleven_text_to_sound_v3`, flow `qCaBwiHQASaWQgyWMkAg`): **21 gerações, 216,6 créditos**. Ids, prompts e razões das escolhas em `Audio/prompts.json`.

| Gesto | Tomada escolhida | Porquê |
| --- | --- | --- |
| Disparo | t3 | Ataque imediato, −30 dB aos 310 ms (o disparo anterior aprovado faz 330 ms), 75 % da energia entre 200 Hz e 1 kHz. |
| Disparo a vazio | t1 | Clique único, cauda de 50 ms, ruído de fundo a −81 dB. |
| Tambor fora | t1 | Um toque seco, cauda de 40 ms. |
| Tambor dentro | t2 | Um encaixe, cauda de 35 ms. |
| Manivela | t2 | Dois contactos, atrás e à frente, recortados em separado. |

- Ficheiros em `Audio/Propostas/{Direto,Cinema,Tambor,Seco,Mola}/Basalt_<gesto>.wav`, com 7 gestos: disparo, vazio, recarga, recarga_vazio, tambor_fora, tambor_dentro, manivela. PCM 16 bits, mono, 48 kHz, ganho unitário.
- A proposta **Anterior** (Estalo shot6_0 com 08/09-basalto do Direto 06) só existe na preview, como referência.
- Contactos na preview:
  - Ar.
  - Aprovados: Personagem, Parede, Metal, Madeira, Vidro, Cabeça, Corpo.
  - **Derivados provisórios:** Proteção, Pedra, Desconhecido, Chapa, Janela, Pneu e Farol. Precisam de tomadas próprias antes de entrar no jogo.
- Aprovação do jogador: **Direto em tudo** (ver abaixo).

### Aprovado pelo jogador · 18 de dezembro de 2026

O jogador escolheu **Direto em todos os gestos**: disparo, disparo a vazio, recarga, recarga a vazio, tambor fora, tambor dentro e manivela. As propostas Cinema, Tambor, Seco e Mola ficam só como arquivo de comparação.

Importa estes WAV tal como estão (PCM 16 bits, mono, 48 kHz, ganho unitário) e confirma o SHA-1 antes de integrar:

| Ficheiro | SHA-1 (12) |
| --- | --- |
| `Audio/Propostas/Direto/Basalt_disparo.wav` | 5918fbe54148 |
| `Audio/Propostas/Direto/Basalt_manivela.wav` | a8f62219fb1c |
| `Audio/Propostas/Direto/Basalt_recarga.wav` | 84bc0163fabe |
| `Audio/Propostas/Direto/Basalt_recarga_vazio.wav` | 0120cbb1eeec |
| `Audio/Propostas/Direto/Basalt_tambor_dentro.wav` | 16ccab21c0c3 |
| `Audio/Propostas/Direto/Basalt_tambor_fora.wav` | 902833285238 |
| `Audio/Propostas/Direto/Basalt_vazio.wav` | c9de40ff0684 |

Nas recargas, sincroniza as marcas de contacto da secção anterior com os fotogramas. Os contactos derivados (Proteção, Pedra, Desconhecido, Chapa, Janela, Pneu, Farol) **não** fazem parte desta aprovação.

## Anatomia (banco `anatomia.js` do estudo de knockdown, corpo Rua_M sobre SK_Ladrao)

**Aprovado nas duas variantes, fotograma a fotograma (29 + 29 fotogramas a 24 fps, 18 dez 2026):**

| Variante | Amplitudes fora da tabela | Colisões no próprio corpo (1,2 cm) | Mão/antebraço dentro da arma > 1,2 cm | Penetração máxima |
| --- | --- | --- | --- | --- |
| Normal | 0 | 0 | 0 | **0,81 cm** (fotograma 0, ponta do médio direito no punho) |
| A vazio | 0 | 0 | 0 | **0,85 cm** (fotograma 3, ponta do médio esquerdo) |

- **Residual:** o solver ainda afasta a mão esquerda num só fotograma no fim da chegada ao tambor: 2,2 cm no fotograma 4 da normal e 1,3 cm no fotograma 3 da vazio. É um pequeno salto. Na integração, alarga a curva `late` do `recarga.js` (hoje 2,6 cm) para ~4 cm ou suaviza esse troço.
- A mão direita precisa só de 0,1 cm de folga, dentro da tolerância.
- O ensaio usou o corpo Rua_M (licenciado, só local) sobre o esqueleto SK_Ladrao. **Falta validar no Unreal** nos corpos competitivos Lean/Slim e em primeira e terceira pessoa.

Métodos:
- As amplitudes vêm de `surf.limits()` e as colisões do próprio corpo de `surf.collisions(null,.012)`.
- A penetração mão/antebraço na arma é medida por paridade de raios na malha visível da Basalt, com o tambor na pose de cada fotograma.
- Os dedos fecham por contacto: cada dedo abre por bisseção até assentar à superfície. O polegar reduz a oposição em vez de abraçar o punho. A mão afasta-se pela normal da palma só se ainda entrar.
- Valores resolvidos por fotograma (fecho por dedo e afastamento em cm) estão no fim deste ficheiro.

## Riscos e limites

- **Preview provisória:** não houve render no Unreal. Falta importar, rever a luz da Baía, configurar a colisão simples e os LODs.
- **Import não testado no Unreal.** Reimportados no Blender 4.5 sem erros: `Basalt.fbx` e `Basalt.glb` com 3 malhas, `Basalt_Centrado.glb` com 1. Os três com 19 606 triângulos e 94,0 × 13,1 × 36,3 cm. O FBX está nos eixos do `.blend`, com cano em +X, e **só referencia BaseColor e Normal**: no Unreal liga `T_Basalt_ORM` à mão (R = AO, G = roughness, B = metálico). Os GLB trazem as três texturas.
- A largura do tambor foi alterada à mão (21,6 → 11,8 cm), o que pode esticar ligeiramente a textura nas faces laterais.
- Os cortes do tambor e da manivela foram fechados com enchimento plano, visível só com a peça fora.
- A manivela só se anima na hierarquia (`Basalt.glb`). No `Basalt_Centrado` está soldada ao corpo.
- A cadência semiautomática e o `SlideRoll` ainda dependem da aprovação do jogador (o som já está aprovado).
- Os contactos derivados são provisórios.
- Créditos: 216,6 do ElevenLabs. O Tripo gastou da conta Pro uma geração HD e um low poly.

## Anexo · fecho dos dedos resolvido por contacto

A mão direita tem ainda a oposição do polegar a −0,489: o polegar fica rente ao lado esquerdo do punho, sem o abraçar.

### Normal

| Fotograma | Fecho direito (indicador, médio, anelar, mindinho, polegar) | Fecho esquerdo | Afastamento cm (dir/esq) |
| --- | --- | --- | --- |
| 0 | [0.555, 0.589, 0.479, 0.011, 0] | [0.659, 0.727, 0.76, 0.81, 0.3] | 0.1/0 |
| 1 | [0.555, 0.589, 0.479, 0.011, 0] | [0.634, 0.701, 0.734, 0.784, 0.3] | 0.1/0 |
| 2 | [0.555, 0.589, 0.479, 0.011, 0] | [0.547, 0.61, 0.644, 0.694, 0.3] | 0.1/0 |
| 3 | [0.555, 0.589, 0.479, 0.011, 0] | [0.454, 0.513, 0.548, 0.598, 0.3] | 0.1/0 |
| 4 | [0.555, 0.589, 0.479, 0.011, 0] | [0.026, 0, 0.508, 0.558, 0] · oposição 0.025 | 0.1/2.2 |
| 5 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 6 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 7 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 8 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 9 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 10 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 11 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 12 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 13 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 14 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 15 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 16 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 17 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 18 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 19 | [0.555, 0.589, 0.479, 0.011, 0] | [0.11, 0.059, 0.508, 0.558, 0.267] | 0.1/0 |
| 20 | [0.555, 0.589, 0.479, 0.011, 0] | [0.032, 0.015, 0.508, 0.558, 0] · oposição -0.084 | 0.1/0 |
| 21 | [0.555, 0.589, 0.479, 0.011, 0] | [0.032, 0.015, 0.508, 0.558, 0] · oposição -0.073 | 0.1/0 |
| 22 | [0.555, 0.589, 0.479, 0.011, 0] | [0.425, 0.483, 0.518, 0.568, 0.3] | 0.1/0 |
| 23 | [0.555, 0.589, 0.479, 0.011, 0] | [0.466, 0.525, 0.56, 0.61, 0.3] | 0.1/0 |
| 24 | [0.555, 0.589, 0.479, 0.011, 0] | [0.524, 0.585, 0.62, 0.67, 0.3] | 0.1/0 |
| 25 | [0.555, 0.589, 0.479, 0.011, 0] | [0.585, 0.649, 0.683, 0.733, 0.3] | 0.1/0 |
| 26 | [0.555, 0.589, 0.479, 0.011, 0] | [0.634, 0.701, 0.734, 0.784, 0.3] | 0.1/0 |
| 27 | [0.555, 0.589, 0.479, 0.011, 0] | [0.658, 0.726, 0.759, 0.809, 0.3] | 0.1/0 |
| 28 | [0.555, 0.589, 0.479, 0.011, 0] | [0.659, 0.727, 0.76, 0.81, 0.3] | 0.1/0 |

### Vazio

| Fotograma | Fecho direito (indicador, médio, anelar, mindinho, polegar) | Fecho esquerdo | Afastamento cm (dir/esq) |
| --- | --- | --- | --- |
| 0 | [0.555, 0.589, 0.479, 0.011, 0] | [0.659, 0.727, 0.76, 0.81, 0.3] | 0.1/0 |
| 1 | [0.555, 0.589, 0.479, 0.011, 0] | [0.625, 0.692, 0.725, 0.775, 0.3] | 0.1/0 |
| 2 | [0.555, 0.589, 0.479, 0.011, 0] | [0.516, 0.577, 0.612, 0.662, 0.3] | 0.1/0 |
| 3 | [0.555, 0.589, 0.479, 0.011, 0] | [0.033, 0, 0.518, 0.568, 0] · oposição 0.025 | 0.1/1.3 |
| 4 | [0.555, 0.589, 0.479, 0.011, 0] | [0.097, 0.022, 0.508, 0.558, 0.3] | 0.1/0 |
| 5 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 6 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 7 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 8 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 9 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 10 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 11 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 12 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 13 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 14 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 15 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.472, 0.508, 0.558, 0.3] | 0.1/0 |
| 16 | [0.555, 0.589, 0.479, 0.011, 0] | [0.415, 0.118, 0.508, 0.558, 0.3] | 0.1/0 |
| 17 | [0.555, 0.589, 0.479, 0.011, 0] | [0.019, 0, 0.509, 0.559, 0] · oposição 0.047 | 0.1/0 |
| 18 | [0.555, 0.589, 0.479, 0.011, 0] | [0.465, 0.524, 0.559, 0.609, 0.3] | 0.1/0 |
| 19 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.5, 0.535, 0.585, 0.3] | 0.1/0 |
| 20 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.499, 0.535, 0.585, 0.3] | 0.1/0 |
| 21 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.499, 0.535, 0.585, 0.3] | 0.1/0 |
| 22 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.499, 0.535, 0.585, 0.3] | 0.1/0 |
| 23 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.499, 0.535, 0.585, 0.3] | 0.1/0 |
| 24 | [0.555, 0.589, 0.479, 0.011, 0] | [0.442, 0.499, 0.535, 0.585, 0.3] | 0.1/0 |
| 25 | [0.555, 0.589, 0.479, 0.011, 0] | [0.451, 0.51, 0.545, 0.595, 0.3] | 0.1/0 |
| 26 | [0.555, 0.589, 0.479, 0.011, 0] | [0.546, 0.608, 0.643, 0.693, 0.3] | 0.1/0 |
| 27 | [0.555, 0.589, 0.479, 0.011, 0] | [0.645, 0.712, 0.745, 0.795, 0.3] | 0.1/0 |
| 28 | [0.555, 0.589, 0.479, 0.011, 0] | [0.659, 0.727, 0.76, 0.81, 0.3] | 0.1/0 |
