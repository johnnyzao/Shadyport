Add-Type -AssemblyName System.Drawing
$img=[Drawing.Bitmap]::new("$PSScriptRoot/tecido.png")
$flux=[Drawing.Bitmap]::new("$PSScriptRoot/ombros-19-0.62.png")
$mask=[Drawing.Bitmap]::new("$PSScriptRoot/limite.png")
try {
 for($y=135;$y -lt 340;$y++){
  for($x=30;$x -lt 1660;$x++){
   if($mask.GetPixel($x,$y).R -gt 128){    $a=1.0
    foreach($d in 2,4,6,8){
     if(!$mask.GetPixel(($x+$d),$y).R){$a=$d/10;break}
     if(!$mask.GetPixel(($x-$d),$y).R -or !$mask.GetPixel($x,($y-$d)).R -or !$mask.GetPixel($x,($y+$d)).R){$a=$d/10;break}
    }
    $c=$img.GetPixel($x,$y); $f=$flux.GetPixel($x,$y)
    $img.SetPixel($x,$y,[Drawing.Color]::FromArgb(($c.R*(1-$a)+$f.R*$a),($c.G*(1-$a)+$f.G*$a),($c.B*(1-$a)+$f.B*$a)))}
  }
 }
 $img.Save("$PSScriptRoot/ladrao-02.png")
} finally {$img.Dispose();$flux.Dispose();$mask.Dispose()}
& "$PSScriptRoot/separar.ps1" "$PSScriptRoot/ladrao-02.png"

$img=[Drawing.Bitmap]::new("$PSScriptRoot/ladrao-02.png")
$heads=[Drawing.Bitmap]::new(864,160)
$g=[Drawing.Graphics]::FromImage($heads)
try{
 for($i=0;$i -lt 6;$i++){
  $g.DrawImage($img,[Drawing.Rectangle]::new(($i*144),0,144,160),[Drawing.Rectangle]::new(($i*288+72),6,144,160),[Drawing.GraphicsUnit]::Pixel)
 }
 $heads.Save("$PSScriptRoot/rostos.png")
} finally {$img.Dispose();$g.Dispose();$heads.Dispose()}
