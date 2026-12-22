"""Original Raven scar studies. The numerical fields are generated only in private output."""
from pathlib import Path
import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT/'output/raven-scars-study/series/art'
PRIVATE = next((Path.home()/'Humanoit/PrivateAssets').glob('*-Fit10-Blender/Fit12/Unreal/RavenLayers'))
SIZE = (4096,8192)
NEUTRAL = [0,0,128,0]
cv.setNumThreads(2)


def apply(index, original):
    """Return a new C/N/ORM list and signed height in millimetres. Keep the GL normal."""
    packed = cv.imread(str(OUT/f'Scar{index:02}.png'),cv.IMREAD_UNCHANGED)
    if packed is None or packed.shape != SIZE+(4,):
        raise ValueError('Missing or invalid private material field')
    b,g,r,a = (packed[:,:,k] for k in range(4))
    pos = np.where((b!=128)|(g>0)|(r>0)|(a>0))
    c,n,o = [q.copy() for q in original]
    h = np.zeros(SIZE,'f')
    h[pos] = (b[pos].astype('f')-128)/127
    light,pink,polish = [v[pos].astype('f')/255 for v in (r,g,a)]
    colour = c[pos].astype('f')
    # Preserve the wearer's pigmentation, including lip colour.
    colour += light[:,None]*([17,14,12]+.035*colour) - pink[:,None]*[9,20,16]
    c[pos] = np.rint(colour.clip(0,255))
    rough = o[:,:,1][pos].astype('f')-21*polish+5*pink
    o[:,:,1][pos] = np.rint(rough.clip(0,255))
    return [c,n,o],h


def surface():
    """Evaluate every chart independently at texel centres in the same 3D space."""
    mesh = np.load(PRIVATE/'mesh.npz')
    xyz = mesh['xyz'].astype('f')*1000
    uv = mesh['uv']*[8192,-4096]+[0,4096]
    selected = (xyz[:,:,2].max(1)>1395)&(xyz[:,:,1].min(1)<-12)
    xyz,uv = xyz[selected],uv[selected].astype('f')
    labels = np.zeros(SIZE,'i4')
    for i,tri in enumerate(np.rint((uv-.5)*16).astype('i4')):
        cv.fillConvexPoly(labels,tri,i+1,shift=4)
    row,col = np.nonzero(labels)
    points = np.empty((len(row),3),'f')
    for j in range(0,len(row),200000):
        s = slice(j,j+200000)
        t = labels[row[s],col[s]]-1
        p,q,r = uv[t].transpose(1,0,2)
        q,r = q-p,r-p
        d = np.column_stack((col[s],row[s])).astype('f')+.5-p
        def cross(a,b):
            return a[:,0]*b[:,1]-a[:,1]*b[:,0]
        det = cross(q,r)
        det[abs(det)<1e-6] = 1
        u,v = (cross(d,r)/det).clip(0,1),(cross(q,d)/det).clip(0,1)
        v = np.minimum(v,1-u)
        a,b,c = xyz[t].transpose(1,0,2)
        points[s] = a+u[:,None]*(b-a)+v[:,None]*(c-a)
    return row.astype('i4'),col.astype('i4'),points


# Coordinates in an anatomical tangent projection, millimetres. Third value is radius.
PATHS = {
 4: [[(-22,1563,.04),(-17,1563.3,.75),(-12,1564.1,1.08),(-8,1563.6,.78),
      (-3,1564.8,1.16),(1,1565.5,1.37),(5,1565.4,1.1),(8,1566.1,.84),
      (13,1565.6,1.14),(17,1566.3,.58),(23,1567.3,.02)],
     [(10,1565.8,.49),(13,1564.3,.43),(16,1563.7,.02)]],
 5: [[(8,1540,.02),(8.2,1536,.58),(9.3,1532,.96),(9,1528,1.16),
      (10,1523,.86),(9.6,1519,1.14),(10.4,1515,1.25),(11.7,1511,.83),
      (11.4,1507,.94),(12.3,1503,.62),(12.8,1498,.03)],
     [(11.4,1508,.58),(13.5,1505.5,.4),(14.6,1502.7,.03)]],
 6: [[(17,1540,.02),(21,1543,.97),(25.5,1545.5,1.28),(32,1548,1.04),
      (39,1552.5,1.38),(44,1554.3,.97),(51,1559,.04)]],
 8: [[(9,1657,.02),(16,1650,.66),(22,1643,1.02),(29,1638,1.39),
      (36,1630,1.07),(43,1625,1.46),(51,1617,1.18),(57,1613,.94),
      (65,1604,.78),(73,1598,.02)],
     [(43,1625,.72),(47,1620,.52),(52,1612,.02)],
     [(56,1615,.03),(60,1610,.61),(69,1604,.03)]],
 9: [[(12,1543,.03),(15,1540,.93),(18,1535,.02)],
     [(20,1531,.02),(23,1529,1.19),(26.5,1527,.03)],
     [(30,1543,.02),(33,1542,.97),(38,1542.5,.03)],
     [(34,1535,.02),(35,1534,.8),(36,1531,.02)],
     [(34,1522,.03),(36,1521,1.08),(40,1518,.03)],
     [(42,1534,.03),(45,1535,.72),(47,1535,.03)],
     [(47,1525,.04),(48.5,1524,.6),(50,1521,.02)],
     [(26,1516,.03),(27.5,1514,.7),(28,1512,.02)]],
 10: [[(27,1521,.02),(30,1516,.9),(32,1510,1.49),(35,1506,1.88),
       (35.8,1499,1.48),(39,1493,2.0),(40,1486,1.76),(43,1478,2.12),
       (42,1470,1.51),(44,1463,1.8),(43.5,1456,1.42),(46,1447,1.76),
       (45,1439,1.24),(46,1431,1.47),(43,1422,1.08),(40,1416,.71),(38,1405,.03)],
      [(40,1486,1.02),(44,1481,.94),(50,1476,.58),(54,1470,.02)],
      [(45,1447,.97),(41,1441,.72),(39,1434,.02)]]
}


def smooth(t):
    x = np.clip(t,0,1)
    return x*x*(3-2*x)


def field(index,u,v):
    rng = np.random.default_rng(1081+index)
    def noise(scale):
        # Continuous seeded value noise, shared by adjacent UV charts.
        grid = rng.standard_normal((512,512),dtype='f')
        return sample(grid,scale)
    def sample(grid,scale):
        coords = np.arange(len(u))
        # Keep the burn domains inside the native OpenCV sampling range.
        # Large vertical coordinates can collapse to one row on some builds.
        if index == 7:
            from scipy.ndimage import map_coordinates
            return map_coordinates(grid, [v/scale,u/scale], order=3, mode='grid-wrap')
        return np.concatenate([cv.remap(grid,(u[s]/scale).reshape(-1,1),(v[s]/scale).reshape(-1,1),
                               cv.INTER_CUBIC,borderMode=cv.BORDER_WRAP).ravel()
                               for s in np.array_split(coords,len(u)//30000+1)])
    large,mid,small,grain = noise(3.1),noise(1.13),noise(.48),noise(.19)
    if index==7:
        return burn(u,v,large,mid,small,grain)
    a = u+.21*noise(1.8)+.092*noise(.69)+.038*noise(.27)
    b = v+.20*noise(1.9)+.087*noise(.74)+.039*noise(.3)
    output = np.zeros((len(u),4),'f')
    for i,path in enumerate(PATHS[index]):
        knots = np.array(path)
        lengths = np.linalg.norm(np.diff(knots[:,:2],axis=0),axis=1).cumsum()
        curve = PchipInterpolator(np.r_[0,lengths],knots)
        s = np.linspace(0,lengths[-1],int(lengths[-1]*32)+2)
        line = curve(s)
        dist,j = cKDTree(line[:,:2]).query(np.stack((a,b),1))
        tx,ty = np.gradient(line[:,:2],axis=0).T
        side = np.tanh(((b-line[j,1])*tx[j]-(a-line[j,0])*ty[j])*140)
        radius = line[j,2]*np.clip(1+.12*large+.105*mid+.06*small,.6,1.48)
        d = dist/np.maximum(radius,.1)
        fade = smooth(radius/.78)
        body = np.exp(-1.65*d*d)*fade
        rim = np.exp(-7*(d-.99)**2)*fade
        core = body*np.clip(.9+.16*large+.125*mid+.07*small+.032*grain,.42,1.23)
        height = .54*core+(.147*side-.074)*rim+.04*body*small
        if index==6:
            # Healed puncture pairs and short compressed cross folds.
            for k,at in enumerate([6,10.6,15.1,20.2,25.9,30.2]):
                along = s[j]-at+.27*side*(-1 if k%2 else 1)
                cross = dist-(2.36+.36*np.sin(3*k)+.21*side)
                hole = np.exp(-3.1*along**2-3.1*cross**2)
                fold = np.exp(-3.5*along**2-.10*dist**2)
                height += .25*fold-.51*hole
                core += .47*fold
                rim += .97*hole
        vals = np.stack((core,.79*rim+.19*body,height,.84*body),1)
        take = (vals[:,0]+vals[:,1])>(output[:,0]+output[:,1])
        output[take] = vals[take]
    return output


def burn(u,v,large,mid,small,grain):
    # A contracted tissue island with scalloped borders and fine radial tension.
    x = u+.94*large+.31*mid+.12*small
    y = v+.67*mid+.25*small
    d = np.minimum.reduce([np.hypot((x-c)/w,(y-z)/h) for c,z,w,h in
        [(54,1554,15,19),(63,1569,11,15),(49,1536,11,15),(39,1549,8,7),(58,1541,10,9)]])
    edge = np.exp(-64*(d-.91)**2)
    inner = smooth((1.13-d)/.47)
    tissue = np.clip(.46+.22*large+.15*mid+.052*small+.034*grain,.03,1)
    # Fractured tension folds follow independent irregular tissue domains.
    fold = .79*large+.32*mid+.075*small
    strand = np.exp(-5.3*(fold-.24)**2)*inner*smooth(.6+.42*mid)
    strand += .56*np.exp(-7.3*(.47*large-.54*mid+.11*small+.45)**2)*inner
    light = inner*tissue+.22*edge+.23*strand
    pink = .58*edge+inner*(1-tissue)*.71
    height = inner*(.16*large+.073*mid+.029*small)+.23*edge+.21*strand
    return np.stack((light,pink,height,.55*light+.11*inner),1)


def generate(indices):
    row,col,xyz = surface()
    x,y,z = xyz.T
    heart = cv.imread(str(PRIVATE/'T_RavenControl.png'))[:,:2560,2]
    protected = np.zeros(SIZE,'u1')
    protected[1152:3200,1024:3584] = cv.dilate(heart,np.ones((13,13),'u1'))
    for index in indices:
        if index in (4,5):
            u,v = x,z
            front = y < -97
        elif index==10:
            u,v = x+.30*(y+90),z-.60*(y+90)
            front = (y < -18)&(x>7)
        else:
            u,v = .75*(x if index in (6,7) else -x)+.66*(y+90),z
            front = (y < -35)&((x>12) if index in (6,7) else (x<(-4 if index==8 else -12)))
        if index==7:
            bounds = [23,83,1515,1591]
        else:
            knots = np.vstack(PATHS[index])
            bounds = [knots[:,0].min()-6,knots[:,0].max()+6,knots[:,1].min()-6,knots[:,1].max()+6]
        a,b,c,d = bounds
        # The detached inner mouth charts project onto facial paths. Keep the exterior only.
        use = (row<3700)&front&(u>a)&(u<b)&(v>c)&(v<d)&(protected[row,col]==0)
        values = field(index,u[use],v[use])
        encoded = np.rint(values*[255,255,127,255]+NEUTRAL).clip(0,255).astype('u1')
        packed = np.zeros(SIZE+(4,),'u1')
        packed[:,:,2] = 128
        packed[row[use],col[use]] = encoded
        changed = (encoded!=NEUTRAL).any(1)
        points = xyz[use][changed]
        assert len(points)>100
        print(index,len(points),points.min(0),points.max(0),values[:,2].min(),values[:,2].max(),flush=True)
        assert cv.imwrite(str(OUT/f'Scar{index:02}.png'),cv.cvtColor(packed,cv.COLOR_RGBA2BGRA),
                          [cv.IMWRITE_PNG_COMPRESSION,2])


if __name__ == '__main__':
    import sys
    OUT.mkdir(parents=True,exist_ok=True)
    generate(list(map(int,sys.argv[1:])) or range(4,11))



