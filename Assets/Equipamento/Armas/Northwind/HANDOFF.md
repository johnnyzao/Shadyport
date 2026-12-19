# Northwind · entrega ao orquestrador (18/12/2026)

Substitui o modelo da **Norte** (slot e id interno `Norte`, nome no jogo **Northwind**) pela SMG dos conceitos
`output/concepts/northwind_mp7_concept.jpg` (vista lateral limpa, usada no Tripo) e `icon_mp7_northwind.jpg`.
As secções 1 a 7 descrevem o estudo de 18/12, com a malha leve.

Estado: **integrada com a malha original HD a 19/12/2026 e aprovada pelo jogador no jogo.** O que vale está em «Integração no jogo».

## Integração no jogo · malha original HD

Feita a 19/12/2026 a pedido do jogador, com a receita da Breaker, da Ember, da Crag, da Dune e da Riptide. Substitui os valores propostos na secção 3 e no `INTEGRACAO.md`.

**Recursos**

- `acabamento_northwind_hd.py` parte do `Northwind_Tripo_Original.glb` e grava `HD/Northwind.blend` e `Unreal_HD/`. Não reduz a malha: corpo com 458 166 triângulos e carregador com 39 760, ambos fechados, com 0 arestas abertas.
- O corte do carregador é horizontal, logo abaixo do rebordo do punho (z = -6,67 cm). As duas faces do corte estão tapadas no preto do polímero.
- **Coronha recolhida:** aberta, entrava 10 a 20 cm no ombro ao apontar (visto pelo jogador a 19/12). Saíram o braço e o esqueleto e a chapa encosta à caixa. A arma passa de 76 para 59 cm. Para voltar atrás, retira o bloco «Coronha recolhida» do `acabamento_northwind_hd.py`.
- A mira holográfica, as miras rebatíveis, o silenciador e a chapa da coronha ficam no corpo, porque nenhuma ação do jogo os move.
- `import_northwind.py` importa três malhas com Nanite, o `M_Northwind`, as três texturas originais e os dois sons para `/Game/Shadyport/Equipamento/Armas/Northwind/`.
- Sons aprovados: disparo Ferrolho e disparo a vazio. A recarga continua a ser a Direto 06 que já estava no jogo.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Índice 5, `Norte`/`Northwind`, acabamento «Light alloy and black» (Liga clara e preto), centro {0,0,0}, Tag {-1,-2.95,7}, ganho do disparo 1. |
| `BodyGrip` | (2; -1; 2,3) cm e 3,8° para alinhar o cano com a mira, como na Dune e na Riptide. O indicador fica no gatilho. |
| `ShadyportSupportGrip.cpp`, `ShadyportBodyMesh.cpp` | {17, 20, 10, 0, 6.85, 3.14, 3.1, 30}: ao apontar, a mão de apoio passa a segurar o guarda-mão. |
| `ShadyportReloadBake.cpp` | Carregador {-4,6,-17,-6,9}. O movimento da recarga não mudou. |
| `ShadyportAccessories.cpp` | {-2.5, 2, -12.2, 6.5, .36, 4.8}. |
| `ShadyportKillIcons.h` | Silhueta com a coronha recolhida, gerada por `Tools/kill_icons.cjs` a partir do `SM_Northwind_Silhueta.glb`. |

Dano, cadência (70 ms), abertura, preço (950) e saque ficam iguais.

**Validação a 19/12/2026, na cópia isolada 2, com a coronha recolhida e a pega final**

- `NORTHWIND_IMPORT PASS`, com o PCM igual aos WAV aprovados (±1 passo). Compilação sem erros na cópia e na raiz. `Tests/idiomas.py`: 0 problemas.
- `-ShadyportPoseMotionTest -PoseWeapon=5`: PASS, 11 ações nos dois ombros, com e sem acessórios. Capturas vistas: coronha à frente do ombro, mão de apoio no guarda-mão, carregador separado na recarga e os três acessórios da opção 2 no sítio.
- `Shadyport.TestDamageZones`: PASS, 174/174.
- `Walkthrough ViewTest -Render` (Breaker, Ember e Crag): PASS, sem regressão.
- Pele contra a malha HD no corpo de rua, penetração máxima em cm:

| Ação | Mão que segura | Outras partes |
| --- | --- | --- |
| Porte parado | 1,13 (ombro direito), 1,17 (esquerdo) | — |
| Corrida e sprint | 0,93 | antebraço 1,24 |
| Porte a andar | 0,90 | antebraço 1,34 |
| Mira parada | 1,34 | chapa 2,3 para lá da superfície do ombro |
| Mira a andar | 1,88 (dedo médio) | igual à mira parada |
| Recarga | 2,03 (anelar) | chapa sem tocar no corpo |

**Fora do limite de 1,2 cm:** mira, recarga e antebraço. A pose dos dedos é partilhada com as outras armas.

**Por verificar:** rede com dois clientes, FPS, corpos Lean e Slim, as outras opções de acessórios, a rajada ouvida dentro do jogo e o pacote Windows.

**Aprovado pelo jogador a 19/12/2026, visto no jogo:** a pega, a coronha recolhida e o aspeto.

## 1. Ficheiros

| Ficheiro | O que é |
| --- | --- |
| `Northwind_Tripo_Original.glb` | Tripo HD v3.5, 582 662 tri, PBR 2K (com EXT_meshopt). Tarefa `01a28879-ae01-7257-90e2-398c25fe77aa`, modelo `01a2887a-76af-7702-b988-e3de260f08c1` |
| `Northwind_Tripo_LowPoly16k.glb` | Smart Low Poly P-v4.0, bake de textura e normal: 20 508 tri. Tarefa `01a2887b-9235-7b74-a044-8a46c6b78187`, modelo `01a2887c-c059-77f7-bcd6-e6fed13b5ae5` |
| `Northwind.blend` | Editável: objetos `Northwind_Body` e `Northwind_Magazine`, material `M_Northwind`, texturas relativas em `Textures/` |
| `SM_Northwind.fbx` | **Para o Unreal**: uma malha, carregador como ilha separada (serve o `ShadyportReloadBake`). Cano em +X, Z para cima, cm. Exportado com `axis_forward=-Y, axis_up=Z` como o `export_estaleiro.py` |
| `SM_Northwind_Parts.fbx` / `.glb` | Corpo e carregador como objetos separados (preview e Blender) |
| `SM_Northwind.glb` | A malha única em glTF |
| `Textures/T_Northwind_BaseColor.jpg`, `T_Northwind_Normal.jpg` | 2048², sRGB / linear. O FBX embute estas duas |
| `Textures/T_Northwind_MetalRough.png` | 2048², linear, G = roughness, B = metallic (convenção glTF). **Não vai no FBX**: liga-a à mão no material (G→Roughness, B→Metallic) |
| `Audio/PROMPTS.md`, `Audio/converter.py` | Prompts das 6 tomadas, registo e conversor mp3 → WAV 16 bits mono 48 kHz |

Preview: `.runtime/previews/shadyport-northwind-01/index.html` (§6).

## 2. Malha, escala e pivot

- **Faces:** 17 259 triângulos (corpo 16 499 + carregador 760). Dentro de 8k–20k. Decimação de 20 508 → 17 259 com delimitação por UV e costuras.
- **Limpeza:** 3 687 vértices duplicados fundidos, sem soltos nem degenerados, uma só ilha antes do corte. Corte do carregador por plano em z = −6,67 cm, tampas fechadas nas duas peças (encostam no mesmo plano, sem folga nem sobreposição).
- **Roughness:** o Tripo dava roughness médio 0,21 (plástico molhado). Remapeado: metal 0,30–0,62 (média 0,46), polímero e pintura 0,48–0,85 (média 0,71). Metallic intacto.
- **Escala:** 76,0 cm de comprimento (com silenciador e coronha estendida), 32,9 cm de altura, 7,1 cm de largura. Escolhida pelo punho: a 0,76 m o perímetro do punho (≈16,5 cm; 6,4 × 4,1 cm) iguala o da Norte antiga (≈16,2 cm; 5,5 × 4,8 cm), para a mesma pose de dedos servir.
- **Frente:** cano em **+X** no `.blend` e no FBX (igual ao que o `export_estaleiro.py` produz depois de rodar a Norte antiga 180°). **Não passes este modelo pelo `export_estaleiro.py`**: roda 180°, troca as UV por projeção em caixa e deita fora as texturas.
- **Pivot:** no ponto da mão `HandGrip_R` do punho, o mesmo ponto anatómico da Norte antiga: a meio do punho (46 % da frente para trás) e à altura do fundo do guarda-mato. Na Norte antiga esse ponto estava em (−5, 0, −1) cm no espaço do mesh, daí o `Centre {5,0,1}`.

### Comparação com `Assets/Armas/Estaleiro/Modelos/Norte.glb` (cm, relativo ao ponto da mão, cano em +X)

| Medida | Northwind | Norte antiga | Diferença |
| --- | --- | --- | --- |
| Boca do cano | +40,5 | +37,0 | +3,5 à frente |
| Fim da coronha | −35,5 | −27,0 | +8,5 atrás |
| Topo (mira) | +16,7 | +19,1 | −2,4 |
| Fundo do carregador | −16,3 | −17,1 | +0,8 |
| Punho X (frente / trás) | +3,0 / −3,4 | +2,5 / −2,9 | mais 0,9 de profundidade |
| Punho Y | ±2,05 | ±2,4 | 0,7 mais estreito |
| Altura útil do punho | 6,7 | 7,5 | **−0,8** |
| Carregador X / Y / Z | −2,2…+4,3 / ±2,06 / −16,3…−6,7 | −5,0…+0,7 / ±1,7 / −17,1…−7,5 | 3,2 à frente, 0,8 mais alto, 0,7 mais largo |
| Centro do carregador | (+1,0, 0, −11,5) | (−2,2, 0, −12,3) | (+3,2, 0, +0,8) |
| Mira holográfica X / topo | −6,2…+2,1 / 16,7 | −2,3…+3,8 / 19,1 | 2,8 mais atrás, 2,4 mais baixa |

## 3. Valores para integrar (não editei estes ficheiros)

| Onde | Linha da Norte hoje | Valor novo | Porquê |
| --- | --- | --- | --- |
| `Gameplay/Equipment/ShadyportEstaleiro.h` `Designs[5]` | `Centre {5,0,1}` | **`{0,0,0}`** | o pivot já está no ponto da mão |
| idem | `Tag {-6,-2.9,6}` | **`{-1,-2.9,7}`** | mesmo sítio em relação à mão; caixa com ±2,66 de meia largura a z = 7 |
| idem | `Finish TEXT("Petrol blue")` | `TEXT("Light alloy and black")` | só se quiseres o acabamento novo; acrescenta «Liga clara e preto» em `ShadyportPortuguese.inl` e corre `python Tests/idiomas.py` |
| idem | `Motion .72, Recovery .13, Zoom 19`, `Asset "Norte"` | **iguais** | o id interno e as regras ficam |
| `Visuals/Characters/ShadyportReloadBake.cpp` `Moving[5]` | `{-11.,-4.5,-19.,-8.,9.}` | **`{-4.,6.,-17.,-6.,9.}`** | ilha do carregador novo: centro (1,0, −11,5), 6,4 de comprimento. O corpo (centro z ≈ +5, 76 de comprimento) fica de fora |
| `Visuals/Characters/ShadyportReloadView.cpp` `Pins[5]` | `{-4,2,8}` | **`{1,2,9}`** | mesmo ponto em relação à mão; fica dentro da caixa (±2,6 a z = 9) |
| idem `SupportOffset`, `Design==Norte` | `Grip (.3,-3.6,-4.5)` | **`(.3,-4.0,-4.5)`** | o carregador é 0,7 cm mais largo: mantém os 1,9 cm entre o centro da palma e a face (pele da palma 1,7 → 0,2 cm de folga) |
| idem | `NortePull (4.5,-11,-.6)`, `NorteReturnFrom (7,-13,-2.8)`, `ExchangeRelease .23`, `NorteReturn .38`, `ExchangeSeat .71` | **iguais** | ver verificação abaixo |
| `Visuals/Characters/ShadyportViewHandling.h` `Profiles[5]` | `{.8,2.4,2.9,10,9,1.5,3.0}` | **igual** | o recuo da preview usa RecoilPitch 3,0 |
| `ShadyportViewArms.cpp` `Grips[]` | só tem a Vaga | — | a Norte não usa pega no guarda-mão |
| Sacar a arma | — | **sem alterações** | como pedido |

### Verificação de anatomia e colisões (feita fora do motor)

- **Mão direita:** com `Centre {0,0,0}` a mão fica exatamente no mesmo ponto anatómico do punho. A pose do braço direito não muda, por isso as amplitudes da tabela do `AGENTS.md` mantêm-se como estão aprovadas.
- **Mão de apoio:** o alvo da palma desloca-se (+3,2, −0,4, +0,8) cm em relação ao de hoje (carregador mais à frente e mais alto). Para um braço de ≈28 + 26 cm isto muda o cotovelo esquerdo em menos de ~7° (estimativa geométrica, sem a pose real). Não deve sair da amplitude 0–145°, mas **tem de ser confirmado no Unreal** com a sonda do `ShadyportViewArms` (`bProbe`) e o `anatomia.js` sobre os clips cozidos.
- **Carregador contra o punho:** a saída é lateral com descida de 0,6·p cm e o picado de 5·p° só sobe a esquina 0,28·p cm: nunca entra no punho (folga mínima 0,32·p cm). Na entrada, a descida de 2,8·L cm cobre a subida das rotações (≤ 0,63·L cm). As tampas partilham o plano z = −6,67, por isso no encaixe o contacto é exato, sem interpenetração.
- **Palma de apoio contra o carregador:** 0,2 cm de folga com o `Grip` novo (dentro da tolerância de 1,2 cm).
- **Risco — mindinho da mão direita:** o punho novo é 0,8 cm mais baixo. O mindinho pode ficar à altura do topo do carregador, que sobressai 0,6–1,2 cm à frente do punho. Estimo uma sobreposição de pele até ~0,8 cm (abaixo de 1,2 cm), mas é preciso ver na malha visível. Se passar, abre 5–8° a última falange do mindinho só na Norte.
- **Não verifiquei fotograma a fotograma no motor:** o `anatomia.js` precisa do rig a correr a ação real em primeira e terceira pessoa (Lean e Slim), que só existe no Unreal. Fica para a integração.

## 4. Som

- **Recarga:** mantém o **Direto 06 `07-norte.wav`** (marcas 4 e 14, 45 600 amostras). O mecanismo e os contactos não mudam. Nenhum som de recarga novo.
- **Disparo e disparo a vazio:** gerados a 18/12/2026 no ElevenLabs (`eleven_text_to_sound_v3`, 1 s, uma tomada por pedido, 6 pedidos, ≈10 créditos), flow `ln9CKAQemsFvqWvVFXAj`. Originais mp3 em `Audio/originais/`, prompts e ids em `Audio/PROMPTS.md`. `Audio/converter.py` passa-altos de 45 Hz (as tomadas traziam 35–61 % da energia abaixo de 40 Hz), corta e normaliza o pico a −1 dBFS: `disparo_direto/cinema/ferrolho/pressao.wav` 0,30 s, `disparo_cais.wav` 0,40 s (cauda de cais) e `vazio_direto.wav` 0,15 s (só o primeiro clique; a tomada tinha um segundo estalo aos 0,29 s). Todos WAV PCM 16 bits, mono, 48 kHz. Loudness: Direto −26,7 LUFS (muito picudo: estalo curto e pouco corpo), Cinema −18,7, Ferrolho −18,9, Cais −19,5, Pressão −21,1, vazio −18,4; a igualação da preview compensa. As tomadas não têm o atrito contínuo nem tinidos que a identidade proíbe, mas Ferrolho e Pressão têm 2–3 pulsos graves em 80 ms que podem embolar na cadência de 70 ms — ouvir na rajada. **Aprovado pelo jogador (18/12/2026): Ferrolho** para o disparo e o **Direto 06** para a recarga. O disparo a vazio `vazio_direto.wav` também foi aprovado. Não integrados.
- **Anterior:** o disparo atual da Norte (`Lambda0_shot5`, Estalo masterizado) fica como referência fora das cinco.
- **Silenciador:** o modelo novo tem silenciador. Um disparo silenciado muda a leitura em partida (mais baixo que as outras armas). Decisão do jogador ao ouvir as propostas; o Estalo atual continua disponível.
- **Ritmo:** com a recarga de 1,32 s, o encaixe do WAV (fotograma 14) foi alinhado com a fase .71; a saída do WAV (fotograma 4) fica 0,22 s depois de o carregador sair na animação (fase .23). É a mesma relação que já existe hoje com a Norte antiga; a preview mostra as duas marcas.

## 5. Contactos e marcas

| Ação | Duração | Marcas (s) |
| --- | --- | --- |
| Disparo | — | tiro 0,000; impacto +0,055 (Ar sem impacto) |
| Rajada | 0,070 por tiro | 0 / 0,070 / 0,140 / 0,210 / 0,280 |
| Disparo a vazio | — | gatilho 0,020 |
| Recarga | 1,32 | carregador sai 0,304 (fase .23); reaparece 0,502 (.38); encaixa 0,937 (.71). WAV Direto 06 a começar em 0,354 s: marcas em 0,521 e 0,937 |

Contactos da preview: Ar, Personagem, Parede, Metal, Madeira, Vidro, Pedra, Desconhecido, Chapa, Janela (do veículo, distinta do Vidro do cenário), Pneu, Farol, e no manequim Cabeça, Corpo, Proteção. Parede, Metal, Madeira, Vidro (Estalo) e Cabeça, Corpo, Personagem (Polpa) usam os ficheiros aprovados; os outros reaproveitam um aprovado a outra velocidade e estão marcados como provisórios.

## 6. Preview

`.runtime/previews/shadyport-northwind-01/index.html` — base Estaleiro 07, só Chrome desktop. Rotação 360° de 48 vistas, perfil, topo, zoom e expansão; faixa com Northwind e a Norte antiga; Coleção com a tabela de comparação. Painel de ações: Disparo, Rajada, Disparo a vazio, Recarga (com o percurso real `NortePull`/`NorteReturnFrom`), propostas de som, contactos, combinado/só disparo/isolar impacto, tocar, repetir, sequência, 0,25×/0,5×/1×, linha de tempo com forma de onda e marcas, volume, silêncio, igualação a −20 LUFS, downloads (GLB, FBX, .blend, WAV, créditos). Ligações diretas: `#northwind/recarga/anterior/metal`.

Renders feitos no **Blender EEVEE**, não no Unreal: **provisória** até validar luz, materiais e mira no motor. Para reconstruir, ver «Reproduzir» no fim deste ficheiro.

## 7. Riscos e pendentes

1. **Som aprovado (Ferrolho + Direto 06):** falta confirmar a licença comercial do plano ElevenLabs e, ao integrar, ouvir a rajada a 70 ms no jogo (o Ferrolho tem pulsos graves que podem embolar) e verificar a correspondência amostra a amostra dos WAV.
2. **Mira 2,4 cm mais baixa e 2,8 cm mais atrás** em relação à mão. Se a mira em primeira pessoa usar um afinamento fixo por modelo (não encontrei onde), a linha de mira tem de ser corrigida no motor.
3. **Mindinho direito** junto ao topo do carregador (§3).
4. **Comprimento 76 cm** (12 cm mais longa que a Norte): confirma em primeira pessoa que o silenciador não atravessa paredes próximas e que a coronha não entra no ombro em terceira pessoa (Lean e Slim).
5. **Textura MetalRough** fora do FBX: ligar à mão. Material atual com uma só textura 2K para a arma inteira.
6. **Carregador:** só o carregador é peça móvel. A manivela de armar não foi separada (o Tripo funde-a no corpo e a animação da Norte não a usa).
7. **Faltou o Unreal** em todo o trabalho (proibido nesta tarefa): importação, colisão simples, LODs, materiais à luz da Baía e registo no Menu de Administrador (`K`) ficam para a integração. O `Asset` continua `Norte`, por isso o Menu de Administrador já a mostra no mesmo sítio.

## Reproduzir

1. Tripo: as tarefas acima (idempotency keys `shadyport-northwind-i2m-hd35-v1`, `shadyport-northwind-lowpoly-p2-16k-v1`).
2. Descomprimir o meshopt: `npx -y @gltf-transform/cli@4 copy Northwind_Tripo_LowPoly16k.glb low.glb` (o importador glTF do Blender 4.5 não lê EXT_meshopt).
3. Blender 4.5.15 em linha de comando: rodar −90° em Z, escalar a 0,82 m, centrar; depois escalar ×0,927 (0,76 m), fundir duplicados, decimar para 17 000 com delimitação UV, cortar o carregador em z = −0,074·s, fechar buracos, rodar 180° e pôr o pivot em (0,0268, 0, −0,002)·s. Os scripts estão em `Scripts/` (`stage1.py`, `stage2.py`, `export.py`, `rough.py`, `render.py`, `audio_prep.py`, `section.py`). Têm caminhos absolutos deste PC e esperavam a pasta de trabalho `output/northwind-1218/` (já limpa): ajusta-os antes de os voltar a correr. O `audio_prep.py` precisa de `07-norte.wav` extraído do ZIP do Direto 06 em `output/northwind-1218/ref/`.
4. Renders: `blender -b --python Scripts/render.py -- Northwind.blend <saída> spin` e `... actions` (EEVEE, 1400×700, WebP com transparência).
