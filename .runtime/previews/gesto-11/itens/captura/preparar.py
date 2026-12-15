"""Instrument a disposable source copy made under FUGA/output. Never patch the playable project."""
from pathlib import Path
import shutil,sys
here=Path(__file__).resolve().parent
game=here.parents[3]
if not (game/'Fuga.uproject').is_file(): raise SystemExit('Executa a partir da entrega em FUGA/output/gesto-11/itens/captura.')
d=game/'output'/'g11-poses-repro'
d.mkdir(exist_ok=False)
for folder in ['Source','Config']:
    shutil.copytree(game/folder,d/folder)
shutil.copy2(game/'Fuga.uproject',d)
p=d/'Source/Fuga/Visuals/Characters'
for f in ['Capture11.inl','Extra11.inl']:
    shutil.copy2(here/f,p/f)
r=p/'FugaRig.cpp'
s=r.read_text()
a=s.index('void AFugaCharacter::UpdateRig(')
s=s[:a]+'#include "Capture11.inl"\n#include "Extra11.inl"\n'+s[a:]
a=s.index('{',s.index('void AFugaCharacter::UpdateRig('))+1
s=s[:a]+"""
    if(IsLocallyControlled() && !IsBot()){
        PerspectiveOptions.Mode=FugaSettings::EPerspectiveMode::Third;
        bShowingFirstPerson=false;
        if(FParse::Param(FCommandLine::Get(),TEXT("Extra11"))) CaptureExtra(*this,OuterProp,bAiming,BodySupply);
        else Capture11(*this,OuterProp,bAiming);
        TuckBlend=0;
        bTucked=false;
    }
"""+s[a:]
s=s.replace('if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())\n    {\n        const float State=', 'if (GetNetMode()!=NM_DedicatedServer)\n    {\n        const float State=')
r.write_text(s)
r=p/'FugaConsumeRig.cpp'
r.write_text(r.read_text().replace(' || !FApp::CanEverRender()',''))
print(d)
