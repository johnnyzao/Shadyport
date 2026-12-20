"""Monta as cinco propostas de som da Placa (Palma, 2,0 s) e do Kit (Ombro, 5,0 e 5,5 s). Cada camada assenta no instante do gesto."""
import sys,os,json,numpy as np,soundfile as sf
from scipy.signal import resample_poly,butter,sosfiltfilt,fftconvolve
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from medir import rd
AQUI=os.path.dirname(os.path.abspath(__file__)); SR=48000; C={}
def fonte(n):
  if n not in C:
    x,sr=rd(f'{AQUI}/bruto/{n}.mp3'); C[n]=resample_poly(x,SR//300,sr//300)
  return C[n]
def filt(x,hz,tipo): return sosfiltfilt(butter(2,hz,tipo,fs=SR,output='sos'),np.pad(x,2000))[2000:-2000]
def nivel(x,w=.04):
  w=min(len(x),int(w*SR)); e=np.convolve(x*x,np.ones(w)/w,'same'); return 10*np.log10(e.max()+1e-12)
def camada(y,n,em,lv,pre=.03,pos=.2,lp=0,hp=0,pico=None):
  x=fonte(n); a=int((pico if pico is not None else abs(x).argmax()/SR)*SR); i,j=max(0,a-int(pre*SR)),min(len(x),a+int(pos*SR)); s=x[i:j].copy()
  if lp: s=filt(s,lp,'lowpass')
  if hp: s=filt(s,hp,'highpass')
  fi=max(48,min(a-i,int(.35*(a-i)))) if a-i>96 else 48; fo=int(.45*(j-a)); s[:fi]*=np.linspace(0,1,fi)**2 if fi>96 else np.linspace(0,1,fi); s[-fo:]*=np.cos(np.linspace(0,np.pi/2,fo))**2
  s*=10**((lv-nivel(s))/20); p=int(em*SR)-(a-i)
  if p<0: s=s[-p:];p=0
  s=s[:len(y)-p]; y[p:p+len(s)]+=s
def sala(y,q,seg=.16):
  r=np.random.default_rng(7); n=int(seg*SR); h=r.standard_normal(n)*np.exp(-np.arange(n)/(seg*SR/5)); h[:int(.006*SR)]=0; h=filt(h,2600,'lowpass'); h/=np.sqrt((h*h).sum())
  return y+10**(q/20)*fftconvolve(y,h)[:len(y)]
def acabar(y,rms):
  y=filt(y,45,'highpass'); n=len(y)
  for _ in range(6):
    y*=10**((rms-10*np.log10((y*y).mean()))/20); t=.66; k=abs(y)>t*.7; y[k]=np.sign(y[k])*(t*.7+t*.3*np.tanh((abs(y[k])-t*.7)/(t*.3)))
  y[:144]*=np.linspace(0,1,144); y[-1200:]*=np.linspace(1,0,1200); y[:2]=y[-2:]=0; return y
# Níveis em dB (RMS máx. de 40 ms). None retira a camada.
PLACA={
 'direto':  dict(guarda=-24,agarra=-21,sobe=-30,enfia=-22,mao=-34,corpo=-13,placa=-23,grave=None,velcro=-30,saca=-23,sala=None,sinal=None),
 'cinema':  dict(guarda=-23,agarra=-20,sobe=-27,enfia=-21,mao=-31,corpo=-14,placa=-20,grave=-11,velcro=-30,saca=-21,sala=-12,sinal=None),
 'blindagem':dict(guarda=-28,agarra=-21,sobe=-35,enfia=-27,mao=None,corpo=-17,placa=-13,grave=None,velcro=None,saca=-20,sala=-20,sinal=None),
 'cordura': dict(guarda=-22,agarra=-27,sobe=-25,enfia=-18,mao=-28,corpo=-18,placa=None,grave=None,velcro=-20,saca=-28,sala=None,sinal=None),
 'sinal':   dict(guarda=-28,agarra=-23,sobe=None,enfia=-23,mao=None,corpo=-14,placa=-21,grave=-18,velcro=None,saca=-26,sala=None,sinal=-21)}
KIT={
 'direto':  dict(guarda=-25,saca=-24,tira=-27,peso=-30,fecho=-21,tampa=-25,gaze=-26,pano=-32,toca=-27,trata=-28,fecha=-19,arruma=-25,sala=None,sinal=None,lp=0),
 'cinema':  dict(guarda=-24,saca=-22,tira=-25,peso=-24,fecho=-20,tampa=-23,gaze=-26,pano=-28,toca=-20,trata=-26,fecha=-17,arruma=-20,sala=-12,sinal=None,lp=0),
 'clinico': dict(guarda=-29,saca=-24,tira=-32,peso=None,fecho=-18,tampa=-26,gaze=-20,pano=None,toca=-32,trata=-27,fecha=-20,arruma=-31,sala=-22,sinal=None,lp=0),
 'pano':    dict(guarda=-23,saca=-27,tira=-23,peso=-26,fecho=-27,tampa=-28,gaze=-28,pano=-25,toca=-23,trata=-22,fecha=-24,arruma=-22,sala=None,sinal=None,lp=4200),
 'sinal':   dict(guarda=-28,saca=-26,tira=-28,peso=None,fecho=-21,tampa=-27,gaze=-25,pano=None,toca=-26,trata=-29,fecha=-19,arruma=-28,sala=None,sinal=-21,lp=0)}
def placa(v,k):
  y=np.zeros(2*SR); L=lambda n,em,c,**o: v[c] is not None and camada(y,n,em,v[c]+(k-1)*.5,**o); d=[0,.006,-.006][k]
  L(['guardar2','guardar3','guardar1'][k],.18+d,'guarda',pre=.16,pos=.14)
  L(['agarrar2','agarrar3','agarrar4'][k],.446+d,'agarra',pre=.07,pos=.22)
  L(['pano1','pano2','pano4'][k],.74+d,'sobe',pre=.13,pos=.15)
  L(['enfiar1','enfiar2','enfiar4'][k],1.215,'enfia',pre=.16,pos=.07)
  L(['pano4','pano3','pano1'][k],1.36,'mao',pre=.1,pos=.1)
  L('assentar1',1.507,'corpo',pre=.01,pos=.22,lp=[0,5200,3600][k])
  L(['claque2','claque1','claque3'][k],1.507,'placa',pre=.012,pos=.12)
  L(['grave4','grave3','grave4'][k],1.509,'grave',pre=.02,pos=.26,lp=[900,900,600][k])
  L(['velcro1','velcro2','velcro4'][k],1.585,'velcro',pre=.06,pos=.07)
  L(['sacar1','sacar4','sacar3'][k],1.94+.5*d,'saca',pre=.02,pos=.1,lp=6500); L(['pano2','pano1','pano3'][k],1.885,'guarda',pre=.08,pos=.1)
  L(['sinal1','sinal3','sinal4'][k],1.60,'sinal',pre=.01,pos=.34)
  if v['sala'] is not None: y=sala(y,v['sala'])
  return acabar(y,-27)
def instante(c,dur):
  # Relógio do Ombro no jogo (HandProgress): guarda a arma 0,28 s, trata, arruma devagar e saca nos últimos 0,2 s.
  u=.885*c/4.54 if c<4.54 else .885+.115*(c-4.54)/.36
  return .28+u*(dur-.48)
def kit(v,k,dur):
  y=np.zeros(round(dur*SR)); lp=v['lp']; d=[0,.008,-.008][k]
  L=lambda n,em,c,q=0,**o: v[c] is not None and camada(y,n,instante(em,dur),v[c]+q+(k-1)*.4,**{'lp':lp,**o})
  A=lambda n,em,c,**o: v[c] is not None and camada(y,n,em,v[c]+(k-1)*.4,**{'lp':lp,**o})
  A(['guardar2','guardar3','guardar1'][k],.18+d*.7,'guarda',pre=.16,pos=.14)
  A(['sacar1','sacar4','sacar3'][k],dur-.06+.35*d,'saca',**{'pre':.02,'pos':.1,'lp':lp or 6500}); A(['pano2','pano1','pano3'][k],dur-.115,'guarda',pre=.08,pos=.1)
  L(['tirarkit1','tirarkit2','tirarkit4'][k],.28+d,'tira',pre=.24,pos=.24); L(['arrumar1','arrumar4','arrumar2'][k],.40,'peso',pre=.02,pos=.14)
  a=[['abrir1','abrir3'],['abrir4','abrir1'],['abrir3','abrir2']][k]
  L(a[0],.635+d,'fecho',pre=.015,pos=.10); L(a[1],.795-d,'fecho',-1,pre=.015,pos=.12)
  L(['pano3','pano4','pano2'][k],1.15,'pano',pre=.15,pos=.15); L(['tampa1','tampa4','tampa3'][k],1.40,'tampa',pre=.04,pos=.26)
  L(['gaze4','gaze1','gaze3'][k],1.62+d,'gaze',pre=.16,pos=.10); L(['gaze2','gaze2','gaze4'][k],1.74,'gaze',-5,pre=.05,pos=.12)
  L(['pano1','pano2','pano4'][k],1.94,'pano',pre=.12,pos=.14)
  L(['grave3','grave4','grave3'][k],2.135,'toca',pre=.03,pos=.2,lp=520)
  n=['gazeB4','gazeB2','gazeB1'][k]; L(n,2.12,'trata',pre=0,pos=1.3,pico=.03)
  L(['grave4','grave3','grave4'][k],2.60,'toca',-7,pre=.03,pos=.2,lp=380)
  L(['pano2','pano3','pano1'][k],3.62,'pano',pre=.12,pos=.16); L(['pano4','pano1','pano3'][k],4.08,'pano',-3,pre=.15,pos=.15)
  L(['fechar1','fechar3','fechar4'][k],4.295,'fecha',pre=.012,pos=.12)
  L(a[1],4.435+d,'fecho',-1,pre=.012,pos=.07); L(['fechar2','abrir2','abrir4'][k],4.535,'fecho',pre=.012,pos=.11)
  L(['arrumar2','arrumar3','arrumar4'][k],4.80,'arruma',pre=.10,pos=.14); L(['tirarkit2','tirarkit4','tirarkit1'][k],4.76,'tira',-2,pre=.14,pos=.14)
  L(['sinal1','sinal3','sinal4'][k],4.60,'sinal',pre=.01,pos=.34,lp=0)
  if v['sala'] is not None: y=sala(y,v['sala'])
  return acabar(y,-28.5)
if __name__=='__main__':
  o=f'{AQUI}/propostas'; os.makedirs(o,exist_ok=True)
  for n,v in PLACA.items():
    for k in range(3): sf.write(f'{o}/placa-{n}-20-{"ABC"[k]}.wav',placa(v,k),SR,subtype='PCM_16')
  for n,v in KIT.items():
    for k in range(3):
      for q in (5.,5.5): sf.write(f'{o}/kit-{n}-{round(q*10)}-{"ABC"[k]}.wav',kit(v,k,q),SR,subtype='PCM_16')
