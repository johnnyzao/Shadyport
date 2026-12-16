"""Resolve test captures independently of the caller's working directory."""
from pathlib import Path

OUTPUT = Path(__file__).resolve().parents[1] / "output"


def capture_directory(value):
    path = Path(value)
    if path.parts and path.parts[0].lower() == "output":
        path = Path(*path.parts[1:])
    dest = (OUTPUT / path).resolve()
    if not dest.is_relative_to(OUTPUT.resolve()):
        raise ValueError(f"Guarda as capturas em {OUTPUT}")
    return dest
