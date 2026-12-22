"""Prepare private Unreal source textures from the approved revision 2 RGB masks."""

import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
REVISION = ROOT / "output/raven-makeup-study/revision2"
STYLES = ("None", "Switchblade", "Quill", "Breakwater", "Afterhours",
          "Masquerade", "Solstice", "Undertow")
FACE_SIZE = (2560, 2048)
TEXTURE_SIZE = (4096, 2048)


def main():
    from PIL import Image

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    args.destination.mkdir(parents=True, exist_ok=True)
    for style in STYLES:
        with Image.open(REVISION / "masks" / f"{style}.png") as source:
            if source.mode != "RGB" or source.size != FACE_SIZE:
                raise ValueError(f"{style}: expected an RGB mask of size {FACE_SIZE}")
            if (source.getbbox() is None) != (style == "None"):
                raise ValueError(f"{style}: unexpected mask coverage")
            # Keep the original texels at their exact Fit12 coordinates and keep mipmaps.
            texture = Image.new("RGB", TEXTURE_SIZE)
            texture.paste(source, (0, 0))
            texture.save(args.destination / f"T_Paint_{style}.png")


if __name__ == "__main__":
    main()
