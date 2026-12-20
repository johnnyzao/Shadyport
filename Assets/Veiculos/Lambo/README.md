# Lambo ¬∑ teste de condu√ß√£o

O ficheiro fornecido pelo jogador, "white sports car 3d model.glb", foi exportado pelo Tripo. O original local tem SHA-256 1DC4D2F74CF81A4B76C5061D81EA1009588A830322B73AFC67A5035D997F9056. A licen√ßa para distribui√ß√£o externa fica por confirmar.

A variante 7 usa dois lugares, 4,70 m de comprimento e o perfil de supercarro do Mar√© GT. As rodas dianteiras viram. Cada roda tem o seu piv√¥ e a sua zona de borracha. As portas sobem quando muda a ocupa√ß√£o. A mala segue o comando habitual e o cap√¥ abre com O junto √† frente, em jogo local.

## Reconstru√ß√£o a partir da raiz

1. `blender -b -P Tools/Atelier/LamboReduce.py` une os v√©rtices coincidentes antes de reduzir a malha √∫nica de 4 983 414 tri√¢ngulos para 63 398 (alvo de 63 400). O Blender conserva as UV por canto e as texturas no GLB interm√©dio.
2. Executa `python -B Tools/Atelier/Lambo.py --geometry-only` com NumPy, SciPy e Pillow para reconstruir as peÁas usando os mapas existentes. Para repor os mapas a partir do GLB intermÈdio, omite `--geometry-only` e instala tambÈm OpenCV. O exportador usa o original para transferir as normais e o LOD0 para definir a malha. Os dois FVC ficam em `Content/Shadyport/Frota/`.
3. O comando Python do Unreal para `Tools/Atelier/LamboMaterial.py` sÛ È necess·rio ao importar os mapas das jantes. O material fica em `/Game/Shadyport/Art/Lambo/Bodywork/QuarterGlass`. A pintura exterior, os vidros, os pneus e os acabamentos usam secÁıes de cor sÛlida sem amostragem do atlas.
4. Executa `blender -b -P Tools/Atelier/LamboBlend.py` para atualizar o ficheiro edit·vel e o GLB. O jogo lÍ os FVC diretamente.

## PeÁas e materiais

O Blender e o GLB organizam o carro em 77 objetos, com 14 raÌzes correspondentes aos conjuntos FVC. O Unreal agrupa os acabamentos por material e pelo movimento da peÁa principal. As peÁas de ediÁ„o n„o s„o todas atores ou articulaÁıes independentes no jogo.

- A carroÁaria tem objetos para para-choques, tejadilho, pilares traseiros, retrovisores, para-brisas, vidro traseiro, frisos, Ûticas, entradas de ar e forros das quatro cavas. Os lados do condutor e do passageiro usam os sufixos `.L` e `.R`.
- Os pneus ficam ligados ‡s rodas. Os forros e os vidros laterais acompanham as portas. Os tri‚ngulos fumados dianteiros e os espelhos ficam fixos. O aileron e a cobertura do motor acompanham a mala.
- `LamboTopology.py` divide a malha nos limites de material, interpola as normais e verifica a conservaÁ„o de ·rea antes da reduÁ„o. A simplificaÁ„o do interior e das grelhas mantÈm o perÌmetro de cada secÁ„o. `LamboCabin.py` acrescenta os equipamentos do habit·culo.
- No Blender e nos FVC h· 74 641 tri‚ngulos. O GLB tem 74 127 apÛs a deduplicaÁ„o na exportaÁ„o.

## ValidaÁ„o

- `python Tests/lambo_uv.py` verifica as UV das jantes, a ausÍncia de textura no exterior, os pivÙs, os pneus, as cavas, a continuidade do capÙ e dos frisos, o movimento do aileron e os encaixes dos vidros laterais.

- `Tests/Lambo.ps1 -DebugGame -Cabin` captura o habit√°culo para verificar bancos, volante, tablier, consola e forros. Usa esta op√ß√£o separadamente de `-Panels`.
- `Tests/Lambo.ps1 -DebugGame -Panels` faz uma inspe√ß√£o est√°tica com portas, cap√¥ e mala abertos. Confirma visualmente que o forro acompanha cada porta e que n√£o ficam faixas de chapa no v√£o. N√£o mede a anima√ß√£o de abertura.
- `Tests/Lambo.ps1 -DebugGame -Reference` e `Tests/Lambo.ps1 -DebugGame -RegentReference` capturam, em execu√ß√µes separadas, o Mar√© GT e o Regente para compara√ß√£o.
- `Tests/Lambo.ps1 -DebugGame -Tyres` mostra cada pneu, com as rodas dianteiras viradas a 32 graus para cada lado.
- `Tests/Lambo.ps1 -DebugGame -CloseUp` captura os encaixes da carro√ßaria em pormenor na TestZone.
- `Tests/Lambo.ps1 -DebugGame -Inspect` captura a frente, o lado e a traseira antes e depois de uma amolgadela na TestZone.
- `Tests/Lambo.ps1 -DebugGame` verifica as pe√ßas m√≥veis em andamento. Para jogar, usa -TestLambo na TestZone local com administrador ou escolhe Lambo em K na base.

A separa√ß√£o das portas, do cap√¥ e da mala recorta os tri√¢ngulos nos planos de cada painel. O exportador interpola as coordenadas UV e verifica a conserva√ß√£o da √°rea em cada face de origem. Os frisos assentam nas mesmas arestas, no referencial da pe√ßa m√≥vel. O v√£o traseiro alarga depois das entradas de ar, deixando os respetivos rebordos fixos. As paredes dos dois compartimentos assentam no contorno dos cortes e permanecem no carro. Os quatro vidros, os frisos e os compartimentos interiores s√£o aproxima√ß√µes. A redu√ß√£o foi feita no Blender, sem Smart Mesh do Tripo.
