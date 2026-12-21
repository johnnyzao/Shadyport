# Auditoria gráfica inicial do Shadyport

Levantamento estático da árvore local da main em 20 de dezembro de 2026, com alterações locais e 27 commits atrás da referência origin/main então disponível. Sem sincronização, alteração do motor ou consulta de faturação. Recontar antes de planear um lote.

## O que já existe

- Em Assets há 76 ficheiros Blender e 236 GLB. Equipamento contém 114 GLB, Ambientes 69, Veiculos 20, Armas 19, Granadas 11 e Wardrobe 3. Nos GLB acima de 1 KiB, agrupar por tamanho e comparar SHA-256 revelou 21 grupos de conteúdo idêntico. Por exemplo, azulejo e barra repetem-se em Equipamento/Revisao-01 a 03, na pasta modelos. Preservar o histórico. Estes números não identificam gerações pagas.
- Em Content/Shadyport há 1 508 ficheiros uasset. Pelos prefixos, 184 SM_, 158 MI_, 113 M_ e 322 T_. São pistas de pesquisa. O uso efetivo requer confirmar referências e o nível. Pesquisar também Content/Vehicles, Characters e Fuga.
- [WoodCrate](../Assets/Environments/Interiors/WoodCrate/README.md) já tem bloco de cinco caixas e 60 triângulos. Para um caixote semelhante, verificar medidas e testar materiais antes de gerar. Faltam aprovação e integração. Em Content/Shadyport/Ambientes/Estudos/CabecoPolyHaven há instâncias para cais, betão e ferro a avaliar antes de criar novas superfícies.
- [BlockScene](../Source/Shadyport/Visuals/ShadyportBlockScene.cpp) agrupa decoração em ISM e [Scenery](../Source/Shadyport/Visuals/ShadyportScenery.cpp) usa HISM. Reutilizar estes padrões para módulos repetidos. [Caldeira](../Source/Shadyport/Gameplay/Equipment/ShadyportCaldera.cpp) exemplifica materiais dinâmicos.

## Configuração e prioridades

[DefaultEngine.ini](../Config/DefaultEngine.ini) define bloom ligado, exposição automática desligada, GI dinâmica 0 e reflexos 2 (SSR). [ShadyportVideo.cpp](../Source/Shadyport/Core/ShadyportVideo.cpp) oferece Off, FXAA, TAA e TSR, com TSR por defeito. Valores de configuração não demonstram o estado de cada mapa ou perfil. A rota Nanite para equipamento estático consta do AGENTS.md. Não foi inspecionado cada uasset nem verificado o uso de POM, GI pré-calculada ou reflexos planares em execução.

Priorizar variantes do equipamento por material, interiores por módulos e decoração repetida por instâncias. Para medir poupança futura, registar operações e créditos reais por família, separando repetições, adaptações e novas malhas. Não há base para estimar créditos históricos ou ganhos de FPS nesta auditoria.

[Procedimento obrigatório](../.agents/skills/shadyport-graphics/SKILL.md) · [Técnicas e medições](../.agents/skills/shadyport-graphics/references/techniques.md)
