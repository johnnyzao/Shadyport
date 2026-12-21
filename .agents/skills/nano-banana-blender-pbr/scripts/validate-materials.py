"""Complementary audit of GLB PNG/JPEG/WebP maps with Pillow."""
import argparse
import base64
import io
import json
import struct
import sys
from pathlib import Path
from PIL import Image
from verificar import check


def audit(path):
    check(path)
    blob = path.read_bytes()
    length = struct.unpack_from("<I", blob, 12)[0]
    doc = json.loads(blob[20:20+length])
    start = 28 + length
    cache = {}

    def inspect_map(link):
        tex = doc["textures"][link["index"]]
        source = tex.get("extensions", {}).get("KHR_texture_basisu", {}).get(
            "source", tex.get("source"))
        if source not in cache:
            image = doc["images"][source]
            if "uri" in image:
                raw = base64.b64decode(image["uri"].split(",", 1)[1], validate=True)
            else:
                view = doc["bufferViews"][image["bufferView"]]
                offset = start + view.get("byteOffset", 0)
                raw = blob[offset:offset+view["byteLength"]]
            with Image.open(io.BytesIO(raw)) as im:
                cache[source] = (im.size, im.convert("RGB").getextrema())
        return cache[source]

    used = {p["material"] for m in doc["meshes"] for p in m["primitives"] if "material" in p}
    varied = False
    for i in sorted(used):
        mat = doc["materials"][i]
        pbr = mat.get("pbrMetallicRoughness", {})
        name = mat.get("name", str(i))
        links = [pbr.get("baseColorTexture"), mat.get("normalTexture"),
                 pbr.get("metallicRoughnessTexture")]
        if not all(links):
            print(name, "REVIEW: partial maps or constant parameters")
            continue
        color, normal, rm = map(inspect_map, links)
        print(name, "cor RGB, normal XY, RM GB:", color, (normal[0], normal[1][:2]),
              (rm[0], rm[1][1:]))
        if normal[1][2][1] < 128:
            raise ValueError(f"{name}: normal inteiramente invertida em Z")
        detail = normal[1][:2] if links[1].get("scale", 1) else ()
        detail += tuple(channel for channel, key in zip(
            rm[1][1:], ("roughnessFactor", "metallicFactor")) if pbr.get(key, 1))
        if any(hi > lo for lo, hi in detail):
            varied = True
        else:
            print(name, "REVIEW: no active relief or RM variation")
    if not varied:
        raise ValueError("no PBR set with active variation in normal XY or RM")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    failed = False
    for path in parser.parse_args().files:
        try:
            print(path)
            audit(path)
        except (OSError, ValueError, KeyError, TypeError, IndexError, struct.error) as error:
            print(f"FAIL: {error}", file=sys.stderr)
            failed = True
    sys.exit(int(failed))
