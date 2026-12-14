Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies @("$PSHOME/System.Private.Windows.GdiPlus.dll","$PSHOME/System.Private.Windows.Core.dll",[Drawing.Bitmap].Assembly.Location,[Drawing.Color].Assembly.Location,[Drawing.Graphics].Assembly.Location,[Drawing.Rectangle].Assembly.Location,([System.Runtime.InteropServices.Marshal].Assembly.Location)) -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;

public class Finish {
 public static void Run(){
 using(var b=new Bitmap("uniforme-7-0.45.png"))
 using(var original=new Bitmap("../ajuste-7-0.43.png"))
 using(var pants=new Bitmap("base-7-0.52.png"))
 using(var mask=new Bitmap(1728,704)){
 using(var p=Graphics.FromImage(mask)){
 p.Clear(Color.Black);
 foreach(var r in new int[][]{new[]{45,190,20,55},new[]{215,185,18,65},new[]{477,189,25,66},new[]{714,181,48,86},new[]{955,177,44,86},new[]{1351,185,33,65},new[]{1624,189,26,66}}){
 p.FillEllipse(Brushes.White,r[0],r[1],r[2],r[3]);
 for(int y=r[1];y<r[1]+r[3];y++)for(int x=r[0];x<r[0]+r[2];x++){
 var c=b.GetPixel(x,y);
 if(c.G>c.R && c.G>c.B && c.G>48 && c.R<160)b.SetPixel(x,y,Color.FromArgb(224,159,44));
 }
 }}
 for(int y=0;y<704;y++)for(int x=0;x<1728;x++){
 if(x<288 && y<183)b.SetPixel(x,y,original.GetPixel(x,y));
 if(x>1190 && x<1410 && y>489)b.SetPixel(x,y,pants.GetPixel(x,y));
 if(y>=590 && y<660){
 var c=b.GetPixel(x,y);
 if(c.R>c.G+11 && c.R>c.B+5)b.SetPixel(x,y,Color.FromArgb(21,24,36));
 }}
 b.Save("tecido.png");mask.Save("mangas.png");
 }}}
"@
[Environment]::CurrentDirectory=$PSScriptRoot;[Finish]::Run()
