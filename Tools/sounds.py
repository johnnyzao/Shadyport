"""Original short, mono practice sounds, synthesized at import time."""
import math
import random
import struct
import wave
from pathlib import Path

CUES={"Tap":.39,"Snap":.26,"Ping":.105,"Chime":.32,"Latch":.28,"Slide":.56,
      "Stone":.19,"Metal":.34,"Glass":.38,"Wood":.21}

def generate(folder):
    folder=Path(folder)
    folder.mkdir(parents=True,exist_ok=True)
    rng=random.Random(789)
    result=[]
    rate=44100
    for name,length in CUES.items():
        data=bytearray()
        low=0
        for i in range(round(length*rate)):
            t=i/rate
            def osc(hz):
                return math.sin(math.tau*hz*t)
            def decay(k):
                return math.exp(-k*t)
            noise=rng.uniform(-1,1)
            low+=.15*(noise-low)
            if name in ("Tap","Snap"):
                f=1.38 if name=="Snap" else 1
                bass=math.sin(math.tau*f*(75*t+2.5*(1-decay(58))))
                sample=(.84*bass*decay(19*f)+.44*osc(433*f)*decay(66)
                        +.85*noise*decay(95)+1.4*low*decay(12*f))
                if t>.049:
                    sample+=.24*(noise+osc(275*f))*math.exp(-65*(t-.049))
            elif name=="Ping":
                sample=(.58*osc(1550)+.26*osc(2130)+.54*noise)*decay(53)
            elif name=="Chime":
                sample=(.52*osc(824)+.24*osc(412)+.46*noise)*decay(27)
                if t>.045:
                    sample+=.51*math.sin(math.tau*1236*(t-.045))*math.exp(-20*(t-.045))
            elif name=="Latch":
                sample=(noise+.65*osc(370))*sum(math.exp(-85*abs(t-k)) for k in (.02,.093,.19))
            elif name=="Slide":
                sample=(.16*noise+1.24*low)*math.sin(math.pi*t/length)**.6
            elif name=="Glass":
                sample=sum(.23*osc(2100+j*699)*math.exp(-26*abs(t-j*.019)) for j in range(6))
            elif name=="Metal":
                sample=(.29*osc(872)+.32*osc(1771)+.26*osc(3956))*decay(15)+noise*decay(105)
            elif name=="Wood":
                sample=(.78*osc(261)+.4*osc(483)+2*low)*decay(33)
            else:
                sample=(.83*noise+1.3*low+.51*osc(171))*decay(30)
            sample=math.tanh(sample*1.35)*min(1,i/25,(round(length*rate)-i)/130)
            data+=struct.pack("<h",round(30000*sample))
        path=folder/(name+".wav")
        with wave.open(str(path),"wb") as file:
            file.setparams((1,2,rate,0,"NONE","not compressed"))
            file.writeframes(data)
        result.append(path)
    return result
