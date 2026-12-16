# Ladrão 1024 · Malha jogável

O jogador e o Mostruário usam `/Game/Shadyport/Pessoas/Ladrao1024/Alfaiataria/SK_Ladrao` através de `FugaPeople::MainMesh`. A seleção de personagens apresenta uma entrada. Os ficheiros anteriores `SK_Ladrao` e `SK_Ladrao1024` na pasta superior ficam fora dessa seleção. A versão estática `SM_Ladrao1024` serve de referência.

O ficheiro SK_Ladrao1024.fbx é uma reexportação da malha histórica /Game/Shadyport/Pessoas/Ladrao1024/SK_Ladrao1024 pelo Unreal 5.9. O FBX original não consta do Git. O hash de importação guardado no .uasset corresponde ao original. Para preparar a malha jogável, mantém o fluxo com SK_Ladrao.fbx descrito abaixo.

O original `Ladrao1024.glb` reúne o corpo Rodin Gen-2.5 High e a cabeça TRELLIS.2 1024. SHA-256 `03cd85e967922f661e85109a62f39584b21a45f87fb8e0f35e364ec32698e6d7`. Os pontos de referência e as coordenadas de textura do script de preparação correspondem a esta montagem.

## Preparação

O Blender separa cada manga pelos vincos da axila até à zona do punho. Mantém o topo do ombro ligado e reconstrói o interior com duas superfícies que partilham a costura debaixo do braço. Os novos triângulos reutilizam uma área de tecido amarelo nos mapas originais de cor, rugosidade, metal e normais. O script verifica a orientação, a área UV, o número de arestas abertas e os pesos. A difusão dos pesos segue as ligações da malha para evitar que o punho arraste o saco ou o fecho.

O FBX de origem em `Jogavel` tem 182 cm de altura e 259 762 triângulos. Mantém dois materiais, o esqueleto `SK_Mannequin` e a física `PA_Mannequin`. A importação no Unreal 5.9 reconstrói a pose de referência do FBX sem atualizar a pose do esqueleto partilhado.

## Reconstrução no Windows

Executar na raiz do FUGA com Blender 4.5 e Unreal 5.9. O projeto já inclui os materiais e as cinco texturas. Para os reconstruir de origem, correr primeiro `Tools/export_ladrao1024.py` no Blender e `Tools/import_ladrao1024.py` no Unreal. Se faltar `.artifacts/human-fuga/Manny.fbx`, usar `Tools/export_pessoas_rigs.py` no Unreal. Uma sessão com a malha carregada pode bloquear a reimportação no Windows.

```powershell
$ue = 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64'
blender -b --factory-startup --python-exit-code 1 -P Tools/rig_ladrao1024.py
& "$ue/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/import_ladrao_rig.py" -AllowCommandletRendering -unattended -NoLiveCoding
```

## Vestuário

A malha personalizável deriva do FBX jogável. Executar a preparação e a importação descritas em `VESTUARIO.md` depois de reconstruir a base. A versão original do rosto é a opção 06 sem deformação. O rosto anterior mantém-se. As peças começam sem acessórios até gravares a primeira combinação da coleção Cais.

Para reproduzir as miniaturas, executar o mapa Menu com `-game -FugaWardrobe -WardrobeTest -windowed -ResX=1280 -ResY=720 -RenderOffscreen` e indicar `-GalleryShots` e `-abslog` numa pasta nova em `output/`. Depois do resultado `WARDROBE_TEST PASS`, copiar `RostosLadrao.png` para `Assets/Interface/Bruma/` e executar `Tools/import_bruma_retrato.py` no Unreal com `FUGA_WARDROBE_PORTRAITS=1`.

## Verificação no motor

Com o módulo ShadyportEditor compilado, abrir o Mostruário em modo de jogo. Espaço reproduz a animação selecionada.

```powershell
& "$ue/UnrealEditor.exe" "$PWD/Shadyport.uproject" /Game/Shadyport/Maps/Menu -game -FugaInventory -FugaInspect=SK_Ladrao -LiveCoding
```

Para registar a corrida na Baía, o teste usa a personagem da partida com a câmara a acompanhá-la de três quartos até às costas. Grava dois segundos a 30 imagens por segundo. O modo de gravação termina em separado e não atribui um resultado ao teste de locomoção.

```powershell
$out = New-Item -ItemType Directory -Path "output/ladrao-$([guid]::NewGuid().ToString('N'))"
& "$ue/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" /Game/Shadyport/Maps/Baia -game -FugaWalkthrough -FugaLocomotionTest -FugaSprintCapture -UseFixedTimeStep -FPS=60 "-LocomotionShots=$($out.FullName)" -RenderOffscreen -windowed -ResX=1024 -ResY=640 -NoLiveCoding -NoSound -unattended "-abslog=$($out.FullName)/sprint.log"
```

Para verificar os 22 passos de locomoção com imagens, substituir `-FugaSprintCapture` por `-FugaCapture` e manter o passo fixo. Para medir em tempo real, retirar as opções de captura e de passo fixo. Na revisão de 14 de dezembro, passaram o Mostruário, a locomoção em tempo real sem capturas e os 22 passos com captura a 60 Hz fixos. Ao gravar PNG em tempo real, o teste voltou a exceder o limite de aceleração no passo 13. A aprovação visual continua em aberto.
