Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies @("$PSHOME/System.Private.Windows.GdiPlus.dll","$PSHOME/System.Private.Windows.Core.dll",[Drawing.Bitmap].Assembly.Location,[Drawing.Color].Assembly.Location,[Drawing.Graphics].Assembly.Location,[Drawing.Rectangle].Assembly.Location,([System.Runtime.InteropServices.Marshal].Assembly.Location)) -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;

using System.Drawing.Imaging;
public class R4 {
 static Bitmap src=new Bitmap("../ajuste-7-0.43.png"), b=new Bitmap(src), m=new Bitmap(1728,704);
 static Graphics g=Graphics.FromImage(b),p=Graphics.FromImage(m);
 static SolidBrush grey=new SolidBrush(Color.FromArgb(183,183,185));
 static void patch(int x,int y,int w,int h,int u,int v,int a,int d,bool flip=false){
 using(var t=src.Clone(new Rectangle(x,y,w,h),PixelFormat.Format32bppArgb)){
 if(flip)t.RotateFlip(RotateFlipType.RotateNoneFlipX);
 g.DrawImage(t,u,v,a,d);}}
 static void region(int x,int y,int w,int h){p.FillRectangle(Brushes.White,x,y,w,h);}
 static void bag(int x,int y,int w,int h,int deg){
 var s=g.Save();g.TranslateTransform(x+w/2,y+h/2);g.RotateTransform(deg);
 using(var pen=new Pen(Color.FromArgb(24,30,40),h)){pen.StartCap=pen.EndCap=LineCap.Round;g.DrawLine(pen,(h-w)/2,0,(w-h)/2,0);}
 using(var pen=new Pen(Color.FromArgb(60,66,73),3)){g.DrawLine(pen,-w/2+12,-h/5,w/2-12,-h/5);g.DrawLine(pen,-w/4,-h/2+3,-w/4,h/2-3);}
 g.Restore(s);region(x-14,y-25,w+28,h+50);}
 public static void Run(){
 p.Clear(Color.Black);g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.SmoothingMode=SmoothingMode.AntiAlias;
 // Separate shoulder and waist lines from the front and back axes
 g.FillRectangle(grey,317,147,217,213);
 patch(335,147,125,213,352,147,91,213);
 patch(460,147,63,213,443,147,71,213);
 g.FillRectangle(grey,317,360,40,67);patch(334,360,182,68,350,360,158,68);
 g.FillRectangle(grey,1480,149,220,224);
 patch(1490,149,134,224,1518,149,79,224);
 patch(1624,149,54,224,1597,149,72,224);
 g.FillRectangle(grey,1494,373,185,46);patch(1494,373,188,47,1516,373,152,47);
 region(319,144,210,365);region(1484,142,221,380);
 // use one profile for both sides, preserve opposite body angles
 g.FillRectangle(grey,952,12,107,111);
 patch(655,13,96,127,956,13,96,127,true);
 
 patch(1231,507,49,43,1231,550,49,69);patch(1313,507,46,43,1313,550,46,69);
 for(int x=0;x<1728;x+=288)region(x+32,509,220,152);
 patch(636,570,145,111,932,570,145,111,true);
 for(int x=0;x<1728;x+=288){
 if(x==0){region(44,196,26,54);region(198,196,36,55);}
 if(x==576||x==864)region(x+50,167,174,197);
 }
 bag(752,248,89,75,11);bag(882,251,82,74,-12);
 bag(1284,261,123,82,24);bag(1512,258,109,84,21);
  foreach(var a in new int[][]{new[]{51,221,13,39},new[]{218,220,15,43},new[]{476,223,29,53},new[]{716,226,43,54},new[]{954,228,39,50},new[]{1365,217,23,44},new[]{1613,223,44,55}}){
 int x=a[0],y=a[1],w=a[2],h=a[3];
 g.FillEllipse(new SolidBrush(Color.FromArgb(224,154,37)),x-w/2,y-h/2,w,h);
 }
 using(var pen=new Pen(Color.FromArgb(29,32,41),16)){g.DrawLine(pen,1557,150,1551,270);}
  region(925,336,145,82);region(640,336,135,80);
 g.FillRectangle(grey,1045,363,17,28);
 g.FillRectangle(grey,644,375,18,40);
 g.Dispose();p.Dispose();
 for(int x=0;x<1728;x++)for(int y=0;y<694;y++){
 Color c=b.GetPixel(x,y);
 if(x>288 && y<87 && c.R>c.G*1.65 && c.R>c.B*1.6){
 b.SetPixel(x,y,Color.FromArgb((int)(c.R*.78),(int)(c.G*.86+c.R*.065),(int)(c.B*.72)));}
 if(y>582 && y<653 && c.R>c.G*1.27 && c.R>c.B*1.25)b.SetPixel(x,y,Color.FromArgb(23,26,38));
 }
 b.Save("uniforme.png");m.Save("mascara.png");
 }}
"@
[Environment]::CurrentDirectory=$PSScriptRoot; [R4]::Run()




