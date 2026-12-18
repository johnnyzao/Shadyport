# Crag · verificação anatómica (18 dez 2026)

Este estudo foi feito no banco de browser e não foi validado no Unreal. As poses foram construídas por IK sobre o SK_Ladrao com a pele Rua_M. Não são clips do jogo.

## Método

- O banco está em `output/crag-1218/anat/`. Abre-se com `index.html` (servido por HTTP) e repete-se com `node run.mjs "index.html" relatorio.json`. Aceita os parâmetros `?so=cara` e `?so=recarga&roll=&gmz=&kno=&arc=`. Usa o verificador de referência `anatomia.js` (igual ao do `knock-anim-1217`), o motor IK, o `Crag.glb` sem alterações e a pele Rua_M.
- As colisões foram medidas na malha visível contra um campo de distância por peça (Crag_Body, Crag_Magazine e Crag_Bolt, grelha de 3 mm), com tolerância de pele de 1,2 cm. A amostragem cobriu a palma, cada dedo, os braços, o tronco e a cabeça.
- O punho pedido calcula-se antes do *clamp* do motor (flexão, desvio e prono-supinação a partir da pose de referência). O `anatomia.js` não mede o punho e o motor limita-o, por isso o verificador nunca acusa violações.
- A recarga reproduz as curvas do design 3 de `ShadyportReloadView.cpp`, com T de 0 a 1 em passos de 1/48. O ferrolho levanta 65° (0–45 % do Sweep) e recua 9 cm (45–100 %). Esta divisão do Sweep é uma suposição.
- As posições estão em cm no referencial do punho: X para a frente (cano), Y para a esquerda e Z para cima. A origem é o socket HandGrip_R.

## Resultados por pose

| Pose | Ângulos | Maior penetração | Estado |
| --- | --- | --- | --- |
| Mira | Pescoço 30/15/10, coluna 30/−10/0, cotovelo 87,7°. Punho D: flexão 33°, desvio −17°, pronação 81°. Sem limites ultrapassados | Mão esquerda, anelar −2,15 cm em (47,3, 0, 6,8) com X40 (médio −2,85 com X36). Coronha no tronco −1,3 cm em (−31,4, 2,1, 6,9) | Falha |
| Pronto | Cotovelo 71,7°. Punho D: flexão 53°, desvio −18°, pronação 80° | A mão esquerda não chega a X36/40/44: faltam 10,1/13,7/17,3 cm. Coronha no tronco −1,95 cm em (−30,7, 0,8, −4,4) | Falha |
| Anca | Cotovelo 104,8° | Coronha no tronco −3,45 cm em (−28,2, 0,2, 1,2) e braço D −2,37 cm. Faltam 3,9/7,5 cm à mão E em X36/40 | Falha |
| Recarga (curvas do jogo) | Cotovelo E até 110°. Punho E pedido: prono-supinação até −114° (limite ±95) em T 0–0,04 e 0,958–1, desvio até 58° (limite ±25) em T 0,08–0,79 | Ver falhas 4 a 7 | Falha |

- **Olho e luneta:** em mira, o olho fica no eixo (Z 15,7) com erro de 0,02 cm e uma distância à ocular de 6,6 cm. A cabeça fica a +1,55 cm da ocular, em (−5,1, 1,3, 19,6), sem a tocar.
- **Mão direita e gatilho:** com o contacto deslocado para (1,4, 0, −1,5) (+2 cm em X), o indicador chega ao gatilho a 0,1 cm com fecho quase total. O polegar entra −1,17 cm, a palma e o mindinho −0,57 cm e o indicador −0,45 cm, tudo dentro da tolerância. Com o contacto original (−0,6, 0, −1,5), o polegar entrava −1,77 cm, o mindinho −1,35 cm e o indicador ficava a 1,24 cm do gatilho.
- **Ferrolho:** a bola fica a 1,13 cm da arma (mínimo com o ferrolho levantado e sem recuo) e a 1,37 cm quando recua totalmente. A haste fica a 0,39 cm em (8, 2,9, 12,3). Não bate na ocular nem na coronha.
- **Colisões no próprio corpo:** nenhuma, em todas as poses e em todos os T.

## Falhas reproduzíveis e correções

1. **Cara sem apoio na coronha (mira).** Com o olho no eixo e o pescoço fletido 30°, a cara fica +3,46 cm acima da crista, em (−12,5, 3,9, 12). Com a cabeça direita, o queixo entrava −3,15 cm na coronha. A crista está a 6,35 cm abaixo do eixo (Z 9,35). **Correção:** acrescentar uma *cheek riser* de +3,0 a 3,5 cm (crista em Z ≈ 12,5) entre X −30 e −14. A alternativa é aceitar a cara sem apoio, mantendo o pescoço fletido 30°.
2. **Coronha no tronco (mira, pronto, anca e recarga).** Entra entre −1,3 e −3,45 cm. **Correção:** afastar o talão do peito ao longo de +Z do corpo, 0,5 cm em mira, 1 cm em pronto, 2 cm em recarga e 2,5 cm em anca, ou deslocá-lo 2,5 cm para fora da axila.
3. **Mão esquerda no guarda-mão.** Em mira, a mão chega a X36–40, mas os dedos entram −1,65 a −2,85 cm, e a X44 faltam 4,4 cm. Em pronto e anca não chega a X ≥ 36. O alcance máximo medido é X30 em mira, X18 em pronto e X22 em anca e recarga. **Correção:** usar X38–40 em mira com a mão em concha lateral e o fecho dos dedos limitado a ≤ 0,5, ou baixar a pega 1 cm em Z. Em pronto e anca, colocar a mão em X18–22.
4. **Polegar E no corpo em repouso (recarga, T 0–0,04 e 0,958–1).** Entra −1,9 cm em (26,7, 1,2, 4,3) e pede uma prono-supinação de −114°. **Correção:** rodar a mão em repouso 20° em supinação e subir o polegar 1,5 cm.
5. **Carregador (T 0,06–0,23 e 0,44–0,77).** O desvio do punho pedido fica entre 54 e 58° nas cinco orientações testadas e o motor falha o alvo em até 1,8 cm. Os dedos entram −1,65 cm no carregador e −2,25 cm no corpo. No encaixe (T 0,729), o anelar entra −2,55 cm em (16,9, 0, 3,6). **Correção testada (variante B):** roll da arma de 30° em vez de 12° e pega a Z −2,5 em vez de −1. A prono-supinação passa a −94,7° (dentro do limite) e as penetrações descem para −1,65 cm. O desvio continua entre 24 e 65°, por isso falta rodar o alvo da mão uns 35° em desvio radial.
6. **Mão a caminho do ferrolho (T 0,81–0,83 e 0,92–0,94).** O mindinho e o anelar atravessam a caixa: −2,85 cm em (19,8, 0,1, 3,8), (11,7, −0,1, 6) e (16,6, 0, 7,5). A variante B não resolve. **Correção (não testada):** abrir os dedos (fecho 0) nestes intervalos e passar a mão 3 cm acima em Z.
7. **Anelar na ocular (T 0,854–0,896).** Entra −1,35 a −1,97 cm em (−0,2 a 0,2, 0,5 a 1,1, 14,9 a 15,6). **Correção testada:** desviar o alvo da bola (0, +1,2, −0,8) cm e acrescentar um arco de 5 cm para fora. A penetração desce para −0,67 a −1,0 cm, dentro da tolerância.

## Limites

- O Lean e o Slim não são mensuráveis: o `Rua_M.glb` e o `Ladrao.glb` não têm *morph targets*.
- No jogo, `FShadyportReloadView::SupportOffset` está declarado mas não é chamado, e a tabela `FSupportGrip` de ViewArms só tem o design 0. A mão esquerda da Crag não segue a peça no motor, por isso as fases 4 a 7 descrevem o alvo e não o comportamento atual.
- Ficou por medir a elevação e a protração da clavícula (o banco devolve extensão de ombro 0). A primeira pessoa não foi verificada. O Unreal não foi aberto.
- A malha não tem rasgo para o ferrolho. A raiz da haste em repouso fica dentro da caixa e foi excluída num raio de 4 cm.

Resultados: `relatorio_A.json` (todas as poses), `relatorio_B_recarga.json` e `relatorio_cara.json`. As capturas estão em `capturas/A/` e `capturas/B_recarga/`.
