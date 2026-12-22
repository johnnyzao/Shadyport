"""Apply the approved Fit12 finish to packed BGRA material channels."""
import cv2 as cv
import numpy as np

ZERO = np.array([128,0,0,128],'f')



def blur(x,s):
    return cv.GaussianBlur(x,(0,0),s)


def smooth(x):
    t = np.clip(x,0,1)
    return t*t*(3-2*t)


def revise(index, a):
    # Work in BGRA order. Keep the existing support, including protected cutouts.
    valid = (a[:,:,0]!=128)|(a[:,:,1]!=0)|(a[:,:,2]!=0)|(a[:,:,3]!=128)
    y,x = np.where(valid)
    box = np.s_[y.min()-16:y.max()+17,x.min()-16:x.max()+17]
    support = valid[box]
    h,g,r,q = (a[box].astype('f')-ZERO).transpose(2,0,1)
    rng = np.random.default_rng(2160+index)
    def noise(s):
        grid = rng.standard_normal(tuple(max(3,round(i/s)) for i in h.shape),dtype='f')
        return cv.resize(grid,h.shape[::-1],interpolation=cv.INTER_CUBIC)
    broad,medium,fine = noise(43),noise(13),noise(4)
    # Retain short suture and fragment details and the raised folds of the burn.
    width = {1:3.1,2:3.6,3:2.85,5:2.15,6:1.75,7:1.75,9:1.65,10:3.3}.get(index,2.4)
    inside = cv.distanceTransform(support.astype('u1'),cv.DIST_L2,5)
    feather = smooth(inside/(width*1.6))
    weight = smooth(np.maximum(np.maximum(r,g)/255,abs(h)/127)*2.1)
    # Temper the central crest, with low irregular stretches and intact relief.
    gain = {1:.78,2:.77,3:.78,4:.83,5:.84,6:.89,7:.87,8:.79,9:.9,10:.76}[index]
    factor = np.clip(gain+.095*broad+.065*medium+.022*fine,.48,1.04)
    shape = .38*h+.62*blur(h,width)
    relief = shape*factor + weight*(1.55*medium+.82*fine)
    relief = np.where((abs(h)>=20) & (relief*h<0), 0, relief)
    # Mix rim tissue into nearby skin tones while retaining each scar's colour family.
    warm = (.45*g+.55*blur(g,width*1.15))*np.clip(.77+.057*medium-.044*broad,.55,.95)
    pale = (.48*r+.52*blur(r,width))*np.clip(.86+.067*broad+.034*medium,.61,1.04)
    warm += weight*np.maximum(0,4.2+3.1*fine+4.4*medium)
    pale += weight*np.maximum(0,4.3+2.7*fine-4.1*medium)
    # Redistribute gloss along each path. One alpha level corresponds to 1/508.
    rough = (.45*q+.55*blur(q,width))*.79 + weight*(3.25*broad+2.45*medium+1.6*fine)
    channels = np.stack((relief,warm,pale,rough),2)*feather[:,:,None]
    revised = np.rint((channels+ZERO).clip(0,255)).astype('u1')
    assert np.all(revised[~support]==ZERO)
    if index in (3, 9):
        height = np.rint((revised[:, :, 0].astype('f') - 128) * 1.10) + 128
        assert height.min() >= 0 and height.max() <= 255
        revised[:, :, 0] = height
    a[box] = revised
    return a
