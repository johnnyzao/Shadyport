Provisório sem original disponível. Vaso Ø32 cm, altura 24 cm, terra a 21 cm. Pivô no centro da base. Planta pronta ~90 cm.

## Estado da entrega F7
19/12/2026. Não apareceu qualquer GLB com coca ou plant nas Transferências. Modelo simples original de teste gerado no Blender 4.5.15. Sem Tripo ou créditos. Não existe original para arquivar, comparar ou polir. Repetir a pesquisa em cada integração e preservar o GLB recebido e respetivo SHA-256 antes de substituir o provisório.

| Peça | Ligação, pivô e contacto | Material e estado |
|---|---|---|
| Vaso | Raiz fixa, centro inferior Z0, rebordo Z24 | M_Pot, todos exceto Wild |
| Terra | Fixa no vaso, superfície Z21 | M_Soil, exposta em Empty |
| Caule e ramos | Fixos à raiz, assentam na terra ou Z0 em Wild | M_Stem, expostos em Harvested |
| Folhas | Presas aos ramos, UV V zero no contacto | M_Leaf com T_CocaLeaf e M_Dry na seca, ausentes após colheita |
| Frutos | Fixos aos ramos | M_Fruit apenas Ready e Wild |

## Reprodução
Nesta pasta executar por ordem, com Blender 4.5 e Python com Pillow.

    blender -b --factory-startup --python-exit-code 1 -P build.py
    blender -b --factory-startup --python-exit-code 1 -P verify.py
    python views.py

O .blend dispõe as coleções lado a lado em metros. GLB e FBX individuais têm origem local no apoio. manifest.json contém materiais e contagens. checks.txt regista as 14 reimportações. verify.py também gera faces.json temporário para views.py. views.png mostra projeções geométricas de seis lados por cor de secção, pela ordem do manifesto, sem iluminação nem simulação do motor. A primeira verificação detetou a altura da terra em vez do rebordo no manifesto Empty. Corrigido. Reduzi o alcance dos ramos para o passo de 60 cm. Verificados altura, apoio, raio inferior a 28,66 cm, materiais, UV das folhas verdes, triângulos, perímetros abertos das folhas e fecho dos sólidos na geração. Máximo 2772 triângulos.

## Importação no Unreal 5.9

A importação de teste foi feita com UnrealEditor-Cmd.exe, -ExecutePythonScript, -NullRHI e uma pasta de conteúdo isolada no projeto de importação F7. Para a repetir, copiar esta pasta para F7/Assets/Environments/Farm/Coca e usar F7/Content sem ligação ao conteúdo do jogo. A importação converte metros em centímetros com convert_scene_unit. A opção -run=pythonscript não carrega a tempo o StaticMeshEditorSubsystem.

Passaram as sete malhas, os limites de altura e apoio do manifesto, quatro LOD com redução estrita e colisão de caixa. A planta pronta tem 2772, 1801, 1108 e 610 triângulos. O material das folhas tem duas faces e o parâmetro Ventilation. A compilação dos materiais requer renderização. Permanecem por verificar a iluminação, a leitura a 5 m, o movimento e o desempenho no jogo. Este modelo continua provisório.