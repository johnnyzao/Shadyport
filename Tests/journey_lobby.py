"""Exercise the development lobby and inspect the resulting isolated profile.

python Tools/Testar.py -n 1 -- Tests/journey_lobby.py --development
"""
from pathlib import Path
import shutil
import tempfile

import baia_aberta as bay
from journey_profile import read


def run():
    flags = ["-ShadyportLobbyProbe", "-ResX=1280", "-ResY=720"]
    if bay.args.arrival == "off":
        flags.append("-NoShadyportArrival")
    elif bay.args.arrival == "skip":
        flags.append("-LobbySkip")
    if bay.args.capture:
        flags.append("-LobbyShots")
    text = bay.local_probe("lobby", "ShadyportLobbyMode", *flags)
    assert "SHADYPORT_LOBBY_PROBE PASS step=16 " in text
    assert "SHADYPORT_LOBBY_PROBE FAIL" not in text
    assert text.count("SHADYPORT_LOBBY Bica delivered") == 1
    assert "SHADYPORT_LOBBY enlisted=1" in text and "SHADYPORT_LOBBY enlisted=0" in text
    p = read(bay.folder, "lobby")
    assert p.bica and not p.in_bay and not p.house and len(p.pack) == 1, p
    if bay.args.arrival != "off":
        assert p.arrival and "SHADYPORT_LOBBY arrival begin" in text, p
        assert f"SHADYPORT_LOBBY arrival end skip={int(bay.args.arrival == 'skip')} " in text
    gun = p.pack[0]
    assert gun.rarity == 1 and gun.count == 1 and 32 <= gun.kind < 64, gun
    legal_prices = {33: 1500, 34: 4000, 37: 3500, 38: 4000, 39: 3500, 40: 2000}
    assert gun.kind in legal_prices and p.credits == 10000 - legal_prices[gun.kind], p
    assert [i.kind for i in p.equipment] == [86] and not p.pouch and not p.stash, p
    if bay.args.capture:
        bay.args.capture.mkdir(parents=True, exist_ok=True)
        for tag in ("start", "store", "map", "runway", "terminal", "exit"):
            source = bay.folder / f"lobby.cmd-{tag}.png"
            if tag in ("runway", "terminal", "exit") and not source.exists():
                continue
            assert source.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n", source
            shutil.copyfile(source, bay.args.capture / f"lobby-{tag}.png")
    print("PASS / lobby, Bica, legal purchase, police station, map cancellation and persistence")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="journey-lobby-", dir=bay.OUTPUT) as tmp:
        bay.folder = Path(tmp)
        run()
