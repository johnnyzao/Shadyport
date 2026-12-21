# Toggles the A/B syringe (Original <-> GASPALS) in the open Live session, without a console.
# Uses the native MCP port of UE 5.9 that Tools/Shadyport.ps1 Live already connects.
param([ValidateSet('Toggle','GASPALS','Original')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Syringe' }
if ($Now -notin "0","1") { throw "Session $($S.Id): this build does not have Shadyport.Syringe." }
$Want=switch ($Mode) { 'GASPALS' {'1'} 'Original' {'0'} default { if ($Now -eq '1') {'0'} else {'1'} } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Syringe'; value=$Want } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Syringe' }
if ($Got -ne $Want) { throw "Session $($S.Id) did not change gesture." }
if ($Got -ne $Want) { throw "The switch failed on port $($S.Port)." }
$Label=if ($Got -eq '1') {'GASPALS'} else {'Original'}
Write-Host "Session $($S.Id) (port $($S.Port)): syringe = $Label"
