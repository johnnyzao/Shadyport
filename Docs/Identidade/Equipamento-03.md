# Equipamento da Baía · revisão 03

**Aprovação final.** As cinco mochilas desta revisão foram aprovadas para a Baía. O [guia de comércio](../Economia.md) substitui as hipóteses anteriores de aquisição e queda. A descrição abaixo regista o estudo original.

[Comparar as mochilas](../../Assets/Equipamento/Revisao-03/index.html#mareta) · [Inventário e decisões](../../Assets/Equipamento/Revisao-03/inventario.csv) · [Kit do estúdio](../../Assets/Equipamento/Revisao-03/kit.zip) · [Revisão anterior](Equipamento-02.md)

Em 12 de dezembro de 2026, o jogador aprovou a revisão 02 com um pedido de acabamento para as cinco mochilas. A ligadura Dobra mantém a versão aprovada (saiu do jogo a 20 de dezembro de 2026). As cinco peças conservam as cores e a construção geral. **Antes** e **Agora** comparam as duas gerações no ângulo selecionado. As imagens são capturas do Unreal 5.9. O enquadramento adapta-se aos novos volumes, pelo que pode haver pequenas diferenças de escala aparente.

| Modelo | Onde ver a diferença |
| --- | --- |
| [Mareta](../../Assets/Equipamento/Revisao-03/index.html#mareta) | A manta ganhou duas ourelas. Na pala e no bolso, o pesponto acompanha a dobra do tecido. As correias têm furos e presilhas. |
| [Bica](../../Assets/Equipamento/Revisao-03/index.html#bica) | Dois puxadores em pele correm no fecho oblíquo. A costura acompanha a aba e, atrás, vê-se o passe a sair do bolso. |
| [Vazante](../../Assets/Equipamento/Revisao-03/index.html#vazante) | A costura soldada segue a curva do saco. Duas presilhas seguram a boca enrolada. A graduação desce até à base de borracha. |
| [Giro](../../Assets/Equipamento/Revisao-03/index.html#giro) | A guia de entrega encaixa numa bolsa debruada. As fixações levam costura em cruz e o bolso frontal tem pespontos azuis. |
| [Calafate](../../Assets/Equipamento/Revisao-03/index.html#oficina) | Cantoneiras de cobre protegem a madeira. Os rebites prendem as travessas e pequenos entalhes marcam a rosa dos ventos. |

## Seleção e movimento

A lista mantém as 20 peças aprovadas visualmente. Ficaram 18 selecionadas. O Facho e a Volta estão em reserva, fora da carga, dos conjuntos sugeridos e da implementação prevista. As restantes condições de desenho da revisão 02 continuam válidas.

Para vestir o colete ou aplicar uma cura, a raridade da peça que se está a usar determina se o jogador precisa de parar. Abaixo de épico, a aplicação exige imobilidade. Um épico ou lendário admite andar, sem correr. A regra termina com a aplicação. Não se aplica à locomoção normal com o colete vestido. Um colete épico não torna uma ligadura comum utilizável a andar.

| Durante a aplicação | Itens atuais |
| --- | --- |
| Parado | Lota, Barra, Turno, Dobra, Posto 9 e Conserva |
| Parado ou a andar | Vigia e Ribeira |

A Conserva exige parar para comer. A recuperação gradual continua em movimento depois de comer. Não foi criada uma cura épica. A raridade da Dobra e do Posto 9 mantém-se. O Turno reduz o tempo das duas primeiras aplicações da Dobra, mas não permite andar durante a cura.

## Alcance e reprodução

A galeria permite experimentar as regras de movimento na comparação de curas e consultar a condição ao escolher o colete. A simulação é local. Não foram alterados código, inventário jogável, colisões, perfis, regeneração de vida ou rede. Os cinco GLB são modelos de estudo, ainda sem simplificação para jogo ou ajuste às personagens.

O [gerador Blender](../../Assets/Equipamento/modelar.py) e o [inventário](../../Assets/Equipamento/inventario.json) são as fontes da revisão 03. Usar Blender 4.5 em segundo plano numa cópia da pasta ou seguir as instruções do kit. A variável PECAS pode limitar o processo a `mareta,bica,vazante,giro,oficina`. O kit contém os FBX, a paleta, o material M_Clay e a cena configurada por script. O ficheiro LEIA-ME.md descreve os passos. A versão completa oferece 24 vistas por volta mais perfil e topo. A lateral tem 12 vistas por volta mais perfil e topo.

