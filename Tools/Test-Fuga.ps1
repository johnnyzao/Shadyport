[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Executable,
    [ValidateSet('Rules','Smoke','Game','Network','All')][string]$Suite='Smoke',
    [ValidateRange(1,65535)][int]$Port=17847,
    [switch]$Parallel,
    [string]$TeamPictures
)
$ErrorActionPreference='Stop'
$tests=Join-Path (Split-Path -Parent $PSScriptRoot) 'Tests'
if ($Suite -in 'Rules','Smoke','All') {
    & (Join-Path $tests 'check.ps1')
    if ($Suite -eq 'Rules') { return }
}
if (!(Test-Path -LiteralPath $Executable -PathType Leaf)) {
    throw 'Missing FUGA build. Run .\Tools\Fuga.ps1 Package first.'
}
$binary=Get-FileHash -LiteralPath $Executable -Algorithm SHA256
Write-Output "FUGA $Suite | $Executable | SHA256 $($binary.Hash)"
$walk=Join-Path $tests 'Walkthrough.ps1'
$teams=Join-Path $tests 'teams.py'
if ($Parallel -and $Suite -eq 'All') {
    # Game and Network use different UDP ports and isolated profile directories.
    if ($Port -ge 65535) {throw 'Parallel testing needs two adjacent ports.'}
    $solo=Start-Job -ScriptBlock {
        param($ScriptPath,$GamePath,$GamePort)
        & $ScriptPath -Executable $GamePath -Suite Game -Port $GamePort
    } -ArgumentList $PSCommandPath,$Executable,($Port+1)
    try {
        & $PSCommandPath -Executable $Executable -Suite Network -Port $Port -TeamPictures $TeamPictures
        Receive-Job -Job $solo -Wait -ErrorAction Stop
        if ($solo.State -ne 'Completed') {throw 'Game checks failed.'}
    } finally {
        if ($solo.State -eq 'Running') {Receive-Job -Job $solo -Wait}
        Remove-Job -Job $solo
    }
    if ((Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash -ne $binary.Hash) {
        throw 'Package changed during the tests.'
    }
    Write-Output 'FUGA All PASS'
    return
}
if ($Suite -in 'Smoke','Game','All') {
    & (Join-Path $tests 'Gallery.ps1') -Executable $Executable
    & (Join-Path $tests 'Gallery.ps1') -Executable $Executable -Range
    & $walk -Executable $Executable -Scenario Pass
}
if ($Suite -in 'Game','All') {
    & $walk -Executable $Executable -Scenario Settings
    & $walk -Executable $Executable -Scenario Drift
    & $walk -Executable $Executable -Scenario Coast
    & $walk -Executable $Executable -Scenario ViewTest -Render -NoCapture
    foreach ($fps in 30,60,120) {
        & $walk -Executable $Executable -Scenario Varanda -Fps $fps
    }
    & $walk -Executable $Executable -Scenario Round
    & $walk -Executable $Executable -Scenario City
    & python -B $teams --executable $Executable --training --port $Port
    if ($LASTEXITCODE) { throw 'Solo/training failed.' }
}
if ($Suite -in 'Smoke','Network','All') {
    & $walk -Executable $Executable -Scenario Varanda -Pair -Port $Port
}
if ($Suite -in 'Network','All') {
    & $walk -Executable $Executable -Scenario Coast -Pair -Port $Port
    & $walk -Executable $Executable -Scenario Varanda -Pair -Port $Port -LagMs 40
    & $walk -Executable $Executable -Scenario Duel -Pair -Port $Port
    & $walk -Executable $Executable -Scenario Round -Pair -Port $Port
    $pictures=@()
    if ($TeamPictures) { $pictures=@('--pictures',$TeamPictures) }
    & python -B $teams --executable $Executable --port $Port @pictures
    if ($LASTEXITCODE) { throw '3v3 failed.' }
}
if ((Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash -ne $binary.Hash) {
    throw 'The game changed during validation. Run the tests again on the same build.'
}
Write-Output "FUGA $Suite PASS"
