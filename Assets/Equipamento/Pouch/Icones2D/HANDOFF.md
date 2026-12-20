# Pouch 2D

Ícone da pouch fornecido pelo jogador a 19/12/2026, em três raridades: Epic (roxo), Covert (vermelho) e Legendary (dourado). O desenho é igual nas três. Só muda a cor.

- `conceito.jpeg` é o original. `gerar_cartoes.py` recria os recortes e os cartões, com o gerador aprovado das armas (variação Sombra). Nos cartões a pouch fica ao centro.
- `Tools/import_pouch_pictures.py` importa `T_Pouch` (recorte, para o inventário) e `T_Pouch_3` a `T_Pouch_5` (cartões, para o Menu `K`).
- No código são os tipos 85 a 87 de `ShadyportFieldGrid` (`PouchBase`). Ocupa uma célula, não empilha e não vai para a barra rápida.
- O teste é `Tests/field_inventory.py --pouch`.

## Como funciona

- A pouch é uma extensão da mochila só para consumíveis. Veste-se com um clique e fica por baixo da fila Quick. Só se usa uma de cada vez.
- Tem 2 espaços na roxa, 4 na vermelha e 6 na dourada, uma pilha por espaço. Os kits de duas células da mochila ocupam aqui um só espaço.
- Aceita munições, cocaína, seringa, comprimidos, kits médicos, conservas, cantil, placas e kits de reparação. Recusa tudo o resto, incluindo dinheiro, seda, relógio, armas, utilitários, coletes, rádio e bússola.
- O que está dentro usa-se como se estivesse na mochila. Responde às teclas rápidas e ao botão direito, serve para recarregar e a seringa aparece no knock. A recarga gasta primeiro as balas da mochila.
- Na morte, ficam a pouch vestida e o que está dentro. Os consumíveis da mochila perdem-se, comprados ou encontrados, e caem na caixa do jogador.
- Não se tira com objetos dentro, nem se troca por uma onde não caibam.
- Numa sala Alpha-Tester, o kit volta a encher em cada vida e desconta o que ficou na pouch. A solo, na TestZone, o que se perde só volta ao reiniciar o treino.

As regras estão em `FitsPouch` (`ShadyportFieldGrid.cpp`), `MoveToFieldPouch`, `ClearFieldLoot` e `FieldCarried` (`ShadyportFieldInventory.cpp`). Os testes são `Tests/field_inventory.py --pouch` e `Tests/AlphaNet.ps1`.

**Por fazer:** a pouch e o que guarda duram só a sessão. Um consumível comprado que fique lá dentro perde-se ao sair da Baía. As armas e o colete iniciais continuam a voltar em cada vida. A pouch não tem modelo 3D, preço nem lugar no saque.
