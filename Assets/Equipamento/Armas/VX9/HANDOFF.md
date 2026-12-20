# VX9 · HANDOFF (integrada a 19/12/2026)

- **Nome no jogo:** VX9. **Id interno:** `VX9`, índice 7. SMG num slot novo, sem modelo anterior.
- **Estado:** no jogo com a malha original HD do Tripo e o som Ferrolho aprovado. Ver [Integração no jogo](#integração-no-jogo--malha-original-hd). Pega e valores de jogo aprovados pelo jogador a 19/12/2026.
- **Preview:** [`.runtime/previews/shadyport-vx9-01/index.html`](../../../../.runtime/previews/shadyport-vx9-01/index.html#VX9/disparo/direto/parede). Render do Blender, **provisório** até ser renderizado no Unreal.

## Integração no jogo · malha original HD

Feita a 19/12/2026 a pedido do jogador, com a receita da PX9S, da MK4A, da AWX e da KA47. Substitui as propostas de pega, anatomia e pendências escritas abaixo para o estudo.

**Recursos**

- `acabamento_VX9_hd.py` parte do `VX9_Tripo_Original.glb` e grava `HD/VX9.blend` e `Unreal_HD/`. Não reduz a malha: corpo com 900 776 triângulos e carregador com 63 390, ambos fechados, com 0 arestas abertas.
- O corte do carregador segue o plano inclinado do lábio do poço. As duas faces do corte estão tapadas no preto do polímero.
- A manivela e o silenciador ficam no corpo, porque nenhuma ação do jogo os move.
- `import_VX9.py` importa três malhas com Nanite, o `M_VX9`, as três texturas e os três sons para `/Game/Shadyport/Equipamento/Armas/VX9/`.

**Código**

| Ficheiro | Valor |
| --- | --- |
| `ShadyportEstaleiro.h` | Índice 7, `VX9`/`VX9`, acabamento «Gunmetal and black», rasto ciano, Tag {12,-3.2,6}, ganho do disparo 0,85. Campo novo `Reload` para uma arma trazer a sua própria recarga. |
| `BodyGrip` | (0,2; -1,1; 1,3) cm e 3,8° para alinhar o cano com a mira, como na KA47. O indicador fica no gatilho. |
| `ShadyportCadence.h`, `ShadyportFpsRules.h` | Automática, 60 ms (1000 tiros/min), abertura 0,038. |
| `ShadyportRules.h` | 19 / 13 / 11 / 9, com curva própria até aos 150 m. Ver [DanoPorZona](../../../../Docs/DanoPorZona.md). |
| `ShadyportBlockShop.cpp` | Preço 1 050 (a MX7 custa 950). |
| `ShadyportSupportGrip.cpp` | {35, 20, 10, 0, 11.65, 2.97, 2.87, 30}: a mão de apoio segura o guarda-mão à frente do batente. |
| `ShadyportReloadBake.cpp`, `ShadyportReloadView.cpp` | Carregador {8,16,-9,-1,9} e o movimento da MK4A. |
| `ShadyportAccessories.cpp` | {11, 11.5, -7.5, 10.9, .38, 4.3}. |
| `ShadyportKillIcons.h` | Silhueta gerada por `Tools/kill_icons.cjs`. |

**Validação, na cópia isolada 1**

- `VX9_IMPORT PASS`, com o PCM igual aos WAV aprovados (±1 passo). Compilação sem erros. `Tests/idiomas.py`: 0 problemas.
- `-ShadyportPoseMotionTest -PoseWeapon=7`: PASS, com 11 ações nos dois ombros. `-PoseWeapon=<índice>` é novo e testa só uma arma.
- `Shadyport.TestDamageZones`: PASS, 174/174. `DamageBalance.cpp` e `rules.cpp`: PASS.
- `Walkthrough ViewTest -Render` (MK4A, PX9S e AWX): PASS, sem regressão.
- Som da recarga: o encaixe cai aos 0,945 s e a animação aos 0,937 s.
- Pele contra a malha HD no corpo de rua, penetração máxima em cm:

| Ação | Mão que segura | Outras partes |
| --- | --- | --- |
| Mira, parada e a andar | 1,18 (ombro direito), 1,21 (esquerdo) | ombro na coronha 1,31 |
| Corrida e sprint | 1,13 e 1,29 | antebraço 1,35 |
| Porte | 1,51 e 1,57 | — |
| Recarga, ombro direito | 1,71 | braço 0,91 |

**Testes que falham por motivos anteriores à VX9**

- `DamageNet.ps1` (três processos) para no caso 0, com a MK4A. A mesma falha está num registo de 18/12 às 20:47.
- `Walkthrough ViewTest -Pair` passa na MK4A e na PX9S e para na R880, que já não troca pela tecla.
- `-ShadyportGestoTest` saca, troca e guarda as oito armas (máscara 255), mas dá um erro de altura em todas, porque ainda exige o porte baixo retirado a 18/12.

Por isso a VX9 **ainda não está confirmada em rede**.

**Live Coding:** uma arma nova aumenta tabelas fixas e o Live Coding mantém as antigas. A 19/12 isso fez cair uma sessão aberta (`ShadyportFieldGrid::IsPistol`). Para juntar armas é preciso reiniciar o jogo.

**Fora do limite de 1,2 cm:** porte, recarga, encosto da coronha e antebraço na corrida. A pose dos dedos é partilhada com as outras armas. O `Tests/amplitudes.py` dá os mesmos ângulos da MK4A, por isso os desvios que aponta já vinham das poses.

**Por verificar:** FPS, corpos Lean e Slim, acessórios um a um na VX9, audição dentro do jogo e o pacote Windows.

**Aprovado pelo jogador a 19/12/2026:** cadência, dano, preço, abertura, ganho do disparo e o aspeto no jogo.

## Ficheiros

| Ficheiro | O que é |
| --- | --- |
| `VX9_Tripo_Original.glb` | Saída do Tripo Image-to-3D HD v3.1: 962 546 faces, meshopt. Fica como arquivo |
| `VX9_Tripo_LowPoly.glb` | Smart Low Poly P-v4.0: 22 750 tri, PBR (cor e normal a 2k, RM a 1k) |
| `VX9.blend` | Editável, com as texturas embutidas |
| `SM_VX9.glb` / `SM_VX9.fbx` | Exportação final. O FBX sai com `axis_forward=-Y`, `axis_up=Z` (no UE: X = Blender X, Y = −Blender Y) |
| `Audio/` | Tomadas originais, propostas e `CREDITOS.md` (prompts, medições, processamento) |

Ids do Tripo (conta Pro do jogador):

| Passo | Tarefa | Modelo | Chave de idempotência |
| --- | --- | --- | --- |
| Image-to-3D | `01a2887d-969e-780b-be76-a0e653cc61d1` | `01a2887e-c243-7d1a-9b29-5b4dd0bf841b` | `shadyport-riptide-i2m-v1` |
| Low poly | — | `01a28880-c493-7e96-bd99-84c3a9dd9ded` | `shadyport-riptide-lowpoly-v1` |

O histórico do Tripo expira em 7 dias, mas os dois `.glb` já estão aqui.

## Malha, escala e pivot

- **Objetos:** `SM_VX9_Body` 18 256 tri, `SM_VX9_Mag` 228 tri, `SM_VX9_ChargingHandle` 714 tri. Total 19 198, dentro dos 8k–20k.
- O carregador e a manivela são filhos do corpo. O carregador está 0,3 mm abaixo do poço e a manivela 0,3 mm atrás, para o `ShadyportReloadBake` os separar por ilhas (soldadura por posição ×10 000).
- **Escala:** 0,84, com 84,0 cm de comprimento total. Caixa do corpo (cm, origem no pivot): X −24,5..59,5, Y ±4,5, Z −11,7..18,9.
- **Orientação:** cano em +X, topo em +Z, esquerda da arma em +Y (Blender).
- **Pivot:** no eixo do punho, logo abaixo do guarda-mato. É o mesmo sítio onde o encaixe da MX7 cai no punho dela.
- **Material:** `M_VX9`, com a RM corrigida: roughness média 0,64 e metallic 0,22, com máscara de metal pelo canal B.
- **Aspeto:** a textura do Tripo lê-se cinzenta no inferior, quando o conceito o tem preto. Ajustar na direção de arte, à luz da Baía.

Medidas úteis (cm, a partir do pivot):

- **Carregador:** caixa X 8,1..15,6, Z −11,7..1,3. Origem no topo, ao centro (11,83, 0, 1,27).
- **Manivela:** caixa X −1,0..1,5, Z 12,6..14,4. Origem na face da frente (1,47, 0, 13,51).
- **Punho de apoio:** X 24,5..27,5, com o fundo a Z 5,3. A guarda tem cerca de 5,6 cm de largura entre X 20 e 32, com o fundo a Z ≈ 7,9.
- **Punho:** inclinado cerca de 20° da vertical (a MX7 tem 10°), com 9,6 cm de comprimento.
- **Linha de mira:** ≈ 17,8 cm acima do pivot. Na MX7 o ponto vermelho fica a 16,8 cm acima do encaixe.

## Pegas e offsets propostos no estudo (substituídos pela integração)

Calculados contra `ShadyportEstaleiro.h`, `ShadyportViewHandling.h`, `ShadyportViewArms.cpp`, `ShadyportReloadView.cpp` e `ShadyportReloadBake.cpp`, sem editar nenhum.

```cpp
// Estaleiro::Designs, entrada nova (a ordem decide o índice; atualizar Count e os static_assert)
{TEXT("VX9"), TEXT("VX9"), TEXT("Gunmetal and black polymer"), TEXT("Cyan"),
 /*Motion*/ .78f, /*Recovery*/ .14f, /*Zoom*/ 20.f, /*Centre*/ {-0.3f, 0.f, -0.8f}, /*Tag*/ TEXT("RPT")}
```

- **Centre** {−0,3, 0, −0,8}: o socket fica 1,2 cm abaixo do guarda-mato, no eixo do punho, como na MX7 (Centre {5,0,1}). Valida-se com o `ModelGrip` (ponto = −Centre).
- **Trail:** `Cyan` e **Tag:** `RPT` são sugestões, a decidir. Os materiais existentes são `M_Light`, `M_Coral`, `M_Foam`, `M_Cyan`, `M_Ochre` e `M_Mint`; não confirmei que cores as outras armas novas escolheram.
- **Perfil de manuseamento** (`ShadyportViewHandling` Profiles): partir do da MX7 {.8, 2.4, 2.9, 10, 9, 1.5, 3.0}, com o recuo vertical a 2,2 em vez de 2,9, por causa do silenciador e do 9 mm.
- **Cadência proposta:** 0,060 s, ou 1000 tiros/min (a MX7 faz 857).
- **FSupportGrip (mão de apoio no punho vertical):** {X 30, Yaw 20, Roll 10, Y 0, Z 11,2, A 2,8, B 3,3, Swing 30}. Hoje só a MK4A tem um.
- **Ilha móvel no ReloadBake** (`Moving[]`): {8, 16, −9, −1, 9}, com o carregador em cm do corpo.
- **Recarga:** reaproveitar o ramo da MX7 em `ShadyportReloadView` (fases .10/.23/.38/.47/.71). Valores propostos:
  - `CorrentePull` ≈ (0,8, ±2,5, −11,5) com inclinação −5°;
  - `ReturnFrom` ≈ (1,5, ±4..6, −16);
  - apoio da mão no carregador, `Grip` ≈ (0,3, −3,0, −3,5).
- **Risco:** esse ramo está codificado por índice (`Design==MX7`), por isso a VX9 precisa de um ramo próprio ou de uma tabela.
- **Saque:** o mesmo da MX7, sem alterações.
- **Pulso direito:** cerca de +10° de flexão em relação à MX7, para compensar o punho mais inclinado (20° contra 10°).

## Anatomia (verificador em browser, `anatomia.js` do estudo de knockdown)

- **Corpo de teste:** Rua_M com o rig do `motor.js`. Grelha SDF de 3 mm por malha.
- **Tolerância:** 1,2 cm.
- **Medição:** penetração na arma por região da mão, limites articulares, autocolisões e pulso pedido.

| Pose | Limites | Autocolisões | Penetração na arma | Notas |
| --- | --- | --- | --- | --- |
| Mira | ok | nenhuma | nenhuma | Pulso direito: flexão −63°, desvio 7°. **A mão direita não fecha:** a palma fica a 26 mm do punho, só os dedos tocam |
| Pronto | ok | braço esquerdo no tronco | polegar esquerdo −13,2 mm | Passa a tolerância por 1,2 mm |
| Recarga (agarra, solta, novo, encaixe) | rotação do ombro esquerdo a 77–91° em duas chaves | braço esquerdo com a bacia e o tronco | polegar esquerdo −18 mm | Pulso esquerdo pedido a 70°/50°, fora do desvio de ±25 |

**Conclusão:** a pega **não está validada**. A posição do socket e da mão de apoio é coerente, mas falta à Animação, no Clay Graph ou no Unreal:

- fechar a mão direita sobre o punho de 20°: palma em contacto e polegar à volta;
- refazer as chaves da mão esquerda na recarga dentro dos limites;
- validar nos corpos Lean/Slim.

Os números vêm de um verificador próprio (cópia temporária em `output/`, já apagada), não do Unreal. O relatório completo está em `Anatomia/anatomia_VX9.json`. Não guardei as capturas, porque mostram o corpo licenciado Rua_M.

## Marcas de contacto e som

**Recarga:** o Direto 06 `07-MX7.wav` (0,95 s) tem as marcas nos fotogramas **4** (solta, 167 ms) e **14** (encaixe, 583 ms), a 24 fps. Na recarga de 1,32 s da MX7 alinha-se pelo encaixe: o WAV começa a 0,354 s, para o fotograma 14 cair na fase .71.

**Disparo:**

- o ataque está no primeiro milissegundo da tomada e coincide com o fotograma 0 do recuo;
- o impacto chega 55 ms depois, como na MX7;
- disparo a vazio: `Audio/VX9_Vazio.wav`, com o clique aos 23 ms.

**Aprovado pelo jogador a 18/12/2026: Ferrolho em tudo.**

- Disparo: `Audio/Propostas/VX9_Disparo_03_Ferrolho.wav`
- Disparo a vazio: `Audio/VX9_Vazio.wav`
- Recarga: `Audio/Propostas/VX9_Recarga_03_Carregador.wav`, a variação Ferrolho do Direto 06

Aviso: a identidade sonora manda usar o Direto 06 como referência principal da recarga. Esta é uma variação dele, escolhida pelo jogador.

Propostas na preview (detalhe em `Audio/CREDITOS.md`):

| Proposta | Disparo | Recarga |
| --- | --- | --- |
| Direto | tomada A cortada | Direto 06, byte a byte (SHA-256 confere) |
| Cinema | grave e reflexões curtas | Cinema da seleção de recargas |
| Ferrolho | tomada B, com clack do ferrolho | Direto 06 com o encaixe mais grave |
| Abafado | passa-baixo a 2,6 kHz, 200 ms | Direto 06 seco |
| Cobalto | corpo da A e ataque da B | Direto 06 com eco de doca |
| MX7 ✓ (referência) | Ferrolho aprovado da MX7 | Direto 06 |

Gastaram-se 32 créditos do ElevenLabs em 4 tomadas, 2 por gesto, sem repetir gerações. Não se geraram recargas novas, porque o gesto é o da MX7. Só se justificam se a recarga a vazio passar a puxar a manivela.

## Riscos e pendências do estudo

1. A malha do Tripo tem superfícies onduladas na guarda e no superior. Lê bem a distância de jogo, mas em primeira pessoa pode pedir um normal map mais limpo ou retopologia manual da guarda.
2. **Mãos:** ver a secção Anatomia.
3. O ramo de recarga da MX7 é codificado por índice. Integrar a VX9 obriga a mexer em `ShadyportReloadView.cpp`, `ShadyportReloadBake.cpp`, `ShadyportViewHandling.h` (static_assert) e no Menu de Administrador (`K`, automático via `Estaleiro::Designs`). Falta também o texto `VX9` em inglês, a tradução em `ShadyportPortuguese.inl` e correr `Tests/idiomas.py`.
4. A mira fica cerca de 1 cm mais alta do que na MX7, o que pede um ajuste da câmara de mira em primeira pessoa. Validar com o ensaio de perspetiva da Baía.
5. O disparo Ferrolho e o Cobalto da VX9 estão espectralmente perto do Ferrolho aprovado da MX7. Para distinguir as duas SMG, Direto e Abafado são as escolhas mais seguras.
6. Licença: confirmar o uso comercial do plano do ElevenLabs antes de integrar.
7. A preview é **provisória**: não há render do Unreal. Falta importar o FBX, aplicar colisão simples e LODs, ver o material à luz da Baía e renderizar no motor (UE 5.9).
