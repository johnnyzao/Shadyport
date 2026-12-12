[CmdletBinding()]
param([switch]$Build, [switch]$Review, [string]$EngineRoot = 'E:/EpicGames/UE_5.9')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'Fuga.uproject'
$bin = Join-Path $EngineRoot 'Engine/Binaries/Win64'
$dir = if ($Review) { Join-Path $root 'output/foz' } else { Join-Path $root '.artifacts/foz' }
New-Item $dir -ItemType Directory -Force | Out-Null
if ($Build) {
    $script = Join-Path $PSScriptRoot 'build_foz.py'
    $log = Join-Path $dir 'build.log'
    $argsBuild = '"{0}" -run=pythonscript -script="{1}" -Multiprocess -AllowCommandletRendering -unattended -nosplash -nop4 -NoSound -NoLiveCoding -abslog="{2}"' -f $project,$script,$log
    $p = Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList $argsBuild -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
    if ($p.ExitCode -or !(Select-String -Quiet -SimpleMatch 'FUGA_FOZ OK' $log) -or
        (Select-String -Quiet 'Failed to compile Material .*M_(Queda|Rua|Fumo)' $log)) {throw "Falha a gerar o mapa. Ver $log"}
}
if (!(Test-Path (Join-Path $root 'Content/Fuga/Maps/Foz.umap'))) {throw 'Usa -Build para gerar o mapa.'}
# Local input layer supplied to this window only. Never save bindings to PlayerInput.
$layer = Get-Content -Raw (Join-Path $root 'Config/DefaultInput.ini')
$layer += @'

[/Script/Engine.PlayerInput]
+DebugExecBindings=(Key=One,Command="BugItGo 24600 -11200 21300 -40 153 0")
+DebugExecBindings=(Key=Two,Command="BugItGo -12500 51700 6400 -18 -46 0")
+DebugExecBindings=(Key=Three,Command="BugItGo -12200 46300 13200 -24 49 0")
+DebugExecBindings=(Key=Four,Command="BugItGo -33500 84500 11400 -27 22 0")
+DebugExecBindings=(Key=Five,Command="BugItGo 22100 180600 47500 -43 -126 0")
+DebugExecBindings=(Key=Six,Command="BugItGo 2000 65000 134000 -89.9 11 0")
+DebugExecBindings=(Key=R,Command="BugItGo -19200 54500 11400 -19 -15 0")
+DebugExecBindings=(Key=LeftShift,Command="set FloatingPawnMovement MaxSpeed 11000 | OnRelease set FloatingPawnMovement MaxSpeed 3400")
+DebugExecBindings=(Key=Z,Command="set FloatingPawnMovement MaxSpeed 700 | OnRelease set FloatingPawnMovement MaxSpeed 3400")
'@
$name = if ($Review) {'Review'} else {'Voo'}
if ($Review) {
    $layer = $layer.Replace('CapturePermanently_IncludingInitialMouseDown','NoCapture')
    $layer = $layer.Replace('bEnableMouseSmoothing=False', @'
bEnableMouseSmoothing=False
+AxisConfig=(AxisKeyName="MouseX",AxisProperties=(DeadZone=0.0,Sensitivity=0.0,Exponent=1.0,bInvert=False))
+AxisConfig=(AxisKeyName="MouseY",AxisProperties=(DeadZone=0.0,Sensitivity=0.0,Exponent=1.0,bInvert=False))
'@)
    $layer += [Environment]::NewLine + ('+DebugExecBindings=(Key=J,Command="Shot filename={0}/frame.png -nosuffix")' -f $dir.Replace('\','/'))
    $layer += [Environment]::NewLine + (Get-Content -Raw (Join-Path $root 'Tests/FozViews.ini'))
}
if (!$Review) {
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=F,Command="BugItGo -8900 40800 930 5 -31 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=G,Command="BugItGo -3900 60800 820 3 154 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=M,Command="BugItGo -32920 111162 660 -10 144 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=B,Command="BugItGo -52634 66488 880 -1 -64 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=Seven,Command="BugItGo -47537 112844 8400 -20 26 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=Eight,Command="BugItGo -88500 58500 32000 -34 8 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=Nine,Command="BugItGo -74000 56100 9100 -27 20 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=C,Command="BugItGo -41600 68300 5600 -26 -158 0")'
    $layer += [Environment]::NewLine + '+DebugExecBindings=(Key=Zero,Command="BugItGo -52058 61112 960 -3 101 0")'
}
$ini = Join-Path $dir "$name.ini"
$layer | Set-Content -LiteralPath $ini -Encoding Ascii
$opts = '"{0}" /Game/Fuga/Maps/Foz -game -Multiprocess -windowed -nosplash -forcelogflush -NoSaveConfig -ModelContextProtocolPort=18697 -NoSteam -DefInputIni="{1}" -abslog="{2}" ' -f $project,$ini,(Join-Path $dir "$name.log")
$opts += '-ExecCmds="t.MaxFPS 60,set FloatingPawnMovement MaxSpeed 3400,set FloatingPawnMovement Acceleration 19000,set FloatingPawnMovement Deceleration 30000,DisableAllScreenMessages" '
if ($Review) {
    $opts = $opts.Replace('18697','18698')
    $opts += '-ini:Engine:[/Script/Engine.LocalPlayer]:AspectRatioAxisConstraint=AspectRatio_MaintainXFOV -NoVSync -NoLiveCoding -unattended -NoSound -NoAnalytics -ForceRes -ResX=1440 -ResY=1440 -WinX=5 -WinY=35'
} else {
    $opts += '-LiveCoding -ResX=1280 -ResY=800'
}
Start-Process (Join-Path $bin 'UnrealEditor.exe') -ArgumentList $opts -WorkingDirectory $root -WindowStyle Normal -PassThru

