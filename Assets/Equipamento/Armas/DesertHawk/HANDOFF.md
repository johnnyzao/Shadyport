# DesertHawk · HANDOFF (no jogo, aprovada a 20/12/2026)

- **Nome no jogo:** Desert Hawk. **Id interno:** `DesertHawk`, índice 8. Segunda pistola: partilha o slot 2, os clips e a reserva de balas com a PX9S.
- **Estado:** entregue. O jogador aprovou o som Cinema e, a 20/12/2026, o aspeto no jogo e os valores. Malha original HD do Tripo.

## Integração no jogo · malha original HD

Substitui as propostas de pega, anatomia e pendências escritas abaixo para o estudo.

**Recursos**

- `acabamento_DesertHawk_hd.py` parte do `DesertHawk_Tripo_Original.glb` e grava `HD/DesertHawk.blend` e `Unreal_HD/`. Não reduz a malha: 966 544 triângulos no corpo e 28 130 na base do carregador, com as duas faces do corte tapadas.
- A corrediça fica no corpo: em terceira pessoa nenhuma ação do jogo a move.
- `import_DesertHawk.py` importa três malhas com Nanite, o `M_DesertHawk`, as três texturas e os três sons para `/Game/Shadyport/Equipamento/Armas/DesertHawk/`.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Índice 8, rasto coral, Tag {7,-2.9,5}, ganho do disparo 1,35. `Estaleiro::IsPistol` substitui as comparações com o índice 1. |
| `ShadyportCharacter.h`, `ShadyportRig.cpp` | `SidearmDesign`, replicado: qual das duas pistolas está no slot 2. |
| `BodyGrip` | (3,3; 0; 2,35) cm. |
| `ShadyportBodyMesh.cpp` | `CloseGrip`: no porte e na recarga os dedos fecham como na mira. Só na DesertHawk. |
| `ShadyportFpsRules.h` | Tiro a tiro, 0,45 s, abertura 0,018, 7 balas. |
| `ShadyportRules.h` | 55 / 36 / 30 / 26, completo até 25 m e 50 % aos 60 m. |
| `ShadyportBlockShop.cpp` | Preço 850 (a PX9S custa 450). |
| `ShadyportAccessories.cpp` | {2.9, 0, -6.5, 7.1, .36, .5}. |
| `ShadyportKillIcons.h` | Silhueta gerada por `Tools/kill_icons.cjs`. |

**Validação, na cópia isolada 1**

- `DesertHawk_IMPORT PASS`, com o PCM igual aos WAV aprovados (±1 passo). `Tests/idiomas.py`: 0 problemas.
- `-ShadyportPoseMotionTest -PoseWeapon=8`: PASS nos dois ombros, corpos masculinos Lean e Slim.
- `Shadyport.TestDamageZones`: PASS, 194/194 na cópia, com as tabelas de dano anteriores. `DamageBalance.cpp`: PASS.
- `Tests/field_inventory.py --reload` e `--casings`: PASS nas nove armas. Cada pistola guarda as suas balas ao trocar.
- Rede, `Tests/carry_testzone.py net --pistol 8` (servidor e dois clientes, sem desenhar a cena): PASS. O dono e o observador mostram a `SM_DesertHawk` e fazem as mesmas trocas, com 28 ms de diferença máxima.

**Validação, na raiz (compilação de 20/12/2026)**

- `Shadyport.TestDamageZones`: PASS, 204/204, com as tabelas de dano novas.
- `Tests/field_inventory.py --casings` e `--shop`: PASS. `--reload` chega às nove armas, mas o teste completo para na R880: exige a recarga cartucho a cartucho, que ainda não está no código. Sem esse bloco passa.
- Com a máquina carregada, o `--reload` falha em armas variadas: o jogo de teste anda 2 a 5 vezes mais devagar e o teste espera tempos fixos.
- Vistas no jogo: a DesertHawk na mão, no slot 2 com o ícone, e na loja a 850 créditos.

Pele contra a malha HD, penetração máxima em cm nos dois corpos e ombros:

| Ação | Mão que segura | Mão de apoio |
| --- | --- | --- |
| Porte, corrida, sprint, mira e agachado | 1,13 | sem penetração |
| Recarga | 1,22 | 1,48 |

**Fora do limite de 1,2 cm**

- Na recarga, a mão de apoio na arma (1,48) e as duas mãos uma na outra (3,2). O gesto é o da PX9S.
- `Tests/pele.py`, um fotograma em cada seis e sem a malha da mala: cabeça com o tronco até 3,4 (na recarga), braço de apoio com o tronco 1,8 e pé no chão 2,3 numa viragem em sprint. São das poses partilhadas, não da malha da arma.

**Pose partilhada:** no porte ao alto a PX9S continua com os dedos abertos. A correção da DesertHawk serve-lhe, mas mexe numa arma já aprovada.

**Live Coding:** não serve para esta alteração. Uma arma nova aumenta tabelas fixas e é preciso reiniciar o jogo.

**Por verificar:** corpos femininos, acessórios um a um, miniatura na loja e entrada no menu `K` vistas no jogo, audição dentro do jogo, FPS e o pacote Windows.

---

# Estudo (18/12/2026)

## Ficheiros

| Ficheiro | O que é |
| --- | --- |
| `DesertHawk_Tripo_Original.glb` | Image-to-3D HD v3.1, PBR, 992 202 faces, tal como saiu do Tripo (meshopt) |
| `DesertHawk_Tripo_Retopo16k.glb` | Smart Low Poly P1.0 com bake e Smart UV, 14 645 faces (meshopt) |
| `DesertHawk.blend` | Editável: `DesertHawk` (vazio na origem) com `DesertHawk_Frame`, `DesertHawk_Slide`, `DesertHawk_Magazine` |
| `DesertHawk.glb` | Final, escala real, sem meshopt, texturas embebidas |
| `DesertHawk.fbx` | Final para o Unreal (`axis_forward=-Y`, `axis_up=Z`). Só leva uma textura embebida: usa `Textures/` |
| `Textures/T_DesertHawk_BaseColor.png`, `T_DesertHawk_Normal.png`, `T_DesertHawk_ORM.png` | 2K. ORM = R oclusão, G roughness, B metálico |
| `Audio/` | Tomadas ElevenLabs em WAV, originais MP3, propostas e `creditos.md` |

Tripo (conta Pro do jogador), 3 tarefas, cada uma com a sua chave de idempotência: `shadyport-anchor-i2m-v1-20261218` (modelo 01a2887e-c98d-7e57-8f00-bedc8e6b1819), `shadyport-anchor-slp-v1-16k` (modelo 01a28880-19d6-7317-9152-f5b4b834402b) e duas exportações. Nenhuma geração repetida.
Os GLB do Tripo usam `EXT_meshopt_compression`, que o Blender 4.5 não lê. Descodifiquei-os com `@gltf-transform/core` + `meshoptimizer`.

SHA-256: `DesertHawk.glb` b68f388a…4dc3 · `DesertHawk.fbx` ef5005b6…e5bf · `DesertHawk.blend` c40061b5…766.

## Geometria, escala e pivot

- **Faces:** armação 10 800, corrediça 3 636, carregador 674, num total de 15 110 (alvo para armas: 8k–20k). Os cortes foram tapados com polígonos triangulados.
- **Escala real:** 27,0 × 5,4 × 15,8 cm (C × L × A). É o comprimento de uma Desert Eagle .50 de 6″. O Tripo deu-lhe 5,4 cm de largura, mais grossa do que a real (cerca de 3,2 cm sem miras).
- **Orientação:** cano em +X, cima em +Z, largura em Y.
- **Pivot:** no punho, a meio da profundidade e 6,5 cm acima da base do carregador, no plano de simetria. Corresponde ao ponto de pega da PX9S (centro do punho a cerca de 35 % da altura).
- **Peças móveis:**
  - Corrediça: bloco traseiro de X 3,0 a 11,2 cm (desde a traseira) com Z > 11,0 cm. O pivot fica no centro da peça. Recua 3,2 cm no disparo.
  - Carregador: placa da base mais uma caixa interior em *blockout*, inclinada 15° como o punho, com pivot no centro da peça. Sai pelo eixo do punho (0,26; 0; 0,965). A caixa interior não tem UV própria e aparece escura. Fica escondida dentro do punho e só se vê durante a recarga.
- **Roughness:** o Tripo deixou zonas espelhadas a 0,14. Remapeei o aço para 0,30–0,52 (inox escovado) e a borracha para 0,62–0,87.
- **Escala no jogo (risco):** as armas do Estaleiro estão acima da escala real. A PX9S mede 44 cm com o silenciador e o punho dela tem 4,0 × 5,4 cm. O punho da DesertHawk à escala real tem 6,0 × 4,0 cm, por isso a mão da PX9S serve sem a aumentar. A DesertHawk fica mais curta do que a PX9S com silenciador. Se a direção de arte a quiser maior, proponho ×1,15 (31 cm). Mais do que isso deixa o punho grande demais para a mão.

## Pegas e offsets (para o integrador)

A pose de mãos vem do slot compacto: `Model = bCompact ? 1 : 0` em `ShadyportRig.cpp`. Uma pistola no slot compacto reaproveita os clips da PX9S, incluindo **o sacar sem alterações**.

**Atenção:** `Estaleiro::ModelGrip()` decide a pega compacta pelo **índice do design** (`Compact=Model==1`). Com a DesertHawk no índice 7, receberia a pega de espingarda. A condição tem de passar a abranger a DesertHawk, por exemplo `Model==1 || Model==7`, ou passar a ler o slot.

Entradas propostas (não estão escritas no código):

```cpp
// ShadyportEstaleiro.h · Estaleiro::Designs (índice 7)
{TEXT("DesertHawk"),TEXT("DesertHawk"),TEXT("Brushed steel and rubber"),TEXT("coral"),1.05f,.24f,18,{7.2,0,1.4},{-9,-2.9,3}},
// ShadyportViewHandling.h · Profiles: recuo mais forte e mais rolamento da corrediça do que a PX9S
{ .8f, 1.6f, 2.8f, 10.f,  9.f, 1.6f, 5.0f }, // Desert Hawk
// ShadyportReloadBake.cpp · Moving: carregador inteiro (centro ~(-7.0,0,-3.1) cm com origem no centro da caixa)
{-11.,-3.,-8.5,.5,9.}, // Desert Hawk carregador
// ShadyportFpsRules.h · Patterns (se ganhar entrada própria): tiro a tiro mais lento e com mais deriva do que a PX9S (.27/.010)
{ETrigger::Tap,.45,1,.018},
```

- `Centre {7.2,0,1.4}` é o centro da caixa da malha em relação ao ponto de pega, em cm. Vale se a malha for recentrada na caixa como as do Estaleiro. Se for importada com o pivot no punho, como está no GLB, `Centre` passa a `{0,0,0}`.
- `export_estaleiro.py` roda os GLB 180° em Z (as armas do Estaleiro têm o cano em −X no GLB). A DesertHawk já tem o cano em +X: não pode levar essa rotação, ou tem de ser invertida antes.
- Mesmo sendo slot novo, os `static_assert` de `Profiles` e `Moving` obrigam a acrescentar as linhas acima. `ShadyportFps::Patterns` também é indexado por design.
- Capacidade: o slot compacto dá 10 balas. Uma Desert Eagle .50 real leva 7. Fica à decisão de Design de jogo.
- Menu de Administrador (`K`): ao entrar em `Estaleiro::Designs`, aparece sozinho. Falta a tradução PT-PT («Desert Hawk», «Aço escovado e borracha») em `ShadyportPortuguese.inl` e correr `python Tests/idiomas.py`.

## Animação

- **Sacar:** o da PX9S, sem alterações.
- **Disparo:** o clip compacto atual com mais recuo. Na preview, a corrediça recua 3,2 cm em 1 fotograma e volta ao sítio em 5. A boca sobe 9° no 2.º fotograma e assenta ao 9.º a 24 fps. No jogo isto corresponde a `RecoilPitch` 5,0 (PX9S 3,2) e `SlideRoll` 9.
- **Recarga:** o gesto da PX9S com 1,06 s e contactos nos fotogramas 5 (o carregador sai do punho) e 16 (encaixa). É o tempo do Direto 06 `02-brasa.wav` e do `Compact.ReloadSeconds` 1,05. A preview segue esta marcação.
- **Anatomia:** ver a secção seguinte.

## Verificação anatómica (anatomia.js · tolerância 1,2 cm)

Usei o harness da VX9 (`output/DesertHawk-1218/anat/`, apagado no fim) sobre o SK_Ladrao com o corpo de rua, com a pega de pistola a duas mãos e três fases da recarga.

**Resultado: NÃO PASSA.** As poses-chave de teste são minhas, não os clips compactos reais.

| Pose | Limites articulares | Penetração na arma (>1,2 cm) | Colisões entre partes do corpo | Pulso: alvo vs obtido | Punho pedido (flexão/desvio, D · E) |
| --- | --- | --- | --- | --- | --- |
| mira | ok | nenhuma | mão E ↔ mão/antebraço D | D 68 mm · E 2 mm | 15/−36 · 95/95 |
| pronto | ok | nenhuma | mão E ↔ mão/antebraço D | D 81 mm · E 2 mm | −10/−43 · 81/79 |
| recarga_novo | ok | nenhuma | nenhuma | 0 · 0 | 18/−39 · 115/107 |
| recarga_entra | ok | nenhuma | mão D ↔ mão/antebraço E | D 41 mm · E 0 | 26/−40 · 121/115 |
| recarga_encaixe | ok | nenhuma | mão E ↔ mão D | D 7 mm · E 8 mm | 19/−41 · −19/49 |

- **Malha da arma:** passa. Nenhuma região da mão entra mais de 1,2 cm na armação, na corrediça ou no carregador. As palmas ficam entre −6 e +22 mm.
- **Limites articulares:** passam em todas as poses (o motor limita). Mas os desvios pedidos ao punho (−36° a −43° à direita e 49° a 115° à esquerda) ultrapassam os ±25°. Por isso o pulso direito fica a 4–8 cm do alvo e a orientação da mão de apoio está errada.
- **Mãos sobrepostas:** na pega a duas mãos, a mão esquerda entra na direita além do contacto de pele.
- **Conclusão:** a pega e os offsets da arma servem, mas as poses de apoio deste harness não. A validação a sério é correr o `anatomia.js` sobre os **clips compactos da PX9S** com a malha da DesertHawk no `HandGrip_R`, fotograma a fotograma, em Animação ou no Unreal, e só então integrar. Como a DesertHawk tem o punho mais fundo do que a PX9S (6,0 cm contra 4,0 cm), a mão de apoio dos clips atuais pode precisar de recuar cerca de 1 cm em Y.

## Som

- **Aprovado pelo jogador (18/12/2026): Cinema** no disparo e no vazio. A recarga continua a ser a Direto 06 `02-brasa.wav`. As cópias para integrar estão em `Audio/Aprovado/`, iguais byte a byte às da preview:
  - `DesertHawk_Disparo.wav` (Cinema v2, 0,95 s) · SHA-256 `a1c4d2aa…88f1b`
  - `DesertHawk_Vazio.wav` (Cinema v1) · SHA-256 `ea960c31…713df`
  - `DesertHawk_Recarga.wav` (Direto 06 · 02-brasa) · SHA-256 `aeadbe87…8a6ec`
  - Ao integrar, importa estes WAV e confirma-os amostra a amostra, como pede a identidade sonora.
- **Disparo (v2):** a v1 (estrondo grave, 80–88 % abaixo de 200 Hz) foi recusada pelo jogador por não soar a Deagle e ficou em `Audio/Anterior/`. A v2 tem quatro tomadas ElevenLabs, duas «Deagle» e duas «Magnum». Têm 4–20 % da energia abaixo de 200 Hz (PX9S 43 %) e 45–52 % entre 0,5 e 3 kHz: estalo, latido nos médios e corrediça. Caem 20 dB em 0,06–0,12 s.
- **Vazio:** duas tomadas, clique de cão com corpo curto de aço (0,48 s).
- **Recarga:** Direto 06 `02-brasa.wav` sem alterações, porque o gesto é o da PX9S.
- **Propostas:** Direto, Cinema, Desert Hawk, Cais e Trovão (detalhe em `Audio/creditos.md`). Fora das cinco ficam o Direto v1 («Anterior») e o disparo da PX9S como referências.
- **Créditos:** cerca de 67 créditos ElevenLabs (8 × 8,33: v1 e v2), sem gerações repetidas.
- **Audição:** o jogador ouviu as propostas e escolheu Cinema.

## Preview

`.runtime/previews/shadyport-deserthawk-01/index.html`, aberta por `file://` no Chrome de desktop.

- 360° por arrasto, Perfil, Topo, reprodução automática, zoom, expansão, Inspeção/Coleção e faixa DesertHawk/PX9S.
- Painel de ações: Disparo (F), Vazio (V), Recarga (R) e Sequência (S). Reproduzir/pausar com Espaço, Repetir (L), 1× ou 0,5×, Parar.
- Linha de tempo com forma de onda e marcas (impacto, fotogramas 5 e 16), clicável para saltar.
- Propostas 1–5, Anterior (v1) com 6 e PX9S com 0. Os 15 contactos do `AGENTS.md`, com Combinado, Só disparo e Só impacto. Volume, silêncio e igualação de volume (E).
- Downloads GLB, FBX, .blend, o WAV atual e os créditos. Ligações diretas do tipo `#DesertHawk/disparo/cinema/metal`.

Validei no Chrome: sem erros de consola, áudio ativo, a recarga percorre os 26 fotogramas em sincronia, marcas a 0,208 s e 0,667 s, a igualação aperta o RMS das propostas de 0,059–0,142 para 0,072–0,092, e o *hash* e o WAV acompanham a seleção. Não validei a audição.

## Riscos e pendências

1. **Pega compacta por índice** (`ModelGrip`): sem a alteração, a DesertHawk fica com a pega de espingarda.
2. **Escala:** real (27 cm) contra o exagero do Estaleiro. A decisão cabe à direção de arte.
3. **Largura de 5,4 cm** vinda do Tripo: um pouco grossa. Pode estreitar-se em Y no Blender se incomodar na primeira pessoa.
4. **Contactos provisórios:** Proteção, Pedra, Desconhecido, Chapa, Janela, Pneu e Farol são derivados por filtragem dos aprovados. Não há gravações próprias.
5. **Caixa interior do carregador** sem UV nem detalhe. A cutaway e a luz do Unreal ainda não foram verificadas.
6. **Anatomia:** o harness usa poses-chave próprias e não os clips compactos reais. A validação final tem de ser feita no Unreal, em primeira e terceira pessoa, nos corpos Lean e Slim.
7. **Mira da arma:** sem marcação de mira nem ponto de mira definido. A mira da PX9S terá de ser ajustada à alça e ao ponto da DesertHawk (alça a Z 15,8 cm, ponto na boca).
