# Shadyport · Caldeira

Para testar a integração com personagens no Shadyport, abre [Shadyport - Caldeira na Baia](../../Docs/Organizacao-FUGA.md#atalhos-técnicos). Consulta os [controlos da Doca 09](../../Docs/BaiaAberta.md#caldeira). As instruções abaixo dizem respeito à sala original.

Estudo jogável isolado para Unreal Engine 5.9 em Windows. A pasta Tools/Caldeira é um projeto de revisão dentro da raiz Shadyport. Usa o mapa vazio /Engine/Maps/Entry e constrói o cais, a iluminação, o marcador e a câmara em Bancada.cpp. Não requer uma cópia da Baía. O estudo não altera o pacote do Shadyport, o inventário de partida, a rede ou as regras de pontuação.

## Abrir

1. Extrai o kit inteiro, preservando Tools e Assets lado a lado. Precisas do Unreal 5.9, Visual Studio 2022 com as ferramentas C++ para jogos e o SDK do Windows.
2. Em PowerShell, na pasta Tools/Caldeira, executa `./Caldeira.ps1 Compilar`. Se a instalação não estiver registada, acrescenta `-EngineRoot 'E:/EpicGames/UE_5.9'` com a tua pasta do Unreal. O mesmo parâmetro funciona nos outros comandos.
3. Executa `./Caldeira.ps1 Jogar`. Para editar os materiais e inspecionar as malhas, abre Caldeira.uproject depois de compilar. A sala aparece em modo de jogo.
4. De 1 a 7 selecionas Névoa, Sismo, Lume, Breu, Farol, Alga ou Eco. Cada escolha repete o lançamento. R reinicia, Espaço pausa, M desliga ou liga o som, Esc fecha a sala. Na Névoa, T abre um corte e H provoca uma explosão. Se a nuvem já se desfez, o ensaio repõe a nuvem. O vídeo da galeria permite selecionar as mesmas três situações em capturas com temporização fixa.

## Reproduzir a captura

O kit inclui os recursos UE prontos em Content/Caldeira. Só precisas de importar se alterares os originais. A partir de Tools/Caldeira, com Python 3 e `python -m pip install numpy scipy Pillow imageio-ffmpeg`:

- Os sete pares FBX e GLB e a paleta estão em Assets/Granadas/Caldeira/Modelos. Para regenerar as malhas no Shadyport, usa o [MCP do Blender Lab](../../Docs/Organizacao-FUGA.md#blender-mcp) com o código de `modelos.py`.
- `python sons.py` volta a sintetizar o áudio original, sem amostras externas, em PCM mono a 44,1 kHz.
- `./Caldeira.ps1 Importar` importa FBX e WAV, atribui materiais mate e constrói o material volumétrico a partir de mare.hlsl. As cores vêm da paleta, sem texturas externas. Fecha a instância da Caldeira antes de voltar a importar ou compilar.
- `./Caldeira.ps1 Teste` percorre as teclas na sala renderizada. Para repetir os renders e a mistura de revisão, usa `./Caldeira.ps1 Captar -Destino 'output/caldeira-captura-01'`. Escolhe uma nova subpasta por execução na raiz do Shadyport. A captura contém 48 ângulos, perfil e topo por peça e nove clips de 6 s a 24 fps. O áudio da galeria usa os mesmos WAV sincronizados com os instantes da simulação. O som nativo é reproduzido pelo Unreal.
- A escala na inspeção é normalizada por peça. No cais as peças surgem ampliadas para se distinguirem no enquadramento isométrico. Os ficheiros importáveis mantêm as proporções de origem.

## Ensaio proposto

A ideia do corte e recomposição vem da referência ao CS2 descrita pelo jogador. O código, a arte e o áudio são originais. O objetivo é conseguir distinguir um corte estreito de uma abertura ampla e ver a nuvem regressar antes da dissipação final. Compara o alvo no mesmo enquadramento em Fumo, + Tiro e + HE. Se as aberturas parecerem iguais ou apagarem permanentemente a nuvem, o teste falhou.

O shader integra densidade volumétrica ao longo da direção isométrica fixa. Usa ruído tridimensional, deriva, limite do piso e duas zonas de menor densidade que encolhem com o tempo. O campo está calibrado para este cais e esta câmara. A trajetória e os ressaltos da sala são animados para comparação. O conceito foi aprovado pelo jogador. As colisões, a interação com personagens e a replicação são testadas no projeto principal, na Baía e na Doca 09.

