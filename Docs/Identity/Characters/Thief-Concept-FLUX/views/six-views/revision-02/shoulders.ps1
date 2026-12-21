Add-Type -AssemblyName System.Drawing
$b=[Drawing.Bitmap]::new("$PSScriptRoot/fabric.png")
$m=[Drawing.Bitmap]::new(1728,704)
$p=[Drawing.Graphics]::FromImage($m)
$g=[Drawing.Graphics]::FromImage($b)
$p.Clear([Drawing.Color]::Black)
foreach($rect in @(@(28,173,43,91),@(203,173,47,100),@(465,166,57,148),@(708,175,60,158),@(928,140,71,196),@(1341,168,60,92),@(1616,179,50,91))){
$p.FillEllipse([Drawing.Brushes]::White,$rect[0],$rect[1],$rect[2],$rect[3])
}
$pen=[Drawing.Pen]::new([Drawing.Color]::FromArgb(225,159,47),14)
$g.DrawLine($pen,975,148,948,220)
$g.DrawLine($pen,975,160,988,309)
$g.DrawLine($pen,744,185,752,319)
$pen.Dispose()
$g.Dispose();$p.Dispose()
$b.Save("$PSScriptRoot/shoulders.png");$m.Save("$PSScriptRoot/limit.png")
$b.Dispose();$m.Dispose()
