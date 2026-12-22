"""Cuts the chosen takes and levels them on the scale heard after the game mix.

python Assets/Grenades/Caldera/Audio/Throw/mix.py [cue ...]   (from the project root)"""
import sys
sys.path.insert(0,'.agents/skills/shadyport-sound/scripts')
import numpy as np, soundfile as sf, clean_sound as c
from scipy.signal import resample
from concurrent.futures import ProcessPoolExecutor
SR=c.SR; OUT='Assets/Grenades/Caldera/Audio/Throw'; TAKES=OUT+'/raw'
# cue: in-game level, seconds, final fade, (take, semitones, seconds override), hiss level relative to the opening
R={'Pin':(-21,.30,.10,[('pin1',0),('pin2',0),('pin3',0)]),
 'Throw':(-20,.70,.25,[('air1',0),('air3',0),('air4',0)]),
 'Tremor_Bounce':(-15,.30,.15,[('tremorb2',0),('tremorb3',0),('tremorb2',-1.2)]),
 'Glare_Bounce':(-16,.30,.15,[('glareb1',0),('glareb3',0),('glareb4',0)]),
 'Mist_Bounce':(-16,.32,.18,[('mistb4',0),('mistb3',0),('mistb4',1.2)]),
 'Kelp_Bounce':(-16,.45,.20,[('kelpb4',0),('kelpb2',0),('kelpb3',0)]),
 'Tremor':(-8,2.45,.9,[('tremor1',0),('tremor3',0),('tremor4',0)]),
 'Glare':(-7.5,1.7,.6,[('glare3',0),('glare4',0),('glare2',0)]),
 'Mist':(-14,7.4,2.5,[('mist4',0),('mist1',0)]),
 'Kelp':(-14,7.3,2.5,[('kelp3',0),('kelp4',0)])}
def ease(n): return .5-.5*np.cos(np.linspace(0,np.pi,n))
def job(a):
    cue,i,take,tone=a; level,sec,fade,_=R[cue]
    x=c.read(f'{TAKES}/{take}.mp3')
    if tone: x=resample(x,int(len(x)*2**(-tone/12)))
    lead=.06 if cue=='Throw' else .003
    on=np.flatnonzero(abs(x)>abs(x).max()*(.05 if cue=='Throw' else .1))[0]
    x=x[max(0,on-int(lead*SR)):][:int(sec*SR)].copy()
    if cue in('Mist','Kelp'):
        # The opening pop hides the gas in the raw take: bring the hiss to a steady 13 dB below it, then let it die.
        cut,blend=int(.16*SR),int(.12*SR)
        ref=c.loudness(x[:cut]); hiss=c.loudness(x[int(.6*SR):int(1.6*SR)])
        g=10**((ref-13-hiss)/20); ramp=np.r_[np.zeros(cut),ease(blend),np.ones(len(x)-cut-blend)]
        t=np.arange(len(x))/SR
        x*=(1+(g-1)*ramp)*10**(-1.2*np.maximum(0,t-1)/20)
    f=int(fade*SR); x[-f:]*=np.cos(np.linspace(0,np.pi/2,f))**2
    n=max(48,int(lead*SR*.6)); x[:n]*=np.linspace(0,1,n)
    x/=10**(c.loudness(x)/20)
    head=min(len(x),SR)   # the loudest 100 ms are always in the first second
    def shape(g):
        y=x*g; k=abs(y)>.7; y[k]=np.sign(y[k])*(.7+.22*np.tanh((abs(y[k])-.7)/.22)); return y
    game=lambda d: c.loudness(c.game_mix(shape(10**(d/20))[:head],1.))
    # Short hits reach the same level twice because of the limiter: take the quieter, unsquashed one.
    top=20*np.log10(1.25/abs(x).max())
    if cue not in('Tremor','Glare'): top=min(top,-24)   # d is the WAV loudness: a spiky take may stay a little quieter
    # never push the wave more than 2 dB over full scale
    hi=-50.
    while hi<top and game(hi)<level: hi+=2
    hi=min(hi,top); lo=hi-2
    if game(hi)>=level:
        for _ in range(6):
            m=(lo+hi)/2
            if game(m)<level: lo=m
            else: hi=m
    y=shape(10**(hi/20)); y[0]=y[-1]=0
    sf.write(f'{OUT}/S_{cue}_{i}.wav',y,SR,subtype='PCM_16')
    return f'S_{cue}_{i} {take} {tone:+} {len(y)/SR:.2f}s wav {c.loudness(y):.1f} game {c.loudness(c.game_mix(y[:head],1.)):.1f} peak {abs(y).max():.2f}'
if __name__=='__main__':
    only=sys.argv[1:]
    jobs=[(q,i+1,*t) for q,v in R.items() if not only or q in only for i,t in enumerate(v[3])]
    with ProcessPoolExecutor(4) as e:
        for r in e.map(job,jobs): print(r)
