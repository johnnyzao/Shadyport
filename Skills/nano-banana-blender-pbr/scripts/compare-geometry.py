"""Compara GLB estáticos sem compressão, ignorando materiais e imagens."""
import argparse
import json
import struct
from pathlib import Path


def geometry(path):
    data = path.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20 + size])
    if doc.get("skins") or doc.get("animations") or doc.get("extensionsRequired"):
        raise ValueError("Confirmar manualmente extensões, rig ou animação")
    if len(doc["buffers"]) != 1 or "uri" in doc["buffers"][0]:
        raise ValueError("É necessário um GLB autónomo")

    def read(index):
        acc = doc["accessors"][index]
        view = doc["bufferViews"][acc["bufferView"]]
        if "sparse" in acc or view.get("extensions"):
            raise ValueError("Accessor esparso ou comprimido")
        kind = acc["componentType"]
        width = {5120:1, 5121:1, 5122:2, 5123:2, 5125:4, 5126:4}[kind]
        width *= {"SCALAR":1, "VEC2":2, "VEC3":3, "VEC4":4}[acc["type"]]
        stride = view.get("byteStride", width)
        pos = size + 28 + view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        values = b"".join(data[i:i+width] for i in range(pos, pos+acc["count"]*stride, stride))
        if len(values) != acc["count"] * width:
            raise ValueError("Dados truncados")
        return kind, acc["type"], acc.get("normalized", False), values

    result = {"nodes":doc["nodes"], "scenes":doc["scenes"], "scene":doc.get("scene")}
    for m, mesh in enumerate(doc["meshes"]):
        for p, prim in enumerate(mesh["primitives"]):
            if prim.get("targets") or prim.get("extensions"):
                raise ValueError("Morph targets ou extensão de malha")
            key = f"{m}/{p}"
            result[key] = prim.get("mode", 4)
            if "indices" in prim:
                result[key+"/indices"] = read(prim["indices"])
            for name, index in prim["attributes"].items():
                result[key+"/"+name] = read(index)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("anterior", type=Path)
    parser.add_argument("novo", type=Path)
    args = parser.parse_args()
    a, b = geometry(args.anterior), geometry(args.novo)
    changes = sorted(k for k in a.keys() | b.keys() if a.get(k) != b.get(k))
    if changes:
        raise SystemExit("Diferenças a investigar: " + ", ".join(changes))
    print("Geometria, atributos, nós e cenas idênticos.")
