// Luz de estúdio do Estaleiro. Sem texturas externas.
float3 n=normalize(NN),v=normalize(VV);
float3 worldR=reflect(-v,n);
float3 lateral=normalize(cross(v,float3(0,0,1))+float3(0.00001,0,0));
float3 r=float3(dot(worldR,lateral),dot(worldR,v),worldR.z);
float2 p=UV*float2(32,-24)+float2(-16,14);
float k=Kind;
float q=frac(sin(dot(floor(p*71),float2(12.9898,78.233)))*43758.5453)-.5;
float w=frac(sin(dot(floor(p*float2(2,88)),float2(24.23,31.41)))*10435.142)-.5;
float nn=saturate(dot(n,v));
float rim=pow(1-nn,3.);
float a=r.z-r.x*.46;
float L=saturate(dot(n,normalize(-.25*lateral+.42*v+float3(0,0,.90))));
float strip=exp(-pow(abs(a-.62)*2.9,2.0))*.92+exp(-pow(abs(a+.42)*3.2,2.0))*.47;
float glow=exp(-pow(abs(a-.33)*12.,2.0))*.32+exp(-pow(abs(a+.8)*13.,2.0))*.52;
float lightBand=exp(-pow(abs((r.x+.34*r.z)-.03)*13.,2.0))*.46;
float3 rgb=Tint;
float3 col;
if(k<1.5){
 float flash=exp(-pow(abs((r.x+.34*r.z)+.105)*10.,2.0));
 float falloff=saturate(.43+.61*sin(r.x*12.+r.z*1.76+1.6)+flash*.52);
 float key=exp(-pow(abs(r.x-.31*r.z-.27)*7.,2.));
 float metal=clamp(.17+L*.44+strip*.71+.31*glow+lightBand+.16*r.x+.12*rim,.26,2.)*(.52+.70*falloff+.45*key)+.3*flash;
 if(rgb.x>.181)metal+=.12+.54*exp(-pow(abs(r.x*.97+r.z*.16+.17)*8.,2.));
 col=rgb*(metal+.084*w+.047*q)+(.078*glow+rim*.076+lightBand*.023+.031*flash+.028*key)*float3(.88,.96,1.05);
}else{
 float sheen=(.004+strip*.011+glow*.010+lightBand*.004)*(k<2.5?1:.56);
 float speck=1+q*.17;
 if(k>2.5 && k<3.5){
  float g=p.y*48+2.*sin(p.x*3.+cos(p.y*11.))+.84*sin(p.x*5+p.y*8)+sin(p.x*1.1)*12;
  speck+=sin(g)*.072+.08*sin(g*.46)+.085*sin(g*.87)+.04*w;
 }
 if(k>3.5 && k<4.5){
  float f=sin((p.x+.54*p.y)*111.)*sin((p.y-.54*p.x)*98.);
  speck+=q*.37+f*.19+.09*sin(p.x*33+p.y*11.);
 }
 col=rgb*speck*(.47+.96*L+.18*strip)+sheen+rim*.056;
 if(k>4.5)col=rgb*(.69+.55*L);
}
return min(1.,col)*0.92;
