# Duarte e Leonor · FUGA

Dois perfis adultos com malha, vestuário e texturas próprios, ligados ao esqueleto corporal do jogo. Os ficheiros Blender incluem as texturas. Os GLB incluem as superfícies e pesos do esqueleto sem os clips de movimento do projeto. O Unreal usa os recursos em `Content/Shadyport/Pessoas/Retrato` e as animações do FUGA.

## Experimentar

Na raiz do projeto, abrir `Tools/Shadyport.ps1 Live -Wardrobe`. Usar PgUp ou PgDn para trocar de personagem, Tab para alternar entre o rosto e a roupa e as setas para escolher a categoria e a cor. Enter grava e equipa em solo. Espaço reproduz um movimento. Guardar ou descartar alterações antes de trocar de modelo. A gravação é independente por nome. O perfil anterior continua disponível no catálogo.

Cada perfil tem oito variações do rosto. Estas mudam a forma do maxilar, nariz, testa, olhos e boca através de alvos de deformação. É possível alterar a cor dos olhos, pele, sobrancelhas e cabelo. O cabelo tem volumes opacos esculpidos sobre o crânio. Os mapas C2 usam pigmentos mate em 64 a 1024 px. O esqueleto corporal não inclui animação de expressões.

## Bruma · vestuário

No inventário, F2 abre o provador. Os dois perfis no canto superior direito trocam entre Duarte e Leonor. A barra lateral esquerda abre Rosto, Cabelo, Vestuário, Acessórios e Conjuntos. Escolher as miniaturas para experimentar roupa, adereços, acessórios, mochilas, luvas e calçado. C abre os conjuntos e as teclas 1 a 3 aplicam um deles. Cada conjunto altera cinco peças e mantém a escolha de calçado. O provador memoriza a mochila que se experimentou. O equipamento usado na Baía pertence ao inventário da cidade. Carregar de novo numa peça removível retira-a. Z desfaz a última alteração. Repor atua no separador atual. A seta de regresso e Esc descartam o rascunho. Guardar e usar equipa a personagem em solo.

As opções de roupa e calçado aplicam cores às malhas próprias de cada perfil. A cor do casaco aplica-se à banda turquesa. A máscara é calculada a partir do próprio tecido, preservando a gola, a alça e as calças. O calçado é independente. O quinto campo da identidade guarda a cor dos sapatos nos dois perfis C2. A chave Rosto guarda o índice da forma e os perfis sem esta chave abrem na sexta miniatura. Os perfis anteriores mantêm o significado original desse campo.

As folhas de ícones ficam em `Assets/Interface/Bruma`. Com as dependências em `.artifacts/bruma-provador`, executar `node Tools/bruma_roupa.cjs --retrato` e `node Tools/bruma_retrato.cjs`. Os recursos do estúdio e as três folhas Estilos, Categorias e Rostos entram pelo comando `Tools/import_bruma_retrato.py` via UnrealEditor-Cmd com `-run=pythonscript`. A interface reutiliza as miniaturas geradas em Blender e dispensa câmaras 3D por item.

A versão web usa `Tools/ProvadorBruma`. Preparar as dependências com `npm install --prefix .artifacts/bruma-provador @resvg/resvg-js@2.6.2 three@0.180.0 esbuild playwright-core`. A fonte e a licença acompanham a [versão aprovada](../../../Docs/Identidade/Bruma/Personagem/index.html). O teste usa esta cópia e grava capturas numa pasta própria em `output/`. Executar `node Tools/ProvadorBruma/build.cjs` e `node Tools/ProvadorBruma/test.cjs`. Os modelos GLB são comprimidos sem perdas para permitir o carregamento direto de ficheiros locais.

A pré-visualização em HTML pode ser aberta no Chrome a partir de `index.html`. Usa os dois GLB com versões simplificadas dos adereços. Guarda uma seleção independente no armazenamento do navegador. Os controlos e a animação web servem para comparação visual. Os movimentos, os acessórios em jogo e os perfis de solo são validados no Unreal.

## Rostos e vestuário de rua

O Duarte e a Leonor têm cada um oito formas de rosto, de `Rosto01` a `Rosto08`. O rosto 06 está próximo da forma neutra. Os penteados e as superfícies à volta dos olhos acompanham a deformação da cabeça. O atlas `Assets/Interface/Bruma/Rostos.png` tem 2048 × 512 px e guarda oito cabeças por linha, com Duarte em cima e Leonor em baixo.

As peças acrescentadas incluem gola de pé e alça de tecido com cores em grafite e turquesa. A barba do Duarte integra o mapa de cor da pele de 1024 px. Os modelos preservam os 88 ossos e as oito superfícies usadas pelo FUGA.

Para reconstruir esta edição em Blender 4.5, colocar os `.blend` da edição C2 de base em `.artifacts/human-fuga/rostos/C2`. Correr `blender -b --factory-startup --python-exit-code 1 -P Tools/pessoas_rostos.py`. Os modelos e as texturas saem em `.artifacts/human-fuga/rostos` para revisão. Acrescentar `-- --atlas` para as 16 miniaturas ou `-- --portrait` para os retratos de validação. Os modelos aprovados vão para esta pasta. Os FBX e PNG de `rostos/FBX` vão para `Assets/Personagens/Importacao` para o importador Unreal, com os alvos de deformação ativos. O atlas aprovado vai para `Assets/Interface/Bruma`.

## Origem e reprodução

A base anatómica, os alvos de deformação e os pesos de referência usam os [dados do MPFB](https://github.com/makehumancommunity/mpfb2/blob/master/LICENSE.ASSETS.md). O vestuário, olhos, sobrancelhas, pestanas e mapas de superfície de origem vêm do [pacote de recursos CC0 do MakeHuman](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html). O gerador do FUGA define os dois perfis, esculpe os penteados, ajusta a anatomia, aplica as peças, remove geometria ocluída e transfere os pesos para os esqueletos do projeto. Os dados de referência do Unreal continuam sujeitos às condições do projeto.

Para reconstruir os modelos, colocar estes dois arquivos sem extrair em `.artifacts/human-fuga`. A versão de master pode mudar, por isso conservar as cópias usadas para esta entrega.

| Arquivo | SHA-256 |
| --- | --- |
| [mpfb.zip](https://codeload.github.com/makehumancommunity/mpfb2/zip/refs/heads/master) | `C499FB664EBCCCFA5DCA7F10E7C9C23499445E36504BC2451F7AE806132784AC` |
| [system.zip](https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip) | `B542127A8E25547C7C29C19F2D1D2ADB9A664C80396ECD694095DBC8028A0107` |

1. No Unreal Editor 5.9, executar `Tools/export_pessoas_rigs.py` via `-run=pythonscript` para preparar os FBX de referência do projeto.
2. Correr `blender -b --factory-startup --python-exit-code 1 -P Tools/pessoas.py` com Blender 4.5 LTS. Substitui os ficheiros em `Assets/Personagens/Modelos` e os FBX e texturas em `Assets/Personagens/Importacao`.
3. Antes de importar, repetir a geração da edição de rua descrita acima a partir dos modelos de base. No Unreal Editor, executar `Tools/import_pessoas.py` como no primeiro passo. Substitui apenas os modelos e materiais correspondentes em `/Game/Shadyport/Pessoas/Retrato`. Confirmar as duas linhas `PERSON_OK` e os limites verticais no registo.
4. Para refazer os retratos, repetir o comando Blender do segundo passo com `Tools/pessoas_studio.py` e `Tools/pessoas_duo.py` separadamente. Os PNG aparecem em `.artifacts/human-fuga`.
5. Compilar ShadyportEditor Win64 DebugGame e executar `Tests/Gallery.ps1 -DebugGame`. O percurso curto usa `-game -GalleryTest -PeopleTest` com `-abslog` numa pasta exclusiva do teste, criada antes do arranque. Ao usar `-Multiprocess`, incluir `-MultiprocessSaveConfig` e um diretório de utilizador isolado. O teste nunca deve usar o perfil do jogador.

Para ajustar apenas o mapa de cor da roupa, acrescentar `-- --coat-colors` ao comando do Blender. Para importar esses dois mapas, definir `FUGA_PESSOAS_COAT_COLORS=1` no processo do commandlet do Unreal.

