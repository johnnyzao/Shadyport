"""The shared fair.py on the taller sheets of the van, see tall.py."""
from pathlib import Path

from tall import TOP

_source = (Path(__file__).resolve().parents[2] / "Tools/Atelier/CarBody/fair.py").read_text(encoding="utf-8")
assert "(168-b)" in _source, "the shared sheet height changed"
exec(compile(_source.replace("(168-b)", f"({TOP}-b)"), "fair.py", "exec"))
