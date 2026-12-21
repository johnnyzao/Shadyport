# Entrada · Tambor

Escolhida pelo jogador em 16 de dezembro de 2026, no [estudo da entrada 02](../../.runtime/previews/shadyport-entrada-02/index.html#tambor). Substitui a placa FU|GA e a bola de água.

![Balas a entrar, tiros, notas e menu](Entry/Drum.jpg)

Oito balas entram no tambor, uma por cada parte do arsenal que acaba de carregar: as sete armas e os pendentes. Cada tiro crava uma letra e solta notas. A moeda do Lookout sai do centro e vira-se para ser o O. O nome desliza até ao lugar do título do menu.

- A cena é 3D e corre no jogo: `Source/Shadyport/UI/ShadyportIntro.cpp`. O painel do menu só desenha a partir do nome completo.
- Qualquer tecla ou clique salta para o nome, assim que o arsenal estiver carregado.
- O logótipo Olhar é provisório. O nome SHADYPORT aparece só aqui e no título do menu. O projeto, o executável e os códigos de mira continuam Shadyport.

## Alterar as peças

Os originais estão em `Assets/Interface/Menu/Drum`. Na raiz do Shadyport:

    blender -b -P Tools/export_drum.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_drum.py> -AllowCommandletRendering -unattended

Para rever sem abrir o jogo à mão, arranca `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportIntroProbe=<pasta>`. Guarda dez fotogramas por segundo e fecha no fim. Com `-ShadyportIntroSkip` ensaia o salto.

## Som

Os [sons da entrada](../../Assets/Interface/Menu/Drum/Audio/README.md) seguem o relógio da animação: se o carregamento de uma arma demorar, o som da bala espera com ela. Pertencem ao volume **Interface**. Ao saltar a entrada, os sons em curso apagam-se e toca só o remate. A mistura foi aprovada pelo jogador. O [menu](Menu.md) continua a mesma linguagem.

## Ficha · primeira entrada

Na primeira entrada de um perfil, antes do Tambor, corre a cinemática **Ficha na esquadra**, aprovada pelo jogador a 18 de dezembro de 2026 na [preview](../../.runtime/previews/shadyport-ficha-01/index.html) com a música 2. O plano da saída passa diretamente para o Tambor, que é o ecrã de carregamento. O carimbo final do estudo foi retirado.

- O filme é renderizado no Blender (Cycles), com o corpo animado no Clay Graph, e toca a partir de `Content/Movies/Ficha.mp4` com o plugin Electra. O código está em `Source/Shadyport/UI/ShadyportBooking.cpp`.
- O nome fica gravado na placa. O `Ficha.mp4` tem em cima o filme e em baixo o passe de coordenadas da caixa do nome, renderizado no Blender com a mesma câmara, desfoque, *motion blur* e distorção de lente. O material `M_FichaFilme` lê o nome em `RT_FichaNome` nessas coordenadas, pixel a pixel, e pinta-o com a luz da placa. Assim, o nome mexe com a placa e fica atrás dos dedos.
- Os scripts estão em `Tools/Booking/`. Para refazer o filme, corre `stmap.py` no `ficha.blend` da cena, que fica só local porque usa a personagem do Humanoit, e depois `assemble_film.py`: os fotogramas são gerados em Python e a codificação é feita no Blender. Recria os assets com `booking_material.py` (`UnrealEditor-Cmd … -run=pythonscript -AllowCommandletRendering`). O vídeo tem 1280×1200: em cima o filme e em baixo seis painéis de 426×240 (u grosseiro, v, cobertura, duas ondas triangulares em quadratura e um cinzento de referência para o sRGB).
- O jogo desenha por cima as legendas, a ficha da sala e o flash.
- O filme para na placa até o nome cumprir a regra das nametags (3 a 10 letras, números, `_` ou `-`). O nome fica em `Saved/Ficha.ini` e passa a ser o nome sugerido na página da Guilda. Com `Done=1`, a cinemática não volta a aparecer. Esc salta até ao nome e, depois de assinar, até ao fim.
- Os sons ficam em `Assets/Interface/Booking/Audio`, com créditos do ElevenLabs. Importam-se com `UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/Booking/import_booking.py> -unattended` e ficam no volume **Interface**.
- Para rever sem alterar o perfil, arranca `/Game/Shadyport/Maps/Menu -game -ShadyportFichaProbe=<pasta>`. Guarda duas capturas por segundo, assina «Barqueiro», mostra a passagem para o Tambor e fecha o jogo. `-ShadyportFicha` força a cinemática e `-NoShadyportFicha` salta-a.

## Entrada prevista

**Especificação de 19 de dezembro de 2026, pendente de integração.** A Ficha descrita acima continua a ser a referência da raiz até à mudança de percurso.

Sem nome válido, o percurso abre o Vestuário. Cria um civil, escolhe a máscara e usa **Escolher nome**. Escreve de 3 a 10 caracteres (letras, algarismos, `_` ou `-`). Podes voltar ao visual antes de confirmar em **Criar personagem**. A primeira opção serve de predefinição, incluindo nos visuais antigos. Podes mudar a escolha no editor. A máscara faz parte do visual, não ocupa espaço nem pode ser comprada, perdida ou saqueada. O servidor decide se está posta em cada visita à Bahia.

A [chegada prevista](../Future/Prompt-Arrival-Cinematic.md) usa a personagem criada numa cena de 20 a 30 segundos em tempo real no Unreal. Podes saltá-la. Termina no [lobby da Porta Sul](../OpenBay.md#percurso-previsto), sem passar pelo menu. Ksum Nole entrega o Bica na primeira conversa. Nas sessões seguintes, o jogo principal começa na casa, se já a compraste, ou no lobby.

**Estado da integração.** Na versão em integração, um nome válido dispensa a criação e a Ficha fica reservada à revisão explícita. A cinemática definitiva tem uma entrega separada. A transição provisória do lobby pode ser saltada com Esc ou Espaço e respeita a marca de chegada já vista. O estudo alternativo da chegada fica fora do jogo. O campo da máscara no visual é independente dessa troca. As personagens de rua e máscaras abrangidas pela licença do Humanoit ficam fora do pacote Windows enquanto a restrição vigorar.
