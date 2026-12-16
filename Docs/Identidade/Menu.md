# Menu, Definições e mapa · Tambor

Pedido pelo jogador em 16 de dezembro de 2026: levar a linguagem da [entrada](Entrada.md) para o menu, as Definições e o mapa. A fotografia da baía mantém-se. **Por aprovar em jogo.**

![Menu, disparo para as Definições, separadores, cano do mapa, destino e Definições em partida](Entrada/Menu.jpg)

- **Tambor.** É o centro do menu. Cada linha tem uma câmara e o tambor roda até ela. A escolha é uma bala dourada. Confirmar dispara-a: clarão, rasto, notas e a página nova.
- **Páginas.** O título é acompanhado por um tambor pequeno. Nas Definições, a bala desliza até ao separador. Comutadores e barras usam a base da bala. O painel é o mesmo no menu e em partida.
- **Mapa.** Abre pelo cano da arma e fecha-se sobre o destino ao entrar. Os destinos são moedas e o escolhido fica no centro de um tambor.
- **Cores.** O dourado `#FFC01A` é o foco no menu, nas Definições, no mapa, nas lojas, no inventário de administrador e no [HUD da partida](HUD.md). O Ciano Sinal fica para as placas do colete. A lima marca teclas alteradas e a laranja os avisos.
- **Letra.** Segue a [Contentor](Tipografia.md). As teclas úteis aparecem em baixo, cada uma na sua caixa.

## Som

`ShadyportSfx::Menu` escolhe entre navegar, mudar de secção, ajustar, ligar, voltar, escolher um destino e disparar. A lista está no [LEIA-ME dos sons](../../Assets/Interface/Menu/Tambor/Audio/README.md). As lojas e o Menu de Administrador usam os mesmos. Pertencem ao volume **Interface**.

## Alterar e rever

O desenho partilhado está em `Source/Shadyport/UI/ShadyportTambor.h/.cpp` e as posições das linhas em `ShadyportMenu.h`. As imagens do tambor, da moeda e da bala saem das peças da entrada:

    blender -b -P Tools/render_tambor_ui.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_tambor_ui.py> -unattended

Para rever o movimento, arranca `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportMenuProbe=<pasta>`. Percorre o menu, as Definições e o mapa, guarda vinte fotogramas por segundo e fecha no fim.
