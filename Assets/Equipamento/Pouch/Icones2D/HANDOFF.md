# Pouch 2D

Ícone da pouch fornecido pelo jogador a 19/12/2026, em três raridades: Epic (roxo), Covert (vermelho) e Legendary (dourado). O desenho é igual nas três. Só muda a cor.

- `conceito.jpeg` é o original. `gerar_cartoes.py` recria os recortes e os cartões, com o gerador aprovado das armas (variação Sombra). Nos cartões a pouch fica ao centro.
- `Tools/import_pouch_pictures.py` importa `T_Pouch` (recorte, para o inventário) e `T_Pouch_3` a `T_Pouch_5` (cartões, para o Menu `K`).
- No código são os tipos 85 a 87 de `ShadyportFieldGrid` (`PouchBase`). Ocupa uma célula, não empilha e não vai para a barra rápida.
- O teste é `Tests/field_inventory.py --pouch`.

**Por fazer:** a pouch ainda não guarda itens nem os protege na morte. Não tem modelo 3D, preço nem lugar no saque.
