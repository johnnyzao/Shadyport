# Poses em terceira pessoa · Unreal Engine 5.9

O visor corre no Chrome. Os dados de poses em poses.json e extra.json são amostras do modelo SK_Ladrao da Baía em terceira pessoa. As ligações interativas, o obstáculo e as combinações de teclas são estudos do browser. O vídeo do utilizador não faz parte da entrega.

## Origem e coordenadas

A captura usa a personagem local na Baía, a 60 Hz, sem primeira pessoa e sem o ajuste de proximidade a paredes. Cada frame inclui rotações absolutas em espaço do componente, na ordem XYZW, posição da bacia em centímetros, transformação do objeto e fase de locomoção. As peças visíveis na recarga estão no espaço local do objeto. O sufixo numérico distingue os filhos que partilham a malha. No início de reload e jump, o instante zero corresponde à última pose anterior. As restantes amostras foram calculadas pelo motor.

O ficheiro ref.json contém a hierarquia de referência de SK_Ladrao. Para conferir a transformação típica de cada item relativamente à mão direita, offsets.py usa Python com NumPy e SciPy, ref.json e os dois ficheiros de poses no diretório de trabalho. grips.json contém as medianas dessas medições. Os auxiliares de torção das pernas não controlam a camada dos braços.

## Repetir a extração num projeto descartável

É necessária a versão do FUGA com o Gesto 11 de 15 de dezembro de 2026, os assets em Content, Python e as ferramentas C++ do Unreal 5.9. O script preparar.py cria uma cópia isolada do código e configuração em output/g11-poses-repro. Recusa reutilizar uma pasta existente. Os ficheiros .inl são instrumentos de ensaio exclusivos dessa cópia. Não os instalar no jogo.

Na raiz do FUGA, em PowerShell, executar

```powershell
$kit = "$PWD/output/gesto-11/itens/captura"
python "$kit/preparar.py"
if ($LASTEXITCODE -ne 0) { throw 'Preparação interrompida' }
$dir = "$PWD/output/g11-poses-repro"
New-Item -ItemType Junction -Path "$dir/Content" -Target "$PWD/Content"
$ue = 'E:/EpicGames/UE_5.9/Engine'
& "$ue/Build/BatchFiles/Build.bat" FugaEditor Win64 Development "-Project=$dir/Fuga.uproject" -WaitMutex -NoHotReloadFromIDE -NoDebugInfo
if ($LASTEXITCODE -ne 0) { throw 'Compilação interrompida' }
Push-Location $dir
try {
    foreach ($extra in @('', '-Extra11')) {
        $argsUE = "`"$dir/Fuga.uproject`" /Game/Fuga/Maps/Baia -game -NoLiveCoding -NoSteam -NoSound -nosplash -unattended -NoAnalytics -multiprocess -FugaMotionCheck -FugaTraining -nullrhi -benchmark -fps=60 $extra"
        Start-Process -FilePath "$ue/Binaries/Win64/UnrealEditor.exe" -ArgumentList $argsUE -WindowStyle Hidden -Wait
    }
    python "$kit/finalizar.py"
} finally { Pop-Location }
```

A cópia produz poses.json e extra.json. O diretório Content é uma ligação aos dados originais. Antes de limpar a cópia, desligar apenas a junção Content sem percorrer o seu conteúdo. A reprodução das poses no browser usa os ficheiros já fornecidos e dispensa a compilação.
