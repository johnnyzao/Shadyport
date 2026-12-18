# Alterna a locomoção A/B (Gesto 11 <-> GASP) e o porte da arma na sessão Live aberta, sem consola.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
#   .\Tools\Atelier\Locomocao.ps1               alterna locomoção e porte juntos
#   .\Tools\Atelier\Locomocao.ps1 GASP          força o GASP e a pistola em cima (em revisão)
#   .\Tools\Atelier\Locomocao.ps1 Gesto11       volta ao aprovado (Gesto 11, rifle em baixo, pistola com uma mão)
#   .\Tools\Atelier\Locomocao.ps1 GASP -Porte 1 GASP sem a pistola em cima; -Porte 0 volta ao porte antigo com uma mão
#   .\Tools\Atelier\Locomocao.ps1 GASP -Baixo 30 -Alto 80   ângulos da rifle e da pistola, em graus
param([ValidateSet('Toggle','GASP','Gesto11')][string]$Mode='Toggle',
      [ValidateSet(-1,0,1,2)][int]$Porte=-1, [double]$Baixo=-1, [double]$Alto=-1)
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
    $Init=Invoke-Mcp $Port $null @{ jsonrpc='2.0'; id=1; method='initialize'; params=@{ protocolVersion='2025-06-18'; capabilities=@{}; clientInfo=@{ name='locomocao'; version='1' } } }
    $Sid=$Init.Headers['Mcp-Session-Id']; if ($Sid -is [array]) { $Sid=$Sid[0] }
    Invoke-Mcp $Port $Sid @{ jsonrpc='2.0'; method='notifications/initialized' } | Out-Null
    $R=Invoke-Mcp $Port $Sid @{ jsonrpc='2.0'; id=2; method='tools/call'; params=@{ name='call_tool'; arguments=@{ toolset_name='Engine.ConsoleSubsystem'; tool_name=$Tool; arguments=$Arguments } } }
    $Text=($R.Content | ConvertFrom-Json).result.content[0].text
    ($Text | ConvertFrom-Json).returnValue
}

foreach ($S in $Sessions) {
    $Now=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Locomocao' }
    if ($null -eq $Now) { Write-Warning "Sessão $($S.Id): esta compilação não tem Shadyport.Locomocao."; continue }
    $On=switch ($Mode) { 'GASP' {$true} 'Gesto11' {$false} default { $Now -ne '1' } }
    $Style=if ($Porte -ge 0) { $Porte } elseif ($On) { 2 } else { 1 }
    Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.Locomocao'; value=$(if ($On) {'1'} else {'0'}) } | Out-Null
    Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.Porte'; value="$Style" } | Out-Null
    if ($Baixo -ge 0) { Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.PorteBaixo'; value="$Baixo" } | Out-Null }
    if ($Alto -ge 0) { Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.PorteAlto'; value="$Alto" } | Out-Null }
    $Got=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Locomocao' }
    $Hold=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Porte' }
    $Low=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.PorteBaixo' }
    $High=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.PorteAlto' }
    $Label=if ($Got -eq '1') {'GASP'} else {'Gesto 11'}
    $HoldLabel=switch ($Hold) { '1' {"rifle em baixo ($Low°, aprovado), pistola com uma mão"} '2' {"rifle em baixo ($Low°), pistola em cima ($High°, em revisão)"} default {'uma mão (antigo)'} }
    Write-Host "Sessão $($S.Id) (porta $($S.Port)): locomoção = $Label, porte = $HoldLabel"
}
