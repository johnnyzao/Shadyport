"""The van is taller than the 168 cm of the shared sheets. Here the sheets start at 200 cm, and the shared scripts stay as they are."""
TOP = 200


def intake():
    import sys
    from pathlib import Path
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools/Atelier/CarBody"))
    import intake as shared
    shared.VIEWS = {k: v if k == "top" else (*v[:4], (v[4][0], TOP), (v[5][0], TOP), v[6]) for k, v in shared.VIEWS.items()}
    return shared
