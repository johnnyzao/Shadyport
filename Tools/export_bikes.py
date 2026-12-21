"""Convert the two approved Three.js GLBs into Shadyport FVC1 fleet meshes."""
import json
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Content/Shadyport/Frota'


GAME_CM = 115.0  # metres to cm plus the fleet scale, centred on the tyre contact plane

def srgb(x):
    return round(255 * (12.92*x if x <= .0031308 else 1.055*x**(1/2.4)-.055))


def fit_bin(body, slug):
    # Local centimetres on the tail deck, X towards the tank.
    wind = slug == 'vento'
    cx, height, slope, camber = (-84, 102.55, .20, .009) if wind else (-85, 102.7, .15, .002)
    paint = 'BayE9EFF5' if wind else 'Bay1D2128'

    def deck(x, y):
        return height - slope*x - camber*y*y

    # Cut through both layers of the fairing on the Faisca. Keep the
    # underside of the tail intact. The stepped flange covers the cut.
    def distance(v, plane):
        x,y,z = v[:3]
        x -= cx
        return (14+x,14-x,9+y,9-y,z-height+slope*x+7.5)[plane]

    dest = bytearray()
    for tri in struct.iter_unpack('<18f', body[paint]):
        poly = [tri[j:j+6] for j in (0,6,12)]
        if any(all(distance(v,i)<=0 for v in poly) for i in range(5)):
            dest.extend(struct.pack('<18f', *tri))
            continue
        for plane in range(5):
            if not poly:
                break
            inside, outside = [], []
            for a,b in zip(poly[-1:]+poly[:-1], poly):
                da,db = distance(a,plane),distance(b,plane)
                if da*db < 0:
                    t = da/(da-db)
                    cut = tuple(u+t*(v-u) for u,v in zip(a,b))
                    inside.append(cut)
                    outside.append(cut)
                if db>=0:
                    inside.append(b)
                if db<=0:
                    outside.append(b)
            for i in range(2,len(outside)):
                dest.extend(struct.pack('<18f',*outside[0],*outside[i-1],*outside[i]))
            poly = inside
    body[paint] = dest

    def face(color,a,b,c):
        a,b,c = [(x+cx,y,deck(x,y)+z+camber*y*y*min(1,max(0,-z/5))) for x,y,z in (a,b,c)]
        x,y,z = (v-u for u,v in zip(a,b))
        d,e,f = (v-u for u,v in zip(a,c))
        normal = (y*f-z*e,z*d-x*f,x*e-y*d)
        length = math.hypot(*normal)
        assert length > 1e-6
        n = tuple(v/length for v in normal)
        buf = body.setdefault('Bay'+color, bytearray())
        for p in (a,c,b):
            buf.extend(struct.pack('<6f',*p,*n))

    def contour(dx,dy,w,h,r,z):
        points = []
        for k,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
            for i in range(5):
                angle = math.pi*(k/2+i/8)
                points.append((dx+sx*(w-r)+r*math.cos(angle),dy+sy*(h-r)+r*math.sin(angle),z))
        return points

    def mould(dx,dy,profile):
        prev = None
        for w,h,r,z,color in profile:
            ring = contour(dx,dy,w,h,r,z)
            if prev:
                for i in range(len(ring)):
                    face(color,prev[i-1],prev[i],ring[i])
                    face(color,prev[i-1],ring[i],ring[i-1])
            prev = ring
        # The floor follows the longitudinal slope but is flat across the bike.
        for i in range(len(prev)):
            face(color,prev[i-1],prev[i],(dx,dy,z))

    mould(0,0,[
        (15.8,10.8,4,-1.7,None),
        (15.8,10.8,4,.34,'16191E'),
        (15.3,10.3,3.5,.74,'515B65'),
        (14.2,9.2,3,.74,'303740'),
        (13.8,8.8,2.8,.97,'626D77'),
        (13.3,8.3,2.5,.97,'20242A'),
        (12.9,7.9,2.4,.53,'12151A'),
        (12.1,7.1,2,-5.7,'303740'),
        (11.4,6.4,1.8,-6.25,'15181D'),
        (11,6,1.6,-6.25,'20242A')])
    for y in (-4,-2,0,2,4):
        mould(0,y,[(9,.46,.39,-6.55,None),(8.85,.29,.26,-5.94,'414952')])
    for x in (-11,11):
        for y in (-9.8,9.8):
            mould(x,y,[(.59,.59,.56,.63,None),(.52,.52,.49,.92,'94A0A9'),
                       (.22,.22,.20,.92,'BBC5CE'),(.18,.18,.16,.81,'181C20')])
    latch = -14.4
    mould(latch,0,[(1.31,3,.5,.65,None),(1.2,2.8,.4,1.21,'79848D'),
                   (.68,1.9,.26,1.21,'BBC5CE'),(.52,1.75,.22,1.02,'16191E')])


def split_saddle(parts, pivot):
    """Split the continuous Faisca cushion and piping at the pillion hinge."""
    for slot, data in parts['Boot'].items():
        fixed = parts['Body'].setdefault(slot, bytearray())
        moving = bytearray()

        def emit(tri, rear):
            for v in tri:
                pos = v[:3] if rear else tuple(a+b for a,b in zip(v,pivot))
                (moving if rear else fixed).extend(struct.pack('<6f', *pos, *v[3:]))

        for raw in struct.iter_unpack('<18f', data):
            tri = [raw[i:i+6] for i in (0,6,12)]
            halves = [[], []]
            edge = []
            for a,b in zip(tri[-1:]+tri[:-1],tri):
                if a[0]*b[0] < 0:
                    u = a[0]/(a[0]-b[0])
                    hit = (0.,)+tuple(v+u*(w-v) for v,w in zip(a[1:],b[1:]))
                    edge.append(hit)
                    for poly in halves:
                        poly.append(hit)
                halves[b[0]<0].append(b)
            for rear,poly in enumerate(halves):
                for i in range(2,len(poly)):
                    emit((poly[0],poly[i-1],poly[i]),rear)
            if len(edge)!=2 or slot!='Bay19191C':
                continue
            # The foam section is convex. Close both exposed ends, using
            # the same edge samples as the skin and Unreal's reverse winding.
            a,b = edge
            centre = (0.,0.,91.16-pivot[2])
            if a[1]*(b[2]-centre[2]) > b[1]*(a[2]-centre[2]):
                a,b = b,a
            for rear in (False,True):
                normal = (1. if rear else -1.,0.,0.)
                points = (centre,a,b) if rear else (centre,b,a)
                emit([p[:3]+normal for p in points],rear)
        parts['Boot'][slot] = moving


def convert(source, slug):
    data = (ROOT / 'Assets/Vehicles/Models/Motorbikes' / (source+'.glb')).read_bytes()
    size = struct.unpack_from('<I', data, 12)[0]
    doc = json.loads(data[20:20+size])

    def read(key):
        a = doc['accessors'][key]
        v = doc['bufferViews'][a['bufferView']]
        fmt = {5126:'<3f', 5123:'<H', 5125:'<I'}[a['componentType']]
        stride = struct.calcsize(fmt)
        assert v.get('byteStride', stride) == stride
        start = 28+size+v.get('byteOffset', 0)+a.get('byteOffset', 0)
        return list(struct.iter_unpack(fmt, data[start:start+a['count']*stride]))

    # Keep wheel indices stable. Only the passenger cushion lifts on either bike.
    seats = {'Passenger seat','Passenger seam'} if slug=='vento' else {'Two up saddle','Piped seam','Passenger welt'}
    parts = {'Body':{}, 'Roda_DE':{}, 'Roda_TE':{}, 'Boot':{}}
    # Keep the thick front edge of the lifted cushion clear of the bin rim.
    offsets = {'Body':(0,0,0), 'Boot':(-63,0,98) if slug=='vento' else (-56,0,97.6)}

    # Keep dashboard and fork caps fixed. Rotate the complete controls around the stem.
    parts['Handlebar'] = {}
    offsets['Handlebar'] = (56.35, 0, 103.5)
    controls = {
        'Tubular bar', 'Clip on', 'Riser', 'Clamp bolt', 'Control pod', 'Selector ring',
        'Grip flange', 'Grip', 'Grip grooves', 'Bar end collar', 'Bar weight', 'Bar plug',
        'Thumb rocker', 'Control mark', 'Lever clamp', 'Pivot bolt', 'Forged lever',
        'Lever end', 'Cable', 'Mirror mount', 'Mirror stem', 'Mirror pivot', 'Mirror shell',
        'Mirror rim', 'Mirror lens', 'Throttle ferrule', 'Outer rubber lip', 'Stem locknut',
        'Reach adjuster', 'Brake reservoir', 'Reservoir lid'
    }

    def visit(i, parent, part):
        node = doc['nodes'][i]
        assert not any(key in node for key in ('translation','rotation','scale'))
        name = node.get('name','')
        if name in controls:
            part = 'Handlebar'
        if name in seats:
            part = 'Boot'
        local = node.get('matrix', identity)
        m = [sum(parent[r+4*k]*local[4*c+k] for k in range(4)) for c in range(4) for r in range(4)]
        if name in ('FrontWheel','RearWheel'):
            part = 'Roda_DE' if name == 'FrontWheel' else 'Roda_TE'
            offsets[part] = (GAME_CM*m[12], -GAME_CM*m[14], GAME_CM*m[13])
        for child in node.get('children', []):
            visit(child, m, part)
        if 'mesh' not in node:
            return
        for primitive in doc['meshes'][node['mesh']]['primitives']:
            material = doc['materials'][primitive['material']]
            rgb = material['pbrMetallicRoughness'].get('baseColorFactor',[1]*4)
            slot = 'Bay'+''.join('%02X'%srgb(x) for x in rgb[:3])
            if name == 'Tyre':
                slot = 'rubber'
            elif material.get('alphaMode') == 'BLEND' and rgb[3] < .6:
                slot = 'glass'
            points = read(primitive['attributes']['POSITION'])
            normals = read(primitive['attributes']['NORMAL'])
            idx = [x[0] for x in read(primitive['indices'])] if 'indices' in primitive else list(range(len(points)))
            dest = parts[part].setdefault(slot, bytearray())
            # Cofactor transform for normals under non-uniform mesh scales.
            a,b,c,d,e,f,g,h,j = [m[t] for t in (0,4,8,1,5,9,2,6,10)]
            cof = (e*j-f*h,f*g-d*j,d*h-e*g,c*h-b*j,a*j-c*g,b*g-a*h,b*f-c*e,c*d-a*f,a*e-b*d)
            sign = math.copysign(1, a*cof[0]+b*cof[1]+c*cof[2])
            verts = []
            for p,n in zip(points,normals):
                x,y,z = [GAME_CM*(m[r+12]+sum(m[r+4*k]*p[k] for k in range(3))) for r in range(3)]
                u,v,w = [sum(cof[r*3+k]*n[k] for k in range(3)) for r in range(3)]
                norm = sign*math.hypot(u,v,w) or 1
                dx,dy,dz = offsets[part]
                verts.append((x-dx,-z-dy,y-dz,u/norm,-w/norm,v/norm))
            # Three.js shows both sides of sheet metal. FVC culls the reverse.
            # Only open surfaces need a back, never closed volumes or transparent panes.
            boundary = set()
            if material.get('doubleSided') and slot not in ('glass','rubber'):
                ids = [tuple(round(x, 4) for x in v[:3]) for v in verts]
                for i in range(0,len(idx),3):
                    a,b,c = (ids[j] for j in idx[i:i+3])
                    for u,v in ((a,b),(b,c),(c,a)):
                        if u != v:
                            boundary.symmetric_difference_update([tuple(sorted((u,v)))])
            for t in range(0,len(idx),3):
                p,q,r = (verts[k] for k in idx[t:t+3])
                x,y,z = [q[k]-p[k] for k in range(3)]
                u,v,w = [r[k]-p[k] for k in range(3)]
                cross = (y*w-z*v,z*u-x*w,x*v-y*u)
                if math.hypot(*cross) < .00001:
                    continue
                if sum(cross[k]*(p[k+3]+q[k+3]+r[k+3]) for k in range(3)) > 0:
                    q,r = r,q
                dest.extend(struct.pack('<18f', *p,*q,*r))
                if boundary:
                    for vertex in (p,r,q):
                        dest.extend(struct.pack('<6f',*vertex[:3],*(-n for n in vertex[3:])))

    identity = [int(i%5==0) for i in range(16)]
    for root in doc['scenes'][doc.get('scene',0)]['nodes']:
        visit(root, identity, 'Body')
    if slug=='faisca':
        split_saddle(parts, offsets['Boot'])
    fit_bin(parts['Body'], slug)
    packet = bytearray(b'FVC1'+struct.pack('<I',len(parts)))
    def label(s):
        packet.extend(struct.pack('<I',len(s))+s.encode('ascii'))
    for part,slots in parts.items():
        slots = {k:v for k,v in slots.items() if v}
        # Merge the nearest shades when the source exceeds the FVC section limit.
        while len(slots)>40:
            colors = [s for s in slots if s.startswith('Bay')]
            _,one,two = min((math.dist(bytes.fromhex(a[3:]),bytes.fromhex(b[3:])),a,b) for a in colors for b in colors if a<b)
            if len(slots[one])>len(slots[two]):
                one,two = two,one
            slots[two].extend(slots.pop(one))
        count = sum(len(v)//72 for v in slots.values())
        print(slug, part, offsets[part], len(slots), count)
        assert 0<count<=131071
        if part.startswith('Roda_'):
            radii = {s:max(math.hypot(p[0],p[2]) for p in struct.iter_unpack('<6f',v)) for s,v in slots.items()}
            radius = radii.pop('rubber')
            print('tyre',radius,'rim',max(radii.values()))
            assert radius > max(radii.values())+1
        label(part)
        packet.extend(struct.pack('<3fI',*offsets[part],len(slots)))
        for key,buf in slots.items():
            label(key)
            packet.extend(struct.pack('<I',len(buf)//24))
            packet.extend(buf)
    (OUT/(slug+'.fvc')).write_bytes(packet)


if __name__ == '__main__':
    convert('VentoRS','vento')
    convert('Faisca600','faisca')
