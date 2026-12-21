"""Convert Unreal framebuffer captures to WebP or synchronized H.264/AAC clips."""
import sys, subprocess, time
from pathlib import Path
from PIL import Image, ImageChops
import imageio_ffmpeg as ff
here=Path(__file__).resolve().parent
sound=here.parents[1]/'Assets/Grenades/Caldera/Audio'
ids='Mist Tremor Glare Pitch Beacon Kelp Echo shot blast'.split()
mode=sys.argv[1]
src=Path(sys.argv[2])
out=Path(sys.argv[3])
video=mode=='Field'
assert video or mode=='Orbit'
def wait(f):
    for i in range(600):
        if f.is_file() and f.stat().st_size>10000:
            with f.open('rb') as h:
                h.seek(-8,2)
                if h.read(4)==b'IEND':return
        time.sleep(.25)
    raise RuntimeError(f)
for i in range(int(sys.argv[4]),int(sys.argv[5])+1):
    label=ids[i]
    files=[src/f'{mode}_{i}_{f:03}.png' for f in range(144 if video else 50)]
    if not video:
        dst=out/label
        dst.mkdir(parents=True,exist_ok=True)
        for f,path in enumerate(files):
            wait(path)
            im=Image.open(path).convert('RGB')
            r,g,b=im.split()
            mask=ImageChops.lighter(ImageChops.lighter(r,g),b).point(lambda x:min(255,max(0,(x-2)*18)))
            bbox=mask.getbbox()
            assert bbox and min(bbox)>0 and bbox[2]<im.width and bbox[3]<im.height,(path,bbox)
            im.putalpha(mask)
            im.save(dst/f'{f}.webp',quality=92,method=3)
            path.unlink()
    else:
        dst=out/'campo'
        dst.mkdir(parents=True,exist_ok=True)
        wait(files[-1])
        cmd=[ff.get_ffmpeg_exe(),'-y','-loglevel','error','-threads','2','-framerate','24','-i',str(src/f'{mode}_{i}_%03d.png')]
        sources=[('Flight',0),(label if i<7 else 'Mist',600)]
        if i>=7:sources.append(('Cut' if i==7 else 'Tremor',1690))
        import wave,numpy as np
        mix=np.zeros(6*44100)
        for key,ms in sources:
            with wave.open(str(sound/('S_'+key+'.wav')),'rb') as wav:
                assert wav.getframerate()==44100 and wav.getnchannels()==1
                clip=np.frombuffer(wav.readframes(wav.getnframes()),'<i2')
            at=round(ms*44.1)
            mix[at:at+len(clip)]+=clip
        temp=src/f'mix_{i}.wav'
        try:
            with wave.open(str(temp),'wb') as wav:
                wav.setparams((1,2,44100,len(mix),'NONE','not compressed'))
                wav.writeframes(np.clip(mix*.78,-32767,32767).astype('<i2').tobytes())
            cmd+=['-i',str(temp),'-t','6','-pix_fmt','yuv420p','-c:v','libx264','-preset','veryfast','-threads','3','-crf','17','-movflags','+faststart','-c:a','aac','-b:a','144k',str(dst/(label+'.mp4'))]
            subprocess.run(cmd,check=True,timeout=120)
        finally:temp.unlink(missing_ok=True)
        for path in files:path.unlink()
    print(mode,label,flush=True)

