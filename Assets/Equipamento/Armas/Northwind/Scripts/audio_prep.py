import sys, json, shutil, wave, base64
from pathlib import Path
import numpy as np, pyloudnorm as pyln
root=Path(sys.argv[1]); out=Path(sys.argv[2]); (out/'som').mkdir(parents=True,exist_ok=True)
M=root/'Assets/Armas/Estaleiro/Audio/Lambda/Masterizados'
src={
 'recarga_direto06.wav': root/'output/northwind-1218/ref/07-norte.wav',
 'disparo_anterior_a.wav': M/'Lambda0_shot5_0.wav','disparo_anterior_b.wav': M/'Lambda0_shot5_1.wav',
 'imp_parede.wav':M/'Lambda0_wall_0.wav','imp_metal.wav':M/'Lambda0_metal_0.wav','imp_vidro.wav':M/'Lambda0_glass_0.wav',
 'imp_madeira.wav':M/'Lambda0_wood_0.wav','imp_corpo.wav':M/'Polpa_body_0.wav','imp_cabeca.wav':M/'Polpa_head_0.wav',
}
# optional generated takes
gen=root/'Assets/Equipamento/Armas/Northwind/Audio'
for p in sorted(gen.glob('*.wav')): src[p.name]=p
meter=pyln.Meter(48000,block_size=0.2)
bank={}
for name,p in src.items():
    shutil.copyfile(p,out/'som'/name)
    w=wave.open(str(p)); assert w.getframerate()==48000 and w.getnchannels()==1 and w.getsampwidth()==2, name
    x=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768
    n=160; seg=np.array_split(np.abs(x),n); peaks=[round(float(s.max()),3) if len(s) else 0 for s in seg]
    pad=np.concatenate([x,np.zeros(max(0,int(0.45*48000)-len(x)))])
    lufs=float(meter.integrated_loudness(pad))
    bank[name]={'dur':round(len(x)/48000,4),'peaks':peaks,'lufs':round(lufs,2),'peak_db':round(20*np.log10(max(1e-9,np.abs(x).max())),2),'data':'data:audio/wav;base64,'+base64.b64encode(open(p,'rb').read()).decode()}
(out/'som'/'banco.js').write_text('window.BANCO='+json.dumps(bank)+';\n',encoding='utf-8')
for k,v in bank.items(): print(k,v['dur'],v['lufs'],v['peak_db'])
