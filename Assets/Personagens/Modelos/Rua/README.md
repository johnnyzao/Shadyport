# Personagens de rua

Personagens humanas do jogo, com corpo, rosto, cabelo, barba, maquilhagem, marcas e tatuagens à escolha. Foram feitas no Humanoit a partir da base MetaHuman.

## Ficheiros só deste PC

As malhas e as texturas derivam de um pacote licenciado e este repositório é público. Por isso, o Git ignora os FBX e PNG desta pasta e `Content/Shadyport/Pessoas/Rua/`. Sem esses ficheiros, as partidas mostram o corpo `SK_Ladrao` com braços simples em primeira pessoa e o Vestuário avisa que faltam as personagens. A cozedura também não os inclui por agora, por isso acontece o mesmo num pacote Windows. Antes de empacotar o jogo para distribuição, confirma a licença destes recursos.

## Experimentar

Abre `Tools/Shadyport.ps1 Live -Wardrobe`. O Vestuário mostra só estas personagens.

| Tecla | Ação |
| --- | --- |
| Cima / Baixo | Mudar de secção |
| Esquerda / Direita | Opção anterior ou seguinte |
| Enter | Guardar |
| Z | Desfazer |
| Backspace | Voltar ao visual guardado |
| Espaço | Animar |
| Esc | Sair |

O visual fica em `Saved/Rua.ini` e é o que levas para as partidas. Cada jogador envia o seu ao servidor, que o valida e distribui. Os bots usam as quatro personagens de base.

Nas partidas, o corpo novo segue o esqueleto `SK_Ladrao`, que fica invisível e continua a tratar das poses, dos impactos e das quedas. Por isso, todos têm a mesma altura e **não podes apagar `SK_Ladrao`**. Em primeira pessoa, `M_PeleVista` mostra só os braços.

## Como está montado

- Há uma malha por sexo, ligada ao esqueleto `SK_Mannequin` e com a sua própria pose de referência. Os corpos são os morphs `Corpo_<id>` e os rostos são `Cara_<id>`.
- Os cabelos e as barbas são malhas separadas, presas ao osso `head`, com os mesmos morphs de rosto.
- A maquilhagem, as marcas, o cabelo rapado e as tatuagens são camadas do material `M_Pele`.
- O catálogo está em `Source/Shadyport/Visuals/Characters/ShadyportStreet.cpp` e a página em `Source/Shadyport/Gameplay/Modes/Gallery/ShadyportGalleryStreet.cpp`.

## Refazer

1. Com `SHADYPORT_RUA` a apontar para esta pasta, corre `Tools/Rua/import_rua.py` no `UnrealEditor-Cmd` com `-run=pythonscript`. `SHADYPORT_RUA_ONLY` aceita `tex`, `mat` ou `mesh`.
2. Para as miniaturas, abre o Vestuário com `-StreetThumbs=<pasta>`, junta-as com `Tools/Rua/sheet.py <pasta> <Rua>/out/T_Rua_UI.png` e volta a importar com `tex`.
3. Para verificar, abre o Vestuário com `-StreetShots=<pasta>`. O registo termina com `STREET_PROBE PASS`.
4. Para as ver em jogo, abre `TestZone?Admin?Parque?Kit` com `-StreetRun=<pasta>`. Fotografa as quatro de pé, agachadas, ao volante e caídas, e termina com `STREET_RUN PASS`. Usa `-StreetHero=0` a `3` para fixar uma personagem.

## Ajuste de roupa

O [ensaio local de roupa modular](../../../../Tools/Rua/Clothing/HANDOFF.md) aplica as correções de mira e de tecido aos dois Humanoits e valida o casaco e a máscara no Unreal. Corre com `python Tools/Rua/Clothing/fit_stage.py` a partir da raiz. Usa a subpasta local `fbx/Clothing/`, separada da importação dos corpos e do catálogo jogável.
