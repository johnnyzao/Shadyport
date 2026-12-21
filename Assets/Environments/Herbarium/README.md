# Herbário · PortoGaia e Marina

Prova de conceito aplicada a 664 árvores de PortoGaia e 986 da Marina. Os FBX são as fontes de importação dos cinco exemplares do estudo Blender do Shadyport. L1, L2 e L3 correspondem aos LOD 0, 1 e 2 do Unreal, com 45 684, 17 844 e 12 276 triângulos de origem. Limiares iniciais de tamanho no ecrã de 1, 0,32 e 0,105. Não há transição para a versão de 119 924 triângulos.

As variantes são Orla atlântica, Alameda, Encosta exposta, Jardim de outono e Mata húmida. Cor da folha por vértice, casca e folhas com mapas procedurais do projeto em Blender e VibeTextureDesigner 0.1.0. Normais OpenGL convertidas na importação. O vento do visor web não faz parte dos materiais no jogo.

## Utilização no editor Development 5.9

Usar a fila de testes do projeto com UnrealEditor-Cmd e -ExecutePythonScript, num processo separado por passo. Os mapas guardados já têm árvores. Para reimportar as malhas executar Tools/import_herbarium.py com -RenderOffscreen. Depois de regenerar os mapas originais executar Tools/plant_herbarium.py com -NullRHI. Repetir num processo novo com -VerifyHerbarium para conferir os dois mapas sem gravar.

O processamento associa troncos sólidos às copas pela posição em centímetros. Os grupos originais ficam invisíveis e mantêm a colisão. Os postes finos continuam visíveis. A escolha de exemplar e orientação usa a cidade e a posição. Há cinco grupos HISM decorativos por mapa. A validação exige correspondência das posições e das variantes. A velocidade de renderização em áreas densas ainda não foi medida.
