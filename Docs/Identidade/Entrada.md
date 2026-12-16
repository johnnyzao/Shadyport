# Entrada · Tambor

Escolhida pelo jogador em 16 de dezembro de 2026, no [estudo da entrada 02](../../.runtime/previews/shadyport-entrada-02/index.html#tambor). Substitui a placa FU|GA e a bola de água.

![Balas a entrar, tiros, notas e menu](Entrada/Tambor.jpg)

Oito balas entram no tambor, uma por cada parte do arsenal que acaba de carregar: as sete armas e os pendentes. Cada tiro crava uma letra e solta notas. A moeda do Lookout sai do centro e vira-se para ser o O. O nome desliza até ao lugar do título do menu.

- A cena é 3D e corre no jogo: `Source/Shadyport/UI/ShadyportIntro.cpp`. O painel do menu só desenha a partir do nome completo.
- Qualquer tecla ou clique salta para o nome, assim que o arsenal estiver carregado.
- O logótipo Olhar é provisório. O nome SHADYPORT aparece só aqui e no título do menu. O projeto, o executável e os códigos de mira continuam Shadyport.

## Alterar as peças

Os originais estão em `Assets/Interface/Menu/Tambor`. Na raiz do Shadyport:

    blender -b -P Tools/export_tambor.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_tambor.py> -AllowCommandletRendering -unattended

Para rever sem abrir o jogo à mão, arranca `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportIntroProbe=<pasta>`. Guarda dez fotogramas por segundo e fecha no fim. Com `-ShadyportIntroSkip` ensaia o salto.

## Som

Os [sons da entrada](../../Assets/Interface/Menu/Tambor/Audio/README.md) seguem o relógio da animação: se o carregamento de uma arma demorar, o som da bala espera com ela. Pertencem ao volume **Interface**. Ao saltar a entrada, os sons em curso apagam-se e toca só o remate. A mistura foi aprovada pelo jogador. O [menu](Menu.md) continua a mesma linguagem.
