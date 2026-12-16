# Tipografia · Contentor

Aprovada pelo jogador em 16 de dezembro de 2026, no [estudo da entrada 02](../../.runtime/previews/shadyport-entrada-02/index.html). Substitui a Bricolage Grotesque e a Roboto nos menus e no HUD.

| Papel | Fonte | Onde |
| --- | --- | --- |
| Título | Archivo Black | Nome de página e de painel. Nunca em botões nem em valores. |
| Etiqueta | Barlow Condensed Bold | Botões, separadores, nomes, preços, munições, distâncias e teclas. |
| Texto | Barlow Medium | Frases, descrições, avisos e ajuda. |

- Os papéis estão em [ShadyportFonts.h](../../Source/Shadyport/UI/ShadyportFonts.h), no espaço `ShadyportType`. Nos painéis usa `Label`, `Title` e `Note` ou, no HUD Bruma, `Say`, `SayTitle` e `SayNote`. Nos menus, `Bold`, `Black` e `Regular` dão Etiqueta, Título e Texto.
- Todos os algarismos têm a mesma largura, para as munições e os preços não dançarem.
- Para maiúsculas usa `ShadyportType::Upper`. O `ToUpper` do Unreal deixa as letras acentuadas em minúsculas.
- Os originais e a licença SIL OFL estão em `Assets/Interface/Fontes`. `python Tools/build_fonts.py` volta a gerar os ficheiros de `Content/Slate/Fonts`, com os algarismos fixos e as setas.

Ficam de fora os algarismos Ubuntu dos acertos, aprovados à parte, e os letreiros 3D do cenário.
