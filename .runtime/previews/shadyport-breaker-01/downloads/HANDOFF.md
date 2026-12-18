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
