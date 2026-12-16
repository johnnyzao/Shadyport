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
    for seed in [7,23,58]:
        f=face if seed!=113 else face.replace('around neck','covering mouth and chin').replace(', mouth visible','')
        prompt="Six full-body views in one row. Character rotation sheet of the same young adult male standing in relaxed A pose, front, three quarter, left side, right side, back and rear three quarter. Waist-length zipped mustard-yellow bomber jacket with elastic waistband, bold cobalt blue horizontal stripe across chest and upper sleeves, dark triangular patch on sleeve. Dark navy baggy cargo pants, chunky white sneakers, single black crossbody strap over left shoulder going across back, black watch. Tall fiery copper swept up quiff, brown undercut, black round glasses, teal paisley scarf low around neck, exposed chin. Realistic adult proportions, stylized AAA 3D game character render, grey studio background, aligned soles, no text."
        for name,w,h,prompt in [('bomber',2048,832,prompt)]:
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

