import fs from 'node:fs';
import path from 'node:path';

const [source, destination] = process.argv.slice(2);
if (!source || !destination) throw new Error('node exportar_frota.mjs <pasta GLB> <destino>');
fs.mkdirSync(destination, {recursive:true});

for (const name of ['bica','cais','trovao','vertice']) {
    const file = fs.readFileSync(path.join(source,name+'.glb'));
    const length = file.readUInt32LE(12);
    const gltf = JSON.parse(file.toString('utf8',20,20+length));
    const binary = 28+length;
    const parts = new Map([['Body',{origin:[0,0,0], sections:new Map()}]]);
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
        if (/^(Roda_[DMT][ED]|Porta_[ED])$/.test(node.name)) {
            part={origin:position, sections:new Map()};
            parts.set(node.name,part);
        }
        if(node.mesh!==undefined) for(const primitive of gltf.meshes[node.mesh].primitives) {
            if(primitive.indices!==undefined || (primitive.mode??4)!==4) throw new Error('Expected unindexed triangles');
            const {POSITION,NORMAL}=primitive.attributes, count=gltf.accessors[POSITION].count;
            const material=gltf.materials[primitive.material].name;
            if(!part.sections.has(material)) part.sections.set(material,[]);
            const output=part.sections.get(material);
            for(let i=0;i<count;i++){
                const v=read(POSITION,i).map((x,j)=>x+position[j]-part.origin[j]);
                const n=read(NORMAL,i);
                output.push(-v[2]*100,v[0]*100,v[1]*100,-n[2],n[0],n[1]);
            }
        }
        for(const child of node.children||[]) visit(child,position,part);
    }
    gltf.scenes[gltf.scene].nodes.forEach(root=>visit(root,[0,0,0],parts.get('Body')));
    const chunks=[Buffer.from('FVC1')];
    const count=value=>{const b=Buffer.alloc(4);b.writeUInt32LE(value); chunks.push(b);};
    const string=value=>{const b=Buffer.from(value,'ascii');count(b.length);chunks.push(b);};
    const floats=values=>{const b=Buffer.alloc(values.length*4);values.forEach((v,i)=>b.writeFloatLE(v,i*4));chunks.push(b);};
    count(parts.size);
    for(const [label,{origin,sections}] of parts){
        string(label);
        floats([-origin[2]*100,origin[0]*100,origin[1]*100]);
        count(sections.size);
        for(const [material,data] of sections){string(material);count(data.length/6);floats(data);}
    }
    fs.writeFileSync(path.join(destination,name+'.fvc'),Buffer.concat(chunks));
    console.log(name,parts.size,Buffer.concat(chunks).length);
}
