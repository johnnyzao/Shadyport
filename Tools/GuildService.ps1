# Starts the local guild service when port 8787 is free. Data stays in Saved/GuildService.
# A failure here never keeps the player out of the game: it only warns.
$root=Split-Path -Parent $PSScriptRoot
function Test-GuildPort {
    $client=New-Object System.Net.Sockets.TcpClient
    try { return $client.ConnectAsync('127.0.0.1',8787).Wait(500) -and $client.Connected }
    catch { return $false }
    finally { $client.Close() }
}
try {
    if (Test-GuildPort) { return }
    $node=(Get-Command node.exe -ErrorAction Stop | Select-Object -First 1).Source
    $server=Join-Path $root 'Services/Guilds/local/server.mjs'
    $log=Join-Path $root 'Saved/Logs/GuildService.log'
    $null=New-Item -ItemType Directory -Force -Path (Split-Path -Parent $log)
    # Through cmd and the shell, so the service inherits no handles and a caller that captures output does not wait for it.
    $command='/d /s /c ""' + $node + '" "' + $server + '" > "' + $log + '" 2>&1"'
    Start-Process -FilePath $env:ComSpec -ArgumentList $command -WorkingDirectory $root -WindowStyle Hidden -ErrorAction Stop
    for ($i=0; $i -lt 10; $i++) {
        if (Test-GuildPort) { return }
        Start-Sleep -Milliseconds 300
    }
    Write-Warning "The guild service did not start. See $log."
} catch {
    Write-Warning "The guild service did not start: $($_.Exception.Message)"
}
