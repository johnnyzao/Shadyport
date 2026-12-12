"""Exercise the Facetas WAV contract, and optionally compare an Unreal mixer take."""
import argparse
import json
import sys
import wave
from pathlib import Path
import numpy as np
from scipy import signal
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
import facetas_audio as fx

def check_assets():
    expected,credits=fx.read_bank()
    clips={}
    cfg=json.loads((fx.AUDIO/'Direto'/'mix.json').read_text(encoding='utf-8-sig'))
    assert cfg['mix']=='Direto' and cfg['sha256']==fx.SHA256
    assert cfg['trim_db']==-4.0
    gain=10**(cfg['trim_db']/20)
    for key,source in credits.items():
        assert (fx.CREDITS/key).read_bytes()==source,key
    assert {f.stem for f in fx.SOURCE.glob('*.wav')}==fx.NAMES
    assert len(expected)==20
    unique=set()
    for key,approved in expected.items():
        path=fx.SOURCE/(key+'.wav')
        assert path.read_bytes()==approved,key
        with wave.open(str(path)) as f:
            assert f.getparams()[:3]==(1,2,48000)
            raw=f.readframes(f.getnframes())
        x=np.frombuffer(raw,dtype='<i2').astype(float)/32768
        clips[key]=x
        unique.add(raw)
        assert .05<np.max(abs(x))<.91 and max(abs(x[0]),abs(x[-1]))<.0001,key
    assert len(unique)==20
    for name in ['Vortice','Dueto','Vazante']:
        for action in ['Inspect','Draw']:
            cue=clips[name+action]
            assert .6 < len(cue)/fx.RATE < 3.6
    peak=0
    for button,offset in [('L',.164),('R',.281)]:
        for i in [1,2]:
            swing=clips[f'Swing{button}{i}']
            for material in fx.CONTACTS:
                for j in [1,2]:
                    contact=clips[material+str(j)]
                    total=np.zeros(fx.RATE)
                    total[:len(swing)]=swing
                    start=round(fx.RATE*offset)
                    total[start:start+len(contact)]+=contact
                    peak=max(peak,abs(total).max())
    assert peak<1
    print(f'Direto: 20/20 exact WAVs. Peak before trim {20*np.log10(peak):.2f} dBFS, after trim {20*np.log10(peak*gain):.2f} dBFS.')
    return clips

def check_mix(file,clips):
    with wave.open(str(file)) as f:
        assert f.getsampwidth()==2
        mix=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype(float).reshape(-1,f.getnchannels()).mean(axis=1)/32768
        rate=f.getframerate()
    assert abs(mix).max()<.999
    print(f'Mixer recording {len(mix)/rate:.2f} s, peak {abs(mix).max():.4f}')
    candidates=[]
    energy=np.r_[0,np.cumsum(mix**2)]
    for key,x in clips.items():
        # Match the mono source to the recorded bus regardless of channel count or device rate.
        y=signal.resample_poly(x,rate,fx.RATE) if rate!=fx.RATE else x
        corr=signal.correlate(mix,y,mode="valid",method="fft")
        level=energy[len(y):]-energy[:-len(y)]
        norm=corr/np.sqrt(np.maximum(level,1e-5)*y.dot(y))
        # A hit and its movement overlap. Both must survive the first pass.
        # A first cue may start exactly at sample 0 on an offline device.
        peaks,_=signal.find_peaks(np.r_[0.,norm,0.],height=.65,distance=int(rate*.45))
        for t in peaks-1:
            candidates.append((float(norm[t]),t,key,y))
    # Dueto and Vazante inspections include the same foley as short swings.
    # Subtract the strongest full matches before counting shorter ones. An
    # actual second voice remains in the recording after this subtraction.
    residual=mix.copy()
    found=[]
    levels=[]
    for score,t,key,y in sorted(candidates,key=lambda c:c[0],reverse=True):
        segment=residual[t:t+len(y)]
        projection=segment.dot(y)
        if projection < .05 * mix[t:t+len(y)].dot(y):
            continue
        scale=projection/y.dot(y)
        segment-=scale*y
        levels.append(scale)
        found.append((round(float(t)/rate,3),key,round(score,2)))
    remainder=residual.dot(residual)/mix.dot(mix) if found else 1.
    if levels:
        print(f'Median mixer gain {np.median(levels):.5f}, unexplained energy {remainder:.3%}')
    print(*sorted(found),sep='\n')
    names={k for _,k,_ in found}
    for model in ['Vortice','Dueto','Vazante']:
        for action in ['Draw','Inspect']:assert model+action in names,model+action
    for group in ['SwingL','SwingR','Stone','Metal','Glass','Wood','Body']:
        assert any(k.startswith(group) for k in names),group
    expected=[]
    for model in ['Vortice','Dueto','Vazante']:
        expected.extend([model+'Draw',model+'Inspect','SwingL2','SwingR1'])
    expected += ['SwingL2','Stone2','SwingR1','Metal1','SwingL2','Glass2','SwingR1','Wood1','Body1']
    assert [k for _,k,_ in sorted(found)]==expected,'Unexpected, missing or repeated cues in mixer output'
    assert remainder < .02,'Additional audio or distorted cues in mixer output'

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('--mix',type=Path)
    opt=args.parse_args()
    clips=check_assets()
    if opt.mix:check_mix(opt.mix,clips)

