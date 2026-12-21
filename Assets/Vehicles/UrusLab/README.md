# Urus Lab

Estudo jogável em Development. O processo com -UrusLab carrega seis FVC2 de Content/Shadyport/Frota/UrusLab para os carros do tipo Urus. Mantém o identificador, o comportamento, o interior, os lugares, o áudio e os pontos de articulação da Urus. A entrada Urus do menu K usa a experiência só nessa janela. Para comparar, o arranque habitual sem o argumento continua a usar a Urus anterior. O Apex não participa na seleção.

## Origem e materiais

O ficheiro revision.glb vem do estudo local da geração original documentada em ../Urus/README.md. Não houve nova geração. A redução preserva as UV por canto e transfere as normais da malha densa. A separação combina o recorte das peças com a cor e a metalicidade do atlas. A pintura, os frisos, as óticas, os espelhos, a grelha, os escapes e as jantes têm materiais próprios em /Game/Shadyport/Art/UrusLab. A pintura e os frisos usam cores uniformes, sem amostragem do atlas. Os outros cinco usam os três mapas 2K com intervalos próprios de metalicidade e rugosidade. O mapa normal OpenGL é invertido no canal verde na importação. Os oito vidros usam a transparência e a quebra da frota. Os pneus, o interior, os forros e a mecânica usam secções sólidas.

## Reprodução a partir da raiz

~~~powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/UrusLabReduce.py
python -B Tools/Atelier/UrusLab.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/UrusLabBlend.py
python -B Tests/urus_uv.py --lab --fleet output/urus-lab/Art
Copy-Item output/urus-lab/Art/lab*.fvc Content/Shadyport/Frota/UrusLab/
./Tools/Build.ps1
python Tools/RunTest.py -n 1 -- Tools/Atelier/RunUrusLabImport.py
python Tools/RunTest.py -n 2 -- Tests/Urus.ps1 -Lab
python Tools/RunTest.py -n 1 -- Tests/Urus.ps1 -Mode Compare
./Tools/Shadyport.ps1 Live -TestZone -UrusLab
~~~

O Blender e o GLB montados são lab.blend e lab.glb. A regeneração escreve as cópias em output/urus-lab/Art. Conferir os ficheiros antes de os promover. Os 16 conjuntos somam 74 016, 46 677 e 31 787 triângulos. O teste geométrico cobre três níveis, pivôs, oito vidros, materiais com UV válidas e folga dos pneus por amostragem em repouso. As imagens do jogo são a referência para avaliar o acabamento.

## Validação de 20 de dezembro de 2026

Unreal Development, output/urus-lab-20261220-104944-063620. Passaram os oito modos com 55 capturas, incluindo painéis, pneus, condução, menu K, Baía e dois jogadores com troca de lugar e saída. A referência sem a opção está em output/urus-unreal-20261220-075019-110911. A comparação na TestZone mostra maior contraste nas juntas das portas, nos faróis e na grelha. Persistem pequenos vincos nas ilhargas. A verificação visual cobre as vistas captadas e não garante o mesmo detalhe em todas as condições de luz e distância.
