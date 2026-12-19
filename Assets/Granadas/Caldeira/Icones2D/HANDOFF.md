# Caldeira · Ícones 2D

Os quatro conceitos fornecidos estão em `conceitos/` e conservam as imagens originais. Névoa usa `smoke.png`, Sismo usa `he.png`, Lume usa `flashbang.png` e Alga usa `gas.png`.

`python Assets/Granadas/Caldeira/Icones2D/gerar_cartoes.py` reutiliza o recorte com desmistura de orlas e o cartão neutro Sombra da família de munições. O inventário e a barra rápida usam os recortes transparentes e o Menu K usa os cartões. Os PNG incluem versões de 256, 128 e 64 px. As quantidades continuam a ser desenhadas pelo jogo.

`Tools/import_grenade_pictures.py` importa as versões de 256 px como texturas de interface em `/Game/Shadyport/Caldeira/Icones2D`. Usa UnrealEditor-Cmd via `Tools/Testar.py`.
