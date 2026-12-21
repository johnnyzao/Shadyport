"""Verifies the minimum finish on a standalone GLB. Complements the Khronos validator."""
import argparse
import json
from pathlib import Path
import struct
import sys


def check(path):
    data = path.read_bytes()
    magic, version, size, length, kind = struct.unpack_from("<4sIII4s", data)
    if (magic, version, size, kind) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("invalid GLB header")
    doc = json.loads(data[20:20 + length])
    if any("uri" in buf for buf in doc["buffers"]):
        raise ValueError("buffer externo")
    for image in doc.get("images", []):
        if "bufferView" not in image and not image.get("uri", "").startswith("data:"):
            raise ValueError("external or missing image")
    finished = set()
    for mesh in doc["meshes"]:
        for primitive in mesh["primitives"]:
            if "material" not in primitive:
                continue
            index = primitive["material"]
            mat = doc["materials"][index]
            pbr = mat.get("pbrMetallicRoughness", {})
            maps = (pbr.get("baseColorTexture"), mat.get("normalTexture"),
                    pbr.get("metallicRoughnessTexture"))
            for link in filter(None, maps):
                uv = link.get("extensions", {}).get("KHR_texture_transform", {}).get(
                    "texCoord", link.get("texCoord", 0))
                if f"TEXCOORD_{uv}" not in primitive["attributes"]:
                    raise ValueError(f"material {index} without UV {uv}")
                texture = doc["textures"][link["index"]]
                source = texture.get("extensions", {}).get("KHR_texture_basisu", {}).get(
                    "source", texture.get("source"))
                if source is None or not 0 <= source < len(doc["images"]):
                    raise ValueError(f"invalid image in material {index}")
            if all(maps):
                finished.add(index)
    if not finished:
        raise ValueError("no used material with colour, normal and roughness/metal in texture")
    return len(finished)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    failed = False
    for file in parser.parse_args().files:
        try:
            print(f"{file}: {check(file)} material(s) with all three maps connected")
        except (OSError, ValueError, KeyError, TypeError, IndexError, struct.error) as error:
            print(f"{file}: FAIL — {error}", file=sys.stderr)
            failed = True
    sys.exit(int(failed))
