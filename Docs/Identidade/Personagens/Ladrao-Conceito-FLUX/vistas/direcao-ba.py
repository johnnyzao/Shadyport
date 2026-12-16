from pathlib import Path
import tempfile, os
from gradio_client import Client
from PIL import Image
out=Path(__file__).resolve().parent
root=next(p for p in out.parents if (p/'Shadyport.uproject').exists())
head="Fair skinned young adult man, clean shaven slim angular face, defined jaw, straight nose, dark eyebrows, thick black rounded glasses with clear lenses. Tall copper red quiff sculpted into distinct curved pointed locks swept upwards and back, close faded dark brown sides."
clothes=" Short mustard yellow zipped bomber ending at the waist, ribbed waistband and cuffs, full length sleeves, bold cobalt stripe across chest and upper sleeves, dark triangular sleeve badge, plain mustard back crossed by one wide black strap from left shoulder, black watch on left wrist, loose dark navy cargo joggers down to white low top sneakers."
style=" Stylised polished 3D game character, soft studio lighting, plain grey background, no text."
with tempfile.TemporaryDirectory(dir=root/'output') as tmp:
    c=Client('black-forest-labs/FLUX.1-schnell',download_files=tmp,verbose=False,token=os.environ['HF_TOKEN'])
    for seed in [7,23,58]:
        portrait="Three head studies of the identical man side by side, complete hair visible. Left: front view with teal paisley bandana down around neck, mouth visible. Middle: side profile with same bandana pulled up over mouth and nose. Right: direct back view showing knot and short ends at nape. "+head+" Mustard jacket collar."+style
        body="Character turnaround sheet, six evenly spaced full length views of the SAME man in one row, relaxed A pose, aligned feet. Front, three quarter front, left profile, right profile, back, rear three quarter."+clothes+" "+head+" Teal paisley bandana low around neck, tied behind."+style
        for name,w,h,prompt in [('ba-rosto',1536,704,portrait),('ba-corpo',2048,832,body)]:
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

