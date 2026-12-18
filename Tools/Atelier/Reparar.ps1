# Alterna apenas o gesto de reparação nas sessões Live do Shadyport.
param([ValidateSet('Toggle','GASP','GASPALS','Original')][string]$Mode='Toggle',[int]$Port=0)
$ErrorActionPreference='Stop'

$Sessions=@(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Win64-DebugGame.exe'" |
    Where-Object { $_.CommandLine -match ' -LiveCoding\b' -and $_.CommandLine -match 'Shadyport\.uproject' -and $_.CommandLine -match '-ModelContextProtocolPort=(\d+)' } |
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

if ($Port -and $Port -notin $Sessions.Port) { throw "Sem sessão Live na porta $Port." }
foreach ($S in $Sessions) {
    if ($Port -and $Port -ne $S.Port) { continue }
    $Name='Shadyport.RepairGASP'
    $Now=Invoke-Console $S.Port 'GetCVarValue' @{ name=$Name }
    if ($Now -notin '0','1') { throw "Sessão $($S.Id) sem a variante de reparação." }
    $LayerName='Shadyport.RepairLayers'
    $Layer=Invoke-Console $S.Port 'GetCVarValue' @{ name=$LayerName }
    if ($Mode -eq 'GASPALS' -and $Layer -notin '0','1') { throw "Sessão $($S.Id) sem as camadas da reparação." }
    $On=$Mode -in 'GASP','GASPALS' -or ($Mode -eq 'Toggle' -and $Now -eq '0')
    if ($Layer -in '0','1') {
        $Overlay=if ($Mode -eq 'GASPALS') {'1'} else {'0'}
        Invoke-Console $S.Port 'SetCVarValue' @{ name=$LayerName; value=$Overlay } | Out-Null
        if ((Invoke-Console $S.Port 'GetCVarValue' @{ name=$LayerName }) -ne $Overlay) { throw "Falha ao mudar as camadas na sessão $($S.Id)." }
    }
    $Value=if ($On) {'1'} else {'0'}
    Invoke-Console $S.Port 'SetCVarValue' @{ name=$Name; value=$Value } | Out-Null
    $Got=Invoke-Console $S.Port 'GetCVarValue' @{ name=$Name }
    if ($Got -ne $Value) { throw "A sessão $($S.Id) não mudou de gesto." }
    Write-Host "Sessão $($S.Id) — reparação $(if ($Mode -eq 'GASPALS') {'GASPALS'} elseif ($On) {'GASP'} else {'original'})"
}
