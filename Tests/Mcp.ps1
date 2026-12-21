$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$atelier=Join-Path $root 'Tools/Atelier'
. (Join-Path $atelier 'Mcp.ps1')

function Assert-McpFailure([scriptblock]$Operation,[string]$Expected) {
    try { & $Operation | Out-Null }
    catch {
        if ($_.Exception.Message -like "*$Expected*") { return }
        throw
    }
    throw "Expected failure containing $Expected."
}

$project=Join-Path $root 'Shadyport.uproject'
$other=Join-Path $root 'output/copias/1/Shadyport.uproject'
function Get-CimInstance {
    [CmdletBinding()]
    param($ClassName,$Filter)
    foreach ($row in @(
        @(101,'UnrealEditor.exe',$project,18592,'-LiveCoding -game'),
        @(102,'UnrealEditor-Cmd.exe',$project,18591,'-server'),
        @(103,'UnrealEditor.exe',$other,18593,'-LiveCoding -game')
    )) {
        [pscustomobject]@{
            ProcessId=$row[0]
            Name=$row[1]
            CommandLine='"{0}" "{1}" -ModelContextProtocolPort={2} {3}' -f $row[1],$row[2],$row[3],$row[4]
        }
    }
}

$mockState=@{ owner=101 }
function Get-NetTCPConnection {
    [CmdletBinding()]
    param($LocalPort,$State)
    [pscustomobject]@{ LocalAddress='127.0.0.1'; OwningProcess=$mockState.owner }
}

$mockState.calls=[System.Collections.Generic.List[string]]::new()
$mockState.value='1'
$mockState.rejectCall=$false
function Invoke-WebRequest {
    [CmdletBinding()]
    param($Method,$Uri,$Headers,$ContentType,$Body,$MaximumRedirection,$TimeoutSec,[switch]$UseBasicParsing)
    if ($Uri -ne 'http://127.0.0.1:18592/mcp' -or $Method -ne 'Post' -or $MaximumRedirection -ne 0) {
        throw "Unexpected HTTP request to $Uri."
    }
    $rpc=ConvertFrom-Json -InputObject $Body
    if ($rpc.method -ne 'initialize' -and ($Headers['Mcp-Session-Id'] -ne 'test-session' -or
            $Headers['MCP-Protocol-Version'] -ne '2025-06-18')) {
        throw 'Missing negotiated MCP headers.'
    }
    $mockState.calls.Add($rpc.method)
    switch ($rpc.method) {
        'initialize' {
            return @{
                Headers=@{ 'Mcp-Session-Id'=@('test-session') }
                Content='{"jsonrpc":"2.0","id":1,"result":{"protocolVersion":"2025-06-18"}}'
            }
        }
        'notifications/initialized' { return }
        'tools/call' {
            $tool=$rpc.params.arguments.tool_name
            $argsFromRpc=$rpc.params.arguments.arguments
            if ($mockState.rejectCall) {
                return @{ Headers=@{}; Content='{"jsonrpc":"2.0","id":2,"error":{"code":-32602,"message":"invalid tools/call"}}' }
            }
            if ($rpc.params.name -ne 'call_tool' -or $rpc.params.arguments.toolset_name -ne 'Engine.ConsoleSubsystem' -or
                    $argsFromRpc.name -ne 'Shadyport.SlideGASP') {
                throw 'Unexpected console tool payload.'
            }
            if ($tool -eq 'SetCVarValue') { $mockState.value=$argsFromRpc.value }
            $payload=@{
                jsonrpc='2.0'; id=2
                result=@{ content=@(@{ type='text'; text=(@{returnValue=$mockState.value} | ConvertTo-Json -Compress) }) }
            } | ConvertTo-Json -Depth 6 -Compress
            return @{ Headers=@{'Content-Type'='text/event-stream; charset=utf-8'}; Content=": ping`n`ndata: $payload`n`n" }
        }
        default { throw "Unrecognised MCP request $($rpc.method)." }
    }
}

$sessions=@(Get-ShadyportSession)
if ($sessions.Count -ne 2 -or $sessions[0].Id -ne 101 -or !$sessions[0].Live -or $sessions[1].Live) {
    throw 'Project discovery must ignore other copies and distinguish the server.'
}
Assert-McpFailure { & (Join-Path $atelier 'Slide.ps1') Gesture11 } 'Indica -Port'
Assert-McpFailure { & (Join-Path $atelier 'Slide.ps1') Gesture11 -Port 18591 } 'Live Development'
Assert-McpFailure { & (Join-Path $atelier 'Slide.ps1') Gesture11 -Port 18593 } 'Encontrei 0'
if ($mockState.calls.Count) { throw 'Targeting errors must precede network calls.' }

$value=& (Join-Path $atelier 'Mcp.ps1') Get -Port 18592 -Name Shadyport.SlideGASP
if ($value -ne '1' -or ($mockState.calls -join ',') -ne 'initialize,notifications/initialized,tools/call') {
    throw 'MCP read did not return the CVar or follow the handshake.'
}
& (Join-Path $atelier 'Slide.ps1') Gesture11 -Port 18592
if ($mockState.value -ne '0' -or $mockState.calls.Count -ne 12) { throw 'Slide did not write and read back its variant.' }
$mockState.rejectCall=$true
Assert-McpFailure { & (Join-Path $atelier 'Mcp.ps1') Get -Port 18592 -Name Shadyport.SlideGASP } 'invalid tools/call'
$mockState.owner=999
$before=$mockState.calls.Count
Assert-McpFailure { & (Join-Path $atelier 'Slide.ps1') GASP -Port 18592 } 'PID 101'
if ($mockState.calls.Count -ne $before) { throw 'A foreign port owner must block HTTP requests.' }
Write-Output 'SHADYPORT_TEST PASS MCP'
