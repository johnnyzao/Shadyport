# Breaker · entrega ao orquestrador (18/12/2026)

Substituto do modelo da **Vaga** (slot 0, id interno `Vaga`, nome Breaker). **Ainda não está integrado.** Não mexi em `Source/`, `Config/` nem `Content/`, não abri o Unreal e não fiz commits. Estado: **Em revisão**. O modelo e os sons dependem da aprovação do jogador.

## 1. Ficheiros finais (`Assets/Equipamento/Armas/Breaker/`)

| Ficheiro | O que é | Triângulos |
| --- | --- | ---: |
| `Breaker_Tripo_Original.glb` | Tripo HD v3.5 Image-to-3D, PBR, conforme saiu (EXT_meshopt) | 295 780 |
| `Breaker_Tripo_LowPoly15k.glb` | Tripo Smart Low Poly P2.0, alvo de 15k triângulos com bake de textura e normais (EXT_meshopt) | 17 995 |
| `Breaker.blend` | Editável: `SM_Breaker_Body` + `SM_Breaker_Mag`, pivot no punho | 18 103 + 162 |
| `SM_Breaker.glb` | As duas peças, com o mesmo pivot e texturas embebidas | 18 265 |
| `SM_Breaker_Body.glb` · `SM_Breaker_Mag.glb` | As peças em separado | 18 103 · 162 |
| `SM_Breaker.fbx` | Pronto para o Unreal: cano em +X, Z para cima, texturas embebidas (mesma transformação de `Tools/export_estaleiro.py`) | 18 265 |
| `acabamento_breaker.py` | Script do Blender que gera tudo o que está acima a partir do low poly descodificado | — |
| `render_preview.py` | Renders da preview (360°, recarga e disparo) | — |
| `Audio/` | Som (ver secção 5) | — |

- Tarefas Tripo: image_to_model `01a28878-f105-7846-8494-5aaa844ad092` (modelo `01a28879-a459-…`) e smart low poly `01a28879-c97f-7af1-9d9a-3cd59971e409` (modelo `01a2887a-6abf-…`). Conceito: `output/concepts/icon_m4_breaker.jpg`.
- Texturas (2K): base color, normal e `rm` (1K). No `rm`, G é o roughness (0,36–0,49) e B o metálico (média 0,76). R está a 1, sem uso. **O roughness não está excessivo e não foi alterado.**
- Os GLB do Tripo usam `EXT_meshopt_compression`, que o Blender 4.5 não lê. Para descodificar: `npx -y @gltf-transform/cli@4 copy in.glb out.glb`.
- **Não passes este modelo por `Tools/export_estaleiro.py`.** Esse script refaz as UVs em projeção de caixa e usa cores planas da paleta, o que apaga as texturas PBR. Importa o `SM_Breaker.fbx` (ou o GLB) diretamente como `/Game/Shadyport/Estaleiro/SM_Vaga`, para preservar o id. O material usa as três texturas: o G do `rm` no Roughness e o B no Metallic.

## 2. Escala, frente e pivot

- **Escala real de M4 com coronha aberta: 84,0 cm** do quebra-chamas ao talão (fator 0,8404 sobre o Tripo, que normaliza a 1 m). Caixa no Unreal: X −25,3…58,7, Y ±3,63, Z −5,93…20,7 cm. A Vaga tem 95,3 × 7,1 × 32,4 cm.
- **Frente:** cano em +X no Unreal (no Blender/GLB em −X, a mesma convenção da `Vaga.glb`). O lado do seletor e do retém do ferrolho fica em −Y.
- **Pivot = ponto da palma no punho** (o equivalente ao `HandGrip_R` da Vaga): 31 % abaixo da saída do punho e 45 % da traseira para a frente, como na Vaga. A inclinação do punho é de ~18,6°, contra ~17,9° na Vaga, por isso as rotações de `ModelGrip()` ficam iguais.
- **Carregador:** peça própria (`SM_Breaker_Mag`), cortada na base do poço (Z = +2,2 cm), com tampa nas duas faces. No modelo combinado é uma ilha solta, por isso o particionador da recarga encontra-a. O ferrolho e a alavanca de armar não foram separados: o Tripo funde a malha numa única superfície, e a recarga da Vaga não tem gesto de ferrolho (marcas 6 e 20).
- O acabamento fechou 38 buracos de fronteira no corpo (o poço e aberturas do remesh). Nos renders não se vê nenhum artefacto, mas convém verificar o sombreamento no Unreal.

### Comparação com a Vaga (cm no Unreal, a partir da palma da mão direita, X para a frente, Z para cima)

| Ponto | Vaga | Breaker | Diferença |
| --- | --- | --- | --- |
| Boca do cano (X) | 65,6 | 58,7 | −6,9 |
| Talão (X) | −29,6 | −25,3 | +4,3 |
| Eixo do cano (Z) | 10,3 (TipZ 11) | 10,8 | +0,5 |
| Centro da ótica (X, Z) | 3,2 · 17,9 | 10,8 · 18,3 | +7,6 · **+0,4** |
| Topo da ótica (Z) | 20,2 | 20,7 | +0,5 |
| Carregador X / Z | 10,6…23,3 / −12,1…2,5 | 10,2…20,3 / −10,2…2,2 | 2,3 cm mais baixo, 2,7 cm mais curto |
| Espessura do punho (Y) | ±2,55 | ±1,7 | 1,7 cm mais fino no total |
| Frente do punho vertical (X) | 35,6 | 29,9 | −5,7 |
| Guarda-mão no apoio (Z / ½ largura / ½ altura) | 10,5 / 3,3 / 3,48 | 10,9 / 3,6 / 3,55 | quase igual |

Na primeira pessoa, a linha de mira depende só de `Centre` e do socket da mão: confirmei que a câmara não lê os bounds da malha. Com o pivot proposto, a lente fica 0,4 cm acima da da Vaga. Para alinhar a mira exatamente, baixa o pivot 0,4 cm no `acabamento_breaker.py` (`GRIP_UE.z = 10.6`).

## 3. Novos valores de pega e offsets (para o orquestrador escrever — não editei estes ficheiros)

Todos em cm, no espaço local da nova malha (pivot na palma). **Mudar o pivot obriga a mudar todos os offsets locais do slot 0.** O comentário de `ShadyportAccessories.cpp` («Display meshes have centred pivots») deixa de valer para este slot.

| Ficheiro · campo (slot 0) | Atual (Vaga) | Proposto (Breaker) |
| --- | --- | --- |
| `Gameplay/Equipment/ShadyportEstaleiro.h` · `Designs[0].Centre` | `{18,0,4}` | `{0,0,0}` |
| idem · `Designs[0].Tag` | `{-5,-3.3,6}` | `{13,-2.9,10}` |
| idem · `ModelGrip()` rotações | `Grip(-16.28,11.49,-12.48)`, `Rest(0,-4,1)` | sem alteração |
| idem · `BodyGrip()` desvio do Model 0 | `(0,-2.5,0)` | `(0,-1.65,0)` (o punho é 0,85 cm mais fino por lado) |
| `Visuals/Characters/ShadyportAccessories.cpp` · `Layout[0]` | `{-14,-1,-12,7,.40,4.7}` | `{10.8,15.2,-7.1,10.8,.40,4.7}` |
| idem · `DetailScale` (Model 0) | `.55,.53,.53` | sem alteração (rever no motor) |
| `Visuals/Characters/ShadyportReloadBake.cpp` · `Moving[0]` | `{-6.5,2.5,-18.,-1.7,14.}` | `{9.,21.5,-11.,1.,12.}` |
| `Visuals/Characters/ShadyportReloadView.cpp` · `Pins[0]` | `{-10,2.4,6}` | `{8,2.6,10}` |
| idem · `SupportOffset` `Grip` (Vaga) | `(-.8,-3.2,-4.5)` | `(-.6,-3.0,-4.0)` |
| `Visuals/Characters/ShadyportViewArms.cpp` · `Grips[0]` (X Yaw Roll Y Z A B Swing) | `{21,20,10,0,6.52,3.3,3.48,30}` | `{33.3,20,10,0,10.9,3.6,3.55,30}` |
| `Visuals/Characters/ShadyportViewHandling.h` · `Profiles[0]` | `{0,0,4,8,11,2,4}` | sem alteração (sensação de arma, não geometria) |
| `Designs[0]` Motion, Recovery, Zoom | `1, .17, 22` | sem alteração |

- O `Muzzle()` lê `Box.Max.X` sozinho (58,7) e o `TipZ` passa a 10,8.
- O apoio a X = 33,3 mantém a mesma relação da Vaga com o punho vertical: a palma fica 3,4 cm à frente da frente do punho.
- Para afinar no motor sem compilar, o `-SupportGrip="33.3 20 10 0 10.9 3.6 3.55 30"` já existe (fora de Shipping).
- `Moving[0]` só se aplica se o FBX for importado como **uma** malha combinada. Também podes usar o `SM_Breaker_Mag` diretamente como peça da recarga.

## 4. Anatomia e colisões (estimativa geométrica — falta a verificação no motor)

O `anatomia.js` e o `Tests/amplitudes.py` precisam das poses exportadas pelo Unreal (`-ShadyportPoseMotionTest -PoseSkin=…`). Não os corri, porque a tarefa não permite abrir o Unreal. O que medi na geometria:

- **Apoio mais perto:** a distância da palma direita à palma esquerda passa de 40,4 para 35,0 cm (−5,4 cm). O cotovelo esquerdo dobra mais, cerca de +8° a +12° (estimativa). Fica dentro dos 145° se o clip atual estiver abaixo de ~130°. Confirma com `-ArmsProbe` e `Tests/amplitudes.py`.
- **Palma esquerda (largura ~8,5 cm) entre X 29,05 e 37,55:** sobrepõe-se 0,85 cm à frente do punho vertical, como na Vaga (0,88 cm), dentro da tolerância de 1,2 cm. Fica a 2,4 cm do bloco de gases. O fundo do guarda-mão está a Z 7,36 (Vaga 3,04 + 4 = 7,0).
- **Mão direita:** com o `ModelGrip` igual, o punho mais fino deixa 0,85 cm de folga por lado entre a palma e a superfície na primeira pessoa. Os dedos podem não tocar no punho. Pode ser preciso mais flexão dos dedos (Animação). Na terceira pessoa, o `BodyGrip` proposto (−1,65) compensa essa folga.
- **Recarga:** o carregador é 2,3 cm mais baixo e 2,7 cm mais curto. O alvo da mão no carregador já está escalado (`SupportOffset`). A trajetória da peça é a do clip da Vaga (marcas 6 e 20). **O sacar fica igual, sem alterações.**

## 5. Som (`Audio/`, ver `Audio/CREDITOS.md`)

| Gesto | Proposta | Estado |
| --- | --- | --- |
| Recarga | **Direto 06 `01-vaga.wav`, sem alterações** (SHA-256 confere com `Direto-06.sha256`). O mecanismo e os contactos mantêm-se. | Reaproveitado (aprovado) |
| Disparo | **Aprovado a 18/12: `Breaker_Disparo_EL04.wav`** (ElevenLabs · Cheio, PCM 16 bits, mono, 48 kHz, 470 ms). Substitui o Estalo na Breaker. As outras tomadas (EL01–EL03) e o Cinema ficam como referência. | **Aprovado** |
| Disparo a vazio | `Breaker_Vazio_EL01.wav` (ElevenLabs SFX v3, 1 tomada, 50 créditos), PCM 16 bits, mono, 48 kHz, 0,301 s | **Aprovado a 18/12** |
| Troca de modo | — | Não gerado |

- O disparo foi gerado a 18/12, depois do aumento da subscrição. A troca de modo continua por gerar; o prompt está em `CREDITOS.md`.
- `preparar_audio.py` reconstrói os WAV e o banco da preview a partir dos arquivos aprovados.

## 6. Marcas de contacto (24 fps, 2 000 amostras por fotograma a 48 kHz)

| Ação | Marcas | Amostra |
| --- | --- | --- |
| Recarga (Direto 06) | 6 (carregador sai) · 20 (carregador encaixa) · duração 1,29 s | 12 000 · 40 000 |
| Disparo | 0 (tiro e clarão). Na preview, o impacto entra a +45 ms | 0 |
| Disparo a vazio | 0 (gatilho) | 0 |

Na preview, a peça desce entre as imagens 4 e 6 (solta), sai entre 6 e 12, o carregador novo sobe entre 14 e 20 e assenta em 20.

## 7. Preview

`.runtime/previews/shadyport-breaker-01/index.html` (base do Estaleiro 07, só Chrome desktop). Inclui:

- Inspeção e Coleção, 360° com arrasto, perfil, topo, rotação automática, zoom e expansão, e miniaturas da Breaker e da Vaga anterior.
- Painel de ações com Disparo, Vazio, Recarga e Sequência, reprodução e pausa, repetição, velocidade, linha de tempo e forma de onda com as marcas.
- Cinco propostas de som mais a Anterior, os 15 contactos (≈ marca os derivados, sem som aprovado), Combinado/Só a arma/Só o impacto, as tomadas A e B, volume, silêncio, igualação de volume e downloads com créditos.

Validei no Chrome a 1600×900: o layout, a navegação, o 360°, o perfil e o topo, o zoom, a Coleção e a sincronização da recarga (r20 a t = 0,852 s, ou seja 20/24 = 0,833 s, mais o arranque). A sequência agenda 8 fontes e a troca de proposta e a igualação funcionam. Não houve erros de consola. **É provisória:** as imagens são do Blender EEVEE, não do Unreal, e a recarga mostrada é uma reconstrução simples do movimento do carregador, não o clip real da Vaga.

## 8. Riscos e pendências

1. **Pivot novo:** todos os offsets locais do slot 0 mudam (tabela 3). Se algum código assumir um pivot centrado, verifica a galeria, a loja e o menu de Administrador (`K`).
2. **Arma mais curta (84 contra 95 cm):** a boca do cano fica 6,9 cm mais perto, o que muda o enquadramento na primeira pessoa e o ponto do tracer. Verifica o `ShadyportAimPoseTest`.
3. **Anatomia não verificada no motor** (secção 4): é preciso o `anatomia.js`/`amplitudes.py` a cada fotograma e a colisão de 1,2 cm nas mãos, nos dois corpos (Lean/Slim).
4. **Mão direita na primeira pessoa:** possível folga nos dedos com o punho mais fino.
5. **Disparo:** o jogador aprovou o EL04 (Cheio) a 18/12, e a recarga Direto 06 mantém-se. O WAV não tem igualação de volume (pico do original −5,4 dBFS): acertar o nível no jogo contra o Estalo das outras armas. **Troca de modo** sem tomada; só faz sentido se o jogo tiver seletor de modo.
6. **Malha Tripo:** o ferrolho e a alavanca de armar não estão separados e os 38 buracos foram tapados. Os LODs e a colisão simples ficam para a importação no Unreal.
7. **Licença:** modelo gerado na conta Tripo Pro do jogador (termos Tripo) e tomadas ElevenLabs na conta do jogador.
8. Os contactos derivados (Pedra, Desconhecido, Chapa, Janela, Pneu, Farol, Proteção) são processamentos provisórios no browser. Não há som aprovado para eles.

## 7. Integração no jogo · 18/12/2026

**Estado: integrada, por commitar.** O orquestrador junta os commits.

- **Assets** em `Content/Shadyport/Equipamento/Armas/Breaker/`, importados com o `import_breaker.py` a partir dos ficheiros que o `exportar_unreal.py` tira do `Breaker.blend` (pasta `Unreal/`):
  - Malhas: `SM_Breaker` (18 265 triângulos), `SM_Breaker_Fixed` e `SM_Breaker_Piece` (recarga, já separados, sem passar pelo bake).
  - Material e texturas: `M_Breaker`, com `T_Breaker_BaseColor`, `T_Breaker_Normal` (verde invertido, glTF → DirectX) e `T_Breaker_RM`. O roughness é remapeado para 0,55–0,85 e o metálico para 0–0,45, com os parâmetros `RoughnessMin/Max` e `MetallicMin/Max`, porque os valores do Tripo davam um aspeto de plástico envernizado.
  - Sons: `Estaleiro_Breaker_Disparo` (EL04) e `Estaleiro_Breaker_Vazio` (EL01), em PCM inline. O PCM confere com os WAV (±1 passo).
- **Código:**
  - `ShadyportEstaleiro.h`: o `FDesign` ganha `Mesh`, `Shot`, `ShotGain` e `Dry`, e a função `ReloadPath()`. Linha do slot 0 com os valores da secção 3.
  - `ShadyportAccessories.cpp`, `ShadyportViewArms.cpp`, `ShadyportReloadView.cpp` e `ShadyportReloadBake.cpp`: valores da secção 3.
  - `ShadyportRig.cpp`: qualquer arma com `Shot` usa essa tomada nas duas variações, a tocar a `ShotGain` (Breaker: 1,41, +3 dB, a pedido do jogador).
  - `ShadyportCharacter.cpp`: disparo a vazio local, um clique por toque no gatilho, com o carregador vazio, para as armas com `Dry`. Antes da recarga automática.
- **Validação:**
  - `Tools/Shadyport.ps1 Build` sem erros.
  - `Walkthrough ViewTest -Render`: PASS, mira centrada e arma na mão em terceira pessoa.
  - `PerspectiveTest`: PASS.
  - `HandlingTest`: a Breaker (model=1) passou em todos os estados, com desvio da mira 0. O teste falhou depois, na Salina (model=3, stage 1, seleção da arma), fora da Breaker.
- **Por verificar:**
  - Anatomia do cotovelo esquerdo com `-ShadyportPoseMotionTest` e `Tests/amplitudes.py` nos corpos Lean e Slim. O teste de poses tem alterações por commitar de outra sessão.
  - Recarga e disparo a vazio, só ouvidos e vistos no jogo pelo jogador.
  - O sacar, em ensaio dedicado. O código do sacar não mudou.

## 8. Ótica com mais detalhe · bake 4K e lentes · 18/12/2026

**Estado:** importado no Unreal, por commitar. Falta a aprovação do jogador na primeira pessoa.

- O jogador achou a ótica pobre em detalhe na primeira pessoa. A malha leve tinha 18k triângulos e uma textura de 2K, e as UV do Tripo estavam 54 % sobrepostas (ilhas simétricas empilhadas).
- O `bake_4k.py` resolve isto:
  - guarda as UV do Tripo em `UVTripo`;
  - reprojeta a primeira camada de UV num atlas sem sobreposição (0,6 %);
  - passa o modelo original do Tripo (296k triângulos) para texturas 4K: `Unreal/T_Breaker_4K_BaseColor.png` (sRGB), `_Normal.png` (OpenGL) e `_RM.png` (G = roughness, B = metálico).
  - Precisa do `Breaker_Tripo_Original.glb` descodificado com `npx -y @gltf-transform/cli@4 copy`.
- Lentes: o `exportar_unreal.py` junta à malha dois discos, na ocular (X 5,95 cm) e no objetivo (X 15,4 cm), com centro em Z 17,9 cm e raio de 1,52 cm, e o material `M_Breaker_Lens`. É um vidro opaco, escuro e esverdeado, com specular 1 e roughness 0,04.
- O `import_breaker.py` importa as texturas 4K e cria o `M_Breaker_Lens`. O `M_Breaker` mantém o remapeamento mate da secção 7.
- Resultado:
  - `SM_Breaker`: 18 325 triângulos.
  - `SM_Breaker_Fixed`: 18 163.
  - `SM_Breaker_Piece`: 162.
  - `BREAKER_IMPORT PASS`.
  - No HandlingTest, a Breaker passou em todos os estados. O teste continua a falhar na Salina (model=3, stage 1).
- Por verificar: o grande plano na primeira pessoa, no jogo, pelo jogador.

## 9. M4 HD original no jogo, com Nanite · 18/12/2026

**Estado:** no jogo, por commitar. É o que está ativo, substitui as secções 7 e 8 na arte, e fica à espera da comparação do jogador.

- O jogador recusou a retopologia: «não vamos fazer smart poly nisto, coloca dentro do jogo a original hd».
- Fonte: `Breaker_Tripo_Original.glb` (tarefa `01a28878-f105…`, modelo `01a28879-a459-7eda-a930-ad33c2f58996`).
  - Tem 295 780 triângulos e texturas de 2K (o normal em PNG).
  - Pelo MCP, o Tripo só exporta isto: um export novo com `texture_size` 4096 voltou a dar 2K e 296k triângulos, com o normal em JPEG, e foi apagado.
  - O viewer do Tripo mostra 1,97 milhões de faces, que só se obtêm pela exportação web, se existir.
- Passos:
  1. `acabamento_breaker.py` sobre o GLB descodificado → `HD/Breaker.blend`. Escala de 84 cm, pivot na palma e carregador separado. A malha não é reduzida.
  2. `exportar_unreal_hd.py` → `Unreal_HD/`: os três FBX e as texturas `T_Breaker_HD_*`, tal como vêm do Tripo.
  3. `import_breaker.py` → Nanite ligado nas três malhas e material com remapeamento neutro (roughness 0–1, metálico 0–1, valores do Tripo).
- Malhas: corpo com 274 648 triângulos, carregador com 22 464. A malha de recurso do Nanite tem cerca de 10k.
- Validação: `BREAKER_IMPORT PASS` e Walkthrough ViewTest -Render PASS. A arma está na mão e na posição certa. Os encaixes e a recarga continuam a servir, porque o pivot e o carregador são os mesmos.
- O `M_Breaker_Lens` e os ficheiros de `Unreal/` (versão leve com bake 4K) ficam como histórico e já não são usados.

## 10. M4 completa da exportação web do Tripo · 18/12/2026

**Estado:** versão final, aprovada pelo jogador a 18/12/2026. Substitui a secção 9 na arte.

- O jogador exportou na página do Tripo a M4 que quer seguir. É outra geração, sem ótica.
  - Fica guardada em `Breaker_Tripo_Full.glb`: 1 976 340 triângulos, texturas de 4K, sem meshopt.
- A exportação web vem com outra orientação: roda-se 90° em Z para a convenção do acabamento, alinhando por distância à HD anterior (desvio médio de cerca de 1 cm em 84 cm).
- O corte do carregador desta geração passa-se ao `acabamento_breaker.py`:
  `-- full_aligned.glb HD 13.35 -4.0 7.2` (Z do corte e X do carregador, em cm do Unreal antes do pivot).
- Malhas: corpo com 1 823 118 triângulos e carregador com 157 246, com Nanite. As texturas `T_Breaker_HD_*` são de 4K.
- Validação: `BREAKER_IMPORT PASS` e ViewTest -Render PASS, com a arma na mão em terceira pessoa.
- O alinhamento foi feito uma vez por script temporário. A fonte que vale é o `HD/Breaker.blend`: para refazer o Unreal basta o `exportar_unreal_hd.py` e o `import_breaker.py`.
- A primeira pessoa saiu do jogo a 18/12/2026, por isso já não há malha própria para a vista da câmara.
- Retirados por terem sido substituídos: `Unreal/` e `bake_4k.py`, do bake 4K, e `exportar_unreal.py`. O `M_Breaker_Lens` fica no Content mas já não é usado, porque esta geração não tem ótica.

## 11. Mão de apoio e medidas da M4 final · 18/12/2026

- Mão de apoio em terceira pessoa: `Source/Shadyport/Visuals/Characters/ShadyportSupportGrip.h/.cpp`, que entrou no commit `4c86ff1`. É chamada pelo `ShadyportBodyMesh`.
  - Com a arma levantada, a mão esquerda fecha à volta do guarda-mão: palma por baixo, dedos à volta do lado de lá e polegar ao longo do lado de cá.
  - Só a Breaker usa a mão de apoio. A sessão «Arma posicionamento em movimento» também a liga ao porte em baixo.
- Guarda-mão da M4 final (quad rail de X 26 a 40, Y ±3,7, Z 9,8 a 17,3): `{33.3,20,10,.09,13.52,3.7,3.76,30}`.
- Medidas acertadas à nova geometria:
  - amuleto `Tag` {13,-2.9,12.7};
  - acessórios Layout[0] {10.8,18,-7.1,13.4,.40,3.2} (encaixe de cima, carregador e ponta do cano);
  - recarga: ilha do carregador {12,24,-11,1,12} e pino {8,2.6,12.7}.
