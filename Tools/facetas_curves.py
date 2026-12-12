"""Bake the approved display curves as Hermite keys in seconds, preserving unwrapped turns."""
from pathlib import Path
import runpy
root=Path(__file__).resolve().parents[1]
poses=runpy.run_path(str(root/'Assets/Facas/Facetas/Modelos/02/motion.py'))['poses']
lines=['// Generated from Facetas 02 by Tools/facetas_curves.py.','']
for name,keys in poses.items():
 lines.append('constexpr FInspectKey '+name+'[] = {')
 for t,*channels in keys:
  lines.append('    {'+str(t)+', {'+', '.join(map(str,channels))+'}},')
 lines.extend(['};',''])
(root/'Source/Fuga/Visuals/Personagens/FugaFacetKeys.inl').write_text('\n'.join(lines),encoding='utf8')

