# Toggles only the plate gesture in the Shadyport Live sessions.
param([ValidateSet('Toggle','A','B')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

$Name='Shadyport.PlateB'
$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name=$Name }
if ($Now -notin '0','1') { throw "Session $($S.Id) has no plate variant." }
$On=$Mode -eq 'B' -or ($Mode -eq 'Toggle' -and $Now -eq '0')
$Value=if ($On) {'1'} else {'0'}
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name=$Name; value=$Value } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name=$Name }
if ($Got -ne $Value) { throw "Session $($S.Id) did not change gesture." }
Write-Host "Session $($S.Id) — plate $(if ($On) {'B · Arco'} else {'A · Original'})"
