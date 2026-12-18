# Alterna a locomoção A/B (Gesto 11 <-> GASP) na sessão Live aberta, sem consola. A arma vai sempre para cima.
# Usa a porta MCP nativa do UE 5.9 que o Tools/Shadyport.ps1 Live já liga.
#   .\Tools\Atelier\Locomocao.ps1               alterna a locomoção
#   .\Tools\Atelier\Locomocao.ps1 GASP          força o GASP
#   .\Tools\Atelier\Locomocao.ps1 Gesto11       volta ao aprovado (Gesto 11)
param([ValidateSet('Toggle','GASP','Gesto11')][string]$Mode='Toggle',
      [ValidateSet(-1,0,1)][int]$Agachado=-1)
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
    # -Agachado 1/0 changes only the crouch study, preserving gait and weapon preferences.
    if ($Agachado -ge 0) {
        Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.CrouchGASP'; value="$Agachado" } | Out-Null
        $Value=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.CrouchGASP' }
        if ("$Value" -ne "$Agachado") { throw "CrouchGASP indisponível na sessão $($S.Id)" }
        Write-Host "Sessão $($S.Id) · CrouchGASP = $Value"
        continue
    }
    $Now=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Locomocao' }
    if ($null -eq $Now) { Write-Warning "Sessão $($S.Id): esta compilação não tem Shadyport.Locomocao."; continue }
    $On=switch ($Mode) { 'GASP' {$true} 'Gesto11' {$false} default { $Now -ne '1' } }
    Invoke-Console $S.Port 'SetCVarValue' @{ name='Shadyport.Locomocao'; value=$(if ($On) {'1'} else {'0'}) } | Out-Null
    $Got=Invoke-Console $S.Port 'GetCVarValue' @{ name='Shadyport.Locomocao' }
    $Label=if ($Got -eq '1') {'GASP'} else {'Gesto 11'}
    Write-Host "Sessão $($S.Id) (porta $($S.Port)): locomoção = $Label"
}
