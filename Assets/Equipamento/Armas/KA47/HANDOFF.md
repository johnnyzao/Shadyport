# KA47 · handoff para integração (18/12/2026)

A nova **KA47** (rifle automático de madeira e aço, conceito `output/concepts/icon_ak47.jpg`) substitui o modelo da arma com o id interno **`KA47`**. O id e o slot mantêm-se.
**Estado: integrada na `main` (commit 78c5349, 18/12/2026) e aprovada pelo jogador a 19/12/2026.** A 19/12/2026 o jogador pediu menos cadência: passou de 600 para **400 tiros por minuto** (`DunaInterval=.150`), com o mesmo dano. A menos de 100 m dá cerca de 233 de dano por segundo, contra 240 da MK4A.

**Medição das mãos a 19/12/2026** (malha visível, captura `carry-catalog-control` de 18/12, cinco poses em cada ombro, 7 fotogramas por caso, um vértice em cada três; tolerância de 1,2 cm):
- Pega corrigida a 19/12 em `Estaleiro::BodyGrip` (deslocamento `1.4, -1.5, 4.1` e 3,8° de guinada) e mão de apoio ligada em `ShadyportBodyMesh.cpp`, com `B 3.1` na tabela de `ShadyportSupportGrip.cpp`. O jogador aprovou os dois ombros a 19/12.
- Medido na TestZone depois da correção, numa cópia isolada da `main` (limite 1,2 cm): a apontar no ombro direito, a mão de apoio fecha no guarda-mão e entra 1,0 cm no máximo. Fora da recarga e do sacar, a mão da arma entra 1,1 a 1,4 cm (antes 2,4 a 2,6). Parado, o antebraço entra 0,1 cm (antes 2,4).
- Antebraço na coronha corrigido a 19/12 em `ShadyportBodyMesh.cpp`: no porte ao alto, o cotovelo abre mais e o cano inclina mais 10° para a frente (`ApplyUp`). Ao guardar e sacar, o pulso afasta a coronha (`ClearStock`). Medido na TestZone nos dois ombros (limite 1,2 cm): nenhum fotograma acima com a arma ao alto, parado, a correr, em sprint e agachado, nem na recarga completa. Restam 2 a 4 fotogramas por caso, até 2,7 cm, ao guardar e sacar em sprint e, no ombro esquerdo, também a correr. A mão de apoio já fecha nos dois ombros.
- Recarga completa medida a 19/12: o antebraço não entra, a mão da arma entra até 2,0 cm e o braço até 2,2 cm. Por testar: dois clientes em rede e FPS.

> **A regra de tiro muda:** a KA47 é hoje de rajada (`FpsRules {Burst, 0.58 s, 1, 0.015}`, `BurstInterval 0.103 s`). A KA47 passa a **automática a 600 rpm (0,1 s)**. **Aprovada pelo jogador a 18/12/2026.** Proposta: `Repeat` a 0,1 s, como a MK4A em `Repeat` a 0,146 s. O carregador de 24 balas e a recarga de 1,32 s ficam como estão.

## Ficheiros

| Ficheiro | O quê |
| --- | --- |
| `KA47.fbx` | Para importar no Unreal. `axis_forward='-Y'`, `axis_up='Z'`, FBX_SCALE_ALL, texturas relativas, como em `Tools/export_estaleiro.py` |
| `KA47.glb` | Mesmo conteúdo, com texturas JPEG q90 (1,5 MB) |
| `KA47.blend` | Editável. Usa `Textures/` por caminho relativo. A cópia da preview (`downloads/KA47.blend`) tem as texturas embutidas |
| `Textures/T_KA47_{BaseColor,Normal,Roughness,Metallic}.png` | PBR 2048². Madeira com veio, metálico 0 e roughness 0,48–0,70. Aço com roughness 0,30–0,58 e metálico ≥ 0,85 onde já era metal |
| `medidas.json` | Todas as medidas abaixo, geradas pelo script |
| `Blender/acabamento_KA47.py`, `Blender/texturas_KA47.py` | Reproduzem o acabamento a partir do FBX do Tripo (o uso está no cabeçalho de cada script) |
| `Tripo/` | Originais do Tripo: `KA47_Tripo_Original.glb` (HD v3.1), `KA47_Tripo_LowPoly.glb` (Smart Low Poly P-v3.0) e os FBX zip equivalentes. Os GLB usam EXT_meshopt_compression, que o Blender 4.5 não lê, por isso o acabamento parte do FBX |
| `Audio/` | `KA47_Disparo.wav`, `KA47_Vazio.wav`, os originais, `CREDITOS.md` com os prompts e `processar_audio_KA47.py` |

Ids do Tripo: tarefa de imagem para modelo `01a2887e-6331-7ce4-9306-f58f8a50e06b` (modelo `01a2887f-fca5-7bed-ad88-643d6d34ba78`); low poly `01a28880-a316-748f-bb20-01c8907520a7` (modelo `01a28881-a1c6-73cf-bec3-1d935122b671`). Chaves de idempotência: `shadyport-dune-i2m-v1`, `shadyport-dune-lowpoly-16k-tri-v1` e `shadyport-dune-export-*`.

## Malha, escala e pivot

- **Faces:** 14 710 no total (corpo `KA47_Body` 12 073, carregador `KA47_Mag` 2 535, alavanca `KA47_ChargingHandle` 102), dentro do alvo de 8k–20k.
- **Escala:** 0,8817 aplicada ao Tripo (vinha com 99,8 cm). Comprimento **88,0 cm**, altura 29,4 cm, largura 8,3 cm.
- **Eixos:** cano em +X, Z para cima. No Unreal, Y é a direita (no Blender, a direita é −Y).
- **Pivot no punho:** fica no eixo do punho, 1,45 cm abaixo da junção com a caixa. O punho inclina 20,3° para trás (a KA47 andava pelos 28°, medido nas capturas), com 3,98 cm de largura e 5,07 cm de profundidade.
- **Bbox (cm, a partir do pivot):** min (−27,11, −4,96, −16,61), max (60,89, 3,37, 12,84).
- Carregador e alavanca são filhos de `KA47_Body`, cada um com a sua origem (ver Peças móveis).

### Diferenças face à KA47 atual (`Assets/Armas/Estaleiro/Modelos/KA47.glb`)

| | KA47 atual | KA47 |
| --- | --- | --- |
| Arma | Carabina de rajada, carregador de tambor, silenciador e mira | Rifle automático de madeira e aço com carregador curvo, sem mira nem silenciador |
| Comprimento | 92,3 cm | 88,0 cm |
| Faces | 14 712 | 14 710 |
| Materiais | 9 materiais lisos sem textura | 1 material PBR texturado (`M_KA47`) e o aço escuro (`M_KA47_SteelDark`) na tampa do poço e na alavanca |
| Origem | Centro da bbox e cano em −X no GLB | No punho, com o cano em +X |
| Peças | Peça móvel recortada no bake (`ReloadBake`) | Carregador e alavanca já separados na malha |

## Pegas e offsets (valores para `ShadyportEstaleiro.h` e `ShadyportViewArms.cpp`, já aplicados)

- **`Centre` (ModelGrip):** a KA47 usa `{18, 0, 4}` com origem no centro da bbox. Para a KA47:
  - com o pivot no punho deste FBX: **`Centre = {1, 0, 0}`**;
  - se a integração voltar a pôr a origem no centro da bbox: **`Centre = {17.89, 0.79, −1.88}`**.
  - O +1 cm em X vem do ensaio anatómico (ver abaixo). Com Centre a 0, a mão direita toca no carregador e o braço entra na caixa durante a recarga.
- **Rotações** `Grip (−16.28, 11.49, −12.48)` e `Rest (0, −4, 1)`: mantêm-se (as animações são reaproveitadas). A KA47 continua sem offset de BodyGrip.
- **`Profiles` (ViewHandling.h:19):** mantém-se `{0.1, 1.1, 4.2, 8, 12, 2.3, 4.4}`. O comprimento quase não muda (−4 cm) e o peso visual é parecido.
- **`FSupportGrip` (pega da mão de apoio, nova para esta arma):** o guarda-mão inferior vai de X 23,26 a 38,72 cm. Proposta em relação ao pivot: `{X 31.0, Yaw 20, Roll 10, Y 0, Z 5.52, A 3.01, B 1.98, Swing 30}`. Em relação ao centro da bbox fica X ≈ 14,1 e Z ≈ 7,4. Os ângulos e o swing são os da MK4A, ainda por validar. A KA47 atual não tem pega de apoio e a captura `design4` não põe a mão esquerda no guarda-mão fora da mira, por isso esta pega é opcional.
- **Pontos de referência (cm, a partir do pivot):** boca do cano (60,89, 0, 6,12); alça ≈ (23,87, 0, 11,57); ponto de mira ≈ (56,3, 0, 11,57), aproximados a partir das capturas. A altura da linha de mira, 11,57, serve para o perfil de mira em primeira pessoa.

## Peças móveis e animação

- **O sacar fica igual** e as animações da KA47 (`design4`) são reaproveitadas.
- **Carregador `KA47_Mag`:** origem em (18,53, 0, 2,33), no topo da frente, onde o carregador engata. Bbox (10,78, −2,14, −16,61) a (25,76, 2,34, 2,33).
  - Se o bake continuar a recortar uma ilha em vez de usar a peça separada, a ilha da KA47 `{−5, 5, −16, −2.9, 17}` passa a X −6,1 a 8,9 e Z −14,7 a 4,2 relativamente ao centro (MaxLength 26). O mais simples é usar a malha `KA47_Mag` diretamente.
  - Trajetória: reaproveita a da KA47 (a peça velha cai e a nova sobe 26 cm). O encaixe passa a basculante: a frente engata primeiro e o carregador roda de cerca de 13° para 0 nos últimos 4 cm, à volta da origem. Rodar no eixo lateral faz a traseira descer.
- **Alavanca `KA47_ChargingHandle`:** fica do lado direito (+Y no Unreal) à frente da janela de ejeção. Origem em (18,57, 2,09, 8,91), com curso de **−7,6 cm em X**: recua em 30 ms e volta em 30 ms a cada disparo. Na recarga não mexe, porque o Direto 06 só tem saída e encaixe.

### Marcas de contacto

| Ação | Contactos |
| --- | --- |
| Recarga (Direto 06, `06-KA47.wav`, 1,47 s) | **Fotograma 7** (0,292 s), saída do carregador; **fotograma 23** (0,958 s), encaixe; a 24 fps |
| Disparo | Som no fotograma do tiro, alavanca a −7,6 cm aos +30 ms, clarão de 35 ms |
| Automático | Um tiro a cada 0,1 s. Na preview, o recuo vertical acumula 2,2° ao longo de 10 tiros |
| Vazio | Clique no puxar do gatilho, sem recuo |

## Anatomia e colisões (verificador `anatomia.js` do knockdown, tolerância de 1,2 cm)

O ensaio corre no browser com o Ladrão, as poses `design4` e a pega `grips.json` capturadas no Unreal (Gesto 11), a cada 3 fotogramas. Compara a KA47 antiga com a nova na mesma pega e mede a pele das duas malhas visíveis.

- **Amplitudes:** nada passa dos limites no sacar, na posição baixa, na mira e na recarga. Na locomoção capturada (corrida, salto e sprint) há excessos que **já existiam** e não dependem da arma: extensão do ombro esquerdo até 76,4°, rotação do ombro esquerdo até 112,4° e rotação da coluna até −57,3°. Ficam como pendência da animação de locomoção.
- **Colisões do corpo consigo próprio:** nenhuma.
- **Arma contra pele, penetração máxima em cm, com Centre {1, 0, 0}:**

| Clip | KA47 antiga | KA47 | Onde |
| --- | --- | --- | --- |
| Sacar | mão D 2,07 · antebraço D 1,73 · braço D 2,13 | mão D 2,55 · antebraço D **2,91** | O antebraço entra na **coronha** (X −22, Z 2) entre os fotogramas 27 e 46. A coronha nova é mais alta |
| Mira | mão D 2,07 · mão E 1,53 | mão D 2,55 · antebraço D 1,64 · mão E 1,40 | |
| Recarga | mão D 2,07 · mão E 1,63 | mão D 2,55 · antebraço D 2,17 · mão E 2,51 | Mão E junto ao poço, do lado esquerdo (X 14,5, Y −4,5), no fotograma 39 |
| Baixa, corrida, salto, sprint | antebraço D 2,05–2,10 | antebraço D 2,77–2,90 | O antebraço pousa no topo da coronha (X −22 a −25, Z ≈ 0) |

  - A mão direita já passava os 1,2 cm na antiga: a palma fecha sobre o punho (é a forma do socket `HandGrip_R`). Na nova, o ponto mais fundo fica no topo do punho, junto à caixa (X 3,6, Z 4,9).
  - Afastar a arma para os lados (±1 cm em Y) piora tudo, por isso Y = 0 é o ótimo lateral. O ajuste de +1 cm em X elimina os contactos da mão com o carregador e do braço com a caixa.
  - **Fica por resolver:** o antebraço direito sobre a coronha em todas as poses fora da mira (cerca de +0,7 cm acima da antiga, +1,2 cm no sacar) e a mão esquerda no poço na recarga (+0,9 cm). O offset não resolve isto sem estragar a pega. Opções, por ordem:
    1. Baixar o topo da coronha cerca de 1 cm no Blender, com uma deformação local de X −14 a −27. Corrige o problema na origem e não mexe na pega.
    2. Rodar a arma cerca de 2° para baixo à volta do punho: a −22 cm desce 0,8 cm, mas a boca do cano sobe cerca de 2 cm e a mira tem de ser revista.
    3. Ajustar o IK do antebraço nas poses baixas e no sacar, e a trajetória da mão esquerda na recarga.
    Valida no Unreal com o verificador.
  - O socket `HandGrip_R` vive no asset do esqueleto e não pôde ser lido offline. O ensaio usa o transform capturado no `grips.json`.

## Som (aprovado)

- **Disparo:** `Audio/KA47_Disparo.wav`, com a **tomada A processada com Fundição** (banda de 380–950 Hz saturada, cauda de 0,32 s). 0,32 s, pico −3,9 dBFS, RMS de 80 ms −12,8 dBFS.
- **Vazio:** `Audio/KA47_Vazio.wav`, também com **Fundição**. 0,16 s, pico −6 dBFS.
- **Recarga:** mantém o **Direto 06** `06-KA47.wav`. O SHA-256 coincide com `Docs/Identidade/SomArmas/Direto-06.sha256`; confirma de novo amostra a amostra ao importar.
- Os masters são idênticos, byte a byte, aos ficheiros da preview que o jogador aprovou. Prompts, créditos e hashes estão em `Audio/CREDITOS.md`. As outras tomadas e propostas ficam só como arquivo.

## Preview

`.runtime/previews/shadyport-ka47-01/index.html`, com a base do Estaleiro 07, só para Chrome de desktop. Tem rotação de 360°, perfil e topo, zoom e ecrã inteiro, e os objetos KA47, KA47 · peças e KA47 anterior. Tem as ações Disparo, Automático, Vazio e Recarga, com animação do recuo, da alavanca, do carregador e do clarão. Inclui as 5 propostas e a anterior, as 3 tomadas, 15 contactos (os derivados estão marcados), isolamento do impacto, forma de onda com marcas, ciclo, sequência, velocidade, volume, silêncio e igualação de volume. Ligações diretas: `#KA47`, `#KA47-pecas`, `#KA47-anterior`, `#KA47/rajada`, `#KA47/recarga`.

## Riscos e pendências

1. **A alavanca de armar é um blockout** (haste, botão e base, em aço liso). Não existia no Tripo nem no conceito, que mostra o lado esquerdo. Precisa de modelação ou de uma segunda passagem no Tripo.
2. A tampa do poço do carregador tem um resto ligeiro de textura de madeira por baixo da caixa, que só se vê durante a recarga.
3. O antebraço entra na coronha no sacar e a mão esquerda no poço na recarga (ver Anatomia).
4. ~~A mudança de rajada para automático~~: aprovada a 18/12/2026.
5. Preview provisória: falta o render no Unreal, com a luz da Baía, os LOD e a colisão simples.
6. O socket `HandGrip_R` e a pega final não foram verificados no motor.
7. Os GLB originais do Tripo estão em meshopt; para os abrir no Blender, usa os FBX zip.
8. Na integração, regista a arma no **Menu de Administrador (`K`)** (o slot da KA47 já está no `Estaleiro::Designs`) e confirma que o nome «KA47» tem tradução em `ShadyportPortuguese.inl`.
