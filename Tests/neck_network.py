"""Network regression for neck_01/head during weapon and locomotion transitions."""
import argparse
import datetime
import re
import subprocess
import time
from pathlib import Path
from gesture_net import check_blends
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
TESTZONE = "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit"


def launch(folder, editor, project, name, url, *flags):
    log = folder / f"{name}.log"
    command = [str(editor), str(project), url, "-unattended", "-nosplash", "-nop4",
               "-NoSound", "-NoLiveCoding", "-NoAnalytics", "-NoSteam", "-NoSaveConfig",
               "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoCrashDialog",
               "-NoShadyportBooking", f"-abslog={log}", f"-UserDir={folder / name}", *flags]
    return launch_game(command, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW), log


def contents(log):
    return log.read_text(errors="replace") if log.exists() else ""


def wait_for(job, pattern, seconds=180):
    proc, log = job
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if re.search(pattern, contents(log)):
            return
        if proc.poll() is not None:
            break
        time.sleep(1)
    raise RuntimeError(f"{log} did not reach {pattern!r}")


def stop(job):
    proc, _ = job
    if proc.poll() is None:
        proc.terminate()
    proc.wait(timeout=30)


def parse(log):
    rows = []
    for line in contents(log).splitlines():
        if "NECK_SAMPLE " not in line:
            continue
        fields = line.split("NECK_SAMPLE ", 1)[1].split()
        name, values = fields[0], tuple(map(float, fields[1:]))
        if len(values) != 12:
            raise AssertionError((log, "unexpected NECK_SAMPLE schema", fields))
        rows.append((name, values))
    return rows


def gesture_rows(log):
    rows = []
    for line in contents(log).splitlines():
        if "GESTURE_SAMPLE " in line:
            row = tuple(map(float, line.split("GESTURE_SAMPLE ", 1)[1].split()))
            if len(row) in (18, 19) and row[0] <= 21.:
                rows.append(row)
    return rows


def gesture_events(log, field):
    out = []
    for line in contents(log).splitlines():
        if "GESTURE_SAMPLE " not in line:
            continue
        row = tuple(map(float, line.split("GESTURE_SAMPLE ", 1)[1].split()))
        if len(row) not in (18, 19) or row[0] > 21.:
            continue
        value = int(row[field])
        if not out or value != out[-1][1]:
            wall_time = datetime.datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f").timestamp()
            out.append((wall_time, value))
    return out


def validate(folder):
    server = contents(folder / "server.log")
    assert "GameNetDriver" in server and "listening on port" in server
    for peer in ("GestureA", "GestureB"):
        log = folder / f"{peer}.log"
        text = contents(log)
        assert not any(term in text for term in ("Ensure condition failed", "Fatal error", "Network Failure")), peer
        role = "owner" if peer == "GestureA" else "proxy"
        assert f"CARRY_NET moving role={role}" in text, (peer, "missing network role coverage")
        assert "CarryLayers applied GASP" in text, (peer, "carry layer missing")
        rows = parse(log)
        assert len(rows) >= 1000 and rows[-1][1][0] >= 34., (peer, "incomplete per-frame neck sampling", len(rows))
        names = {name for name, _ in rows}
        assert names == {"GestureA"}, (peer, "expected the tested player", names)
        values = [row for _, row in rows]
        neck_jumps = [abs(r[7]) for r in values]
        head_jumps = [abs(r[8]) for r in values]
        neck_angles = [r[9] for r in values]
        head_angles = [r[10] for r in values]
        neck_max, head_max = max(neck_jumps), max(head_jumps)
        neck_p99 = sorted(neck_jumps)[int(.99 * (len(neck_jumps) - 1))]
        head_p99 = sorted(head_jumps)[int(.99 * (len(head_jumps) - 1))]
        neck_angle_max, head_angle_max = max(neck_angles), max(head_angles)
        print(f"{peer}: {len(rows)} frames, neck/head X-axis max/p99 {neck_max:.2f}/{neck_p99:.2f}, "
              f"{head_max:.2f}/{head_p99:.2f} deg, total rotation max {neck_angle_max:.2f}/{head_angle_max:.2f} deg")
        assert neck_max <= 12. and head_max <= 12., (peer, "single-frame vertical rotation spike", neck_max, head_max)
        assert neck_angle_max <= 15. and head_angle_max <= 15., (peer, "single-frame rotation spike", neck_angle_max, head_angle_max)
        side_index = 5 if peer == "GestureA" else 6
        assert {int(r[side_index]) for r in values} == {0, 1}, (peer, "both relevant shoulder sides missing")
        if peer == "GestureA":
            assert all(int(r[5]) == int(r[6]) for r in values), "actor and local view shoulder disagree"
        for side in (0, 1):
            subset = [r for r in values if int(r[side_index]) == side]
            edges = set()
            previous = None
            for row in subset:
                if previous is not None and row[4] < 5. and int(row[1]) != int(previous[1]):
                    edges.add((int(previous[1]), int(row[1])))
                previous = row
            assert (0, -1) in edges and (-1, 0) in edges, (peer, "stationary draw/holster missing", side, edges)
            assert any(r[4] > 85. and int(r[1]) == 0 for r in subset), (peer, "armed walking missing", side)
            assert any(r[4] > 85. and int(r[1]) == -1 for r in subset), (peer, "unarmed walking missing", side)
            for model in (0, -1):
                stance = [r for r in subset if int(r[1]) == model]
                assert any(r[4] < 5. for r in stance) and any(r[4] > 85. for r in stance), (
                    peer, "idle/walk transition missing for weapon state", side, model)
        looked = [r[11] for r in values if abs(r[11]) > 1.]
        assert looked and min(looked) > 4., (peer, "non-zero look pitch not exercised")
        assert max(looked) - min(looked) > 2., (peer, "changing look pitch not exercised")
        blended = gesture_rows(log)
        assert blended and blended[-1][0] >= 20., (peer, "regular GestureNet sequence incomplete")
        check_blends(peer, blended)
    for field, expected, label in ((2, [0, -1, 0, 1, -1, 1, 0], "model"),
                                   (3, [1, 0, 1, 0, 1], "visible"),
                                   (4, [0, 1, 0, 1, 0, 1, 0, 1, 0], "aim")):
        owner, proxy = (gesture_events(folder / f"{peer}.log", field) for peer in ("GestureA", "GestureB"))
        assert [v for _, v in owner] == expected, (label, "owner events", owner)
        assert [v for _, v in proxy] == expected, (label, "observer events", proxy)
        delays = [abs(a[0] - b[0]) * 1000 for a, b in zip(owner, proxy)]
        assert len(delays) == len(expected) and max(delays) < 500., (label, "owner/observer divergence", delays)
    print("SHADYPORT_TEST PASS neck_rede")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=ROOT / "Shadyport.uproject")
    parser.add_argument("--editor", type=Path, default=Path("E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"))
    parser.add_argument("--port", type=int, default=17401)
    parser.add_argument("--tag", default=time.strftime("%Y%m%d-%H%M%S"))
    args = parser.parse_args()
    folder = ROOT / "output" / f"neck-rede-{args.tag}"
    folder.mkdir(parents=True)
    print(folder, flush=True)
    common = ["-NoBots", "-ShadyportGestureNet", "-ShadyportNeckNet", "-CarryLayers",
              "-forcelogflush", "-ExecCmds=t.MaxFPS 60"]
    jobs = []
    try:
        jobs.append(launch(folder, args.editor, args.project.resolve(), "server", TESTZONE,
                           "-server", "-NullRHI", f"-port={args.port}", *common))
        wait_for(jobs[0], rf"GameNetDriver.*listening on port {args.port}\b")
        for name in ("GestureA", "GestureB"):
            url = f"127.0.0.1:{args.port}?Profile=1?ShadyportName={name}?Name={name}?Kit"
            jobs.append(launch(folder, args.editor, args.project.resolve(), name, url, "-game",
                               "-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
                               "-windowed", "-ResX=640", "-ResY=360", *common))
        for job in jobs[1:]:
            wait_for(job, r"NECK_SAMPLE GestureA 34\.", 240)
    finally:
        for job in reversed(jobs):
            stop(job)
    validate(folder)


if __name__ == "__main__":
    main()
