"""Original procedural Foley. No samples. Python 3 + NumPy + SciPy."""
from pathlib import Path
import numpy as np
from scipy.signal import butter,sosfilt,fftconvolve
from scipy.io.wavfile import write
dst=Path(__file__).resolve().parents[2]/'Assets/Grenades/Caldera/Audio'
dst.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(907)
fs=44100
t=np.arange(int(5.5*fs))/fs
def noise(lo,hi):
    s=sosfilt(butter(3,[lo,hi],'bandpass',fs=fs,output='sos'),rng.normal(size=t.size))
    return s/s.std()
def env(at,attack,decay):
    x=np.maximum(t-at,0)
    return (1-np.exp(-x/attack))*np.exp(-x/decay)
def hold(end,release=.28):
    return np.clip((end-t)/release,0,1)
def sine(hz):return np.sin(2*np.pi*hz*t)
def pulses(rate):return (.5+.5*sine(rate))
def ding(at,hz,decay):
    return sum(sine(hz*r)*env(at,.0009,decay/r)/r for r in [1,1.52,2.77])
def click(at):
    return (.52*noise(800,5100)+.33*noise(165,650))*env(at,.00045,.016)
def flecks(count,end,lo,hi):
    s=np.zeros(t.size)
    for at in rng.uniform(.03,end,count):
        start=int(at*fs)
        u=t[:min(t.size-start,4600)]
        s[start:start+len(u)]+=np.sin(u*6.283*rng.uniform(lo,hi))*np.exp(-u*rng.uniform(40,560))*rng.random()
    return s
def export(key,s,end,level=.68):
    s=np.tanh(s*1.35)
    u=t[:int(.86*fs)]
    ir=rng.normal(size=len(u))*np.exp(-u*6.6)
    ir[:int(.028*fs)]=0
    ir/=np.linalg.norm(ir)
    wet=fftconvolve(s,ir)[:len(t)]
    s=s+.125*wet
    s=(s*hold(end,.14))[:round(end*fs)]
    s*=level/max(abs(s))
    print(key,round(end,2),round(20*np.log10(np.std(s)),1))
    write(dst/('S_'+key+'.wav'),fs,(s*32767).astype('<i2'))
export('Flight',noise(360,2700)*np.exp(-((t-.155)/.097)**2)*.33+click(.32)+.5*click(.47)+.25*click(.54),.75,.39)
export('Cut',.8*noise(1380,9000)*env(0,.0003,.017)+noise(175,800)*env(.005,.001,.057)+.21*noise(800,2400)*env(.08,.013,.105),.76,.49)
export('Mist',click(0)+.45*ding(.018,1180,.095)+noise(130,410)*env(.03,.012,.29)*.57+
       (.16*noise(510,2300)+.057*noise(3000,8900))*env(.08,.09,2.28)*(.78+.18*pulses(3.2)+.18*pulses(1.37)),5.4,.51)
export('Tremor',noise(1100,6200)*env(0,.001,.043)+noise(90,460)*env(.005,.003,.27)*.73+
       np.sin(6.283*(46*t-3.1*np.exp(-30*t)))*env(.012,.002,.24)+noise(40,97)*env(.07,.01,.58)*.6+
       .39*flecks(43,1.2,280,3850)+noise(200,850)*env(.22,.003,.34)*.21,2.56,.74)
export('Glare',noise(810,8100)*env(0,.0006,.066)*.76+noise(190,840)*env(0,.002,.128)*.42+
       .13*ding(.039,1420,.31)+.046*(sine(950)+sine(954))*env(.08,.075,.68),2.6,.55)
export('Pitch',.88*flecks(72,.37,1380,7990)+noise(80,515)*env(.035,.044,.52)*.69+
       (.092*noise(89,920)+.055*noise(880,3720))*(1+.45*pulses(3.21))*env(.1,.26,6.1)+.55*flecks(140,4.59,510,4180),5.24,.63)
export('Beacon',.41*click(0)+noise(230,520)*env(.02,.015,.23)*.39+
       (.14*noise(860,6200)+.13*noise(125,790))*env(.065,.14,8)*(.75+.19*pulses(12.11))+.41*flecks(198,4.84,1100,7500),5.36,.47)
export('Kelp',click(.03)+noise(140,900)*env(.07,.048,2.04)*(.23+.081*pulses(4.5))+
       .19*flecks(125,3.98,160,590)+.045*sine(148)*env(.18,.32,1.52),5.05,.48)
export('Echo',sum(.34*ding(at,659,.096)+.37*ding(at+.1,988,.14)+.13*noise(450,810)*env(at,.002,.063)
       for at in np.arange(0,4.16,.89)),5.1,.42)
