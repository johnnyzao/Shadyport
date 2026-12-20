# Duffel · saco de viagem a tiracolo

É a mochila do jogo, nos cinco níveis: Common, Uncommon, Rare, Epic e Legendary (`Bica` a `Calafate`, ids 1 a 5). Cada nível conserva o preço, o espaço e os atalhos que já tinha. O modelo 3D é igual em todos e só muda a cor da carta. As cinco mochilas antigas saíram do projeto e estão no histórico do Git.

## Origem

`Original.glb` é o ficheiro entregue pelo jogador, gerado no Tripo («black duffel bag 3d model», 23 528 triângulos, um material, mapas de 4096). SHA-256 `67aad5985157d06f2acfbce3574ccc2d8a269ac26220e3aeb1c8a5e05fadb533`.

## O que estava mal e o que mudou

| Defeito do original | Correção |
| --- | --- |
| Triângulos em falta, vistos como rasgos pretos | 81 vãos fechados no corpo do saco |
| Debruns lilás e brilho metálico no tecido | Cor e rugosidade limpas. O metal passou a material próprio |
| Chumaço a flutuar e correia que não cabia num corpo | Correia refeita, com uma forma para cada um dos dez corpos de rua |
| Um só material e uma só peça | Tecido, precinta e metal separados. Peças do saco separadas no `.blend` |
| O corpo são retalhos com fendas junto aos fechos e nas pontas. Via-se através do saco | Um forro (`Lining`) com o mesmo tecido fica 4 mm por dentro, só atrás das fendas. As pegas abertas por trás ganharam costas. Em 1,08 milhões de raios, os que atravessam passaram de 712 para 93. O tecido é visível dos dois lados no Unreal, para as frestas restantes e os LOD |

## Peças

| Peça | Peça-mãe | Movimento | Material | Contacto |
| --- | --- | --- | --- | --- |
| `SM_Duffel` (corpo, fechos, pegas e argolas) | `spine_04` | Fixo às costas | `M_Duffel`, `M_Duffel_Metal` | Costas, com 6 mm de folga em repouso |
| `SK_Duffel_Strap_M/F` (precinta, chumaço, mosquetões e passador) | Segue a pose de `SK_Ladrao` | Pesos da pele por baixo, com as pontas presas a `spine_04` | `M_Duffel_Webbing`, `M_Duffel_Metal` | Ombro esquerdo, peito e lado direito |
| `SM_Duffel_Display` | Nenhuma | Parado | Os três | Loja e saco pousado |

- A mala tem 48 cm nos homens e 42 cm nas mulheres. Com 53 cm, os braços entravam até 4,4 cm nos cantos ao correr e ao recarregar.
- Nas mulheres a fita faz a mesma diagonal dos homens, por cima do peito. Assenta na mama e fica esticada, sem tocar, no vão do meio. Os pesos da frente são suavizados ao longo da fita, para não dobrar a meio quando o ombro mexe.
- Triângulos em LOD0: saco 10 878, dos quais 2 724 são do forro, correia 1 992. O saco tem quatro LOD e colisão em caixa. A correia tem um só, porque a versão reduzida aparecia ao pé da câmara, aos bicos.
- No Unreal está tudo em `Content/Shadyport/Equipamento/Saco`. Os materiais da correia precisam da permissão `MorphTargets`. Sem ela, o jogo mostra o material cinzento de origem.
- Texturas de 2048 no saco e de 512 na precinta.

## Reconstruir

```powershell
# 1. Corpos de rua (licenciados, ficam só em output/)
$env:DUFFEL_OUT="output/duffel-1219/bodies"; UnrealEditor-Cmd Shadyport.uproject -run=pythonscript -script=Tools/Atelier/DuffelBodies.py -NullRHI
# 2. Texturas, malhas e ícone
python -I Tools/Atelier/DuffelTextures.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/Duffel.py -- output/duffel-1219/bodies
# 3. Importar (precisa de -RenderOffscreen, sem -run nem -NullRHI)
UnrealEditor-Cmd Shadyport.uproject -ExecutePythonScript=Tools/Atelier/DuffelImport.py -RenderOffscreen
```

`Duffel.json` guarda a distância das costas em cada corpo. Se mudar, copia os valores para as tabelas `Men` e `Women` de `ShadyportWearPack.cpp`. Se mudarem os ossos da correia, apaga primeiro os `SK_Duffel_Strap_*` importados.

## Ícone e nomes

- O inventário usa o desenho 2D fornecido pelo jogador, `Icone2D/conceito.png`. `Icone2D/gerar_icone.py` recorta-o e `Tools/import_duffel_picture.py` importa-o como `T_Duffel_Icon2D`. Aprovado a 19 de dezembro de 2026.
- O Menu `K` e a loja mostram `T_Duffel_<raridade>` (0, 1, 2, 3 e 5), o mesmo desenho sobre a cor do nível, como as cartas da pouch.
- O nome é **Duffel bag** em todos e a descrição diz a raridade. A pesquisa também a encontra por "backpack" ou pela raridade, e em português por "mochila" ou "saco".

## Testes

19 de dezembro de 2026, na TestZone, com `-CarryLayers -LocomocaoGASP`, a Breaker e 1332 fotogramas por corpo. `Tests/duffel.py` mede a malha que o motor desenha. O limite de contacto é 1,2 cm.

| Corpo | Fita no tronco | Saco no braço | Saco no tronco ou na perna | Folga máxima às costas |
| --- | --- | --- | --- | --- |
| M athletic / slim / lean / bulky / heavy | 1,2 / 0,5 / 1,1 / 1,2 / 0,6 cm | 0,4 / 0,7 / 0,1 / 0,3 / 0 cm | até 0,1 cm | 0,6 cm |
| F athletic / slim / lean / strong / curvy | 0,6 / 0,3 / 0,4 / 1,2 / 0,3 cm | 0,6 / 0,4 / 0,4 / 0,7 / 0,2 cm | até 1,0 cm | 1,7 cm (slim) |

- O controlo negativo, com o saco 4 cm para dentro das costas, falha como deve.
- Dois clientes na Baía: o observador vê o saco e a fita nos cinco níveis (`Tests/mochilas.py --development`), já sem as mochilas antigas no projeto.

### Limites conhecidos

- **Deslize de lado a apontar:** a coxa dobra-se para trás do tronco e entra no saco, até 9 cm, durante uma fração de segundo.
- No corpo Slim feminino, o saco afasta-se 1,7 cm das costas num instante da recarga. O objetivo do teste é 1,5 cm, por isso `duffel.py` continua a dar `FALHA` nesse ponto.
- Por medir: FPS, outras armas, ocupantes de veículos, queda e derrube.
