# Rua · ajuste de roupa modular

A etapa de ajuste corre nos dois corpos Humanoit locais. Usa o mesmo esqueleto SK_Mannequin dos corpos Rua. Os originais ficam em `Assets/Characters/Models/Street/fbx/Clothing/`, fora do Git e da distribuição. Não publicar os FBX, os ficheiros Blender, os dados das poses ou as cópias das malhas. A importação normal dos corpos continua a percorrer apenas a pasta superior.

## Executar

Com Python 3.13 e as dependências de `requirements.txt`, a partir da raiz do projeto, corre `python Tools/Street/Clothing/fit_stage.py`. A opção `--check-only` valida a integridade dos ficheiros locais sem arrancar o motor. A execução completa usa a fila de testes e cria uma pasta nova em `output/rua-fit-*` com as capturas, as transformações, o relatório de amplitudes e `fit.csv`. O Unreal 5.9 Development importa em memória. Não grava o clip temporário nem substitui os corpos do jogo.

Na máquina de trabalho, o programa deteta o ambiente local em `Intermediate/RuaFit`. Para o reconstruir, executar `python -m venv --system-site-packages Intermediate/RuaFit` e `Intermediate/RuaFit/Scripts/python.exe -m pip install -r Tools/Street/Clothing/requirements.txt`. A opção `--verify-run output/rua-axila22b` volta a medir a execução de referência sem abrir outra instância.

A referência local passou nas 158 poses. Na mira, os 28 fotogramas ficaram sem interseções braço–tronco e sem penetração medida do casaco. O maior desvio das mãos e dedos foi de 0,54 mm e 0,135°. A maior penetração nas outras poses foi de 7,224 mm. O importador FBX reconstruiu a pose de ligação. Os controlos foram executados com materiais de teste e sem arma física.

## Peças e correções

- Os ficheiros Jacket_F.blend e Jacket_M.blend contêm a malha editável com UV, pesos e 28 formas corretivas. Os FBX SK_Jacket e SK_Mask são as peças de teste. Os controladores Fdriver e Mdriver contêm exemplos de dez ossos em espaço do componente, em centímetros.
- A mira de espingarda roda o cotovelo direito 24° em torno da linha ombro–pulso e compensa a rotação da mão. A correção é calculada a cada amostra. Preservam-se as pistas de torção e dos dedos. Não aplicar o ângulo indiscriminadamente a outras armas ou poses.
- Nas axilas, as arestas longas foram divididas dos dois lados com UV interpolados. Os pesos foram suavizados entre braço e tronco com até oito influências. As correções minimizam a penetração e o alongamento. O controlador combina os três exemplos mais próximos. O FBX isolado não ativa estes pesos por pose.
- Cada NPZ contém uma malha de referência para os cálculos de pele. Ao alterar um FBX, regenerar a leitura da malha, as correções, as referências e o manifesto no mesmo lote. A validação verifica a integridade dos ficheiros. Nunca atualizar só os hashes para passar o teste.

## Critérios e âmbito

São 79 poses por corpo, incluindo 14 fotogramas consecutivos de mira a 30 Hz. Testar também repouso, corrida, corrida armada, agachamento, sprint e rotação da cabeça. Os últimos três são amostras de um clip temporário. O teste mede a penetração do casaco em vértices, centros de triângulos e meios de arestas, com limite de 12 mm. A máscara é verificada contra o casaco e a pele por interseção de triângulos. A validação usa deformação linear nos FBX relidos com as poses registadas no motor. Não mede diretamente os vértices da GPU.

Como proteção contra regressões neste conjunto, rejeitar arestas inicialmente acima de 2,5 mm que ultrapassem duas vezes o comprimento original. Na mira, rejeitar contactos dos braços com o tronco, falhas de amplitudes e desvios das mãos ou dedos superiores a 1 mm ou 1° relativamente ao clip de referência. Os limites de estiramento e de conservação da pega são específicos deste ensaio.

## Vestuário

Após validar a base, `python Tools/Street/Clothing/wardrobe.py` transfere as variações de corpo e rosto em Blender, prepara quatro FBX derivados em output e importa as quatro malhas locais em /Game/Shadyport/Pessoas/Rua/Clothing. O comando substitui apenas estas peças. Usar a barreira Bulk antes de gravar o conteúdo. Os FBX aprovados e as referências do teste anterior mantêm-se intactos.

O Vestuário usa Leader Pose, as variações da personagem e as correções Fit_ no casaco. Abrir com `Tools/Shadyport.ps1 Live -Wardrobe`. Em Roupa, clicar em Casaco e Máscara para ligar ou desligar cada peça. As setas laterais percorrem as quatro combinações. Guardar visual persiste a escolha local em Rua.ini. A escolha não entra nos dados de rede nem equipa itens em partida.

Para repetir o teste de integração, correr `python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1`. O teste guarda capturas em output sem gravar o perfil. O ensaio geométrico de 158 poses refere-se às bases. A inspeção dos restantes corpos no Vestuário não substitui medições de contacto de todas as combinações.

Para uso em partida faltam o orçamento e os LOD do conjunto completo, os materiais finais e a validação na TestZone com armas físicas, transições, equipamento e ombros aplicáveis.
O importador prepara M_RuaFit para malhas esqueléticas com morph targets. Conserva os resíduos Fstrong, Fcurvy, Mheavy e Mbulky e as tabelas Fvariants e Mvariants junto dos FBX. O ensaio de ajuste do Vestuário cobriu 38 amostras por corpo nos dez corpos, com máximo de 7,685 mm.
