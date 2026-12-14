Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies @("$PSHOME/System.Private.Windows.GdiPlus.dll","$PSHOME/System.Private.Windows.Core.dll",[Drawing.Bitmap].Assembly.Location,[Drawing.Color].Assembly.Location,[Drawing.Graphics].Assembly.Location,[Drawing.Rectangle].Assembly.Location,([System.Runtime.InteropServices.Marshal].Assembly.Location)) -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
public class Guia {
 static Bitmap sheet=new Bitmap(1728,704);
 static Graphics g=Graphics.FromImage(sheet);
 static Color bg=Color.FromArgb(181,182,183);
 static int offset=0;
 static void Draw(string name,int x,int y,int w,int h,int u,int v,int a,int b,int grey,bool flip=false){
 using(var src=new Bitmap("../"+name+".png"))
 using(var t=src.Clone(new Rectangle(x,y,w,h),System.Drawing.Imaging.PixelFormat.Format32bppArgb)){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
 var c=t.GetPixel(i,j);int mx=Math.Max(c.R,Math.Max(c.G,c.B)),mn=Math.Min(c.R,Math.Min(c.G,c.B));
 if(mx-mn<27 && Math.Abs(c.G-grey)<(grey>220?14:grey<135?19:23) && (j<h*0.88||h<540||grey>220||c.G<170))t.SetPixel(i,j,Color.Transparent);
 }
 if(flip)t.RotateFlip(RotateFlipType.RotateNoneFlipX);
 g.DrawImage(t,offset+u,v,a,b);
 }}
 static void line(int x,int y,int a,int b,int w,string hex){
 using(var pen=new Pen(ColorTranslator.FromHtml(hex),w)){pen.StartCap=pen.EndCap=LineCap.Round;g.DrawLine(pen,offset+x,y,offset+a,b);}
 }
 static void blank(int x,int y,int w,int h){g.FillRectangle(new SolidBrush(bg),offset+x,y,w,h);}
 public static void Run(){
 g.Clear(bg);g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.SmoothingMode=SmoothingMode.AntiAlias;
 string t="local-trio-41",s="local-seis-58",r="local-rosto-23";
 Draw(t,234,128,218,568,36,130,218,556,149);
 blank(30,130,78,279);
 Draw(t,362,138,88,282,30,140,88,276,149,true);
 blank(88,110,111,39);
 Draw("local-par-23",114,16,272,515,102,17,84,159,193);
 line(191,160,72,329,15,"#20232c");
 offset+=288;
 Draw(t,480,120,264,574,12,120,264,564,149);
 blank(67,89,101,43);
 Draw(r,65,35,312,431,75,18,87,120,155);
 offset+=288;
 Draw("rotacao-7-perfil-escolhido",0,26,238,792,44,12,199,673,237);
 offset+=288;
 Draw(s,1223,27,151,625,62,7,164,679,116);
 blank(56,167,10,136);
 line(136,135,169,151,15,"#096976");
 line(140,153,155,167,10,"#08666a");
 offset+=288;
 Draw(t,784,128,252,569,18,129,252,556,149);
 blank(82,104,121,34);
 Draw(r,447,34,258,416,107,18,76,122,155);
 line(118,128,168,128,14,"#08686b");
 line(144,129,159,151,9,"#065956");
 line(144,129,129,144,8,"#08686b");
 line(89,157,213,322,16,"#20232c");
 offset+=288;
 Draw("rotacao-7-costas-escolhidas",0,25,305,790,15,12,258,674,237);
 line(119,149,176,143,12,"#08686b");
 g.Dispose();sheet.Save("guide.png");sheet.Dispose();
 }}
"@
[Environment]::CurrentDirectory=$PSScriptRoot; [Guia]::Run()



