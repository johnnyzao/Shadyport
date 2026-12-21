# Personagens de rua

Personagens humanas do jogo, com corpo, rosto, cabelo, barba, maquilhagem, marcas e tatuagens à escolha. Foram feitas no Humanoit a partir da base MetaHuman.

## Evelyn “Raven” Mercer

O [registo da personagem](EvelynMercer.json) reserva o identificador `EvelynMercer` para a história. No Vestuário aparece como **Raven**. A base feminina mantém o aspeto original por defeito, com a cicatriz, a tatuagem de coração, os olhos assimétricos e o cabelo prateado rígido da Fit 12. No Vestuário podes retirar ou repor o cabelo, o coração, a tatuagem do braço direito, a cicatriz e a maquilhagem. As setas verticais mudam de secção e as horizontais alternam o estado. A vista de rosto permite inspecionar o resultado. O olho esquerdo branco acompanha a cicatriz. Sem cicatriz, a íris esquerda usa o azul da direita. A pele original continua ativa com as quatro camadas de pele ligadas. O braço usa M_RavenArmLayers quando se remove a tatuagem. Sem o material privado M_RavenLayers só aparece o controlo do cabelo. O equipamento de partida continua separado.

No Unreal Editor em Development, a montagem privada usa `~/Humanoit/PrivateAssets/Raven-Fit10-Blender/Fit12/Unreal/FitLab/Content`. O retrato local é `EvelynMercer.png` junto da pasta Content. Não distribuir estes ficheiros. Cada cliente com a base instalada interpreta o campo feminino do perfil e da rede como Raven, inclusive nos visuais femininos antigos e nos bots. O servidor continua a validar o formato existente. Sem a base privada, mantém-se o modelo Rua anterior. Os dados antigos só mudam ao guardar.

Para verificar a troca, o rosto, a animação, o desfazer e a gravação, usar `-ShadyportWardrobe -RavenShots=<pasta de teste>` no mapa Menu. Acrescenta -RavenModules para verificar as 32 combinações. Esta prova escreve o perfil apenas na pasta de teste.

Os campos adicionais 21 a 25 indicam a remoção de cabelo, coração, cicatriz, maquilhagem e desenho do braço direito, por esta ordem. Os perfis antigos usam zero nos cinco campos. A rede conserva os 21 bytes no aspeto original e usa 26 bytes para variantes. Tanto o servidor como os clientes precisam desta versão para transmitir variantes.

### Roupa da Raven

O Vestuário procura SK_Jacket_Raven, SK_Mask_Raven e SK_Onda_Raven na montagem privada. A máscara de tecido e a Onda são alternativas e ambas combinam com o casaco. A seleção local RavenPieces fica separada de Pieces em Rua.ini. Como as restantes peças de prova, não acompanha a personagem nas partidas. Usa -RavenClothes com -RavenShots para verificar as seis combinações, a troca, a gravação, o movimento e o desfazer.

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

1. Com `SHADYPORT_RUA` a apontar para esta pasta, corre `Tools/Street/import_street.py` no `UnrealEditor-Cmd` com `-run=pythonscript`. `SHADYPORT_RUA_ONLY` aceita `tex`, `mat` ou `mesh`.
2. Para as miniaturas, abre o Vestuário com `-StreetThumbs=<pasta>`, junta-as com `Tools/Street/sheet.py <pasta> <Rua>/out/T_Rua_UI.png` e volta a importar com `tex`.
3. Para verificar, abre o Vestuário com `-StreetShots=<pasta>`. O registo termina com `STREET_PROBE PASS`.
4. Para as ver em jogo, abre `TestZone?Admin?Parque?Kit` com `-StreetRun=<pasta>`. Fotografa as quatro de pé, agachadas, ao volante e caídas, e termina com `STREET_RUN PASS`. Usa `-StreetHero=0` a `3` para fixar uma personagem.

## Ajuste de roupa

O [ensaio local de roupa modular](../../../../Tools/Street/Clothing/HANDOFF.md) aplica as correções de mira e de tecido aos dois Humanoits e valida o casaco e a máscara no Unreal. Corre com `python Tools/Street/Clothing/fit_stage.py` a partir da raiz. Usa a subpasta local `fbx/Clothing/`, separada da importação dos corpos e do catálogo jogável.
