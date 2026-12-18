# Shadyport · Ficha 01 · Cinemática da primeira entrada

Abre o `index.html` no Chrome de desktop, com duplo clique ou servido por HTTP. Os sons (`audio/sons.js`) e os cantos do nome (`planos/quads.js`) vão embutidos em JS para funcionarem também a partir de `file://`. O primeiro clique em reproduzir liga o som, por regra do browser. É um estudo: o jogo ainda não tem esta cinemática.

## O que é

Na primeira vez que um perfil entra no Shadyport, o jogador é fichado na sala de cadastro da esquadra da Baía. O boneco é o **Inmate** feito no Humanoit, com o mesmo corpo, rosto, cabelo rapado, cicatriz e tatuagens do catálogo do jogo, vestido com o outfit `covered-prisoner` (t-shirt e cargo laranja, ténis). O corpo e a cara vêm do rig de animação do Humanoit (1185 ossos, texturas de pele de 8K, 51 expressões ARKit). A animação do corpo (tronco, respiração, ombros, braços, mãos, dedos e cabeça) foi feita no **Clay Graph**, num Control Rig montado sobre o esqueleto do Inmate. A roupa (t-shirt, cargo, ténis) vem do export de 4K e foi religada a esse rig pelas matrizes de ligação do glTF, com um erro de 0,5 mm. É o visual por defeito, e o jogador muda-o depois no Vestuário da base. O nome escreve-se na placa com a regra das nametags (3 a 10 letras, números, `_` ou `-`). O mesmo nome atravessa a cena: entra letra a letra na placa, fica no flash do cadastro e cai como carimbo da nametag no corte para a base. Nas entradas seguintes a cinemática não volta a aparecer.

## Planos (24 fps, 1280 × 720, Cycles)

| # | Plano | Duração | O que acontece |
| --- | --- | --- | --- |
| 01 | Chegada | 4,5 s | Os tubos acendem a piscar. Ele espera curvado e de cabeça baixa, com a placa à cintura. Endireita-se, levanta a cabeça e ergue a placa até ao peito, que passa um pouco do sítio e assenta |
| 02 | Rosto | 3,0 s | Arco em grande plano, f/1,6. Ergue o queixo para a lente e pestaneja |
| 03 | Visual | 4,0 s | Corre de seguida, sem pausa nem painel por cima. Respira (peito e ombros), passa o peso de um pé para o outro e a placa acompanha as mãos com atraso |
| 04 | Nome | 3,0 s | A câmara assenta na placa e o nome entra letra a letra (jogável) |
| 05 | Frente | 2,0 s | O foco passa do refletor do flash para ele. O flash carrega e dispara: pestaneja, encolhe os ombros, recua o peito e a cabeça e a placa dá um esticão |
| 06 | Perfil | 2,5 s | Vira o corpo 90° para a esquerda, a cabeça e o peito primeiro, e a placa fica para trás e assenta. Segundo flash |
| 07 | Saída | 3,5 s | As luzes apagam-se uma a uma, a porta de grades abre e a luz dura do corredor deixa-lhe meia cara na sombra. Olhar duro e meio sorriso |
| 08 | Base | — | Carimbo do nome, corte para a base privada |

As letras da placa são desenhadas no browser e deformadas, fotograma a fotograma, pelos cantos que a câmara do Blender exporta (`planos/quads.json`).

## Controlos

Espaço reproduz ou pausa, R repete, Esc salta até ao nome, o único passo obrigatório, Enter confirma, M liga ou desliga o som e F expande. **Jogador** só espera pelo nome. **Automático** repete a demonstração com `Barqueiro`. **Primeira entrada / Entrada seguinte** simula a regra de uma só vez e guarda a ficha no `localStorage` do browser.

## Som

Música e efeitos gerados no ElevenLabs (plano gratuito, 17 de dezembro de 2026). A música tem quatro takes de 30 s, escolhidas nos botões **Música 1 a 4**, que ficam em ciclo por baixo da cena e baixam no carimbo final. Cada efeito começa de forma a que o seu pico caia no instante da ação: o flash nos dois disparos, a letra em cada tecla, o interruptor nas duas luzes, o carimbo na pancada do nome. Os créditos e a lista de ficheiros estão em `audio/CREDITOS.txt` e no download **Som ElevenLabs (.zip)**. O plano gratuito só permite uso não comercial com atribuição.

## Refazer a cena

`cena/Ficha-Cena.zip` tem os scripts, as texturas geradas e a animação do Clay. O boneco vem de dois exports do Humanoit com o Inmate e o outfit `covered-prisoner`: **Rig de animação (GLB)**, com influências *All weights · DCC* e texturas de 4K (`InmateAnim.glb`), e **Rigged model (GLB)** a 4K (`Inmate4k.glb`). O importador do Blender 4.5 não lê os atributos personalizados `_...` do Humanoit, que `fix_glb.py` retira. Com o Blender 4.5 e o Clay Graph 0.9.5:

    python fix_glb.py InmateAnim.glb InmateAnim_fix.glb
    python fix_glb.py Inmate4k.glb Inmate4k_fix.glb
    python prep.py
    blender -b --python char.py                       # character.blend: rig animado + roupa religada
    blender -b cena/character.blend --python clay/export_core.py   # inmate_core.glb: 64 ossos para o Clay

No Clay Graph: importa `inmate_core.glb`, caracteriza o esqueleto (`unreal.manny_metahuman`) e gera o Control Rig. Depois:

    python clay/gen_anim.py                           # keys.tsv (chaves dos controlos) e placa.json
    # Clay: corre Scripts/Scripting/LoadFichaKeys.cs, depois animation.bakeToSkelAnimation (1–540)
    # e rigging.exportRetargetedAnimations (animationOnly, glb) para clay/bake/Ficha_Corpo.glb
    blender -b --python build.py -- <pasta>           # ficha.blend e planos.json
    blender -b <pasta>/ficha.blend --python check.py  # amplitudes e mãos na placa (CHECK_OK)
    blender -b <pasta>/ficha.blend --python quads.py
    blender -b <pasta>/ficha.blend --python render.py -- <frames>
    blender -b --python encode.py -- <frames> <pasta>/planos <pasta>/planos.json

O `render.py` grava PNG e retoma onde parou. Corre no CPU porque a GPU estava ocupada pelas sessões do Unreal. Os GLB do Humanoit, o `inmate_core.glb`, a cena `.usda` do Clay e os `.blend` têm a malha licenciada embutida (pacote de personagens da Epic, aceite no Humanoit a 17 de dezembro de 2026). Não os publiques nem os ponhas no repositório. O `Ficha_Corpo.glb` do pacote só tem as curvas dos ossos, sem malha.

## Animação no Clay Graph

O `gen_anim.py` escreve as chaves dos controlos do Control Rig, fotograma a fotograma para as mãos e de 2 em 2 para o resto:

- **Placa.** Tem trajetória própria: à cintura e inclinada na chegada, erguida até ao peito com um pequeno excesso, e mais baixa e solta na saída. Por cima disso, a respiração empurra-a, a passagem do peso arrasta-a com atraso e rola-a, o flash dá-lhe um esticão e a viragem deixa-a para trás. As mãos seguem-na, e não o contrário.
- **Pega.** Cada mão agarra a aresta lateral no terço de baixo. A palma encosta à aresta, os quatro dedos dobram em cascata sobre a face da frente e o polegar fica escondido atrás. Os ângulos dos dedos e do polegar foram procurados na malha deformada do corpo: as pontas pousam a cerca de 1 mm da face sem a atravessar.
- **Corpo.** A coluna (5 controlos) abre-se ao inspirar e as clavículas sobem. A bacia passa o peso de lado com um pouco de rotação, e as clavículas avançam para segurar a placa. No flash, ombros, peito e cabeça recuam. Na viragem, o peito e a cabeça vão à frente.
- **IK.** Os braços estão em IK. Os cotovelos ficam junto ao corpo e os pés ficam presos ao chão pelo IK das pernas.

No Blender, `build.py` lê o `Ficha_Corpo.glb` e aplica a cada osso o delta de mundo do Clay sobre o repouso do rig de 1185 ossos. A torção do antebraço reparte-se por um terço e dois terços pelos ossos de torção. A viragem de 90° e as expressões ficam no Blender.

O `check.py` mede, de 2 em 2 fotogramas, os ângulos desde a pose de referência e os vértices das mãos dentro da placa. Resultado: cotovelo até 103°, punho até 71°, prono-supinação até 12°, pescoço até 17°, coluna até 8° e no máximo 2 vértices da mão na espessura da placa, dentro da tolerância de contacto (`CHECK_OK`). A placa nunca fica a menos de 3,3 cm do tronco.

## Limites

- Render em Cycles com 32 amostras e denoise OIDN. A cena não foi refeita no Unreal.
- A textura de pele do Humanoit é clara de mais para luz física: o shader baixa-lhe o valor para 0,66 e sobe a saturação para 1,25. Tem dispersão subcutânea, poros por ruído e verniz leve. A roupa tem relevo de tecido e sujidade procedurais.
- No perfil a placa roda com o corpo, por isso o nome desenhado no browser só aparece enquanto ela está virada para a câmara.
- A pega dos dedos foi procurada na pose do plano visual e é a mesma em toda a cena. A mão acompanha a placa em todos os fotogramas, por isso o contacto mantém-se. O `check.py` confirma-o.
- Os ossos corretivos do peito e do dorso ficam na pose de repouso. O peito deforma-se só pela pele dos ossos principais.
- Escolhi uma take de cada efeito sem a ouvir. As outras estão no fluxo ElevenLabs.
- Os textos da cena estão em inglês, a língua principal do jogo. A tradução pt-PT entra em `ShadyportPortuguese.inl` na implementação.

## Por validar no Unreal

- Montar a sala e os planos no motor com a personagem de rua real e o visual guardado.
- Guardar no perfil a marca de ficha feita, ao lado de `Saved/Rua.ini`, e ligar o fluxo Entrada Tambor → ficha → base.
- Enviar o nome pela regra existente (`?ShadyportName=`, `ChangeName`).
