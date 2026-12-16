"""Shadyport listening studies. Pass the parent of extracted Kenney packs (flat folders)."""
import sys
from pathlib import Path
import numpy as np
from scipy.signal import resample, butter, sosfilt
import soundfile as sf
root=Path(sys.argv[1])
dest=Path(__file__).resolve().parents[2]/'Assets/Partilhados/Audio/Estudos'
dest.mkdir(exist_ok=True,parents=True)
sr=48000
def mix(name,duration,*parts):
    out=np.zeros(round(sr*duration))
    for src,rate,delay,gain in parts:
        folder='impact-sounds' if src.startswith(('impact','footstep')) else 'interface-sounds'
        data,freq=sf.read(root/folder/(src+'.ogg'),always_2d=True)
        a=data.mean(axis=1)
        a=a[np.where(abs(a)>.007*max(abs(a)))[0][0]:]
        a=resample(a,round(len(a)*sr/(rate*freq)))
        k=int(sr*delay/1000)
        a=a[:len(out)-k]
        out[k:k+len(a)]+=a*(gain/max(abs(a)))
    out=sosfilt(butter(2,[58,15500],btype='bandpass',fs=sr,output='sos'),out)
    out[:20]*=np.linspace(0,1,20)
    end=int(min(duration*.38,.098)*sr)
    out[-end:]*=np.linspace(1,0,end)**2
    out=np.tanh(out*1.25)
    out*=min(.82/abs(out).max(),.115/np.sqrt(np.mean(out**2)))
    assert np.isfinite(out).all() and .3<max(abs(out))<.84
    sf.write(dest/(name+'.wav'),out,sr,subtype='PCM_16')
for i in range(3):
    mix('barro-corpo'+str(i),.18,('impactSoft_heavy_00'+str(i),1.16,0,.81),('impactWood_light_002',.89+i*.04,8,.35))
    mix('vidro-corpo'+str(i),.16,('impactPunch_medium_00'+str(i),1.12,0,.72),('impactPlate_light_003',1.42+i*.04,4,.34))
    mix('cais-corpo'+str(i),.16,('impactWood_medium_00'+str(i),1.17,0,.65),('impactSoft_medium_002',.83,6,.58))
mix('barro-cabeca',.36,('impactWood_heavy_002',1.27,0,.75),('impactGlass_light_002',1.48,11,.5),('impactPlank_medium_002',1.45,47,.23))
mix('barro-kill',.57,('impactPunch_heavy_003',.89,0,.75),('impactWood_light_004',1.2,57,.49),('impactPlate_medium_000',1.32,115,.32))
mix('vidro-cabeca',.39,('impactPunch_medium_000',.96,0,.73),('impactGlass_medium_003',1.18,12,.49),('impactGlass_light_004',1.43,43,.27))
mix('vidro-kill',.7,('impactSoft_heavy_002',.86,0,.83),('impactGlass_heavy_000',1.14,25,.49),('impactGlass_light_001',1.24,109,.42),('impactGlass_light_001',1.86,181,.21))
mix('cais-cabeca',.38,('impactMetal_light_003',1.45,0,.63),('impactSoft_heavy_004',1,5,.65),('impactTin_medium_001',1.38,53,.28))
mix('cais-kill',.72,('impactPlank_medium_001',.93,0,.82),('impactMetal_medium_002',1.17,48,.46),('impactBell_heavy_001',1.4,129,.29))
mix('MenuMove',.13,('impactWood_light_004',1.45,0,.37),('click_002',.83,4,.42))
mix('MenuConfirm',.28,('impactWood_medium_002',1.44,0,.62),('impactPlate_light_004',1.13,65,.4))
mix('CaseBounce',.38,('impactSoft_heavy_004',.82,0,.78),('impactWood_medium_002',.92,16,.47),('impactMetal_light_004',.86,76,.22))
mix('CaseCatch',.44,('footstep_carpet_002',1.43,0,.47),('impactSoft_medium_000',.78,31,.7),('impactMetal_light_001',1.13,120,.31))
mix('CaseThrow',.36,('footstep_carpet_000',.75,0,.48),('footstep_grass_002',.9,37,.24),('impactSoft_medium_004',1.21,116,.26))
