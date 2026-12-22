"""Original Fit12 UV material fields. No source pixels or mesh data required."""
from pathlib import Path
import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator

# Local texel x, y and half width along each spine.
brow = [
    [(530,2010,0),(518,1960,5),(516,1895,10),(521,1842,14),(520,1814,13),
     (531,1760,17),(530,1710,11),(538,1662,12),(528,1627,7),(522,1584,0)],
    [(490,1340,0),(481,1318,10),(485,1295,16),(476,1260,18),(486,1239,17),
     (481,1220,21),(493,1192,15),(486,1169,19),(487,1148,18),(477,1121,14),
     (481,1086,13),(471,1065,10),(471,1030,12),(466,995,8),(469,958,6),(463,881,0)],
    [(488,1194,9),(507,1160,5),(514,1139,0)],
    [(519,1852,7),(506,1826,3),(501,1809,0)]
]
cheek = [
    [(106,1500,0),(132,1435,8),(144,1391,15),(166,1353,21),(172,1315,18),
     (199,1264,23),(200,1226,21),(213,1168,17),(244,1103,21),(267,1074,24),
     (304,1055,21),(357,1008,25),(389,975,20),(419,963,19),(457,910,16),
     (473,867,22),(490,846,17),(525,782,20),(541,731,22),(577,692,15),
     (590,641,11),(630,607,0)],
    [(244,1103,12),(313,1085,15),(357,1080,10),(415,1052,8),(459,1040,0)],
    [(351,1014,16),(363,964,13),(390,925,11),(397,891,5),(413,858,0)],
    [(465,892,11),(504,862,8),(527,833,6),(545,796,0)],
    [(604,478,0),(635,453,9),(664,402,16),(699,389,14),(720,366,18),
     (751,317,12),(797,279,15),(823,231,11),(847,210,7),(874,162,4),(887,126,0)],
    [(716,372,10),(754,361,6),(799,327,0)]
]

def create(tracks, healed):
    rng = np.random.default_rng(9521 + healed)
    shape = (2048,1024)
    def noise(scale):
        samples = rng.standard_normal(tuple(round(i/scale) for i in shape), dtype='f')
        return cv.resize(samples,shape[::-1],interpolation=cv.INTER_CUBIC)
    y,x = np.indices(shape,dtype='f')+.5
    for axis in (x,y):
        axis += 1.65*noise(17)+.76*noise(6)+.28*noise(2)
    d = np.full(shape,10,dtype='f')
    weight = np.zeros_like(d)
    for path in tracks:
        knots = np.array(path, dtype=float)
        # Keep the feathered edges clear of the padded heart region.
        if healed:
            knots[:,0] -= 29*np.clip(1-abs(knots[:,1]-1240)/220,0,1)
            knots[:,1] -= 29*np.clip(1-abs(knots[:,1]-1080)/220,0,1)
        else:
            knots[:,0] += 26*np.clip(1-abs(knots[:,1]-1210)/340,0,1)
        lengths = np.linalg.norm(np.diff(knots[:,:2],axis=0),axis=1).cumsum()
        samples = PchipInterpolator(np.r_[0,lengths],knots)(np.linspace(0,lengths[-1],int(lengths[-1]/2)))
        for cx,cy,r in samples:
            region = np.s_[max(0,int(cy)-80):int(cy)+80,max(0,int(cx)-80):int(cx)+80]
            dist = np.hypot(x[region]-cx,y[region]-cy)/max(r,2)
            weight[region] = np.maximum(weight[region],np.minimum(1,r/10)*np.exp(-.59*dist**2))
            d[region] = np.minimum(d[region],dist)
    grain = noise(3)
    tone = np.clip(.93+.11*noise(26)+.055*noise(9)+.03*grain,.6,1.12)
    centre = weight*np.exp(-.65*d*d)
    rim = weight*np.exp(-3.3*(d-1.10)**2)
    if healed:
        light, pink = .94*centre, .72*rim+.08*weight
        elevation = .84*centre-.39*rim
    else:
        light, pink = .36*rim, .75*centre+.25*weight
        elevation = -.90*centre+.43*rim
    packed = np.zeros((2048,2560,4),dtype='uint8')
    packed[:,:,2] = 128
    values = np.stack([255*light*tone,255*pink*tone,128+100*cv.GaussianBlur(elevation*tone,(0,0),1.85),
                       225*weight*tone],axis=2)
    packed[:,:1024] = np.rint(values.clip(0,255)).astype('uint8')
    return packed

if __name__ == '__main__':
    for i,paths in enumerate((brow,cheek),1):
        field = create(paths,i==2)
        assert cv.imwrite(str(Path(__file__).with_name(f'Scar{i:02}.png')),field[:,:,[2,1,0,3]])


