# Alterna a locomoção A/B (Gesto 11 <-> GASP) na sessão Live aberta, sem consola. A arma vai sempre para cima.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
param([ValidateSet('Toggle','GASP','Gesture11')][string]$Mode='Toggle',
      [ValidateSet(-1,0,1)][int]$Agachado=-1,[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

# -Agachado 1/0 changes only the crouch study, preserving gait and weapon preferences.
if ($Agachado -ge 0) {
    Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.CrouchGASP'; value="$Agachado" } | Out-Null
    $Value=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.CrouchGASP' }
    if ("$Value" -ne "$Agachado") { throw "CrouchGASP indisponível na sessão $($S.Id)" }
    Write-Host "Sessão $($S.Id) · CrouchGASP = $Value"
    return
}
$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Locomotion' }
if ($Now -notin "0","1") { throw "Sessão $($S.Id): esta compilação não tem Shadyport.Locomotion." }
$On=switch ($Mode) { 'GASP' {$true} 'Gesture11' {$false} default { $Now -ne '1' } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Locomotion'; value=$(if ($On) {'1'} else {'0'}) } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Locomotion' }
if ([string]$Got -ne [string][int]$On) { throw "A sessão $($S.Id) não mudou a locomoção." }
$Label=if ($Got -eq '1') {'GASP'} else {'Gesto 11'}
Write-Host "Sessão $($S.Id) (porta $($S.Port)): locomoção = $Label"
