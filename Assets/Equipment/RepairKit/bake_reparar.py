"""Bakes Anim_RepararCarro_ClayGraph.usda into Source/Shadyport/Visuals/Characters/ShadyportRepairAnimData.inl.

Run with Blender's Python, which carries OpenUSD:
  "<Blender 4.5>/4.5/python/bin/python.exe" Assets/Equipment/RepairKit/bake_reparar.py
The Clay Graph file is usda 1.1 with spline curves on the scene proxies, which this OpenUSD cannot parse; the
proxies do not drive the rig, so a temporary copy without them is read instead.
"""
import os, sys, json, math, tempfile
from pathlib import Path
import numpy as np
from pxr import Usd, UsdGeom, UsdSkel

project=Path(__file__).resolve().parents[3]
clip=project/'Assets/Equipment/RepairKit/Anim_RepararCarro_ClayGraph.usda'
target=project/'Source/Shadyport/Visuals/Characters/ShadyportRepairAnimData.inl'

def readable_copy(path):
    lines=path.read_text(encoding='utf-8').split('\n'); out=[]; depth=0
    for line in lines:
        if depth:
            depth+=line.count('{')-line.count('}'); continue
        if '.spline = {' in line:
            depth=line.count('{')-line.count('}'); continue
        out.append(line)
    out[0]=out[0].replace('#usda 1.1','#usda 1.0')
    handle,name=tempfile.mkstemp(suffix='.usda'); os.close(handle)
    Path(name).write_text('\n'.join(out),encoding='utf-8')
    return name

Reach=52.5
copy=readable_copy(clip)
try:
    st=Usd.Stage.Open(copy)
    skel=UsdSkel.Skeleton(st.GetPrimAtPath('/World/SK_Rua_M_UE/Node_0/SK_Rua_M/Skeleton'))
    joints=list(skel.GetJointsAttr().Get()); rest=list(skel.GetRestTransformsAttr().Get())
    name={j.split('/')[-1]:i for i,j in enumerate(joints)}
    par={n:(joints[i].split('/')[-2] if '/' in joints[i] else None) for n,i in name.items()}
    M=lambda m: np.array(m,dtype=float)
    R={n:M(rest[i]) for n,i in name.items()}
    skw=M(UsdGeom.XformCache(Usd.TimeCode.Default()).GetLocalToWorldTransform(skel.GetPrim()))
    RW={}
    def restw(n):
        if n not in RW: RW[n]=R[n]@(restw(par[n]) if par[n] else skw)
        return RW[n]
    ctrls={p.GetName():p for p in st.Traverse() if p.GetName().endswith('_ctrl')}
    fk={'spine_01':'spine_center_1_Fk1_ctrl','spine_02':'spine_center_1_Fk2_ctrl','spine_03':'spine_center_1_Fk3_ctrl',
        'spine_04':'spine_center_1_Fk4_ctrl','spine_05':'spine_center_1_Fk5_ctrl','neck_01':'head_center_1_Neck1_ctrl',
        'neck_02':'head_center_1_Neck2_ctrl','head':'head_center_1_Head_ctrl','clavicle_l':'clavicle_left_1_Fk1_ctrl','clavicle_r':'clavicle_right_1_Fk1_ctrl'}
    x0=UsdGeom.XformCache(Usd.TimeCode.Default())
    L0={j:M(x0.GetLocalTransformation(ctrls[c])[0]) for j,c in fk.items()}
    def rot(m):
        r=m.copy(); r[3,:3]=0; return r
    def ue(v): return np.array([v[0],v[2],v[1]])
    def angles(fwd):
        return math.degrees(math.atan2(-fwd[1],math.hypot(fwd[0],fwd[2]))), math.degrees(math.atan2(fwd[0],fwd[2]))
    # local axes: face forward is world +Z at rest for chest and head
    fwd5=np.array([0,0,1.,0])@np.linalg.inv(rot(restw('spine_05')))
    fwdh=np.array([0,0,1.,0])@np.linalg.inv(rot(restw('head')))
    fing={s:(restw(f'middle_01_{s}')[3]-restw(f'hand_{s}')[3])@np.linalg.inv(rot(restw(f'hand_{s}'))) for s in 'lr'}
    seg={s:np.linalg.norm(restw(f'lowerarm_{s}')[3,:3]-restw(f'upperarm_{s}')[3,:3])+np.linalg.norm(restw(f'hand_{s}')[3,:3]-restw(f'lowerarm_{s}')[3,:3]) for s in 'lr'}
    keys=[]
    for f in range(0,145):
        t=Usd.TimeCode(f); xc=UsdGeom.XformCache(t)
        W={'pelvis':M(xc.GetLocalToWorldTransform(ctrls['pelvis_center_1_Pelvis_ctrl']))}
        def live(n):
            if n in W: return W[n]
            p=live(par[n])
            if n in fk:
                Lt=M(xc.GetLocalTransformation(ctrls[fk[n]])[0])
                d=rot(Lt)@np.linalg.inv(rot(L0[n]))
                W[n]=d@R[n]@p
            else:
                W[n]=R[n]@p
            return W[n]
        head=live('head')
        blend=ctrls['head_center_1_Head_ctrl'].GetAttribute('clay:rigControl:headAimBlend').Get(t) or 0
        hf=(fwdh@rot(head))[:3]; hf/=np.linalg.norm(hf)
        aim=M(xc.GetLocalToWorldTransform(ctrls['head_center_1_HeadAim_ctrl']))[3,:3]-head[3,:3]; aim/=np.linalg.norm(aim)
        hd=hf*(1-blend)+aim*blend; hd/=np.linalg.norm(hd)
        # Looking almost straight down, a small turn of the face is a large change of its compass heading:
        # the head yaw is kept as the arc the face really travels (heading times the cosine of its pitch).
        cf=(fwd5@rot(live('spine_05')))[:3]
        bow,tw=angles(cf); hp,hy=angles(hd)
        ua={s:live(f'upperarm_{s}')[3,:3] for s in 'lr'}
        C=(ua['l']+ua['r'])/2
        hand={}; fdir={}
        for s,side in (('l','left'),('r','right')):
            g=M(xc.GetLocalToWorldTransform(ctrls[f'arm_{side}_1_EndIk_ctrl']))
            # The clip stretches both arms past their 56.9 cm around 5.1 s, and the game's bodies have 55 cm arms:
            # keep every goal within 52.5 cm of the upper arm so the elbow never locks straight (the game's IK
            # would otherwise drag the spine after it).
            off=g[3,:3]-ua[s]; most=Reach
            hand[s]=ua[s]+off*min(1.,most/np.linalg.norm(off)); v=(fing[s]@rot(g))[:3]; fdir[s]=ue(v/np.linalg.norm(v))
        pole=ctrls['arm_right_1_EndIk_ctrl'].GetAttribute('clay:rigControl:poleAngle').Get(t)
        k=dict(t=f/24,L=ue(hand['l']-C).tolist(),R=ue(hand['r']-C).tolist(),Bow=bow,Twist=tw,HeadPitch=hp-bow,HeadYaw=(hy-tw)*math.cos(math.radians(hp)),
               RF=fdir['r'].tolist(),LF=fdir['l'].tolist(),RPole=pole,reachL=float(np.linalg.norm(hand['l']-ua['l'])),reachR=float(np.linalg.norm(hand['r']-ua['r'])),
               pelvisY=float(W['pelvis'][3,1]),headY=float(head[3,1]))
        keys.append(k)

finally:
    os.remove(copy)
assert max(max(k['reachL'],k['reachR']) for k in keys)<=Reach+.01, 'a hand goal is out of the arm\'s reach'
rows=['    {'+','.join(f'{x:.2f}f' for x in k['L']+k['R']+[k['Bow'],k['Twist'],k['HeadPitch'],k['HeadYaw']]+k['RF']+k['LF'])+'},' for k in keys]
target.write_text(f'''// Auto-baked 24 Hz ({len(keys)}-sample, 6.0 s) key track of Anim_RepararCarro_ClayGraph.usda (Assets/Equipment/RepairKit),
// rebuilt from its rig controls by Assets/Equipment/RepairKit/bake_reparar.py. Hands are relative to the shoulder
// centre (+X the runner's left, +Y front, Z up, cm); trunk and head in degrees; fingers are wrist to middle knuckle.
// Included by ShadyportConsume.cpp.
struct FRepairKey
{{
    float Lx, Ly, Lz, Rx, Ry, Rz;
    float Bow, Twist, HeadPitch, HeadYaw;
    float RFx, RFy, RFz, LFx, LFy, LFz;
}};
static constexpr int32 RepairKeyCount = {len(keys)};
static constexpr FRepairKey RepairKeys[RepairKeyCount] = {{
'''+'\n'.join(rows)+'\n};\n',encoding='ascii',newline='\n')
print('baked',len(keys),'keys; arm',round(min(seg.values()),1),'cm')
