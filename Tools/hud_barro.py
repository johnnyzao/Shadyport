"""Bake the Shadyport HUD reliefs. Python + Pillow + scipy + numpy, no engine required."""
from pathlib import Path
from math import sin, cos, pi
import numpy as np
from PIL import Image, ImageDraw, ImageColor, ImageFilter
from scipy.ndimage import distance_transform_edt, gaussian_filter

S = 3
N = 128*S
atlas = Image.new("RGBA", (N*5, N*5))
rng = np.random.default_rng(7)
y, x = np.indices((N,N))/S
navy, blue, teal, mint = '#213944','#24577a','#30889a','#75d7b6'
cream, gold, clay, grey = '#f6e8cd','#ffc531','#eb7557','#405967'
black, red, sea = '#122733','#ab4734','#5fbebd'

def rect(x,y,w,h,r=0):
    return lambda d:d.rounded_rectangle(tuple(round(i*S) for i in (x,y,x+w,y+h)),r*S,255)

def disc(x,y,r):
    return lambda d:d.ellipse(tuple(round(i*S) for i in (x-r,y-r,x+r,y+r)),255)

def poly(*xy):
    return lambda d:d.polygon([round(i*S) for i in xy],255)

def stroke(w,*xy):
    def draw(d):
        d.line([round(i*S) for i in xy],255,round(w*S),joint='curve')
        for i in (0,-2): disc(xy[i],xy[i+1],w/2)(d)
    return draw

def new():
    global img
    img = Image.new("RGBA",(N,N))

def finish(i):
    atlas.paste(img,((i%5)*N,(i//5)*N))

def layer(c,r,*shapes,shadow=1):
    m=Image.new('L',(N,N))
    d=ImageDraw.Draw(m)
    for shape in shapes: shape(d)
    m=m.filter(ImageFilter.GaussianBlur(.42*S))
    if shadow:
        shade=Image.new('RGBA',m.size,(10,14,24,0))
        shade.putalpha(m.filter(ImageFilter.GaussianBlur((r*.28+.7)*S)).point(lambda p:p*.62))
        img.alpha_composite(shade,(round(r*.15*S),round(r*.43*S)))
    # Rounded lip, slight hand pressure and fine chamotte in the clay.
    a=distance_transform_edt(np.asarray(m)>122)/S
    t=np.clip(a/r,0,1)
    z=r*np.sqrt(2*t-t*t)+.18*np.sin(x*.16+y*.07)+.13*np.cos(y*.25-x*.08)
    z+=gaussian_filter(rng.normal(size=a.shape),1)*.075
    v,u=np.gradient(gaussian_filter(z,.4*S),1/S)
    dot=(.44*u+.66*v+.76)/np.sqrt(1+u*u+v*v)
    factor=.48+.68*dot+.06*(1-y/70)+rng.normal(0,.026,a.shape)
    rgb=np.array(ImageColor.getrgb(c))*factor[:,:,None]+(np.maximum(0,dot-.77)*70)[:,:,None]
    tile=Image.fromarray(np.uint8(np.clip(rgb,0,255)))
    tile.putalpha(m)
    img.alpha_composite(tile)

# First row and part of the second are nine-sliced slabs with a rolled edge.
for i,c in enumerate([navy,grey,cream,clay,mint,black,blue,gold]):
    new()
    layer(c,8,rect(7,8,114,115,23))
    layer(c,7,rect(7,5,114,114,23),shadow=0)
    finish(i)
# A travelling case with leather straps, handle, clasp and a tiny sticker.
new()
layer(black,5,rect(37,13,54,30,10))
layer(gold,3,rect(46,20,36,17,5))
layer('#bb6d23',7,rect(8,33,112,77,13))
layer(gold,9,rect(8,29,112,75,13))
layer('#9b552d',3,rect(26,29,11,76,4),rect(91,29,11,76,4))
layer(cream,2,rect(25,62,13,11,3),rect(90,62,13,11,3))
layer('#d18829',2,rect(50,53,28,21,5))
layer(black,2,rect(54,56,20,13,4))
layer(cream,2,rect(58,55,12,8,2))
layer(blue,2,disc(76,85,11))
layer(cream,1,poly(76,76,82,85,76,94,70,85))
finish(8)
# Harbour light on a miniature swell
new()
layer(blue,8,disc(64,63,54))
layer('#f6b780',4,disc(87,37,17))
layer(cream,5,poly(37,96,47,45,73,45,82,96))
layer(clay,3,poly(42,72,45,58,75,58,78,72))
layer(navy,2,rect(53,78,13,20,6),rect(38,42,44,7,3))
layer(cream,3,rect(46,26,27,17,3))
layer(clay,3,poly(38,27,60,11,81,27),rect(39,24,42,5,2))
for j,c in enumerate((teal,mint)):
    layer(c,4,stroke(10,*[a for i in range(75-14*j) for a in (26+7*j+i,90+j*13+3*sin(i/7+j))]))
finish(9)
for i,c in enumerate((mint,clay)):
    new()
    layer(c,9,disc(64,61,53))
    layer(navy,5,disc(64,60,43))
    layer(cream,5,rect(52,28,24,64,5),rect(32,48,64,24,5))
    finish(10+i)
# Compass and local heading pointer
new()
layer(cream,6,disc(64,62,54))
layer(blue,5,disc(64,62,47))
for j in range(12):
    a=j*pi/6
    layer(cream,1,stroke(3,64+37*cos(a),62+37*sin(a),64+42*cos(a),62+42*sin(a)))
layer(clay,4,poly(64,18,81,63,47,63))
layer(cream,4,poly(64,106,81,61,47,61))
layer(navy,3,disc(64,62,10))
finish(12)
new()
layer(black,4,poly(64,6,113,113,64,92,15,113))
layer(cream,4,poly(64,18,103,103,64,84,25,103))
finish(13)
# Bonnet of the Maré GT
new()
layer(black,3,rect(16,71,20,35,6),rect(92,71,20,35,6))
layer(mint,6,poly(15,73,32,28,95,28,113,73),rect(9,60,110,35,10))
layer(navy,4,poly(26,59,38,34,90,34,102,59),rect(44,76,40,13,5))
layer(cream,3,rect(16,68,22,12,5),rect(90,68,22,12,5))
finish(14)
# Traditional four-leaf tile
new()
layer(cream,5,rect(6,5,116,116,16))
for j in range(4):
    a=j*pi/2
    pts=[]
    for i in range(32):
        t=i*pi/16
        u,v=27+23*cos(t),14*sin(t)
        pts.extend((64+u*cos(a)-v*sin(a),63+v*cos(a)+u*sin(a)))
    layer(blue,3,poly(*pts))
    layer(teal,2,disc(64+39*cos(a+pi/4),63+39*sin(a+pi/4),8))
layer(cream,3,disc(64,63,16))
layer(clay,3,disc(64,63,9))
finish(15)
# Ferry, afternoon sun, pennant and waves
new()
layer('#f7ab67',7,disc(72,52,43))
layer(cream,3,stroke(4,17,37,27,42,37,35),stroke(3,29,23,36,27,43,21))
layer(navy,2,rect(61,14,4,39,2),rect(87,29,11,38,3))
layer(clay,2,poly(63,14,84,19,63,25),rect(86,28,13,6,2))
layer(cream,4,rect(40,42,43,24,5),rect(25,59,79,22,6))
layer(teal,2,rect(36,40,51,6,3))
layer(navy,2,*[rect(k,48,8,9,2) for k in (45,57,69)],*[disc(k,68,4) for k in range(34,102,12)])
layer(red,4,poly(8,76,119,76,101,99,29,99))
layer(clay,2,stroke(7,14,78,113,78))
layer(cream,2,disc(89,85,10))
layer(red,2,disc(89,85,5))
for j,c in enumerate((blue,sea,cream)):
    layer(c,3,stroke(8-j,*[a for i in range(97-16*j) for a in (16+8*j+i,96+j*9+3*sin(i/8+j))]))
finish(16)
new()
layer(blue,7,disc(64,62,54))
for j,c in enumerate((mint,cream,clay)):
    layer(black,2,stroke(8,29,40+j*22,99,40+j*22))
    layer(c,5,disc((49,79,55)[j],39+j*22,12))
finish(17)
for i,c in enumerate((mint,clay)):
    new()
    layer(c,5,poly(32,53,58,63,43,116,30,103,16,104),poly(96,53,70,63,85,116,98,103,112,104))
    layer(c,6,disc(64,49,43))
    layer(navy,5,disc(64,49,35))
    layer(cream,3,poly(*[a for j in range(10) for a in (64+(13 if j%2 else 28)*sin(j*pi/5),49-(13 if j%2 else 28)*cos(j*pi/5))]))
    finish(18+i)
for i,c in enumerate((mint,clay,cream,grey,teal)):
    new()
    layer(c,29,disc(64,60,52))
    finish(20+i)
atlas.save(Path(__file__).resolve().parents[1]/'Assets/Interface/HUD/Barro.png')

