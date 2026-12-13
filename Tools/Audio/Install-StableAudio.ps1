[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$runtime = Join-Path $root '.runtime/audio'
$source = Join-Path $runtime 'stable-audio-3'
$sourceRevision = '4007b6f2987bcb760626c2b4ae3e3541753984e9'
$venv = Join-Path $runtime '.venv'
$python = Join-Path $venv 'Scripts/python.exe'
$env:UV_CACHE_DIR = Join-Path $runtime 'uv-cache'
$env:HF_HOME = Join-Path $runtime 'hf'

New-Item -ItemType Directory -Path $runtime -Force | Out-Null
if (!(Test-Path -LiteralPath $source)) {
    git init $source
    git -C $source remote add origin https://github.com/Stability-AI/stable-audio-3.git
    git -C $source fetch --depth 1 origin $sourceRevision
    git -C $source checkout --detach FETCH_HEAD
}
if ((git -C $source rev-parse HEAD).Trim() -ne $sourceRevision -or (git -C $source status --porcelain)) {
    throw "Expected an unmodified Stable Audio 3 checkout at $sourceRevision in $source."
}

if (!(Test-Path -LiteralPath $python)) {
    uv venv --python 3.13 $venv
}
uv pip install --python $python --index https://download.pytorch.org/whl/cu126 'torch==2.7.1+cu126' 'torchaudio==2.7.1+cu126'
uv pip install --python $python $source

Push-Location $PSScriptRoot
try {
    @'
from huggingface_hub import snapshot_download
from generate_foley import MODEL_DIR, MODEL_ID, MODEL_REVISION

snapshot_download(
    MODEL_ID,
    revision=MODEL_REVISION,
    local_dir=MODEL_DIR,
    allow_patterns=['model.safetensors', 'model_config.json', 't5gemma-b-b-ul2/*', 'LICENSE*', 'NOTICE'],
)
'@ | & $python -B -
    & $python -c 'import torch; assert torch.cuda.is_available(), "CUDA indisponível"; print(torch.cuda.get_device_name())'
} finally {
    Pop-Location
}
