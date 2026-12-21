# Toggles the A/B locomotion (Gesture 11 <-> GASP) in the open Live session, without a console. The weapon always goes up.
# Uses the native MCP port of UE 5.9 that Tools/Shadyport.ps1 Live already connects.
param([ValidateSet('Toggle','GASP','Gesture11')][string]$Mode='Toggle',
      [ValidateSet(-1,0,1)][int]$Agachado=-1,[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

# -Agachado 1/0 changes only the crouch study, preserving gait and weapon preferences.
if ($Agachado -ge 0) {
    Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.CrouchGASP'; value="$Agachado" } | Out-Null
    $Value=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.CrouchGASP' }
    if ("$Value" -ne "$Agachado") { throw "CrouchGASP unavailable in session $($S.Id)" }
    Write-Host "Session $($S.Id) · CrouchGASP = $Value"
    return
}
$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Locomotion' }
if ($Now -notin "0","1") { throw "Session $($S.Id): this build does not have Shadyport.Locomotion." }
$On=switch ($Mode) { 'GASP' {$true} 'Gesture11' {$false} default { $Now -ne '1' } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Locomotion'; value=$(if ($On) {'1'} else {'0'}) } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Locomotion' }
if ([string]$Got -ne [string][int]$On) { throw "Session $($S.Id) did not change locomotion." }
$Label=if ($Got -eq '1') {'GASP'} else {'Gesture 11'}
Write-Host "Session $($S.Id) (port $($S.Port)): locomotion = $Label"
