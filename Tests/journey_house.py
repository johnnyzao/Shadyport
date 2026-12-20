"""House computer, two black market orders, storage, map and a clean restart.

python Tools/Testar.py -n 1 -- Tests/journey_house.py --development
"""
from pathlib import Path
import shutil
import tempfile

import baia_aberta as bay
from journey_profile import read, seed


def run():
    seed(bay.folder, "house", credits=200000, house=True, bica=True)
    for reopen in (False, True):
        flags = ["-ShadyportHouseProbe"]
        if reopen:
            flags.append("-HouseReopen")
        if bay.args.capture:
            flags.append("-HouseShots")
        text = bay.local_probe("house", "ShadyportHomeMode", *flags)
        expected = "REOPEN PASS" if reopen else "PASS"
        assert f"SHADYPORT_HOUSE_PROBE {expected}" in text and "PROBE FAIL" not in text and "REOPEN FAIL" not in text
        p = read(bay.folder, "house")
        assert p.credits == 164000 and p.house and p.bica and not p.in_bay, p
        assert len(p.pack) == len(p.stash) == 1, p
        for item in (p.pack[0], p.stash[0]):
            assert (item.kind, item.rarity, item.count) == (32, 3, 1), item
        if reopen:
            assert p == saved, (p, saved)
        else:
            saved = p
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True, exist_ok=True)
            if not reopen:
                for tag in ("home", "market", "storage", "map"):
                    image = bay.folder / f"house.cmd-{tag}.png"
                    assert image.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n", image
                    shutil.move(image, bay.args.capture / f"house-{tag}.png")
        bay.retire("house")
    print("PASS / two distinct MK4-A rifles, 36000 debited once, storage intact after restart")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="journey-house-", dir=bay.OUTPUT) as tmp:
        bay.folder = Path(tmp)
        run()
