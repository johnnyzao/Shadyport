# Checks the shared build queue with a stand-in for UnrealBuildTool. Does not compile the game.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'Output.ps1')
$fixture=Resolve-ShadyportTestOutput ('compilar-'+[guid]::NewGuid().ToString('N').Substring(0,8))
$script=(Resolve-Path (Join-Path $PSScriptRoot '../Tools/Compilar.ps1')).Path
$trace=Join-Path $fixture 'trace.txt'
$runs=New-Object Collections.ArrayList
function Confirm([bool]$Condition,[string]$Message) { if (!$Condition) { throw $Message } }
function New-Copy([string]$Name) {
    [void][IO.Directory]::CreateDirectory("$fixture/$Name")
    Set-Content -LiteralPath "$fixture/$Name/Shadyport.uproject" -Value '{}'
    Set-Content -LiteralPath "$fixture/$Name/source.txt" -Value 'one' -NoNewline
}
function Start-Build([string]$Name,[int]$Slots=2) {
    $out="$fixture/out-$($runs.Count).txt"
    $run=Start-Process powershell.exe -PassThru -WindowStyle Hidden -RedirectStandardOutput $out -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$script`" -Project `"$fixture/$Name/Shadyport.uproject`" -EngineRoot `"$fixture/engine`" -Slots $Slots -SpareMemoryGB 0 -StartGap 1"
    [void]$run.Handle
    $run | Add-Member Out $out
    [void]$runs.Add($run)
    $run
}
function Read-Trace { @(if (Test-Path $trace) { Get-Content $trace | ForEach-Object { $p=$_ -split '\|'; [PSCustomObject]@{Kind=$p[0];Copy=$p[1];Source=$p[2];At=[long]$p[3];Id=[int]$p[4]} } }) }
function Wait-Until([scriptblock]$Test,[string]$Message) {
    for ($i=0; $i -lt 200; $i++) { if (& $Test) { return }; Start-Sleep -Milliseconds 100 }
    throw $Message
}
function Wait-Run($Run) { if (!$Run.WaitForExit(40000)) { throw "Build stuck. $(Get-Content -Raw $Run.Out)" } }
try {
    [void][IO.Directory]::CreateDirectory("$fixture/engine/Engine/Source")
    $ubt="$fixture/engine/Engine/Binaries/DotNET/UnrealBuildTool"
    $dot="$fixture/engine/Engine/Binaries/ThirdParty/DotNet/10.0/win-x64"
    [void][IO.Directory]::CreateDirectory($ubt); [void][IO.Directory]::CreateDirectory($dot)
    Set-Content "$ubt/UnrealBuildTool.dll" ''
    Add-Type -OutputType ConsoleApplication -OutputAssembly "$dot/dotnet.exe" -TypeDefinition @'
using System; using System.IO; using System.Threading; using System.Diagnostics;
public static class Fake {
    static void Say(string path, string text) {
        using (var m = new Mutex(false, "Local\\Shadyport-Compilar-Test-Trace")) { m.WaitOne(); File.AppendAllText(path, text + "\r\n"); m.ReleaseMutex(); }
    }
    public static int Main(string[] args) {
        string dir = null, log = null;
        foreach (var a in args) {
            if (a.StartsWith("-Project=")) dir = Path.GetDirectoryName(a.Substring(9));
            if (a.StartsWith("-Log=")) log = a.Substring(5);
        }
        string trace = Path.Combine(Path.GetDirectoryName(dir), "trace.txt"), copy = Path.GetFileName(dir);
        string source = File.ReadAllText(Path.Combine(dir, "source.txt")); int id = Process.GetCurrentProcess().Id;
        string crash = Path.Combine(dir, "crash.txt");
        if (File.Exists(crash)) { File.Delete(crash); return 159; }
        Say(trace, "start|" + copy + "|" + source + "|" + DateTime.UtcNow.Ticks + "|" + id);
        string dll = Path.Combine(dir, "Binaries", "Win64", "UnrealEditor-Shadyport.dll");
        Thread.Sleep(File.Exists(dll) ? 200 : 4000);
        int code = source == "broken" ? 6 : 0; string error = "error C1";
        if (source == "link") {
            try { File.WriteAllText(dll, "new"); } catch (IOException) { code = 6; error = "LINK : fatal error LNK1104: cannot open file '" + dll + "'"; }
        }
        File.WriteAllText(log, code == 0 ? "Result: Succeeded" : error + "\r\nResult: Failed");
        Say(trace, "end|" + copy + "|" + source + "|" + DateTime.UtcNow.Ticks + "|" + id);
        return code;
    }
}
'@
    'a','b','c','d' | ForEach-Object { New-Copy $_ }

    # Two copies overlap. A third one waits for a free slot.
    $first=Start-Build a; $side=Start-Build b
    Wait-Until { @(Read-Trace).Count -ge 2 } 'Two copies did not start.'
    Confirm (@(Read-Trace | Where-Object Kind -eq 'end').Count -eq 0) 'Different copies should compile side by side.'
    $third=Start-Build c
    # Sessions two and three save while copy a compiles, then ask for it.
    Set-Content "$fixture/a/source.txt" 'one+two+three' -NoNewline
    $second=Start-Build a; $again=Start-Build a
    foreach ($run in $first,$side,$third,$second,$again) { Wait-Run $run; Confirm ($run.ExitCode -eq 0) "Unexpected exit $($run.ExitCode): $(Get-Content -Raw $run.Out)" }
    $all=Read-Trace
    $a=@($all | Where-Object { $_.Copy -eq 'a' -and $_.Kind -eq 'start' })
    Confirm ($a.Count -eq 2) "Three requests for one copy should make two builds, not $($a.Count)."
    Confirm ($a[0].Source -eq 'one' -and $a[1].Source -eq 'one+two+three') 'The joint build missed a saved change.'
    Confirm ($a[1].At -ge ($all | Where-Object { $_.Copy -eq 'a' -and $_.Kind -eq 'end' } | Select-Object -First 1).At) 'One copy was compiled twice at once.'
    $busy=0; $peak=0
    $all | Sort-Object At | ForEach-Object { if ($_.Kind -eq 'start') { $busy++ } else { $busy-- }; $peak=[Math]::Max($peak,$busy) }
    Confirm ($peak -eq 2) "Expected two builds at a time, found $peak."

    # A failure reaches its caller, and a killed session leaves no lock behind.
    Set-Content "$fixture/b/source.txt" 'broken' -NoNewline
    Set-Content "$fixture/d/crash.txt" ''
    $bad=Start-Build b; $killed=Start-Build d
    Wait-Until { @(Read-Trace | Where-Object { $_.Copy -eq 'd' }).Count -eq 1 } 'Copy d did not start.'
    Confirm ((Get-Content -Raw $killed.Out) -match 'Trying again') 'A crash of the tool itself should be retried.'
    $killed.Kill()
    $next=Start-Build d
    Wait-Run $bad; Wait-Run $next
    Confirm ($bad.ExitCode -eq 6) "Failure code lost: $($bad.ExitCode)."
    Confirm ($next.ExitCode -eq 0) 'The queue stayed locked after a session was killed.'
    $d=@(Read-Trace | Where-Object Copy -eq 'd')
    Confirm (($d.Kind -join ',') -eq 'start,end,start,end') 'The orphaned build overlapped with the next one.'
    $bulk=Join-Path $PSScriptRoot '../Tools/Bulk.py'
    foreach ($id in 'one','two') {
        & python $bulk editar --root "$fixture/a" --sessao $id
        if ($LASTEXITCODE) { throw 'Registration failed.' }
    }
    $before=@(Read-Trace).Count
    $blocked=Start-Build a
    Wait-Run $blocked
    Confirm ($blocked.ExitCode -ne 0 -and @(Read-Trace).Count -eq $before) 'Incomplete batch reached compiler.'
    foreach ($id in 'one','two') {
        & python $bulk pronto --root "$fixture/a" --sessao $id
        if ($LASTEXITCODE) { throw 'Ready failed.' }
    }
    $batch=Start-Build a
    Wait-Run $batch
    $status=& python $bulk estado --root "$fixture/a"
    Confirm ($batch.ExitCode -eq 0 -and @($status -match ' testar ').Count -eq 2) 'Batch result not shared.'
    # An open game holds the old DLL. The link sets it aside and goes through.
    New-Copy e
    [void][IO.Directory]::CreateDirectory("$fixture/e/Binaries/Win64")
    $dll="$fixture/e/Binaries/Win64/UnrealEditor-Shadyport.dll"
    Set-Content $dll 'old' -NoNewline
    Set-Content "$fixture/e/source.txt" 'link' -NoNewline
    $game=[IO.File]::Open((Get-Item $dll).FullName,'Open','Read','Read,Delete')
    try {
        $open=Start-Build e
        Wait-Run $open
        Confirm ($open.ExitCode -eq 0 -and (Get-Content -Raw $dll) -eq 'new') "A DLL in use blocked the link: $(Get-Content -Raw $open.Out)"
        Confirm ((New-Object IO.StreamReader $game).ReadToEnd() -eq 'old') 'The open game lost its DLL.'
    } finally { $game.Dispose() }
    'Build queue checks passed.'
} finally {
    foreach ($run in $runs) { if (!$run.HasExited) { $run.Kill() } }
    Read-Trace | Select-Object -ExpandProperty Id -Unique | ForEach-Object {
        Get-Process -Id $_ -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$((Get-Item $fixture).FullName)*" } | Stop-Process -Force
    }
    Start-Sleep -Milliseconds 300
    Remove-Item -LiteralPath $fixture -Recurse -Force -ErrorAction SilentlyContinue
}
