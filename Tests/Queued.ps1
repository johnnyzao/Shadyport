# Delegate the complete test, preserving switch parameters and arguments with spaces.
function Invoke-ShadyportQueuedTest($ScriptPath, $Parameters, [int]$Slots) {
    $queue = Join-Path (Split-Path -Parent $PSScriptRoot) 'Tools/RunTest.py'
    $arguments = @($ScriptPath)
    foreach ($entry in $Parameters.GetEnumerator()) {
        if ($entry.Value -is [switch]) {
            if ($entry.Value) { $arguments += "-$($entry.Key)" }
        } else {
            $arguments += "-$($entry.Key)", [string]$entry.Value
        }
    }
    & python -B $queue -n $Slots '--' @arguments
    if ($LASTEXITCODE) { throw "Queued test failed ($LASTEXITCODE): $ScriptPath" }
}

function Save-ShadyportFailure($Run, $Failure, $ScriptPath, $Parameters) {
    try {
        $base = Join-Path (Split-Path -Parent $PSScriptRoot) 'output/qa'
        $name = $Run.Name
        if ($env:SHADYPORT_QA_DIR) {
            $name = Join-Path (Split-Path -Leaf $env:SHADYPORT_QA_DIR) $name
        }
        $dest = New-Item -ItemType Directory -Path (Join-Path $base $name) -Force
        Get-ChildItem -LiteralPath $Run.FullName -Filter '*.log' -File | ForEach-Object {
            Get-Content -LiteralPath $_.FullName -Encoding utf8 -Tail 1000 |
                Set-Content -Encoding utf8 -LiteralPath (Join-Path $dest.FullName $_.Name)
        }
        $values = @{}
        foreach ($entry in $Parameters.GetEnumerator()) { $values[$entry.Key] = $entry.Value.ToString() }
        @{script=$ScriptPath; parameters=$values; error=$Failure.ToString(); stack=$Failure.ScriptStackTrace} |
            ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dest.FullName 'failure.json')
        Write-Output "Failure evidence: $($dest.FullName)"
    } catch { Write-Warning "Could not save failure evidence: $_" }
}
