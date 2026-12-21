# Alterna o salto A/B (Gesto 11 <-> GASP) na sessão Live aberta, sem consola.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
param([ValidateSet('Toggle','GASP','Gesture11')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Jump' }
if ($Now -notin "0","1") { throw "Sessão $($S.Id): esta compilação não tem Shadyport.Jump." }
$Want=switch ($Mode) { 'GASP' {'1'} 'Gesture11' {'0'} default { if ($Now -eq '1') {'0'} else {'1'} } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Jump'; value=$Want } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Jump' }
if ($Got -ne $Want) { throw "A sessão $($S.Id) não mudou de gesto." }
$Label=if ($Got -eq '1') {'GASP'} else {'Gesto 11'}
Write-Host "Sessão $($S.Id) (porta $($S.Port)): salto = $Label"
