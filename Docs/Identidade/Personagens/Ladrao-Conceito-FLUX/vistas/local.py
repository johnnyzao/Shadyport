from pathlib import Path
import subprocess,sys,ast
here=Path(__file__).resolve().parent
base=Path.home()/'FLUX-local'
exe=next(base.rglob('sd-cli.exe'))
values={n.targets[0].id:ast.literal_eval(n.value) for n in ast.parse((here/'direcao-ba.py').read_text(encoding='utf-8-sig')).body if isinstance(n,ast.Assign) and n.targets[0].id in ('head','clothes','style')}
head,coat,style=[values[k] for k in ('head','clothes','style')]
down=" Teal paisley bandana loosely tied around the neck below the exposed chin."
up=" Teal paisley bandana pulled up covering the nose, mouth and chin, tied at the nape."
jobs={
'frente':(640,896,"Full length single adult male thief, relaxed A pose front view, centered from hair to shoes. "+head+down+coat+style),
'rosto':(1152,576,"Three close-up head views in one row, identical man seen from front, side profile and directly behind showing the knot at the nape. Entire hair visible. "+head+down+" Mustard jacket collar."+style),
'folha':(1536,640,"Six full body views of the same man on one horizontal line, turnaround sheet, front, three quarter, left profile, right profile, back and rear three quarter, A-pose, feet aligned. "+coat+head+down+style),
'dupla':(1024,640,"Two matching bust portraits side by side, identical man facing camera. Left portrait:"+down+" Right portrait:"+up+head+" Mustard bomber jacket, blue stripe, black shoulder strap."+style)}
hero="Adult male thief, athletic adult proportions, full body from hair to white sneakers, relaxed A pose. Mustard yellow bomber jacket with a prominent horizontal royal blue stripe across the chest and sleeves, zip front and black triangular sleeve patch, black sling bag strap, dark navy baggy cargo trousers. Teal paisley scarf around neck. Angular clean shaven face, round thick black eyeglasses, swept back spiky copper red pompadour with shaved sides. High-end stylized realistic 3D game character render, grey studio background."
jobs.update({
'modelo':(704,960,hero),
'trio':(1216,704,"Three full-length views side by side, front, strict side profile and back view of the same man. "+hero),
'seis':(1664,672,"Character turnaround sheet. Exactly 6 full length figures side by side in one row, identical outfit. Front, three quarter, facing left, facing right, rear, rear three quarter. "+hero),
'detalhe':(1152,576,"Head turnaround, three aligned busts of one man, straight front, perfect side, back of head. Teal paisley scarf knotted at nape. "+head+" Mustard bomber jacket."+style)})
jobs['assalto']=(704,960,"Masked thief, teal paisley bandana pulled high over his mouth and nose, only eyes visible behind round black glasses. "+hero.replace('Teal paisley scarf around neck.', 'Teal paisley bandana covering lower face.'))
jobs['par']=(1024,640,"Two portraits of identical man. Right man wears a teal paisley bandana over nose and mouth concealing the entire lower face up to his black glasses. Left man has teal scarf down, exposed chin. "+head+" Mustard bomber jacket."+style)
for item in sys.argv[1:] or ['frente-7','rosto-7','folha-7','dupla-7']:
    key,seed=item.rsplit('-',1)
    w,h,p=jobs[key]
    dest=here/('local-'+item+'.png')
    if dest.exists():continue
    print(item,flush=True)
    subprocess.run([str(exe),'--diffusion-model','flux1-schnell-Q3_K_S.gguf','--clip_l','clip_l.safetensors','--t5xxl','t5-v1_1-xxl-encoder-Q4_K_S.gguf','--vae','ae.safetensors','--cfg-scale','1','--steps',('6' if key in ('assalto','par') else '4'),'--sampling-method','euler','--clip-on-cpu','--vae-tiling','--diffusion-fa','-W',str(w),'-H',str(h),'-s',seed,'-p',p,'-o',str(dest)]+(['-i',str(here/('local-dupla-23.png' if key=='par' else 'local-modelo-23.png')),'--mask',str(here/('area-retrato.png' if key=='par' else 'area-lenco.png')),'--strength','0.88'] if key in ('assalto','par') else []),cwd=base,check=True)
    if not dest.is_file():raise RuntimeError(dest)




