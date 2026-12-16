from pathlib import Path
import tempfile, os
from gradio_client import Client
from PIL import Image
out=Path(__file__).resolve().parent
root=next(p for p in out.parents if (p/'Shadyport.uproject').exists())
face="Stylised realistic 3D game art. One handsome lean adult male thief, fair skin, clean shaven angular jaw, high sculpted swept copper red pompadour with dark brown skin fade, thick black round clear eyeglasses, teal paisley bandana around neck tied with short knot behind, mouth visible."
coat=" Mustard yellow hip length bomber jacket with folded collar and ribbed hem, narrow horizontal cobalt blue chest stripe, dark triangular sleeve badge, one wide black strap from left shoulder diagonally across back to compact black sling bag, black wristwatch, dark navy cargo joggers, white leather sneakers."
light=" Soft studio light, seamless light grey backdrop, no text, no labels."
with tempfile.TemporaryDirectory(dir=root/'output') as tmp:
    c=Client('black-forest-labs/FLUX.1-schnell',download_files=tmp,verbose=False,token=os.environ['HF_TOKEN'])
    for seed in [7,41,113,82,309]:
        f=face if seed!=113 else face.replace('around neck','covering mouth and chin').replace(', mouth visible','')
        for name,w,h,prompt in [
            ('retrato',1536,704,'Head turnaround triptych. Three closeups of the same head side by side: FRONT, SIDE PROFILE, BACK OF HEAD. Entire hair and neck visible. '+f+' Yellow jacket collar.'+light),
            ('estudo',2048,768,'Character turnaround model sheet, six evenly spaced full length figures in a single row showing the same character from six angles: front, front three quarter, facing left, facing right, rear, rear three quarter. Identical standing A pose, arms slightly out, aligned feet, whole shoes visible. '+f+coat+light)]:
            dest=out/f'{name}-{seed}.png'
            if dest.exists():continue
            print(dest.name,flush=True)
            try:
                file,actual=c.predict(prompt,seed,False,w,h,4,api_name='/infer')
                assert int(actual)==seed
                with Image.open(file) as im:im.save(dest)
            except Exception as e:
                print(type(e).__name__,str(e).replace(os.environ['HF_TOKEN'],'***')[:230],flush=True)
                raise SystemExit(1)
