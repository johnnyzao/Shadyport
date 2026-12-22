"""The shared fair.py on the larger sheets of the truck, see large.py."""
from pathlib import Path

from large import END, TOP

_source = (Path(__file__).resolve().parents[2] / "Tools/Atelier/CarBody/fair.py").read_text(encoding="utf-8")
for _old, _new in (("(168-b)", f"({TOP}-b)"), ("(256-a)", f"({END}-a)"), ("(a+258)", f"(a+{END})")):
    assert _old in _source, "the shared sheet size changed"
    _source = _source.replace(_old, _new)
exec(compile(_source, "fair.py", "exec"))
