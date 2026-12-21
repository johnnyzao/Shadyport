# Shadyport · Recursos para construir a cidade

Parte da [skill da cidade](.agents/skills/shadyport-city/SKILL.md). Escolhe uma linha e abre apenas as referências úteis, além das leituras obrigatórias. Caminhos relativos à raiz. Confirma o estado local antes de reutilizar. A presença em Content prova que existe um ficheiro, não que esteja carregado, aprovado ou em uso.

## Onde procurar primeiro

Para materiais e iluminação segue o [método da Cave](Docs/Rules/Assets.md#método-da-cave). No ensaio nativo, `brushed_concrete` e `rusty_metal_04` vieram da Poly Haven. Consulta [a preparação dos materiais](Tools/import_knoll_polyhaven.py) sem executar a importação. A grelha local em `output/cave-native/qa-p5r4kodu/grid.jpg`, quando disponível, mostra por ordem o original, Maré alta, Fundição, Sala branca, Turno violeta e Doca molhada. O estudo ficou numa cópia isolada.

| Tarefa | Origem e ponto de entrada | O que confirmar |
|---|---|---|
| Materiais disponíveis | [Biblioteca partilhada](Assets/Shared/Materials/README.md) · [Catálogo](Assets/Shared/Materials/catalog.json) | Consultar antes de criar ou importar texturas. Confirmar escala, canais e parâmetros da cena. |
| Texturas PBR e desgaste | [VibeTextureDesigner aprovado](Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner) | [Blender + VTD](.agents/skills/blender-vtd-pbr/SKILL.md) por defeito para cenário corrente. Doca 07 é o estudo de referência. Distingue materiais repetíveis de desgaste calculado sobre a malha. |
| Ensaio na plantação privada | [A Cave](Docs/Plantation.md) · [ShadyportBunker.cpp](Source/Shadyport/Gameplay/Farm/ShadyportBunker.cpp) | BuildEntrance e BuildRoom montam o espaço. Refresh trata das variantes. O destino é a base no Menu. |
| Mobiliário e instalações | [Encaixes F3](Assets/Environments/Farm/README.md#f3) · [catálogo](Assets/Environments/Farm/catalog.json) · [originais](Assets/Environments/Farm/Meshes) | Dimensões em cm, triângulos e materiais. Comparar com [pacotes Unreal](Content/Shadyport/Ambientes/Farm). Separar SM_Vent de SM_Rotor e SM_Table de SM_Irrigation. |
| Vasos e circulação | [Modelo provisório](Assets/Environments/Farm/Coca/README.md) · [estações](Source/Shadyport/Gameplay/Farm/ShadyportFarmStations.cpp) · [regras](Source/Shadyport/Gameplay/Farm/ShadyportFarmRules.h) | As seis fases de Refresh excluem Wild. Conferir os acessos com quatro e doze vasos. [FarmRules](Tests/FarmRules.cpp) cobre lógica, sem validar geometria. |
| Betão e ferro | [Origem do estudo](Assets/Environments/Foz/Models/Studies/KnollPolyHaven/README.md) · [materiais](Content/Shadyport/Ambientes/Estudos/CabecoPolyHaven) | A Cave referencia M_Cabeco_Betao_PH e M_Cabeco_Ferro_PH. O cabeço é um estudo. As referências antigas a Barro não aprovam uma direção. |
| Vãos e fachadas | [Window](Assets/Environments/Interiors/Window/README.md) · [Door](Assets/Environments/Interiors/Door/README.md) · [Gate](Assets/Environments/Interiors/Gate/README.md) | Window é um bloco técnico de 135 × 5 × 110 cm. Confirmar sentido da frente e abertura livre antes de definir a grelha. |
| Comércio e cais | [ShopShelf](Assets/Environments/Interiors/ShopShelf/README.md) · [ShippingContainer](Assets/Environments/Interiors/ShippingContainer/README.md) · [WoodCrate](Assets/Environments/Interiors/WoodCrate/README.md) | Candidatos locais. Comparar medidas e estado com [Interiores](Assets/Environments/Interiors) antes de importar. |
| Edifícios jogáveis | `Docs/Heists.md` · `Source/Shadyport/Gameplay/Heists/HouseLayout.h` · `Source/Shadyport/Gameplay/Heists/HouseBlocks.inl` | Preservar entradas, volumes de interação, linhas de visão e percursos. |
| Repetição e distância | [BlockScene](Source/Shadyport/Visuals/ShadyportBlockScene.cpp) · [Scenery](Source/Shadyport/Visuals/ShadyportScenery.cpp) | Procurar ISM e HISM. Os mapas Porto/Gaia e Marina carregam inteiros, sem grelha de streaming. |

## Bibliotecas externas para lacunas concretas

Fontes consultadas a partir do [artigo de Offsyntax](https://x.com/offsyntax/status/2134386081701228681). Candidatos sem importação nesta pesquisa.

| Necessidade | Recurso e licença consultada | Primeiro teste |
|---|---|---|
| Superfícies de interior | [Poly Haven](https://polyhaven.com/textures) · [CC0 para assets](https://polyhaven.com/license) | Comparar uma amostra com o betão da Cave à mesma escala. Excluir imagens editoriais do site. |
| Asfalto, pavimento, alvenaria | [ambientCG](https://ambientcg.com/) · [CC0](https://docs.ambientcg.com/license/) | Verificar dimensão real da repetição, orientação da normal e memória das texturas. |
| Módulos de referência | Kenney [City Kit Commercial](https://kenney.nl/assets/city-kit-commercial) e [City Kit Roads](https://kenney.nl/assets/city-kit-roads), ambos CC0 | Medir encaixes, passeio, raio de curva e largura útil face aos veículos do jogo. |

Ao incorporar um recurso, regista no README da família o autor, URL do item, licença e data, original, alterações, destino Unreal e evidência de teste. Atualiza a linha correspondente quando o caminho ou estado mudar. Propõe uma alternativa se o índice estiver desatualizado ou faltar cobertura.
