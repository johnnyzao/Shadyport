# Pouch 2D

Ícone da pouch fornecido pelo jogador a 19/12/2026, em três raridades: Epic (roxo), Covert (vermelho) e Legendary (dourado). O desenho é igual nas três. Só muda a cor.

- `conceito.jpeg` é o original. `gerar_cartoes.py` recria os recortes e os cartões, com o gerador aprovado das armas (variação Sombra). Nos cartões a pouch fica ao centro.
- `Tools/import_pouch_pictures.py` importa `T_Pouch` (recorte, para o inventário) e `T_Pouch_3` a `T_Pouch_5` (cartões, para o Menu `K`).
- No código são os tipos 85 a 87 de `ShadyportFieldGrid` (`PouchBase`). Ocupa uma célula, não empilha e não vai para a barra rápida.
- O teste é `Tests/field_inventory.py --pouch`.

## Como funciona

- Veste-se com um clique e ocupa o lugar próprio no Equipment, por baixo da fila Quick. Só se usa uma de cada vez.
- Tem 2 espaços na roxa, 4 na vermelha e 6 na dourada, um objeto por espaço. As pilhas contam como um objeto.
- Leva só objetos de uma célula. Armas, coletes, o relógio, o saco do banco e outras pouches ficam de fora. Os consumíveis pessoais são recusados, porque já não se perdem na morte.
- Arrasta-se para lá ou usa-se Ctrl + clique com a mochila aberta. O que está dentro não responde às teclas rápidas nem serve para recarregar.
- Na morte, a pouch vestida fica com o jogador e com tudo lá dentro. Uma pouch guardada na mochila cai com o resto.
- No cais, os valores de dentro são vendidos com os da mochila. Os restantes objetos ficam.
- Não se tira com objetos dentro, nem se troca por uma onde não caibam.

As regras estão em `MoveToFieldPouch` e `ClearFieldLoot` (`ShadyportFieldInventory.cpp`). O teste em rede é `Tests/AlphaNet.ps1`.

**Por fazer:** a pouch e o que guarda duram só a sessão, como o resto do inventário de campo. Não tem modelo 3D, preço nem lugar no saque.
