"""The truck is longer and taller than the shared sheets (512 x 168 cm). Here they reach 312 cm to each end and 212 cm up, and the shared scripts stay as they are."""
TOP, END = 212, 312


def intake():
    import sys
    from pathlib import Path
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools/Atelier/CarBody"))
    import intake as shared
    shared.VIEWS = {
        "side": (0, 2, 1, None, (2 * END, TOP), (END, TOP), -1),
        "top": (0, 1, 2, 1, (2 * END, 224), (-END, 112), 1),
        "front": (1, 2, 0, 1, (224, TOP), (-112, TOP), 1),
        "rear": (1, 2, 0, -1, (224, TOP), (-112, TOP), 1),
    }
    return shared
