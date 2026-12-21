// Orthographic ray integration over a stage in metres, Z-up. Static camera at (-1,-1,1).
struct Mar {
 float hash3(float3 p) {
   p=frac(p*.1031); p+=dot(p,p.yzx+33.33);
   return frac((p.x+p.y)*p.z);
 }
 float n(float3 p) {
   float3 i=floor(p),f=frac(p); f=f*f*(3.-2.*f);
   float3 a=float3(1,0,0),b=a.yxz,c=a.yzx;
   return lerp(lerp(lerp(hash3(i),hash3(i+a),f.x),lerp(hash3(i+b),hash3(i+a+b),f.x),f.y),
               lerp(lerp(hash3(i+c),hash3(i+a+c),f.x),lerp(hash3(i+b+c),hash3(i+1.),f.x),f.y),f.z);
 }
 float clouds(float3 p){
   return .57*n(p)+.28*n(p.yzx*2.15+1.91)+.15*n(p.zxy*4.6+7.13);
 }
};
Mar m;
float3 dir=float3(.57735027,.57735027,-.57735027);
float3 ray=Pos*.01;
float3 focus=float3(0,0,1.05);
float3 closest=ray+dir*dot(focus-ray,dir);
float3 screen=closest-focus;
float2 uv=float2(dot(screen,float3(-.7071,.7071,0)),dot(screen,float3(.408248,.408248,.816496)));
float t=max(0.,Age);
float3 ground=closest+dir*(closest.z*1.73205);
float dist=length(ground.xy);
float3 result=0;
float alpha=0;
float fade=1.-smoothstep(4.35,5.42,t);
bool smoke=Kind<.5 || abs(Kind-5.)<.5;
bool gas=Kind>4.5;
bool he=abs(Kind-1.)<.5;
bool fire=abs(Kind-3.)<.5;
bool flare=abs(Kind-4.)<.5;
float pop=he?t:Blast;
float blow=smoothstep(.0,.13,pop)*(1.-smoothstep(.38,1.64,pop));
float cutAmount=smoothstep(0.,.04,Shot)*(1.-smoothstep(.18,.86,Shot));
float size=(.08+.92*(1.-exp(-3.3*t)))*fade;
float drift=t*.115;
float jitter=m.hash3(floor(closest*250));
float3 wind=float3(drift,.06*sin(t),0);
float3 soot=float3(.07,.085,.12);
if (smoke || he || fire || flare) {
 [loop] for (int i=0;i<58;++i) {
   float3 p=closest+dir*(-3.65+(i+jitter)*.128);
   if(p.z<0 || alpha>.992)break;
   float3 rgb=0;
   float d=0;
   if(smoke && size>.001){
     float3 q=p-wind;
     q.z-=size*(gas?.49:1.04);
     float radial=length(q*float3(.49,.48,gas?1.26:.67));
     if(radial>size*1.36)continue;
     float3 v=q*1.39-float3(t*.08,0,t*.34);
     float n=m.clouds(v+float3(sin(v.y+t*.5),0,cos(v.x))*.32);
     float depth=(size*(.52+n*.91)-radial);
     d=smoothstep(-.08,.24,depth)*(gas?.32:.54);
     // A short screen-readable cut follows a 3D line, perpendicular distance in world units.
     float3 delta=p-float3(0,0,1.02+Offset);
     float aperture=length(float2(dot(delta,float3(.408248,.408248,.816496)),.21*dot(delta,dir)));
     d*=smoothstep(cutAmount*.51-.085,cutAmount*.51+.1,aperture+.09*n+.09*(1.-cutAmount));
     d*=smoothstep(blow*2.48-.12,blow*2.48+.18,length(p-float3(-.32,-.32,.82))+.29*n+.12);
     float light=saturate(.17+.22*p.z-.13*q.y+.64*(n-.46)-.42*depth);
     float shade=m.n(v*2.+float3(0,-.32,.36));
     light=saturate(light+.34*(n-shade));
     rgb=gas?lerp(float3(.083,.16,.035),float3(.73,.97,.22),light):
              lerp(float3(.088,.145,.20),float3(1.24,1.33,1.36),light);
     if(Blast>=0.)rgb+=float3(3.,.78,.13)*exp(-6.*Blast);
   }
   if((he||smoke) && pop>=0 && pop<2.1){
     float3 q=p-float3(-.32,-.32,.32+pop*.76);
     float r=length(q);
     if(r<2.5){
       float n=m.clouds(q*2.1-float3(0,0,pop*2.));
       float edge=(1.-exp(-12.*pop))*(.2+1.92*n)-r;
       float density=smoothstep(-.05,.29,edge)*(he?.54:.27)*(1.-smoothstep(.24,he?2.08:.56,pop));
       float hot=saturate(1.74-3.1*pop-.37*r+1.95*(n-.5));
       float3 ember=lerp(soot*(.55+n+p.z*.48),float3(4.,.39,.025),hot*hot)+float3(7,6,2)*pow(hot,9.);
       rgb=lerp(rgb,ember,saturate(density*4.));
       d=max(d,density);
     }
   }
   if(fire || flare) {
     float3 q=p;
     q.x-=p.z*.17;
     float r=length(q.xy);
     if(r>2.26)continue;
     float n=m.clouds(q*float3(2.6,2.6,1.74)-float3(0,0,t*2.75));
     if(flare){
       float w=.08+.27*p.z;
       float plume=smoothstep(.0,.26,w*(n*1.88)-r)*(1.-smoothstep(.44,3.8*size,p.z));
       d=plume*.42*fade;
       rgb=lerp(float3(.54,.012,.039),float3(1.65,.42,.26),n)+float3(8,.44,.03)*exp(-p.z*3.);
     }else{
       float heat=(1.-smoothstep(.54,1.95*max(size,.31),r))*(.3+1.62*n)-p.z*.76+1.67*(n-.57);
       d=.61*smoothstep(.04,.33,heat)*fade;
       rgb=lerp(float3(1.85,.048,.003),float3(5,1.35,.037),saturate(heat))+
           float3(2,2,.56)*smoothstep(.97,1.46,heat);
     }
   }
   result+=rgb*d*(1.-alpha);
   alpha+=d*(1.-alpha);
 }
}
float h=length(uv+float2(0,.63));
if(smoke){
 float shade=.47*(1.-smoothstep(.56,2.34*max(size,.25),length(ground.xy-wind.xy)))*size*(1.-blow);
 result+=soot*shade*(1.-alpha); alpha+=shade*(1.-alpha);
}
float3 glow=0;
if(pop>=0 && pop<1.){
 float r=length(ground.xy+.32);
 float ring=exp(-19.*abs(r-3.6*sqrt(pop)))*(1.-pop);
 glow+=float3(1.47,.72,.24)*(ring+exp(-h*1.65-9.*pop)*9.);
}
if(abs(Kind-2.)<.5 || flare){
 float radius=flare?.46:1.12;
 float brightness=flare?fade*(.9+.1*sin(t*34.)):exp(-t*3.9);
 float star=exp(-abs(uv.y+.63)*52.-abs(uv.x)*1.23)+exp(-abs(uv.x)*56.-abs(uv.y+.63)*2.5);
 glow+=(flare?float3(5,.16,.04):float3(3.4,2.97,1.55))*brightness*(exp(-h*2.4/radius)*3.+star);
}
if(Kind>5.5){
 float pulse=frac(t/.89);
 float wave=exp(-17.*abs(dist-2.9*pulse))+.35*exp(-19.*abs(dist-2.9*pulse+.26));
 glow=float3(.82,.43,2.6)*(wave*(1.-pulse)+exp(-5.*h))*fade;
}
float a=saturate(max(glow.r,max(glow.g,glow.b)));
alpha+=a*(1.-alpha);
return float4((result+glow)/max(.001,alpha),alpha);


