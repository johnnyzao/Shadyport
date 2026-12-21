# Old name of Tools/Build.ps1, kept until the English rename is finished (phase 6).
& (Join-Path $PSScriptRoot 'Build.ps1') @args
exit $LASTEXITCODE
