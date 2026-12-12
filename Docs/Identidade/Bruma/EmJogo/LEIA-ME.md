# FUGA · Bruma no Unreal Engine 5.9

A referência aprovada é a Baía aberta. A galeria Estaleiro mostra fotogramas do jogo a 1600 × 900 e da simulação Doca 09 a 1152 × 720. “Original” mostra a proposta 05 aprovada. Escolhe “Bruma” para comparar a mesma cena na Varanda. A posição é uma condição do teste. O tempo, a vida, os colegas e o equipamento são valores da partida.

## Experimentar

- No visor, M abre a carta. Clica num ponto ou coloca lá o cursor e prime Y para marcar, clica de novo para apagar e regressa com M. O ponto que colocas na página é local e acompanha o minimapa durante 20 segundos. Em Coleção, “No mapa” e “Na rua” mostram os marcadores desenhados pelo Unreal.
- A roda amplia a imagem. As setas percorrem as capturas, Q mostra a troca, Y mostra o ping nativo, Tab abre as classificações e Esc mostra as definições. Os botões no visor mudam de captura. As preferências do jogo são editadas no Unreal.
- No jogo, prime Y ou o botão central do rato para marcar. Em Definições → Controlos · Ping podes escolher um botão lateral. Com o mapa aberto, usa o botão de ping ou o clique esquerdo.

- O botão Arsenal percorre o catálogo da Doca 07 e as capturas da Doca 09 com uma, três e dez escolhas. Prime K para alternar entre o inventário e os atalhos da Doca 09. O inventário e a partida mostram momentos diferentes da simulação.

## Reproduzir as capturas

Este arquivo contém as fontes do HUD e dos pings, a carta importável com o respetivo gerador, as fontes tipográficas, os testes e o código do visor. As capturas encontram-se em cenas/ junto ao index.html da galeria. A pasta Visor/ do ZIP é a fonte editável da página e usa essa mesma pasta cenas/ e os ficheiros WOFF2 da galeria.

A reprodução no motor requer a raiz do projeto FUGA, o módulo FugaEditor Win64 DebugGame e Unreal Engine 5.9. O ZIP documenta a alteração no próprio projeto. Mantém as restantes dependências do FUGA, incluindo os níveis /Game/Fuga/Maps/Baia e /Game/Fuga/Maps/Treino, as malhas, os materiais, as animações e a iluminação desses níveis. O HUD usa a câmara da personagem e a da Doca 07. Os testes usam perfis isolados, sem afetar as preferências do jogador.

A partir da raiz do FUGA, em PowerShell, com o módulo compilado, executa

```powershell
./Tests/HUD.ps1 -DebugGame -City -CaptureDirectory Bruma/Baia -Width 1600 -Height 900
./Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30 -Width 1600 -Height 900 -CaptureDirectory Bruma/Arsenal
python -B Tests/loja_doca09.py --capture Bruma/Doca09
python -B Tests/bruma_pings.py
```

As imagens ficam em output/Bruma/. A galeria usa os PNG da Baía em cenas/baia, o ficheiro Arsenal/model-1-rest.png como cenas/shortcuts.png e a referência histórica em cenas/referencia.jpg. Os valores da partida podem mudar entre execuções. Da Doca 09 são usados dueto.png, inventario.png e atalhos.png. A carta já está importada. Para a regenerar usa python -B Tools/hud_baia.py --bruma e executa Tools/import_hud.py no UnrealEditor-Cmd com -BrumaChart.

Os dados de rede são do teste local com três processos, sem jogadores externos. Na cidade há patrulha comum, e os perfis de ladrão e civil ainda não têm grupos.