"""Read GLB 2.0 metadata without importing geometry or loading external resources."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def inspect(path):
    with path.open("rb") as stream:
        magic, version, size, length, kind = struct.unpack("<4sIII4s", stream.read(20))
        if (magic, version, kind) != (b"glTF", 2, b"JSON") or size != path.stat().st_size:
            raise ValueError("Invalid GLB 2.0 header")
        if length > min(size - 20, 64 << 20):
            raise ValueError("Invalid or oversized JSON chunk")
        doc = json.loads(stream.read(length))
    attrs = Counter()
    triangles = targets = other = 0
    for mesh in doc.get("meshes", []):
        for part in mesh["primitives"]:
            attributes = part["attributes"]
            attrs[",".join(sorted(attributes))] += 1
            targets += len(part.get("targets", []))
            idx = part.get("indices", attributes.get("POSITION"))
            if idx is None or part.get("mode", 4) != 4:
                other += 1
                continue
            triangles += doc["accessors"][idx]["count"] // 3
    return dict(generator=doc["asset"].get("generator"), attributes=attrs,
                triangles=triangles, other_primitives=other, targets=targets,
                **{key: len(doc.get(key, [])) for key in ("skins", "animations", "images", "materials")})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    root = parser.parse_args().source
    paths = sorted(root.rglob("*.glb")) if root.is_dir() else [root]
    if not paths:
        parser.error("No GLB files found")
    results, errors = {}, {}
    for path in paths:
        name = str(path.relative_to(root)) if root.is_dir() else path.name
        try:
            results[name] = inspect(path)
        except (OSError, ValueError, IndexError, KeyError, TypeError, struct.error) as exc:
            errors[name] = str(exc)
    print(json.dumps(dict(files=len(results), errors=errors, models=results)))
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
