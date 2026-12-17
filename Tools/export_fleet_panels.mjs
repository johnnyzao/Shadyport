import fs from 'node:fs';
import path from 'node:path';

import {splitTruck} from './split_truck.mjs';
const source='Assets/Veiculos/Modelos/Frota';
const destination=process.argv[2] || 'Content/Shadyport/Frota';
const liners=JSON.parse(fs.readFileSync(path.join(source,'liners.json')));
const engines=JSON.parse(fs.readFileSync(path.join(source,'bays.json')));

fs.mkdirSync(destination, {recursive:true});

const fleet = ['bica','cais','trovao','vertice','regente'];
const selected = process.argv[3];
if (selected && !fleet.includes(selected)) throw new Error('Unknown vehicle');
for (const name of selected ? [selected] : fleet) {
    const file = fs.readFileSync(path.join(source,name+'-motor.glb'));
    const length = file.readUInt32LE(12);
    const gltf = JSON.parse(file.toString('utf8',20,20+length));
    const binary = 28+length;
    const parts = new Map([['Body',{origin:[0,0,0], sections:new Map()}]]);
    // Network surface anchors allow 17 bits per face. Keep the exterior
    // panels on Body and use a separate fixed part for detailing and cabin.
    const sedan = name==='regente';
    const cabinStart=sedan ? gltf.nodes.findIndex(n=>n.name==='Carpete') : -1;
    const cabinEnd=sedan ? gltf.nodes.findIndex(n=>n.name==='Roda_DE') : -1;
    if (sedan && (cabinStart<0 || cabinEnd<=cabinStart)) throw new Error('Missing Regente cabin boundaries');
    if (sedan) parts.set('Trim',{origin:[0,0,0], sections:new Map()});
    function read(index, i) {
        const a=gltf.accessors[index], view=gltf.bufferViews[a.bufferView];
        if(a.componentType!==5126 || a.type!=='VEC3' || view.byteStride || a.sparse) throw new Error('Unsupported accessor');
        const offset=binary+view.byteOffset+(a.byteOffset||0)+i*12;
        return [0,4,8].map(d=>file.readFloatLE(offset+d));
    }
    function visit(id,parent,part) {
        const node=gltf.nodes[id];
        const position=parent.map((v,i)=>v+(node.translation?.[i]||0));
        if(node.rotation||node.matrix||node.scale) throw new Error('Unexpected node transform');
        if (/^(Roda_[DMT][ED]|Porta_[ED]|Capô|Portao)$/.test(node.name)) {
            part={origin:position, sections:new Map()};
            parts.set(node.name==="Capô"?"Hood":node.name==="Portao"?"Boot":node.name,part);
        }
        if (sedan && (node.name.startsWith('Retrovisor ·') || (id>=cabinStart && id<cabinEnd)))
            part=parts.get('Trim');
        if(node.mesh!==undefined) for(const primitive of gltf.meshes[node.mesh].primitives) {
            if(primitive.indices!==undefined || (primitive.mode??4)!==4) throw new Error('Expected unindexed triangles');
            const {POSITION,NORMAL}=primitive.attributes, count=gltf.accessors[POSITION].count;
            const material=node.name==="Junta frontal"?"rubber":gltf.materials[primitive.material].name;
            // The nose medallion belongs to the damageable shell.
            const seam=sedan && node.name==='Juntas e vincos' && !['rim','mark','disc'].includes(material);
            const target=seam ? parts.get('Trim') : part;
            if(!target.sections.has(material)) target.sections.set(material,[]);
            const output=target.sections.get(material);
            for(let i=0;i<count;i++){
                const v=read(POSITION,i).map((x,j)=>x+position[j]-part.origin[j]);
                const n=read(NORMAL,i);
                output.push(-v[2]*100,v[0]*100,v[1]*100,-n[2],n[0],n[1]);
            }
        }
        for(const child of node.children||[]) visit(child,position,part);
    }
    gltf.scenes[gltf.scene].nodes.forEach(root=>visit(root,[0,0,0],parts.get('Body')));

    const bay=engines[name],hood=parts.get('Hood');
    const extra=new Map([['Body',{origin:[0,0,0], sections:new Map()}]]);
    for(let i=0;i<2;i++) for(let key of ['arm','shaft']) extra.set(key+i,{origin:[...bay.struts[i][key==='arm'?'base':'tip']],sections:new Map()});

    function reverseFaces(arr){
      const size=arr.length;
      for(let i=0;i<size;i+=18)for(let j of [0,12,6]){
        const k=i+j;
        arr.push(arr[k],arr[k+1],arr[k+2],-arr[k+3],-arr[k+4],-arr[k+5]);
      }
    }
    for(let arr of hood.sections.values()) reverseFaces(arr);
    const liner=liners[name], boot=parts.get('Boot');
    if(boot) for(const [slot,arr] of boot.sections){
        // Keep cabin glass classified as a pane when it moves into hatch space.
        if(slot!=='glass' && slot!=='window')reverseFaces(arr);
    }
    if(liner){
        // Keep the side liners inside the tapered rear quarters and below the glass.
        if(name==='vertice'){
            for(const {positions:p} of [...liner.fixed,...liner.moving]){
                for(let i=0;i<p.length;i+=3){
                    const side=Math.min(1,Math.max(0,(Math.abs(p[i])-.42)/.10));
                    const rear=Math.min(1,Math.max(0,(p[i+2]-2.25)/.10));
                    p[i+2]-=.075*side*rear;
                    p[i+1]-=.035*rear*Math.max(0,Math.min(1,(p[i+1]-1.12)/.10));
                }
            }
        }
        for(const m of liner.moving)m.part='boot';
        for(const [i,s] of liner.struts.entries()){
            extra.set('armRear'+i,{origin:s.base,sections:new Map()});
            extra.set('shaftRear'+i,{origin:s.tip,sections:new Map()});
        }
        for(const m of liner.rods)m.part=m.part.replace(/(\d)$/,'Rear$1');
    }
    const meshes=liner ? bay.meshes.concat(liner.fixed,liner.moving,liner.rods) : bay.meshes;
    for(let m of meshes){
      if(m.part.startsWith('shaft')){
        const {base,tip,shaftStart}=(m.part.includes('Rear')?liner:bay).struts[+m.part.slice(-1)];
        const length=Math.hypot(...tip.map((v,i)=>v-base[i]));
        const axis=tip.map((v,i)=>(v-base[i])/length);
        for(let i=0;i<m.positions.length;i+=3){
          const along=axis.reduce((sum,v,j)=>sum+v*(m.positions[i+j]-tip[j]),0);
          for(let j=0;j<3;j++)m.positions[i+j]+=axis[j]*along*(.95*length/(length-shaftStart)-1);
        }
      }
      let part=m.part==='boot'?boot:m.part==='hood'?hood:extra.get(m.part==='fixed'?'Body':m.part),key='Bay'+m.color;
      if(!part.sections.has(key))part.sections.set(key,[]);
      let arr=part.sections.get(key);
      for(let i of m.indices){
        let [x,y,z]=m.positions.slice(i*3,i*3+3).map((v,j)=>(v-part.origin[j])*100),[a,b,c]=m.normals.slice(i*3,i*3+3);
        arr.push(-z,x,y,-c,a,b);
      }
    }

    for(let [key,arr] of hood.sections) if(key.startsWith('Bay'))reverseFaces(arr);
    for(let arr of extra.get('Body').sections.values())reverseFaces(arr);
    if(boot)for(const [key,arr] of boot.sections)if(key.startsWith('Bay'))reverseFaces(arr);
    if(name==='cais')for(const [label,p] of parts)if(label.startsWith('Porta_')){
        for(const [slot,arr] of p.sections)if(slot!=='window' && slot!=='glass')reverseFaces(arr);
    }
    write(parts,name);
    if(name==='trovao'){
        // Six wheels + shell + bonnet use all eight network panel IDs.
        // Store the tailgate with the accessory parts instead.
        const tail=splitTruck(path.join(destination,'trovao.fvc'),file);
        extra.set('Boot',{origin:[tail.origin[1]/100,tail.origin[2]/100,-tail.origin[0]/100],sections:tail.slots});
    }
    write(extra,name+'Bay');
    function write(parts,name){
    if (sedan) {
        for (const [label,part] of parts) {
            const faces=[...part.sections.values()].reduce((sum,data)=>sum+data.length/18,0);
            if (!faces || faces>131071) throw new Error('Invalid Regente face count on '+label);
            // Centre the asymmetric overhangs on the Unreal collision origin.
            part.origin[2]-=.065;
        }
    }
    const chunks=[Buffer.from('FVC1')];
    const count=value=>{const b=Buffer.alloc(4);b.writeUInt32LE(value); chunks.push(b);};
    const string=value=>{const b=Buffer.from(value,'ascii');count(b.length);chunks.push(b);};
    const floats=values=>{const b=Buffer.alloc(values.length*4);values.forEach((v,i)=>b.writeFloatLE(v,i*4));chunks.push(b);};
    count(parts.size);
    for(const [label,{origin,sections}] of parts){
        const faces=[...sections.values()].reduce((sum,a)=>sum+a.length/18,0);
        if(!faces||faces>131071||sections.size>40)throw Error(name+' '+label+' '+faces+' faces '+sections.size+' sections');
        string(label);
        floats([-origin[2]*100,origin[0]*100,origin[1]*100]);
        count(sections.size);
        for(const [material,data] of sections){string(material);count(data.length/6);floats(data);}
    }
    fs.writeFileSync(path.join(destination,name+'.fvc'),Buffer.concat(chunks));
    console.log(name,parts.size,Buffer.concat(chunks).length);
}}
