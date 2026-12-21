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
 if(grey==116 && j>390 && mx-mn<33 && c.G<180 && c.G>83)t.SetPixel(i,j,Color.Transparent); else if(mx-mn<27 && Math.Abs(c.G-grey)<(grey>220?14:grey<135?19:23) && (j<h*0.88||h<540||grey>220||c.G<170))t.SetPixel(i,j,Color.Transparent);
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
 string t="local-trio-41",s="local-six-58",r="local-face-23";
 Draw(t,234,128,218,568,36,130,218,556,149);
 blank(30,130,78,279);
 Draw(t,362,138,88,282,30,140,88,276,149,true);
 blank(88,110,111,39);
 Draw("local-pair-23",114,16,272,515,102,17,84,159,193);
 blank(0,125,32,260);line(191,160,72,329,15,"#20232c");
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
  offset=288;
 blank(226,162,50,203);
 line(182,238,168,321,50,"#cd8b16");
 line(184,357,159,380,32,"#172131");
 offset=0;
 for(int k=0;k<3;k++){
 offset=(k+1)*288;
 int x=k==0?211:k==1?154:130;
 if(k==1){line(123,364,128,379,35,"#18202e");}
 if(k==2){line(161,357,155,378,30,"#151d25");}
 using(var path=new GraphicsPath()){
 path.AddPolygon(new Point[]{new Point(offset+x-19,180),new Point(offset+x+15,171),new Point(offset+x+35,274),new Point(offset+x+35,425),new Point(offset+x-9,420),new Point(offset+x-15,249)});
 g.SetClip(path);
 Draw(t,389,164,58,265,x-24,167,61,266,149);
 g.ResetClip();
 }
 line(x-8,207,x+7,207,9,"#232936");
 line(x,222,x+7,207,8,"#232936");
 line(x,222,x-8,207,8,"#232936");
 }
 offset=0;
 Draw("local-pair-23",147,414,205,121,112,137,62,38,193);
 offset=288;
 Draw("local-pair-23",147,414,205,121,100,137,62,38,193);
 offset=1152;
 Draw(r,848,370,179,102,120,117,57,33,155);
  offset=576;
 line(152,145,187,190,14,"#1b2028");
 line(187,190,198,311,14,"#1b2028");
 line(199,267,203,316,26,"#202227");
 offset=864;
 line(106,151,74,259,13,"#171c26");
 line(75,254,85,299,14,"#171c26");
 offset=1152;
 line(188,299,214,317,42,"#191f24");
 line(139,134,119,164,10,"#08686b");
 line(139,134,159,154,10,"#08686b");
 offset=1440;
 line(193,307,216,321,42,"#191f24");
 line(129,147,118,166,10,"#08686b");
 line(129,147,144,157,9,"#08686b");
 foreach(int col in new int[]{1,5}){
 int x=col*288;
 using(var torso=sheet.Clone(new Rectangle(x,151,288,533),sheet.PixelFormat)){
 blank(x-offset,151,288,540);
 g.DrawImage(torso,x+21,151,246,533);
 }}
 g.Dispose();sheet.Save("adjust.png");sheet.Dispose();
 using(var m=new Bitmap(1728,704)){
 using(var p=Graphics.FromImage(m)){p.Clear(Color.White);p.FillRectangle(Brushes.Black,100,10,89,130);}
 m.Save("fixed.png");
 }
 }}
"@
[Environment]::CurrentDirectory=$PSScriptRoot; [Guia]::Run()






