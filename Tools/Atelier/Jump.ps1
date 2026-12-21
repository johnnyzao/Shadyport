# Toggles the A/B jump (Gesture 11 <-> GASP) in the open Live session, without a console.
# Uses the native MCP port of UE 5.9 that Tools/Shadyport.ps1 Live already connects.
param([ValidateSet('Toggle','GASP','Gesture11')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Jump' }
if ($Now -notin "0","1") { throw "Session $($S.Id): this build does not have Shadyport.Jump." }
$Want=switch ($Mode) { 'GASP' {'1'} 'Gesture11' {'0'} default { if ($Now -eq '1') {'0'} else {'1'} } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Jump'; value=$Want } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Jump' }
if ($Got -ne $Want) { throw "Session $($S.Id) did not change gesture." }
$Label=if ($Got -eq '1') {'GASP'} else {'Gesture 11'}
Write-Host "Session $($S.Id) (port $($S.Port)): jump = $Label"
