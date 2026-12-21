# F8 · integração coordenada

Copiar Assets/Environments/Farm desta entrega sem substituir Coca. Executar import_farm.py só na integração autorizada, em projeto com destino livre. Destino /Game/Shadyport/Ambientes/Farm/ seguido dos nomes SM_ de catalog.json. O Unreal 5.9 importou 18 modelos e 56 imagens no projeto de importação isolado. Os materiais e as malhas foram copiados para Content/Shadyport/Ambientes/Farm e verificados com SHA-256.

## F3
Centímetros, escala 1, largura X, frente -Y, pivô no chão salvo indicação. Confirmar eixos após importação FBX. Usar colisão simples do corpo, sem colisão de câmara nos acessórios.
- SM_Table 240×90. Vasos no tampo Z80, X -90, -30, 30, 90 e Y0. Repetir mesa por nível. SM_Irrigation na mesma origem. SM_Tank 60×67×136 separado. F3 liga a tubagem ao coletor Y37 Z85.
- SM_Light ou SM_LightPlus a Z230, difusor na origem, suspensão até Z336. Larguras 170 e 218. SM_Tripod separado na ponta, lente (0,-6,219) aponta para -Y e baixo a 45°. Iluminação real da F3.
- SM_Vent e SM_Rotor no mesmo centro, rotação contínua local Y apenas no Rotor. Disco frontal livre, conduta para +Y.
- SM_Process e SM_Guns 200×80 tampo Z90. Repetir Process na compra. Peça real no torno em (40,-12,112), ajustar ao pivô da peça, abertura 15 cm.
- SM_Shelf ou SM_ShelfPlus larguras 140/220, SM_Locker largura 120. Profundidade 50,5. Pisos Z20,60,100,140. Cacifo X -40,0,40. Instanciar os sacos existentes e peças reais conforme estado, vazio sem instâncias. SM_Panel 80×25×120.
- SM_Blueprint e SM_JobCard pousam no plano Z0, desenhos abstratos.

## F5
SM_WeaponSafe 75,4×85×115 incluindo volante, corpo 65. SM_BitolaStand 70×200×116,5, tampo Z100. Frente +X, NPC a X -85. Cofre fechado fixo, sem animação de porta.

## Inventário e K
Para Kind de 150 a 177, FString::Printf(TEXT("/Game/Shadyport/Ambientes/Farm/Icons/T_Farm_%d%s"), Kind, bAdmin ? TEXT("_Card") : TEXT("")). Recorte à proporção da grelha, cartão quadrado em K. Ordem FarmApi.h. Registar também os 18 nomes do catálogo em K caso falhe a descoberta automática. Sem textos novos.

## Reprodução e limites
Blender 4.5.15 em modo background com --factory-startup --python-exit-code 1 -P build.py e depois check.py. Farm.blend é uma coleção espaçada para edição. Cada exportação individual conserva o pivô local. GLB guarda os valores PBR. Conferir no Unreal metal, rugosidade e emissão Ice/Rose porque o FBX pode perder estes parâmetros. Sem texturas de desgaste ou UV de lightmap. Estudo modular por formas simples, juntas e chanfros. Não houve Tripo. Falta revisão visual no motor, incluindo alinhamento, luz, colisões, enchimento, animação do rotor e desempenho.

python -B icons.py usa atlas.png gerado pelo image_gen integrado com prompt.txt e o pipeline das armas. check.png mostra cartões a 64 px. As peças são interpretações ilustradas, falta cotejar com os modelos montados em jogo.
