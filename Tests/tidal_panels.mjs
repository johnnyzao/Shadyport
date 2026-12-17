import {readFileSync} from "node:fs";
import assert from "node:assert/strict";

// Standalone checks against the actual cooked fleet inputs. Coordinates are cm.
function readParts(name) {
    const data = readFileSync(new URL('../Content/Shadyport/Frota/'+name+'.fvc', import.meta.url));
    assert.equal(data.toString('ascii', 0, 4), 'FVC1');
    let offset = 4;
    function uint() { const n = data.readUInt32LE(offset); offset += 4; return n; }
    function label() { const n = uint(); const s = data.toString('ascii', offset, offset+n); offset += n; return s; }
    function vector() {
        const v = [0,4,8].map(i => data.readFloatLE(offset+i));
        offset += 12;
        assert(v.every(Number.isFinite));
        return v;
    }
    const parts = {};
    for (let count = uint(); count; --count) {
        const key = label(), origin = vector(), points = [];
        const sections = uint();
        assert(sections && sections <= 40);
        for (let j = 0; j < sections; ++j) {
            label();
            const n = uint();
            assert(n && n % 3 === 0);
            for (let i = 0; i < n; ++i) {
                const p = vector();
                vector();
                if (key !== 'Body' && key !== 'Trim') points.push(p);
            }
        }
        parts[key] = {origin, points};
    }
    assert.equal(offset, data.length);
    return parts;
}
const car = readParts('mare'), bay = readParts('mareBay');
assert.deepEqual(Object.keys(car), ['Body','Roda_DE','Roda_DD','Roda_TE','Roda_TD','Hood','Boot','Trim']);
assert.deepEqual(Object.keys(bay), ['Body','arm0','shaft0','arm1','shaft1']);
for (const name of Object.keys(car).filter(k => k.startsWith('Roda_'))) {
    const {origin,points} = car[name];
    assert(Math.abs(origin[2]+Math.min(...points.map(p => p[2]))) < .01, name+' ground');
    assert(points.every(p => Math.abs(p[1]) < 30), name+' axle');
}
const extent = part => Math.max(...part.points.map(p => Math.hypot(...p)));
for (const i of [0,1]) {
    const arm = bay['arm'+i], shaft = bay['shaft'+i];
    const [x,y,z] = shaft.origin.map((a,j) => a-car.Hood.origin[j]);
    const [dx,dy,dz] = car.Hood.origin.map((a,j) => a-arm.origin[j]);
    for (let angle = 0; angle <= 40; ++angle) {
        const c = Math.cos(angle*Math.PI/180), s = Math.sin(angle*Math.PI/180);
        const length = Math.hypot(dx+c*x-s*z,dy+y,dz+s*x+c*z);
        assert(length < extent(arm)+extent(shaft), 'strut separated at '+angle);
        assert(length > Math.max(extent(arm),extent(shaft)), 'strut overran stop at '+angle);
    }
}
assert(car.Boot.points.some(p => p[2] > 45), 'wing must move with boot');
assert(car.Boot.points.some(p => p[0] < -45), 'boot skin missing');
assert(car.Hood.points.some(p => p[0] > 90), 'bonnet skin missing');
console.log('PASS Tidal GT panels, wheel hubs and both struts 0-40 degrees');
