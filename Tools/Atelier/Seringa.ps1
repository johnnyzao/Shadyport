# Alterna a seringa A/B (Original <-> GASPALS) na sessão Live aberta, sem consola.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
#   .\Tools\Atelier\Seringa.ps1          alterna
#   .\Tools\Atelier\Seringa.ps1 GASPALS     força a GASPALS (1)
#   .\Tools\Atelier\Seringa.ps1 Original  força a original (0)
param([ValidateSet('Toggle','GASPALS','Original')][string]$Mode='Toggle')
$ErrorActionPreference='Stop'

$Sessions=@(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" |
    Where-Object { $_.CommandLine -match 'Shadyport\.uproject' -and $_.CommandLine -match '-ModelContextProtocolPort=(\d+)' } |
    ForEach-Object { [pscustomobject]@{ Id=$_.ProcessId; Port=[int]([regex]::Match($_.CommandLine,'-ModelContextProtocolPort=(\d+)').Groups[1].Value) } })
if (-not $Sessions) { throw 'Nenhuma sessão Live do Shadyport com MCP aberta. Abre com .\Tools\Shadyport.ps1 Live -Patio' }

function Invoke-Mcp([int]$Port,[string]$Sid,[hashtable]$Body) {
    $H=@{ Accept='application/json, text/event-stream' }
    if ($Sid) { $H['Mcp-Session-Id']=$Sid }
    Invoke-WebRequest -UseBasicParsing -Method Post -Uri "http://127.0.0.1:$Port/mcp" -Headers $H `
        -ContentType 'application/json' -Body ($Body | ConvertTo-Json -Depth 8 -Compress) -TimeoutSec 10
}
function Invoke-Console([int]$Port,[string]$Tool,[hashtable]$Arguments) {
    $Init=Invoke-Mcp $Port $null @{ jsonrpc='2.0'; id=1; method='initialize'; params=@{ protocolVersion='2025-06-18'; capabilities=@{}; clientInfo=@{ name='seringa'; version='1' } } }
    $Sid=$Init.Headers['Mcp-Session-Id']; if ($Sid -is [array]) { $Sid=$Sid[0] }
    Invoke-Mcp $Port $Sid @{ jsonrpc='2.0'; method='notifications/initialized' } | Out-Null
    $R=Invoke-Mcp $Port $Sid @{ jsonrpc='2.0'; id=2; method='tools/call'; params=@{ name='call_tool'; arguments=@{ toolset_name='Engine.ConsoleSubsystem'; tool_name=$Tool; arguments=$Arguments } } }
    $Text=($R.Content | ConvertFrom-Json).result.content[0].text
    ($Text | ConvertFrom-Json).returnValue
}

foreach ($S in $Sessions) {
    $Now=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Seringa' }
    if ($null -eq $Now) { Write-Warning "Sessão $($S.Id): esta compilação não tem Shadyport.Seringa."; continue }
    $Want=switch ($Mode) { 'GASPALS' {'1'} 'Original' {'0'} default { if ($Now -eq '1') {'0'} else {'1'} } }
    Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.Seringa'; value=$Want } | Out-Null
    $Got=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Seringa' }
    if ($Got -ne $Want) { throw "Falhou a troca na porta $($S.Port)." }
    $Label=if ($Got -eq '1') {'GASPALS'} else {'Original'}
    Write-Host "Sessão $($S.Id) (porta $($S.Port)): seringa = $Label"
}
