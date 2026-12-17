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
Mar m;// Back faces supply a ray endpoint for both outside and inside the proxy.
// Pos and GroundOrigin are world centimetres. All integration distances below are metres.
if (Facing > 0.0 || Age < 0.0) return 0.0;
float3 surface = (Pos.xyz - GroundOrigin.xyz) * .01;
float3 camera = (Eye.xyz - GroundOrigin.xyz) * .01;
float3 dir = normalize(-CameraRay.xyz);
float viewCos = max(.001, dot(ResolvedView.ViewForward, dir));
float surfaceDistance = dot(surface-camera, dir);
float3 origin = surface - surfaceDistance * dir;
float3 boundsMin = float3(-4.1,-4.1,-.03);
float3 boundsMax = float3(4.1,4.1,3.83);
float3 safeDir = sign(dir + 1.e-9) * max(abs(dir), 1.e-6);
float3 t0 = (boundsMin-origin)/safeDir;
float3 t1 = (boundsMax-origin)/safeDir;
float3 entry = min(t0,t1);
float start = max(0.0,max(entry.x,max(entry.y,entry.z)));
float end = min(surfaceDistance, surfaceDistance + .01*(OpaqueDepth - SurfaceDepth)/viewCos);
if (end <= start) return 0.0;
float stepLength = min(.128, (end-start)/6.0);
float3 focus = float3(0,0,.26);
float focusDistance = clamp(dot(focus-origin,dir),start,end);
float h = length(origin + dir*focusDistance - focus);
float floorDistance = abs(dir.z) < .001 ? -1.0 : -origin.z / safeDir.z;
bool floorVisible = floorDistance >= start-.015 && floorDistance <= end+.035;
float3 ground = origin + dir * floorDistance;
float dist = length(ground.xy);
float t=max(0.,Age);
float3 result=0;
float alpha=0;
float fade=1.-smoothstep(Lifetime-1.2,Lifetime,t);
bool smoke=Kind<.5 || abs(Kind-5.)<.5;
bool gas=Kind>4.5;
bool he=abs(Kind-1.)<.5;
bool fire=abs(Kind-3.)<.5;
bool flare=abs(Kind-4.)<.5;
float pop=he?t*.66:Blast;
float blow=smoothstep(.0,.13,pop)*(1.-smoothstep(he?.38:1.376,he?1.64:3.2,pop));
float cutAmount=smoothstep(0.,.04,Shot)*(1.-smoothstep(.12,.55,Shot));
float size=(.08+.92*(1.-exp(-3.3*t)))*fade;
float drift=gas?.12*sin(t*.4):.34*sin(t*.32);
float jitter=m.hash3(floor(surface*250));
float3 wind=float3(drift,.06*sin(t),0);
// The old volume is swept away once. Only the canister feeds the new plume.
bool clearing=Blast>=0. && Blast<.13;
float emission=Blast>=0.?max(0.,Blast-.32):t;
float widthFactor=smoothstep(.32,2.88,emission);
float heightFactor=smoothstep(0.,2.1,emission);
float sweep=smoothstep(0.,.13,Blast);
float jetTop=1.65*(1.-exp(-2.6*emission));
float jetWeight=(1.-smoothstep(1.25,2.88,emission))*fade;
if(!gas){
  if(clearing){widthFactor=1.;heightFactor=1.;}
  size=fade;
  wind*=widthFactor;
}
float3 soot=float3(.07,.085,.12);
if (smoke || he || fire || flare) {
 [loop] for (int i=0;i<74;++i) {
   float sampleDistance = start + (i+jitter)*stepLength;
   if (sampleDistance >= end) break;
   float3 p=origin+dir*sampleDistance;
   if(alpha>.997)break;
   if(p.z<0)continue;
   float3 rgb=0;
   float d=0;
   if(smoke && size>.001){
     float3 q=p-wind;
     q.z-=size*(gas?.49:1.04*heightFactor);
     float3 metric=float3(.49/Spread,.48/Spread,gas?1.26:.67);
     float radial=length(q*metric/max(float3(widthFactor,widthFactor,heightFactor),.001));
     if(gas)radial=length(q*metric);
     // A rising jet connects the nozzle to a rolling, widening cap.
     float jet=0.;
     float z=p.z-.17;
     [branch] if(!gas && jetWeight>0. && z>=0. && z<jetTop && dot(p.xy,p.xy)<1.44){
       float u=z/max(.001,jetTop);
       float phase=z*6.8-emission*8.6;
       float2 axis=float2(sin(phase),cos(phase*.83))*(.09*z);
       float cap=smoothstep(.44,.88,u)*smoothstep(.0,.68,emission);
       float radius=.085+.12*z+cap*(.12+.22*jetTop);
       float3 jetCoord=float3((p.xy-axis)*4.,z*3.8-emission*5.2);
       float curl=m.n(jetCoord+float3(cos(phase),sin(phase),0)*.48);
       float r=length(p.xy-axis)/radius;
       jet=jetWeight*(1.-smoothstep(.73,1.,u))*
           (1.-smoothstep(.38,1.18,r+.72*(.5-curl)))*(.48+.48*curl);
     }
     if(radial>size*1.36 && jet<=0.)continue;
     float3 v=q*1.39-float3(t*.08,0,t*.34);
     if(!gas)v.z-=1.85*emission*jetWeight;
     float n=m.clouds(v+float3(sin(v.y+t*.5),0,cos(v.x))*.32);
     float depth=size*(.52+n*.91)-radial;
     d=smoothstep(-.08,.24,depth)*(gas?.32:.75);
     if(!gas){
       d=max(d,smoothstep(-.04,.10,size*1.04-radial))*smoothstep(0.,.018,widthFactor);
       d=max(d,jet);
       if(clearing)d*=smoothstep(-.12,.18,length(p-float3(0,0,.82))+.29*n+.12-sweep*5.2)*(1.-sweep);
     }else{
       d*=smoothstep(-.12,.18,length(p-float3(0,0,.82))+.29*n+.12-blow*3.34);
     }
     float3 shotDir=CutDir.xyz*rsqrt(max(dot(CutDir.xyz,CutDir.xyz),.001));
     float3 delta=p-(CutPoint.xyz-GroundOrigin.xyz)*.01;
     float aperture=length(delta-shotDir*dot(delta,shotDir));
     d*=lerp(1.,smoothstep(cutAmount*.192-.028,cutAmount*.192+.04,aperture+.036*n),saturate(cutAmount*5.));
     float light=saturate(.17+.22*p.z-.13*q.y+.64*(n-.46)-.42*(gas?depth:max(depth,-.32))+.28*jet);
     float shade=m.n(v*2.+float3(0,-.32,.36));
     light=saturate(light+.34*(n-shade));
     rgb=gas?lerp(float3(.083,.16,.035),float3(.73,.97,.22),light):
              lerp(float3(.088,.145,.20),float3(1.24,1.33,1.36),light);
     if(Blast>=0.)rgb+=float3(3.,.78,.13)*exp(-6.*Blast);
   }
   if((he||smoke) && pop>=0 && pop<2.1){
     float3 q=p-float3(-.32,-.32,.32+pop*.76);
     float r=length(q)/(he?1.34:1.);
     if(r<2.5){
       float n=m.clouds(q*2.1-float3(0,0,pop*2.));
       float edge=(1.-exp(-12.*pop))*(.2+1.92*n)-r;
       float density=smoothstep(-.05,.29,edge)*(he?.54:.27)*(1.-smoothstep(gas?.24:.075,gas?.56:(he?.21:.28),pop));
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
     if(fire)r/=1.37;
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
       rgb=lerp(float3(1.52,.022,.003),float3(4.5,.71,.011),saturate(heat))+
           float3(1.6,1.15,.22)*smoothstep(.97,1.46,heat);
     }
   }
   d = 1.0-pow(1.0-saturate(d),stepLength/.128);
   result+=rgb*d*(1.-alpha);
   alpha+=d*(1.-alpha);
 }
}

if(smoke && floorVisible){
 float shadowScale=gas?1.:widthFactor;
 float shade=.47*(1.-smoothstep(.56,2.34*Spread*max(size,.25),length(ground.xy-wind.xy)/max(.001,shadowScale)))*size*shadowScale*(gas?1.-blow:(clearing?1.-sweep:1.));
 result+=soot*shade*(1.-alpha); alpha+=shade*(1.-alpha);
}
float3 glow=0;
if(pop>=0 && pop<1.){
 float r=length(ground.xy+.32);
 float ring=floorVisible?exp(-19.*abs(r-4.0*sqrt(pop)))*(1.-pop):0.;
 glow+=float3(1.47,.72,.24)*(ring+exp(-h*1.65-9.*pop)*9.);
}
if(abs(Kind-2.)<.5 || flare){
 float radius=flare?.58:1.48;
 float brightness=flare?fade*(.9+.1*sin(t*34.)):exp(-t*2.7);
 float star = exp(-24.*h);
 glow+=(flare?float3(5,.16,.04):float3(3.4,2.97,1.55))*brightness*(exp(-h*2.4/radius)*3.+star);
}
if(Kind>5.5){
 float pulse=frac(t/.89);
 float wave=floorVisible?exp(-17.*abs(dist-3.6*pulse))+.35*exp(-19.*abs(dist-3.6*pulse+.26)):0.;
 glow=float3(.82,.43,2.6)*(wave*(1.-pulse)+exp(-5.*h))*fade;
}
float a=saturate(max(glow.r,max(glow.g,glow.b)));
alpha+=a*(1.-alpha);
return float4((result+glow)/max(.001,alpha),alpha);



