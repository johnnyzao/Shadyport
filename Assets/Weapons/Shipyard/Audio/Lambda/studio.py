"""FUGA Lambda. Deterministic production stems for Doca 07 and the listening room."""
from functools import lru_cache
import argparse
import json
from pathlib import Path
import sys
import numpy as np
from scipy import signal
from scipy.io import wavfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
sys.path.insert(0, str(ROOT))
from Assets.Weapons.Shipyard.Audio.Lambda import foley
from Tools import echoes_audio

SR = 48000
TWO_PI = 2*np.pi
STYLES = foley.STYLES
CONTACTS = ('head','body','person','wall','metal','wood','glass')
# Close layer, mid layer, break, pitch, low centre, decay and reflections per model.
VOICES = (
    ('s3','bang4','pop',.98, 96,.33, .042),
    ('s2','bang2','snap',1.22,133,.25,.033),
    ('whip','bang9','bang6',.82,77,.46,.068),
    ('bang6','boom','s2',.90,69,.65,.105),
    ('s1','bang7','bang9',1.06,112,.36,.056),
    ('s2','s3','pop',1.29,151,.21,.023),
    ('bang10','bang9','whip',.75,62,.51,.074),
)
def n(sec):
    return int(round(sec*SR))

def tline(sec):
    return np.arange(n(sec))/SR

def filt(y,cut,mode='lowpass'):
    return signal.sosfilt(signal.butter(2,cut,fs=SR,btype=mode,output='sos'),y)

def unit(y):
    return y / max(1e-8,np.max(np.abs(y)))

@lru_cache(maxsize=64)
def sample(name):
    rate,y=wavfile.read(HERE/'Samples'/(name+'.wav'))
    assert rate==SR and y.ndim==1
    return y.astype(float)/32768.

def cut(name,pitch=1,decay=.18,lo=65,hi=15500):
    raw=sample(name)
    x=np.arange(0,len(raw)-1,pitch)
    y=filt(filt(np.interp(x,np.arange(len(raw)),raw),lo,'highpass'),hi)
    return unit(y)*np.exp(-np.arange(len(y))/(decay*SR))

def layer(dst,when,src,level):
    pos=n(when)
    size=min(len(src),len(dst)-pos)
    if size>0:
        dst[pos:pos+size]+=src[:size]*level

def glide(a,b,tau,fade,attack=.00065):
    t=tline(fade*6)
    phase=TWO_PI*(b*t+(a-b)*tau*(1-np.exp(-t/tau)))
    return np.sin(phase)*np.exp(-t/fade)*(1-np.exp(-t/attack))

def key(freq,decay,colour=0,slide=0,mod=0):
    # A short, tuned, mallet-like attack with partials dying faster than the fundamental.
    t=tline(decay*6)
    p=TWO_PI*freq*(t+slide*.015*(1-np.exp(-t/.015)))
    p+=mod*np.sin(2.01*p)*np.exp(-t/.027)
    ratio=(2.01,2.77,3.98,1.5,2.5)[colour]
    y=np.sin(p)+.31*np.sin(p*ratio)*np.exp(-t/(.42*decay))
    y+=.12*np.sin(p*(ratio+1.6))*np.exp(-t/.021)
    return unit(y*(1-np.exp(-t/.0007))*np.exp(-t/decay))

def room(y,dt,wet,tail=.065):
    early=y.copy()
    for pos,g in ((1,1),(1.39,-.61),(2.47,.36),(3.3,.19)):
        layer(y,dt*pos,filt(early,4700/pos),wet*g)
    if wet>.1:
        t=tline(tail*5)
        rng=np.random.default_rng(832)
        ir=filt(rng.normal(size=len(t)),6100)*np.exp(-t/tail)
        ir/=np.linalg.norm(ir)
        layer(y,dt*.63,signal.fftconvolve(early,ir),wet*.75)
    return y

def master(y,ceiling,energy,drive=1.5):
    y=filt(np.asarray(y,dtype=float),37,'highpass')
    y=filt(y,16300)
    y[:24]*=np.linspace(0,1,24)
    y[-720:]*=np.linspace(1,0,720)
    # Use the loudest 40 ms to keep a long echo from raising the transient level.
    sq=np.r_[0.,np.cumsum(y*y)]
    k=n(.04)
    rms=np.sqrt(np.max(sq[k:]-sq[:-k])/k)
    assert rms>1e-7
    z=y*(energy/rms)
    return np.tanh(z*drive/ceiling)*ceiling

def shot(i,style,take):
    s=STYLES.index(style)
    a,b,c,pitch,low,tail,early=VOICES[i]
    p=pitch*(.981 if take else 1.016)
    j=take*.002
    x=tline(min(.9,tail*1.05+(.12,.38,.085,.07,.17)[s]))*0
    add=lambda pos,y,g:layer(x,pos,y,g)
    if s==0:
        add(0,cut(a,p,.13),.94)
        add(.003+j,cut(b,p*.96,.21),.89)
        add(.012,cut(c,p*1.18,.075,1200),.34)
        add(.044+j,cut('plate',p*.69,.046,1350),.11)
        add(.002,glide(265,low,.012,.042),.38)
        room(x,early,.16,.068)
    elif s==1:
        add(0,cut(c,p*.89,.19,450),.92)
        add(.006+j,cut(b,p*.63,.42,49),.72)
        add(.021+j,cut('boom',p*.73,.32,48,7000),.59)
        add(.008,glide(172,low*.66,.019,.082),.52)
        add(.024,cut('bass',p,.25,47,670),.19)
        add(.071,cut(a,p*.68,.12,650),.19)
        room(x,early*1.22,.31,.14)
    elif s==2:
        add(0,cut('snap',p*1.29,.041,590),.61)
        add(.004,cut(a,p*1.06,.076),.91)
        add(.007+j,cut('jab',p*1.34,.08),.72)
        add(.002,glide(710*p,low*.9,.008,.036),.53)
        add(.019+j,cut(c,p*1.38,.049),.43)
        add(.048+j,cut('slap',p,.038),.27)
        add(.052,glide(2*low,low,.021,.022),.18)
        room(x,early*.5,.087)
    elif s==3:
        add(0,cut('slap',p*.91,.06),.87)
        add(.002,cut('hollow',p*1.13,.09),.8)
        add(.003,glide(9.8*low,low*1.22,.011,.036),.54)
        add(.016+j,cut(a,p*1.21,.043,300,7400),.62)
        add(.023,cut('hiss',p*1.16,.045,1500),.27)
        add(.038+j,glide(low*1.25,low*2.7,.024,.021),.23)
        room(x,early*.47,.11,.041)
    else:
        add(0,cut(a,p*.94,.086,520),.63)
        add(.008,cut(b,p*.8,.14,90,6000),.65)
        add(.001,glide(2420*p,low*.94,.009,.048),.33)
        add(.003,glide(375*p,low*.82,.019,.054),.41)
        add(.030+j,key(low*3.1,.04,4,.37,1.8),.24)
        add(.045,cut('hiss',p,.079,1700),.17)
        room(x,early*.82,.24,.085)
    return master(x,.67,.127,1.36)

def contact(name,style,take):
    s=STYLES.index(style)
    p=.969 if take else 1.024
    j=.0028*take
    x=np.zeros(n((.33,.46,.32,.34,.40)[s]))
    add=lambda pos,y,g:layer(x,pos,y,g)
    if name not in ('head','body','person'):
        a,b,hi={'metal':('metal','tin',13200),'wood':('plank','crack',8700),
                'glass':('brittle','glass',14900),'wall':('grit','wood',7400)}[name]
        pitch=p*(1,.85,1.06,1.145,.94)[s]
        add(0,cut(a,pitch,.103,100,hi),.92)
        add(.012+j,cut(b,pitch*.88,.119,170,hi),.52)
        if name=='glass':add(.045+j,cut('coin',1.74,.058,1700),.13)
        room(x,.021,(.07,.23,.09,.13,.16)[s])
        return master(x,.44,.066)
    if name=='head':
        if s==0:
            # Close, crisp, two textures: the painted shell, then a short bright ring.
            add(0,cut('slap',p*1.08,.035),.92)
            add(.001,cut('plate',p*1.52,.059,960),.72)
            add(.005+j,cut('fist',p*1.32,.058),.54)
            add(.009,cut('glass',p*1.32,.05),.47)
            add(.014,key(1568,.064,1,.05),.32)
            add(.031+j,cut('coin',p*1.45,.048,2750),.21)
        elif s==1:
            add(0,cut('pop',p*1.13,.058,850),.9)
            add(.002,cut('metal',p*1.22,.125),.68)
            add(.004,glide(370,79,.013,.067),.38)
            add(.008+j,cut('brittle',p*1.46,.092,1400),.45)
            add(.018,key(1174.66,.102,1,.07),.36)
            add(.055+j,key(1760,.086,1,.014),.16)
        elif s==2:
            add(0,cut('slap',p*1.18,.04),.87)
            add(.004,cut('plate',p*1.07,.056),.58)
            add(.003,glide(440,112,.013,.037),.41)
            add(.011,key(987.77,.035,2,.07,.48),.43)
            add(.065+j,key(1480,.06,2,.04,.22),.39)
            add(.067,cut('glass',p*1.65,.037),.20)
        elif s==3:
            add(0,cut('hollow',p*1.46,.067),.82)
            add(.002,cut('slap',p*1.3,.041),.71)
            add(.003,glide(410,936,.017,.031),.5)
            add(.051+j,cut('glass',p*1.46,.066),.27)
            add(.064,key(1318.51,.072,0,-.16),.37)
            add(.099,key(1975.5,.034,0,-.075),.14)
        else:
            add(0,cut('metal',p*1.6,.083),.68)
            add(.002,cut('slap',p*1.21,.04),.73)
            add(.002,glide(800,126,.015,.038),.4)
            add(.008,key(830.61,.062,4,.21,2.15),.41)
            add(.042+j,key(1661.22,.091,4,-.067,.85),.29)
            add(.076,cut('hiss',1.6,.075,2700),.21)
        room(x,.024,(.075,.23,.096,.07,.18)[s])
        return master(x,.69,.15,1.37)
    person=name=='person'
    pitch=p*(1.15 if person else .94)
    add(0,cut(('slap','wood','plate','hollow','metal')[s],pitch*1.21,.05,480,7300),.58)
    add(.002+j,cut('jab' if person else 'fist',pitch*(1.,.78,1.16,1.31,.92)[s],.07),.75)
    add(.003,glide((290,228,578,697,820)[s],(114,78,144,195,98)[s],.009,.036),.36)
    add(.011,cut('soft',pitch,.065),.47)
    if s==0:add(.015,cut('clack',pitch*.83,.028,1300),.18)
    if s==1:add(.025,cut('bang10',pitch*.69,.072,65,1250),.30)
    if s==2:add(.027,key(369.99,.042,2,.15),.23)
    if s==3:add(.039,glide(254,460,.021,.039),.33)
    if s==4:add(.027,key(293.66,.061,4,.18,2.),.25)
    room(x,.025,(.065,.24,.08,.07,.14)[s])
    return master(x,.56,.11,1.38)

def render():
    profiles=echoes_audio.reload_profiles()
    bank={}
    for style in STYLES:
        b=bank[style]={}
        for take in (0,1):
            for i,(_,duration) in enumerate(profiles):
                b[f'shot{i}_{take}']=echoes_audio.entry(shot(i,style,take))
                f=foley.render(i,style,take,duration)
                b[f'reload{i}_{take}']=echoes_audio.entry(master(f,.63,.115,1.4))
            for zone in CONTACTS:
                b[f'{zone}_{take}']=echoes_audio.entry(contact(zone,style,take))
        print(style,len(b),flush=True)
    bank['anterior']=echoes_audio.render()['direto']
    return bank

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--out',type=Path,required=True)
    out=parser.parse_args().out
    out.mkdir(parents=True,exist_ok=True)
    bank=render()
    (out/'bank.js').write_text('const BANK='+json.dumps(bank,separators=(',',':'))+';\n',encoding='utf-8')
    docs=[(d/'README.md').read_text(encoding='utf-8') for d in [HERE/'Samples',HERE/'Foley']]
    (out/'credits.txt').write_text('FUGA · Lambda   /   48 kHz · PCM 16 bits · mono\n\n'
        'Estalo · Trovão · Duplo · Bolha · Faísca. Cinco segundos por proposta na audição de 25 segundos.\n'
        'Composição, montagem e mistura de jogo para o FUGA. Cinco propostas, duas variações por ação. '
        'Anterior corresponde à primeira mistura Direto de Ecos 07 e usa os recursos originais do projeto. '
        'O ZIP Unreal contém os scripts e as amostras usadas na produção.\n\n'+'\n'.join(docs),encoding='utf-8')

    credits={'credits.txt':(out/'credits.txt').read_text(encoding='utf-8')}
    zip_script=(HERE/'Gallery/wavzip.js').read_text(encoding='utf-8')
    (out/'wavzip.js').write_text('const zipInfo='+json.dumps(credits)+';\n'+zip_script,encoding='utf-8')

if __name__=='__main__':
    main()
