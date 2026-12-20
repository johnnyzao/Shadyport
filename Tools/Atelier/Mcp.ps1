# .\Tools\Atelier\Mcp.ps1 Sessions
# .\Tools\Atelier\Mcp.ps1 Get -Port 18592 -Name Shadyport.SlideGASP
param(
    [ValidateSet('Sessions','Get')][string]$McpAction='Sessions',
    [Alias('Port')][ValidateRange(1,65535)][int]$McpPort,
    [Alias('Name')][string]$McpName
)

function Get-ShadyportSession {
    $rootPath=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
    $roots=@($rootPath) + @((Get-Item -LiteralPath $rootPath).Target | Where-Object { $_ })
    $paths=foreach ($dir in $roots) { [regex]::Escape((Join-Path $dir 'Shadyport.uproject')) }
    $projectPattern='(?:^|\s)"?(?:' + ($paths -join '|') + ')"?(?=\s|$)'
    $processFilter="Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'"
    foreach ($process in Get-CimInstance Win32_Process -Filter $processFilter -ErrorAction Stop) {
        $command=$process.CommandLine
        if ($command -notmatch $projectPattern) { continue }
        $portFlag=[regex]::Match($command,'(?i)(?:^|\s)-ModelContextProtocolPort=(\d{1,5})(?=\s|$)')
        if (!$portFlag.Success) { continue }
        $sessionPort=[int]$portFlag.Groups[1].Value
        if ($sessionPort -lt 1 -or $sessionPort -gt 65535) { continue }
        [pscustomobject]@{
            Id=[int]$process.ProcessId
            Port=$sessionPort
            Live=($process.Name -eq 'UnrealEditor.exe' -and
                $command -match '(?:^|\s)-LiveCoding(?=\s|$)' -and
                $command -notmatch '(?:^|\s)-debug(?:game)?(?=\s|$)')
        }
    }
}

function Select-ShadyportMcpSession([int]$Port,[switch]$ForWrite) {
    if ($Port -lt 1 -or $Port -gt 65535) {
        throw 'Indica -Port. Usa Tools/Atelier/Mcp.ps1 Sessions para consultar as portas.'
    }
    $sessions=@(Get-ShadyportSession | Where-Object Port -eq $Port)
    if ($sessions.Count -ne 1) {
        throw "Esperava uma sessão deste projeto na porta $Port. Encontrei $($sessions.Count)."
    }
    $session=$sessions[0]
    if ($ForWrite -and !$session.Live) {
        throw "A porta $Port não pertence a uma sessão Live Development."
    }
    return $session
}

function Send-ShadyportMcpRequest([int]$Port,[string]$SessionId,[hashtable]$Body) {
    $headers=@{ Accept='application/json, text/event-stream' }
    if ($SessionId) { $headers['Mcp-Session-Id']=$SessionId }
    if ($Body.method -ne 'initialize') { $headers['MCP-Protocol-Version']='2025-06-18' }
    try {
        Invoke-WebRequest -UseBasicParsing -Method Post -Uri "http://127.0.0.1:$Port/mcp" -Headers $headers `
            -ContentType 'application/json' -Body ($Body | ConvertTo-Json -Depth 8 -Compress) `
            -MaximumRedirection 0 -TimeoutSec 10 -ErrorAction Stop
    } catch {
        throw "Pedido $($Body.method) falhou. $($_.Exception.Message)"
    }
}

function Read-ShadyportMcpResult($Response,[int]$Id) {
    if ($Response.Headers['Content-Type'] -like 'text/event-stream*') {
        $messages=@(foreach ($event in ($Response.Content -split '\r?\n\r?\n')) {
            $data=($event -split '\r?\n' | Where-Object { $_ -match '^data:' } |
                ForEach-Object { $_ -replace '^data: ?', '' }) -join "`n"
            if ($data) { ConvertFrom-Json -InputObject $data -ErrorAction Stop }
        })
    } else {
        $messages=@(ConvertFrom-Json -InputObject $Response.Content -ErrorAction Stop)
    }
    $reply=@($messages | Where-Object { $_.jsonrpc -eq '2.0' -and $_.id -eq $Id })
    if ($reply.Count -ne 1) { throw "Resposta JSON-RPC sem correspondência para o pedido $Id." }
    if ($reply[0].error) { throw "JSON-RPC $($reply[0].error.code) $($reply[0].error.message)" }
    if ($null -eq $reply[0].result) { throw "Resposta sem resultado para o pedido $Id." }
    return $reply[0].result
}

function Invoke-ShadyportConsole {
    param(
        [Parameter(Mandatory)]$Session,
        [Parameter(Mandatory)][ValidateSet('GetCVarValue','SetCVarValue')][string]$Tool,
        [Parameter(Mandatory)][hashtable]$Arguments
    )
    $port=[int]$Session.Port
    try {
        $current=Select-ShadyportMcpSession -Port $port -ForWrite:($Tool -eq 'SetCVarValue')
        $listeners=@(Get-NetTCPConnection -LocalPort $port -State Listen -ErrorAction Stop |
            Where-Object LocalAddress -in '127.0.0.1','0.0.0.0','::')
        if ($current.Id -ne $Session.Id -or !$listeners -or @($listeners | Where-Object OwningProcess -ne $Session.Id)) {
            throw 'O processo anunciado já não corresponde ao serviço MCP local.'
        }
        $init=Send-ShadyportMcpRequest $port '' @{
            jsonrpc='2.0'; id=1; method='initialize'
            params=@{ protocolVersion='2025-06-18'; capabilities=@{}; clientInfo=@{ name='shadyport-atelier'; version='1' } }
        }
        $negotiated=Read-ShadyportMcpResult $init 1
        if ($negotiated.protocolVersion -ne '2025-06-18') {
            throw "Versão MCP incompatível ($($negotiated.protocolVersion))."
        }
        $sessionId=[string]@($init.Headers['Mcp-Session-Id'])[0]
        Send-ShadyportMcpRequest $port $sessionId @{ jsonrpc='2.0'; method='notifications/initialized' } | Out-Null
        $response=Send-ShadyportMcpRequest $port $sessionId @{
            jsonrpc='2.0'; id=2; method='tools/call'
            params=@{ name='call_tool'; arguments=@{ toolset_name='Engine.ConsoleSubsystem'; tool_name=$Tool; arguments=$Arguments } }
        }
        $result=Read-ShadyportMcpResult $response 2
        $content=@($result.content | Where-Object type -eq 'text')
        if ($result.isError) { throw "Ferramenta Unreal devolveu um erro. $($content.text -join ' ')" }
        if ($content.Count -ne 1) { throw 'A ferramenta Unreal não devolveu um único resultado de texto.' }
        $value=ConvertFrom-Json -InputObject $content[0].text -ErrorAction Stop
        return $value.returnValue
    } catch {
        throw "MCP $Tool na porta $port (PID $($Session.Id)) falhou. $($_.Exception.Message)"
    }
}

if ($MyInvocation.InvocationName -ne '.') {
    $ErrorActionPreference='Stop'
    if ($McpAction -eq 'Sessions') {
        Get-ShadyportSession
    } else {
        if (!$McpName) { throw 'Indica -Name com o nome da variável.' }
        $target=Select-ShadyportMcpSession -Port $McpPort
        Invoke-ShadyportConsole $target 'GetCVarValue' @{ name=$McpName }
    }
}
