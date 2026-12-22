import struct, numpy as np
from pathlib import Path
def plain(car):
    """Folder with the undressed files of a car. A car with textures keeps them apart: the game files are made from them."""
    root=Path(__file__).resolve().parents[3]; own=root/"Assets/Vehicles"/car.capitalize()/"Plain"
    return own if own.exists() else root/"Content/Shadyport/Fleet"
def read(path):
    d=open(path,"rb").read(); o=4; assert d[:4]==b"FVC2"
    def u():
        nonlocal o; v=struct.unpack_from("<I",d,o)[0]; o+=4; return v
    def s():
        nonlocal o; n=u(); t=d[o:o+n].decode(); o+=n; return t
    out={}
    for _ in range(u()):
        n=s(); pv=np.array(struct.unpack_from("<3f",d,o)); o+=12; sec=[]
        for _ in range(u()):
            k=s(); c=u(); sec.append((k,np.frombuffer(d,"<f4",c*8,o).reshape(-1,8).copy())); o+=c*32
        out[n]=(pv,sec)
    assert o==len(d); return out
def write(path,parts):
    b=bytearray(b"FVC2"+struct.pack("<I",len(parts))); st=lambda t:struct.pack("<I",len(t.encode()))+t.encode()
    for n,(pv,sec) in parts.items():
        assert len(sec)<=40; b+=st(n)+struct.pack("<3f",*pv)+struct.pack("<I",len(sec))
        for k,v in sec: b+=st(k)+struct.pack("<I",len(v))+np.asarray(v,"<f4").tobytes()
    open(path,"wb").write(b)
