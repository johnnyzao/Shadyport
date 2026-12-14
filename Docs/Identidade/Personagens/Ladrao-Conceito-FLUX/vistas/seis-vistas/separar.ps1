param([Parameter(Mandatory)][string]$Folha)
Add-Type -AssemblyName System.Drawing
$img=[Drawing.Bitmap]::new((Resolve-Path $Folha).Path)
$nomes='01-frente','02-tres-quartos-frente','03-perfil-esquerda','04-perfil-direita','05-costas','06-tres-quartos-costas'
try{
 if($img.Width -ne 1728 -or $img.Height -ne 704){throw 'Dimensões inesperadas'}
 for($i=0;$i -lt 6;$i++){
  $b=$img.Clone([Drawing.Rectangle]::new(($i*288),0,288,704),$img.PixelFormat)
  try{$b.Save((Join-Path $PSScriptRoot ($nomes[$i]+'.png')),[Drawing.Imaging.ImageFormat]::Png)}finally{$b.Dispose()}
 }
}finally{$img.Dispose()}
