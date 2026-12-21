param([int]$Seed=23,[string]$Strength='0.52',[int]$Steps=9,[string]$Guide='guide')
$root=Join-Path $HOME 'FLUX-local'
$out=Join-Path $PSScriptRoot "$Guide-$Seed-$Strength.png"
if(Test-Path $out){return}
$prompt="A professional character turnaround in six evenly spaced full length views of the same handsome slim young adult man. Front, three quarter, left profile, right profile, back and rear three quarter. Standing straight arms down, hands outside pockets, aligned soles, seamless grey studio backdrop. Clean stylised realistic 3D game character render. Sharp sculpted copper red spiky quiff with dark tapered sides, round black glasses, youthful angular clean shaven face, teal paisley neckerchief knotted at nape. Short mustard yellow bomber with thin cobalt blue stripe across chest, dark triangular sleeve badge, one diagonal black strap, dark navy cargo joggers and chunky plain white sneakers. Same clothing and proportions in all six views."
$opts=if($Guide -eq "adjust"){@("--mask","$PSScriptRoot/fixed.png")}elseif($Guide -ne "guide"){@("--mask","$PSScriptRoot/preserver.png")}else{@()}
Push-Location $root
try {
& ./sd-cli.exe --diffusion-model flux1-schnell-Q3_K_S.gguf --clip_l clip_l.safetensors --t5xxl t5-v1_1-xxl-encoder-Q4_K_S.gguf --vae ae.safetensors --cfg-scale 1 --steps $Steps --sampling-method euler --backend te=cpu,diffusion=cuda0,vae=cuda0 --vae-tiling --diffusion-fa -W 1728 -H 704 -s $Seed -p $prompt -i "$PSScriptRoot/$Guide.png" --strength $Strength @opts -o $out 2>&1 | Select-String 'error|failed|saved|found 1 CUDA|invalid|unknown backend'
if($LASTEXITCODE -or !(Test-Path $out)){throw 'Render incompleto'}
} finally {Pop-Location}




