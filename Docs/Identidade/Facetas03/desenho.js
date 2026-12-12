// Leitor de malhas GLB do estudo. Os eixos do catálogo seguem os do Blender.
function renderer(canvas){
 const g=canvas.getContext('webgl2',{alpha:true,antialias:true,preserveDrawingBuffer:true})
 if(!g)throw Error('WebGL 2 indisponível')
 function shader(type,src){
  const s=g.createShader(type);g.shaderSource(s,'#version 300 es\nprecision highp float;\n'+src);g.compileShader(s)
  if(!g.getShaderParameter(s,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(s))
  return s
 }
 const P=g.createProgram()
 g.attachShader(P,shader(g.VERTEX_SHADER,`
 layout(location=0) in vec3 position;
 layout(location=1) in vec3 normal;
 uniform vec3 rot;
 uniform vec3 off;
 uniform vec3 joint;
 uniform float width;
 uniform float aspect;
 out vec2 tex;
 out vec3 norm;
 out vec3 view;
 mat2 rotate(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
 vec3 spin(vec3 p){
  p.xy=rotate(joint.z)*p.xy;
  p.yz=rotate(rot.x)*p.yz;
  p.xy=rotate(rot.y)*p.xy;
  p.xz=rotate(rot.z)*p.xz;
  return p;
 }
 void main(){
  vec3 p=position*100.;
  tex=p.xy;
  norm=spin(normal);
  vec3 j=vec3(joint.xy,0.);
  p=spin(p-j)*off.z;
  j.yz=rotate(rot.x)*j.yz;j.xy=rotate(rot.y)*j.xy;j.xz=rotate(rot.z)*j.xz;
  p+=j*off.z+vec3(off.xy,0.);
  view=vec3(0.,0.,75.)-p;
  gl_Position=vec4((150./width)*p.xy*vec2(1.,aspect),-3.*p.z,75.-p.z);
 }`))
 g.attachShader(P,shader(g.FRAGMENT_SHADER,`
 in vec2 tex;
 in vec3 norm;
 in vec3 view;
 out vec4 paint;
 uniform vec3 Tint;
 uniform float Kind;
 float saturate(float x){return clamp(x,0.,1.);}
 vec3 studio(vec3 NN,vec3 VV,vec2 p){
 // Luz de estúdio do Estaleiro. Sem texturas externas.
vec3 n=normalize(NN),v=normalize(VV);
vec3 r=reflect(-v,n);

float k=Kind;
float q=fract(sin(dot(floor(p*71.),vec2(12.9898,78.233)))*43758.5453)-.5;
float w=fract(sin(dot(floor(p*vec2(2,88)),vec2(24.23,31.41)))*10435.142)-.5;
float nn=saturate(dot(n,v));
float rim=pow(1.-nn,3.);
float a=r.z-r.x*.46;
float L=saturate(dot(n,normalize(vec3(-.25,.42,.90))));
float strip=exp(-pow(abs(a-.62)*2.9,2.0))*.92+exp(-pow(abs(a+.42)*3.2,2.0))*.47;
float glow=exp(-pow(abs(a-.33)*12.,2.0))*.32+exp(-pow(abs(a+.8)*13.,2.0))*.52;
float line=exp(-pow(abs((r.x+.34*r.z)-.03)*13.,2.0))*.46;
vec3 rgb=Tint;
vec3 col;
if(k<1.5){
 float flash=exp(-pow(abs((r.x+.34*r.z)+.105)*10.,2.0));
 float falloff=saturate(.43+.61*sin(r.x*12.+r.z*1.76+1.6)+flash*.52);
 float key=exp(-pow(abs(r.x-.31*r.z-.27)*7.,2.));
 float metal=clamp(.17+L*.44+strip*.71+.31*glow+line+.16*r.x+.12*rim,.26,2.)*(.52+.70*falloff+.45*key)+.3*flash;
 if(rgb.x>.181)metal+=.12+.54*exp(-pow(abs(r.x*.97+r.z*.16+.17)*8.,2.));
 col=rgb*(metal+.084*w+.047*q)+(.078*glow+rim*.076+line*.023+.031*flash+.028*key)*vec3(.88,.96,1.05);
}else{
 float sheen=(.004+strip*.011+glow*.010+line*.004)*(k<2.5?1.:.56);
 float speck=1.+q*.17;
 if(k>2.5 && k<3.5){
  float g=p.y*48.+2.*sin(p.x*3.+cos(p.y*11.))+.84*sin(p.x*5.+p.y*8.)+sin(p.x*1.1)*12.;
  speck+=sin(g)*.072+.08*sin(g*.46)+.085*sin(g*.87)+.04*w;
 }
 if(k>3.5 && k<4.5){
  float f=sin((p.x+.54*p.y)*111.)*sin((p.y-.54*p.x)*98.);
  speck+=q*.37+f*.19+.09*sin(p.x*33.+p.y*11.);
 }
 col=rgb*speck*(.47+.96*L+.18*strip)+sheen+rim*.056;
 if(k>4.5)col=rgb*(.69+.55*L);
}
return min(vec3(1.),col);
 }
 void main(){
  vec3 n=normalize(norm);
  vec3 c=studio(vec3(n.x,n.z,n.y),vec3(view.x,view.z,view.y),tex);
  paint=vec4(pow(max(vec3(.0),c),vec3(1./2.2)),1.);
 }`))
 g.linkProgram(P)
 if(!g.getProgramParameter(P,g.LINK_STATUS))throw Error(g.getProgramInfoLog(P))
 g.useProgram(P);g.enable(g.DEPTH_TEST)
 const loc=k=>g.getUniformLocation(P,k)
 const cache=[]
 function unpack(s){
  const raw=s,data=new DataView(raw.buffer)
  const n=data.getUint32(12,true),h=JSON.parse(new TextDecoder().decode(raw.slice(20,20+n))),start=28+n
  function buffer(i,target){
   let a=h.accessors[i],b=h.bufferViews[a.bufferView],k=start+(b.byteOffset||0)
   g.bindBuffer(target,g.createBuffer())
   g.bufferData(target,raw.subarray(k,k+b.byteLength),g.STATIC_DRAW)
   return a
  }
  return h.nodes.flatMap(node=>h.meshes[node.mesh].primitives.map(p=>{
   const vao=g.createVertexArray()
   g.bindVertexArray(vao)
   ;[p.attributes.POSITION,p.attributes.NORMAL].forEach((att,i)=>{
    const a=buffer(att,g.ARRAY_BUFFER);g.enableVertexAttribArray(i)
    g.vertexAttribPointer(i,3,a.componentType,false,h.bufferViews[a.bufferView].byteStride||0,a.byteOffset||0)
   })
   const idx=buffer(p.indices,g.ELEMENT_ARRAY_BUFFER)
   const m=h.materials[p.material].name, rgb=palette[m]
   return {vao,idx,key:node.name,tint:rgb[0].match(/../g).map(x=>Math.pow(parseInt(x,16)/255,2.2)),kind:rgb[1]}
  }))
 }
 return function(id,[roll,pitch,yaw,x,y,scale,moon,sun],w,h,fraction=1){
  if(w!==canvas.width||h!==canvas.height){canvas.width=w;canvas.height=h}
  g.viewport(0,0,w,h);g.clearColor(0,0,0,0);g.clear(g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT)
  g.uniform1f(loc('aspect'),w/h);g.uniform1f(loc('width'),[26.5,28.7,30.15][id]/fraction)
  g.uniform3f(loc('off'),x,y,scale)
  const rad=Math.PI/180
  g.uniform3f(loc('rot'),-roll*rad,pitch*rad,yaw*rad)
  for(const a of (cache[id]??=unpack(models[id]))){
   g.bindVertexArray(a.vao)
   const side=a.key==='DuetoLua'?1:a.key==='DuetoSol'?-1:0
   g.uniform3f(loc('joint'),side?.105:0,.719*side,(side===1?moon:side===-1?sun:0)*rad)
   g.uniform3fv(loc('Tint'),a.tint);g.uniform1f(loc('Kind'),a.kind)
   g.drawElements(g.TRIANGLES,a.idx.count,a.idx.componentType,a.idx.byteOffset||0)
  }
 }
}
