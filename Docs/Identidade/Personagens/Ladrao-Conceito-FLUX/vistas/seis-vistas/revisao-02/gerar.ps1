param([int]$Seed=7,[string]$Strength='0.52',[int]$Steps=10,[string]$Guide='base')
$root=Join-Path $HOME 'FLUX-local'
$out=Join-Path $PSScriptRoot "$Guide-$Seed-$Strength.png"
if(Test-Path $out){return}
$prompt="Professional 3D game character turnaround. Six full length views of ONE identical young clean shaven adult male with a copper brown quiff, thick round black glasses, teal scarf. Front, 45 degree front three quarter facing left, strict left and right profiles, straight back, 45 degree rear three quarter facing right. Slim adult proportions. Short zipped mustard yellow bomber with plain yellow sleeves, narrow horizontal cobalt blue stripe on chest, plain back. A single black strap from left shoulder to a large rounded charcoal black fabric duffel bag across lower back, realistic black zipper. Plain dark navy cargo joggers covering ankles completely, cuffs touching white low sneakers. Smooth plain fabric, grey background. Identical clothing throughout."
$mask=if($Guide -eq "ombros"){"limite"}elseif($Guide -eq "tecido"){"mangas"}elseif($Guide -eq "uniforme"){"mascara"}elseif($Guide -eq "volume"){"area"}else{"zonas"}
$opts=@("--mask","$PSScriptRoot/$mask.png")
Push-Location $root
try {
& ./sd-cli.exe --diffusion-model flux1-schnell-Q3_K_S.gguf --clip_l clip_l.safetensors --t5xxl t5-v1_1-xxl-encoder-Q4_K_S.gguf --vae ae.safetensors --cfg-scale 1 --steps $Steps --sampling-method euler --backend te=cpu,diffusion=cuda0,vae=cuda0 --vae-tiling --diffusion-fa -W 1728 -H 704 -s $Seed -p $prompt -i "$PSScriptRoot/$Guide.png" --strength $Strength @opts -o $out 2>&1 | Select-String 'error|failed|saved|found 1 CUDA|invalid|unknown backend'
if($LASTEXITCODE -or !(Test-Path $out)){throw 'Render incompleto'}
} finally {Pop-Location}








