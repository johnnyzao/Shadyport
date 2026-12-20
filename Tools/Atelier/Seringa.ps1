# Alterna a seringa A/B (Original <-> GASPALS) na sessão Live aberta, sem consola.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
param([ValidateSet('Toggle','GASPALS','Original')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

. (Join-Path $PSScriptRoot 'Mcp.ps1')
$S=Select-ShadyportMcpSession -Port $Port -ForWrite

$Now=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Seringa' }
if ($Now -notin "0","1") { throw "Sessão $($S.Id): esta compilação não tem Shadyport.Seringa." }
$Want=switch ($Mode) { 'GASPALS' {'1'} 'Original' {'0'} default { if ($Now -eq '1') {'0'} else {'1'} } }
Invoke-ShadyportConsole $S 'SetCVarValue' @{ name='Shadyport.Seringa'; value=$Want } | Out-Null
$Got=Invoke-ShadyportConsole $S 'GetCVarValue' @{ name='Shadyport.Seringa' }
if ($Got -ne $Want) { throw "A sessão $($S.Id) não mudou de gesto." }
if ($Got -ne $Want) { throw "Falhou a troca na porta $($S.Port)." }
$Label=if ($Got -eq '1') {'GASPALS'} else {'Original'}
Write-Host "Sessão $($S.Id) (porta $($S.Port)): seringa = $Label"
