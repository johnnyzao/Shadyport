"""Join the pictures of -StreetThumbs into the sheet T_Rua_UI (8 columns, 11 rows)."""
import sys
from pathlib import Path
from PIL import Image
src,out=Path(sys.argv[1]),Path(sys.argv[2]);W,H=188,148
sheet=Image.new('RGB',(W*8,H*11),(21,38,58));files=sorted(src.glob('[0-9][0-9][0-9].png'));assert len(files)==85,len(files)
for i,f in enumerate(files):
    im=Image.open(f).convert('RGB')
    # Bodies stand in the full frame. Everything else is a portrait.
    cx,cy,h=(887,290,350) if 4<=i<14 else (868,372,232) if i>=54 else (862,345,330)
    w=h*W/H;sheet.paste(im.resize((W,H),Image.LANCZOS,box=(cx-w/2,cy-h/2,cx+w/2,cy+h/2)),(i%8*W,i//8*H))
sheet.save(out)
