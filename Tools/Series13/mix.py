"""Shadyport · Vozes da Maré 12 para séries. Renderiza as tomas integrais a 48 kHz mono."""
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile
from scipy.interpolate import PchipInterpolator
from scipy.ndimage import gaussian_filter1d

import parselmouth as pm
from parselmouth.praat import call
import argparse
import io
root=Path(__file__).resolve().parents[2] / 'Assets/Interface/HUD/Series13'
def read(n):
    sr,x=wavfile.read(root/'Source'/'Takes'/(n+'.wav'))
    assert sr==24000 and x.ndim==1 and x.dtype==np.int16
    return x.astype(float)/32768
def filt(x,cut,mode,sr=48000,order=2):
    return signal.sosfilt(signal.butter(order,cut,mode,fs=sr,output='sos'),x)
def curves(x,stretch,knots,mix,tempo):
    # Corrigir apenas a parte sonora. A altura local mantém as inflexões de cada toma.
    s=pm.Sound(x,24000)
    m=call(s,'To Manipulation',.005,104,475)
    p=call(m,'Extract pitch tier')
    time0=np.array([call(p,'Get time from index',j+1) for j in range(call(p,'Get number of points'))])
    old=np.array([call(p,'Get value at index',j+1) for j in range(len(time0))])
    call(p,'Remove points between',0,s.duration)
    target=PchipInterpolator(*np.asarray(knots).T)(time0/s.duration)
    # Adouçar as mudanças locais de afinação, sem cruzar silêncios nem consoantes.
    values=np.log(old)*(1-mix)+np.log(target)*mix
    for part in np.split(np.arange(len(time0)),np.nonzero(np.diff(time0)>.012)[0]+1):
        if len(part)==0:continue
        contour=gaussian_filter1d(values[part],1.45,mode='nearest')
        for j,h in zip(part,np.exp(contour)):
            call(p,'Add point',time0[j],float(np.clip(h,112,430)))
    call([p,m],'Replace pitch tier')
    d=call(m,'Extract duration tier')
    for t,h in tempo:
        call(d,'Add point',t*s.duration,h*stretch)
    call([d,m],'Replace duration tier')
    return call(m,'Get resynthesis (overlap-add)').values[0]
def eq(x,freq,Q,db):
    a=10**(db/40)
    w=2*np.pi*freq/48000
    r=np.sin(w)/(2*Q)
    c=-2*np.cos(w)
    return signal.lfilter([1+r*a,c,1-r*a],[1+r/a,c,1-r/a],x)
def studio(x,level,env):
    # Uma só voz com compressão suave para manter o ataque das consoantes.
    x=signal.resample_poly(x,2,1)
    x=filt(x,82,'highpass')
    for b in [(234,.86,1.8),(660,1.08,-1.05),(1950,.84,2.85),(3880,1.06,.9),(7100,2.6,-1.65)]:
        x=eq(x,*b)
    # A presença cresce nas vogais e o ataque destaca as consoantes iniciais.
    drive=max(0,(level-2)/4)
    if drive:
        x=eq(x,2850,.84,drive*1.35)
        fast=np.sqrt(1e-10+signal.fftconvolve(x*x,signal.windows.hann(338)/168.5,mode='same'))
        slow=np.sqrt(1e-10+signal.fftconvolve(x*x,signal.windows.hann(3020)/1509.5,mode='same'))
        x*=1+drive*.33*np.clip(fast/(slow+.001)-.88,0,1)
    x*=.122/max(.0001,x.std())
    t=np.arange(len(x))/48000
    amp=np.sqrt(1e-10+signal.fftconvolve(x*x,signal.windows.hann(1520)/759.5,mode='same'))
    x*=np.minimum(1.65,(.145/np.maximum(.01,amp))**.45)
    x*=10**(np.interp(t/t[-1],*np.asarray(env).T)/20)
    # Reforçar o centro da voz sem acentuar os assobios no fim da frase.
    body=filt(x,[165,3800],'bandpass')
    x+=.017*np.tanh(body*4.5)
    x=.79*np.tanh(x*(1.22+.1*drive)/.79)
    x[:192]*=np.sin(np.linspace(0,np.pi/2,192))**2
    x[-672:]*=np.cos(np.linspace(0,np.pi/2,672))**2
    # Uma difusão escura e discreta, sem cópias da voz nem atrasos tonais.
    # Manter a duração exata de cada anúncio, incluindo a margem de saída.
    q=np.arange(19008)/48000
    rng=np.random.default_rng(907+level)
    ir=rng.standard_normal(len(q))*np.exp(-q/.048)
    ir*=np.clip((q-.019)/.022,0,1)
    ir/=np.linalg.norm(ir)
    send=np.interp(t/t[-1],[0,.65,.82,.95,1],[.018,.016,.026,.057,.065])
    wet=signal.fftconvolve(x*send,ir)
    wet=filt(wet,[240,4100],'bandpass')
    y=np.pad(x,(0,len(wet)-len(x)))+wet
    y*=min(.925/max(abs(y)),.141/np.std(y[:len(x)]))
    y[-3960:]*=np.cos(np.linspace(0,np.pi/2,3960))**2
    return np.rint(y*32767).astype('<i2')



# Cada linha especifica início e final, duração relativa, intensidade da afinação,
# pontos de altura em Hz, tempo local e dinâmica em decibéis.

takes={
'1':(0.025, 0.85, 1.01, 0.78, [(0, 181), (0.11, 189), (0.21, 199), (0.31, 168), (0.385, 174), (0.46, 201), (0.54, 266), (0.615, 227), (0.74, 158), (0.83, 142), (1, 135)], [(0, 0.92), (0.21, 0.98), (0.38, 0.855), (0.49, 1.09), (0.56, 1.245), (0.68, 0.92), (0.81, 0.985), (1, 0.99)], [(0, 0.4), (0.16, 0.3), (0.33, -1.15), (0.47, 0.35), (0.55, 1.68), (0.62, 1.1), (0.72, -0.45), (0.82, 1.35), (1, 0.5)]),
'first':(.135,1.135,.92,.50,[(0,210),(.16,297),(.26,234),(.44,154),(.62,245),(.69,275),(.83,180),(1,152)],[(0,1),(.26,1.09),(.45,.71),(.67,.83),(.80,1.18),(1,1)],[(0,3),(.14,1.5),(.30,.8),(.65,1.8),(.76,-1),(1,.6)]),
'2':(.024,.872,1.02,.52,[(0,209),(.12,269),(.22,255),(.36,195),(.44,174),(.56,237),(.64,221),(.78,166),(1,136)],[(0,.91),(.18,1.09),(.30,1.05),(.47,.74),(.60,.96),(.71,1.12),(1,1)],[(0,1.6),(.14,.55),(.39,-1.7),(.50,1.8),(.65,1.1),(1,-.72)]),
'3':(.238,1.235,.97,.56,[(0,200),(.10,258),(.19,327),(.26,302),(.44,212),(.53,191),(.64,289),(.71,255),(.82,183),(1,143)],[(0,.85),(.18,1.26),(.30,1.1),(.48,.75),(.60,.66),(.73,1.19),(.9,1.01),(1,.89)],[(0,.4),(.2,1.2),(.42,-1.1),(.57,2.4),(.71,3.8),(.87,1.1),(1,-1.5)]),
'4':(.177,1.188,.97,.84,[(0,248),(.094,356),(.18,351),(.26,266),(.35,256),(.405,304),(.49,192),(.63,247),(.707,330),(.78,269),(.88,175),(1,141)],[(0,1.09),(.13,1.32),(.28,.91),(.41,.89),(.56,.59),(.66,.93),(.752,1.32),(.86,1.11),(1,.89)],[(0,1.85),(.13,-1),(.25,-2.4),(.38,2.8),(.50,.8),(.64,3.6),(.74,4.25),(.85,1.9),(1,-.6)]),
'5':(.152,1.307,1.055,.46,[(0,255),(.11,318),(.18,301),(.27,227),(.35,245),(.44,338),(.51,412),(.58,383),(.70,269),(.77,202),(.88,151),(1,138)],[(0,.98),(.114,1.33),(.21,1.03),(.30,.73),(.39,.8),(.47,1.63),(.536,1.71),(.6,.99),(.7,.74),(.78,.89),(1,.95)],[(0,1.4),(.14,.8),(.29,-2.6),(.43,2.1),(.50,4.55),(.59,3.84),(.69,-1.8),(.80,2.1),(1,.65)]),
'6':(.077,1.138,1.235,.74,[(0,221),(.088,352),(.17,382),(.295,304),(.376,321),(.486,383),(.55,417),(.622,410),(.708,301),(.777,226),(.85,166),(1,137)],[(0,.98),(.12,1.21),(.25,.9),(.33,.86),(.43,1.08),(.505,1.50),(.568,1.59),(.67,1.22),(.73,.88),(.86,.95),(1,.89)],[(0,1),(.10,.43),(.23,-1.7),(.33,.26),(.445,.87),(.58,3.4),(.683,2.21),(.82,1.32),(1,.95)])
}
# Usar --check para comparar os bytes antes de gravar uma nova edição.
parser=argparse.ArgumentParser(description='Editar as vozes de Séries 13 a partir das tomadas Qwen.')
parser.add_argument('faixas',nargs='*',default=list(takes),help='1, first, 2, 3, 4, 5 ou 6. Por omissão recalcula todas as tomadas da série.')
parser.add_argument('--check',action='store_true',help='Verificar os WAV em disco sem os alterar.')
args=parser.parse_args()
for n in args.faixas:
    if n not in takes: parser.error('Faixa desconhecida: '+n)
    a,b,stretch,mix,pitch,tempo,dynamics=takes[n]
    # Fixar o ruído das consoantes surdas na ressíntese de Praat.
    pm.praat.run('random_initializeWithSeedUnsafelyButPredictably (184003)')
    samples=read(n)[round(a*24000):round(b*24000)]
    performance=curves(samples,stretch,pitch,mix,tempo)
    out=studio(performance,1 if n=='first' else int(n),dynamics)
    dest=(root if n=='first' else root/'Source'/'Direto') / ('Series13_' + ('First' if n=='first' else n) + '.wav')
    rendered=io.BytesIO()
    wavfile.write(rendered,48000,out)
    if args.check:
        if rendered.getvalue()!=dest.read_bytes():
            raise RuntimeError(f'A edição não corresponde ao ficheiro {dest}')
    else:
        dest.write_bytes(rendered.getvalue())
    print(dest.name,round(len(out)/48000,3),round(np.max(abs(out))/32768,3))
