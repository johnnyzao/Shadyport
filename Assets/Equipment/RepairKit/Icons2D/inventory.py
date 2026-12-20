"""Place the approved transparent cutout on the inventory square without changing its aspect ratio."""
from pathlib import Path
from PIL import Image
import sys
src=Image.open(Path(__file__).with_name('RepairKit.png')).convert('RGBA')
src.thumbnail((232,232),Image.Resampling.LANCZOS)
out=Image.new('RGBA',(256,256))
out.alpha_composite(src,((256-src.width)//2,(256-src.height)//2))
out.save(sys.argv[1])
