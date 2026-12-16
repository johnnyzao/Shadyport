from pathlib import Path
import tempfile, os, shutil
from gradio_client import Client
from PIL import Image
out=Path(__file__).resolve().parent
root=next(p for p in out.parents if (p/'Shadyport.uproject').exists())
base=(out.parent/'COMO-FOI-GERADO.md').read_text(encoding='utf8').split('```')[1].strip()
face="Same fair skinned young adult man, angular face, strong dark eyebrows, blue eyes, towering flame-shaped copper quiff with short brown faded sides, thick black round glasses with clear lenses, teal triangular bandana with fine white paisley covering mouth and chin, tied in a visible small knot with two short ends at nape. Mustard turned up collar."
prompts={
'rotacao':(2048,832,"Wide orthographic character turnaround sheet. Exactly SIX separate full body views of ONE identical thief in a single horizontal row, equal height, feet aligned, relaxed A-pose, entire shoes visible. In order: straight front, front three-quarter, left profile facing left, right profile facing right, straight back, rear three-quarter. "+base[base.index('Realistic'):]+ " "+face+" Two flap chest pockets, black watch on left wrist, single black bag strap on left shoulder in every view."),
'cabeca':(1536,768,"Stylised 3D heist game character head turnaround, three close-up busts side by side, straight front, strict side profile and directly from behind. Identical head repeated, full hair and neck visible, aligned eyes. "+face+" Clean detailed stylised game art, soft studio lighting, plain grey background, no text or logo.")}
(root/'output').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=root/'output') as tmp:
    c=Client('black-forest-labs/FLUX.1-schnell',download_files=tmp,verbose=False,**({'token':os.environ['HF_TOKEN']} if os.getenv('HF_TOKEN') else {}))
    for seed in [7,41,113]:
        for name,(w,h,prompt) in prompts.items():
            dest=out/f'{name}-{seed}.png'
            if dest.exists():continue
            print(dest.name,flush=True)
            try:
                file,actual=c.predict(prompt,seed,False,w,h,4,api_name='/infer')
                assert int(actual)==seed
                with Image.open(file) as im:im.save(dest)
            except Exception as e:
                print(type(e).__name__,str(e).replace(os.getenv('HF_TOKEN') or 'XXXXX','***')[:350],flush=True)
                if seed==7 and name=='cabeca':break
                if seed!=7:raise SystemExit(1)
        if not any(out.glob('*.png')):break
