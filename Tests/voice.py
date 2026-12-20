"""Verify push-to-talk, proximity routing and speaking indicators in the native TestZone."""
import argparse
import re
import time
from itertools import count
from pathlib import Path
from typing import NamedTuple

import chat

HOST, VASCO, INES = "Alexandre", "Vasco", "Ines"
NAMES = (HOST, VASCO, INES)
REPORT_IDS = count()


class Report(NamedTuple):
    local: int
    tx: int
    rx: int
    active: int


def report(name):
    tag = f"voice{next(REPORT_IDS)}"
    prefix = f"VOICE_REPORT {tag} "
    chat.write_command(name, "voicereport " + tag)
    chat.wait_for(name, prefix, timeout=20)
    log = (chat.run / f"{name}.log").read_text(encoding="utf-8", errors="replace")
    match = re.search(prefix + r"local=(\d+) tx=(\d+) rx=(\d+) active=(\d+)", log)
    if match is None:
        raise AssertionError(f"{name} returned a malformed report for {tag}")
    return Report(*map(int, match.groups()))


def expect(name, description, predicate, timeout=25):
    deadline = time.monotonic() + timeout
    while True:
        observed = report(name)
        if predicate(observed):
            return observed
        if time.monotonic() >= deadline:
            raise AssertionError(f"{name}: expected {description}, got {observed}")
        time.sleep(0.25)


def quiet(name):
    return expect(name, "all speaking icons hidden", lambda s: s.local == s.active == 0)


def capture(name, label):
    from PIL import Image

    raw = chat.run / f"{name}.txt.png"
    chat.write_command(name, "shot " + label)
    deadline = time.monotonic() + 30
    expected_size = (1600, 900) if name == HOST else (1280, 720)
    attempt = 0
    while True:
        try:
            with Image.open(raw) as image:
                image.load()
                assert image.size == expected_size, (label, image.size)
                # Check the speaker bodies beside the fixed fixture names, excluding the text.
                centers = ((156, 702), (192, 764), (145, 828)) if name == HOST else (
                    (196, 562), (126, 611), (70, 662))
                colors = ((184, 242, 90), (244, 182, 219), (131, 243, 255))
                visible = []
                for (x, y), color in zip(centers, colors):
                    region = image.crop((x-6, y-8, x+7, y+9)).convert("RGB")
                    visible.append(any(rgb == color and count >= 30 for count, rgb in region.getcolors()))
            if visible != [label.endswith("speaking")] * 3:
                # The first GPU readback can stall longer than the speech hangover.
                assert attempt < 3, (label, visible)
                attempt += 1
                raw.replace(chat.run / f"{label}-attempt{attempt}.png")
                time.sleep(0.5)
                chat.write_command(name, f"shot {label}-{attempt}")
                continue
            raw.replace(chat.run / f"{label}.png")
            return
        except OSError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(0.25)


def check_voice(render_remote):
    for name in NAMES:
        chat.start(name, host=name == HOST)
    chat.wait_for(HOST, "humans=3")
    chat.command(HOST, "voicegroups all")
    baseline = {name: quiet(name) for name in NAMES}

    chat.command(VASCO, "voice silence")
    time.sleep(1)
    for name in NAMES:
        assert report(name) == baseline[name], f"Silence activated voice for {name}"
    chat.command(VASCO, "voice stop")
    print("PASS silent push-to-talk", flush=True)

    for speaker in NAMES:
        baseline = {name: quiet(name) for name in NAMES}
        chat.command(speaker, "voice talk")
        for name in NAMES:
            initial = baseline[name]
            if name == speaker:
                expect(name, "local speaking icon and outgoing audio",
                       lambda s: s.local == 1 and s.active == 0 and
                       s.tx > initial.tx and s.rx == initial.rx)
            else:
                expect(name, f"audio and speaking icon from {speaker}",
                       lambda s: s.local == 0 and s.active == 1 and
                       s.rx > initial.rx and s.tx == initial.tx)
        chat.command(speaker, "voice stop")
        stopped = {name: quiet(name) for name in NAMES}
        time.sleep(0.7)
        for name in NAMES:
            assert report(name) == stopped[name], f"Voice continued after release for {name}"
        print(f"PASS {speaker} and both squadmates", flush=True)

    chat.command(HOST, "voice talk")
    expect(VASCO, "speech before opening text chat", lambda s: s.active == 1)
    chat.command(HOST, "press Enter")
    muted = {name: quiet(name) for name in NAMES}
    chat.command(HOST, "chatkey Escape")
    time.sleep(0.5)
    for name in NAMES:
        assert report(name) == muted[name], f"Voice resumed after closing text chat for {name}"
    chat.command(HOST, "voice stop")
    print("PASS text chat interrupts push-to-talk", flush=True)

    for name in NAMES:
        chat.command(name, "voice talk")
    for name in NAMES:
        expect(name, "one local and two remote icons", lambda s: s.local == 1 and s.active == 2)
    capture(HOST, "all-speaking")
    if render_remote:
        capture(INES, "remote-all-speaking")
    for name in NAMES:
        chat.command(name, "voice stop")
    for name in NAMES:
        quiet(name)
    capture(HOST, "all-quiet")
    if render_remote:
        capture(INES, "remote-all-quiet")
    print("PASS simultaneous speech and visible icons", flush=True)

    def gain():
        data = (chat.run / "Ines.log").read_text(encoding="utf-8", errors="replace")
        frames = re.findall(r"VOICE_PLAYBACK player=(\d+) seq=(\d+) gain=([\d.]+)", data)
        return float(frames[-1][2])

    for mode in ("all", "split", "solo"):
        chat.command(HOST, "voicegroups " + mode)
        chat.command(HOST, "voicerange 2")
        before = quiet(INES)
        chat.command(HOST, "voice talk")
        near = expect(INES, "close speech", lambda s: s.rx > before.rx + 4 and s.active == 1)
        close_gain = gain()
        assert close_gain > .94, (mode, close_gain)
        chat.command(HOST, "voicerange 14")
        expect(INES, "attenuated speech", lambda s: s.rx > near.rx + 5 and s.active == 1)
        mid_gain = gain()
        assert .4 < mid_gain < .6, (mode, mid_gain)
        chat.command(HOST, "voicerange 25")
        far = quiet(INES)
        other = report(VASCO)
        time.sleep(1)
        assert report(INES) == far, f"{mode}: listener at the cutoff received speech"
        chat.command(HOST, "voicerange 30")
        time.sleep(0.6)
        assert report(INES) == far, f"{mode}: far listener received speech"
        assert report(VASCO).rx > other.rx, "Near listener stopped hearing speech"
        chat.command(HOST, "voicerange 2")
        expect(INES, "speech after returning into range", lambda s: s.rx > far.rx and s.active == 1)
        chat.command(HOST, "voice stop")
        for name in NAMES:
            quiet(name)
        chat.command(INES, "voice talk")
        expect(HOST, "remote speaker in range", lambda s: s.active == 1)
        chat.command(INES, "voice stop")
        for name in NAMES:
            quiet(name)
        print(f"PASS {mode}: 2m={close_gain}, 14m={mid_gain}, 25m/30m=silent, return and reverse", flush=True)
    print("PASS", flush=True)


def check_microphone():
    # Only the visible player uses physical input. The listeners drain the
    # decoded wave without playing it back into the same microphone.
    for name in NAMES:
        chat.start(name, host=name == HOST)
    chat.wait_for(HOST, "humans=3")
    chat.command(HOST, "chatgroups all")
    print("READY hold V in the game and speak for five seconds", flush=True)
    end = time.monotonic() + 300
    previous = set()
    last = time.monotonic()
    while time.monotonic() < end:
        if any(p.poll() is not None for p in chat.players.values()):
            raise RuntimeError("A player exited during the microphone test")
        packets = []
        for name in (VASCO, INES):
            log = (chat.run / f"{name}.log").read_text(encoding="utf-8", errors="replace")
            packets.append(set(re.findall(r"VOICE_PLAYBACK player=(\d+) seq=(\d+)", log)))
        shared = packets[0] & packets[1]
        if shared != previous:
            print("Audible packets", *(len(p) for p in packets), "shared", len(shared), flush=True)
            last = time.monotonic()
            previous = shared
        if len(shared) >= 20 and time.monotonic() - last > 3:
            print("PASS microphone to both receivers", flush=True)
            return
        time.sleep(0.5)
    raise TimeoutError("Insufficient common microphone audio")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, default=Path("E:/EpicGames/UE_5.9"))
    parser.add_argument("--development", action="store_true", help="Use the Development editor")
    parser.add_argument("--render", action="store_true", help="Also capture the remote Ines HUD")
    parser.add_argument("--microphone", action="store_true", help="Use the visible host's microphone while holding V")
    options = parser.parse_args()
    options.voice = True
    options.orbits = False
    chat.configure(options, prefix="voice-testzone-")
    try:
        if options.microphone:
            check_microphone()
        else:
            check_voice(options.render)
    finally:
        chat.stop()


if __name__ == "__main__":
    main()
