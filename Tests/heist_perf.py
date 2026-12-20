"""Bahia A/B. Run via python Tools/Testar.py -n 2 -- python -B Tests/heist_perf.py --development --port 18474

A = legacy cache spawn, B = current heists, same Development module and map.
One NullRHI listen server (police) and one rendered remote thief. The route
uses server placements, not a human playthrough. Run --self-test without UE.
"""
import csv
import hashlib
import json
import math
from pathlib import Path
import platform
import re
import socket
import statistics
import subprocess
import sys
import tempfile
import time
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "output/loot-bahia/L74"
HOST, CLIENT = "police", "thief"
# ShadyportTeamProbe::place, centimetres. Start at the quay before each lap.
ROUTE = (("market", -9095, -11500), ("quay", 14600, 0))
DWELL = 5
ORDER = ("AB", "BA", "AB")
COMMON = ("-game", "-HeistPerf", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite",
          "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
          "-NoAnalytics", "-NoCrashDialog", "-NoLogTimes", "-forcelogflush", "-FixedSeed",
          "-BahiaEntry=3", "-windowed", "-ResX=1280", "-ResY=720",
          "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
          "-ini:Engine:[SystemSettings]:r.ScreenPercentage=40",
          "-ini:Engine:[SystemSettings]:r.ShadowQuality=0",
          "-ini:Engine:[SystemSettings]:r.DynamicGlobalIlluminationMethod=0",
          "-ini:Engine:[SystemSettings]:r.ReflectionMethod=0",
          "-ini:Engine:[SystemSettings]:r.VolumetricFog=0")


def check(ok, *info):
    if not ok:
        raise ValueError(info)


def stats(values):
    ordered = sorted(values)
    result = {"mean": statistics.fmean(values)}
    for q in (50, 95, 99):
        result[f"p{q}"] = ordered[math.ceil(q * len(values) / 100) - 1]
    return result


def sample(path, host, seconds, cpu_ms=None):
    """UE appends the complete header immediately before the metadata row."""
    csv.field_size_limit(4_000_000)
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = [r for r in csv.reader(stream) if r]
    check(len(rows) >= 24 and "FrameTime" in rows[-2], path, "incomplete CSV")
    header = rows[-2]
    frame = header.index("FrameTime")
    # Capture starts after warmup. Keep hitches, including boundary frames.
    data = rows[1:-2]

    def column(index):
        check(all(len(r) > index for r in data), path, "short row", header[index])
        values = [float(r[index]) for r in data]
        check(all(math.isfinite(x) and x >= 0 for x in values), path, header[index])
        return values

    frames = column(frame)
    duration = math.fsum(frames) / 1000
    check(min(frames) > 0 and abs(duration - seconds) <= 1.25, path, duration, seconds)
    result = dict(frames=len(frames), seconds=duration, frame_ms=stats(frames))
    if host:
        if cpu_ms is not None:
            check(math.isfinite(cpu_ms) and cpu_ms > 0, "invalid CPU time")
            # CSV boundaries follow the probe timer. Estimate tick count over
            # the fixed lap using the observed cadence, not the longer CSV.
            result["process_cpu_ms"] = cpu_ms
            result["process_cpu_ms_per_tick"] = cpu_ms * duration / (seconds * len(frames))
        for name in ("HeistWorldMs", "GameThreadTime"):
            if name in header:
                times = column(header.index(name))
                if statistics.median(times) > 0:
                    result.update(source=name, server_ms=stats(times))
                    break
        else:
            # NullRHI does not draw the viewport that updates GameThreadTime.
            # Exclusive scopes do not overlap. This measures instrumented GT
            # work, not wall time or the time sleeping under the host cap.
            prefix = "Exclusive/GameThread/"
            scopes = [i for i, key in enumerate(header) if key.startswith(prefix)
                      and not key.startswith(prefix + "EventWait")]
            if all(prefix + k in header for k in ("WorldTickMisc", "TickActors", "ServerReplicateActors")):
                times = [math.fsum(row) for row in zip(*(column(i) for i in scopes))]
                check(statistics.median(times) > 0, path, "empty exclusive scopes")
                result.update(source="Exclusive/GameThread (without EventWait)", server_ms=stats(times))
            else:
                check(cpu_ms is not None, path, "no server timing")
                result["source"] = "process_cpu_ms_per_tick"
    else:
        check(statistics.median(column(header.index("RenderThreadTime"))) > 0,
              path, "no rendered client timing")
        result["fps"] = len(frames) / duration
    return result


def marker(line, variant, phase, host):
    fields = dict(re.findall(r"(\w+)=(\S+)", line))
    check(fields["phase"] == phase and fields["players"] == "2", line)
    if not host:
        return {}
    counts = {k: int(fields[k]) for k in ("sites", "boxes", "far", "ticking", "awake")}
    expected = (0, 13) if variant == "A" else (37, 113)
    check((counts["sites"], counts["boxes"]) == expected, expected, line)
    check(0 < counts["far"] <= counts["boxes"] and
          all(0 <= counts[k] <= counts["far"] for k in ("awake", "ticking")), line)
    return counts


def launch(who, url, *extra):
    import ctypes
    memory = (ctypes.c_ulonglong * 8)()
    memory[0] = ctypes.sizeof(memory)
    if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(memory)):
        raise ctypes.WinError()
    check(memory[2] >= 5 * 1024**3, "less than 5 GiB free", who)
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    base = bay.folder / who
    base.mkdir()
    flags = ["-NullRHI", "-ExecCmds=t.MaxFPS 60"] if who == HOST else [
        "-RenderOffscreen", "-ExecCmds=r.VSync 0,t.MaxFPS 0"]
    args = [*bay.launch, url, *COMMON, *extra, *flags, f"-ModelContextProtocolPort={port}",
            f"-UserDir={base}", f"-abslog={base}.log", f"-ShadyportBayProbe={base}.cmd"]
    bay.sessions[who] = launch_game(args, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)


def wait_line(who, token, timeout=30):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        check(all(p.poll() is None for p in bay.sessions.values()), who, "process exited")
        for line in reversed(bay.tail(who)):
            if token in line:
                return line
        time.sleep(.04)
    raise TimeoutError((who, token, bay.folder))


def cpu_time_ms():
    """Kernel + user time across all listen-server threads, excluding sleeps."""
    import ctypes
    from ctypes import wintypes
    get_times = ctypes.windll.kernel32.GetProcessTimes
    get_times.argtypes = [wintypes.HANDLE] + [ctypes.POINTER(wintypes.FILETIME)] * 4
    times = [wintypes.FILETIME() for _ in range(4)]
    if not get_times(bay.sessions[HOST]._handle, *map(ctypes.byref, times)):
        raise ctypes.WinError()
    return sum((t.dwHighDateTime << 32) + t.dwLowDateTime for t in times[2:]) / 10000


def phase(variant, name):
    # Publish both commands together. Probe() polls every 250 ms.
    for who in (HOST, CLIENT):
        path = bay.folder / (who + ".cmd")
        tmp = path.with_suffix(".tmp")
        tmp.write_text("perf " + name, encoding="ascii")
        deadline = time.monotonic() + 2
        while True:
            try:
                tmp.replace(path)
                break
            except PermissionError:
                if time.monotonic() >= deadline:
                    raise
                time.sleep(.01)
    token = "HEIST_PERF phase=" + name + " "
    marker(wait_line(CLIENT, token), variant, name, False)
    return marker(wait_line(HOST, token), variant, name, True)


def lap():
    start = time.monotonic()
    positions = []
    for i, (place, x, y) in enumerate(ROUTE, 1):
        bay.send(HOST, "place " + place)
        line = bay.wait(CLIENT, rf"job=0 players=2 .*out=0 x={x} y={y} ", 3)
        pos = tuple(map(int, re.search(r"x=(-?\d+) y=(-?\d+) z=(-?\d+)", line).groups()))
        positions.append(pos)
        remaining = start + i * DWELL - time.monotonic()
        check(remaining > 0, "route overrun", place)
        time.sleep(remaining)
    return positions


def validate_log(log, who):
    check(not re.search(r"Fatal error:|Ensure condition failed|Network Failure", log), who)
    states = log.split("HEIST_PERF phase=start")[-1].split("HEIST_PERF phase=stop")[0]
    samples = [s for s in states.splitlines() if "BAY_STATE " in s]
    job = int(who == HOST)
    check(len(samples) >= 16 and all(f"job={job} players=2 " in s and "out=0 " in s
                                    for s in samples), who, "unstable population")
    if who == HOST:
        check(all("x=4300 y=-21600 " in s for s in samples), "police moved")
    else:
        # A slow renderer can emit multiple timer callbacks for the same frame.
        # Check distinct timestamps, not the number of log messages.
        index = 0
        for place, x, y in ROUTE:
            target = f"x={x} y={y} "
            stamps = set()
            while index < len(samples):
                line = samples[index]
                index += 1
                if target not in line:
                    stamps.clear()
                    continue
                stamps.add(int(re.search(r" ms=(\d+)", line)[1]))
                if len(stamps) >= 3 and max(stamps) - min(stamps) >= 2000:
                    break
            else:
                raise ValueError(("incomplete stop", place))


def run(folder, variant):
    bay.folder = folder
    folder.mkdir()
    flags = ["-HeistBaseline"] if variant == "A" else []
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    try:
        launch(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", "-ShadyportPolice",
               f"-port={bay.args.port}", "-MULTIHOME=127.0.0.1", *flags)
        bay.wait(HOST, "job=1 ", 240)
        launch(CLIENT, bay.endpoint + "?Profile=0", *flags)
        if "job=2 " in bay.wait(CLIENT, "job=[02] ", 300):
            bay.mask(CLIENT)
        bay.wait(HOST, "job=1 players=2 .*out=0 x=4300 y=-21600 ", 60)
        bay.wait(CLIENT, "job=0 players=2 ", 60)
        bay.send(HOST, "place quay")
        bay.wait(CLIENT, "x=14600 y=0 ", 10)
        time.sleep(3)
        lap()
        before = phase(variant, "start")
        cpu_start = cpu_time_ms()
        positions = lap()
        cpu = cpu_time_ms() - cpu_start
        after = phase(variant, "stop")
        for who in (HOST, CLIENT):
            wait_line(who, "CSV finalize time", 60)
            log = (folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
            validate_log(log, who)
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
        for proc in bay.sessions.values():
            proc.wait(30)
        bay.sessions.clear()
    result = dict(variant=variant, positions=positions, start=before, stop=after)
    for who in (HOST, CLIENT):
        paths = list((folder / who).rglob("Profiling/CSV/*.csv"))
        check(len(paths) == 1, who, paths)
        result[who] = sample(paths[0], who == HOST, DWELL * len(ROUTE), cpu if who == HOST else None)
    return result


def compare(runs):
    check(len(runs) == 2 * len(ORDER), "incomplete run set")
    check("".join(r["variant"] for r in runs) == "".join(ORDER), "wrong order")
    check(len({r[HOST]["source"] for r in runs}) == 1, "different server counters")
    for run in runs:
        check(len(run["positions"]) == len(ROUTE) and
              all(math.dist(a, b) <= 100 for a, b in zip(run["positions"], runs[0]["positions"])),
              "different route", run["positions"])
    pairs = [dict(zip(order, runs[2*i:2*i+2])) for i, order in enumerate(ORDER)]
    results = {"server_source": runs[0][HOST]["source"]}
    keys = ["fps", "frame_ms.mean", "frame_ms.p95", "frame_ms.p99", "process_cpu_ms_per_tick"]
    if "server_ms" in runs[0][HOST]:
        keys.extend(["server_ms.mean", "server_ms.p95", "server_ms.p99"])
    for key in keys:
        def metric(row):
            value = row[HOST if key.startswith(("server", "process")) else CLIENT]
            for part in key.split("."):
                value = value[part]
            return value
        a, b = ([metric(pair[k]) for pair in pairs] for k in "AB")
        changes = [100 * (y/x - 1) for x, y in zip(a, b)]
        results[key] = dict(A=statistics.median(a), B=statistics.median(b),
                            paired_pct=changes, median_pct=statistics.median(changes),
                            range_pct=[min(changes), max(changes)])
    results["far_idle"] = all(not (r[p]["ticking"] or r[p]["awake"])
                              for r in runs if r["variant"] == "B" for p in ("start", "stop"))
    return results


def benchmark():
    check(bay.args.development and not bay.args.executable and not bay.args.capture,
          "use --development --port <port>")
    OUT.mkdir(parents=True, exist_ok=True)
    root = Path(tempfile.mkdtemp(prefix="bench-", dir=OUT))
    print("Logs and CSVs:", root, flush=True)
    manifest = ROOT / "Binaries/Win64/UnrealEditor.modules"
    def active_module():
        return manifest.parent / json.loads(manifest.read_text(encoding="utf-8-sig"))["Modules"]["Shadyport"]
    module = active_module()
    digest = hashlib.sha256(module.read_bytes()).hexdigest()
    runs = []
    report = dict(machine=platform.node(), os=platform.platform(), processor=platform.processor(),
                  editor=str(bay.launch[0]), module=str(module), module_sha256=digest, common=COMMON, port=bay.args.port,
                  host="NullRHI listen police 60 cap", client="offscreen thief VSync off uncapped",
                  route=ROUTE, seconds_per_stop=DWELL, warmup_laps=1, runs=runs)
    for i, variant in enumerate("".join(ORDER), 1):
        row = run(root / f"{i}-{variant}", variant)
        check(active_module() == module and hashlib.sha256(module.read_bytes()).hexdigest() == digest, "module changed")
        print(i, variant, row, flush=True)
        runs.append(row)
        (root / "runs.json").write_text(json.dumps(report, indent=2), encoding="utf8")
    summary = compare(runs)
    text = json.dumps(summary, indent=2)
    (root / "comparison.json").write_text(text, encoding="utf8")
    print(runs[0][HOST]["source"], text, flush=True)
    check(summary["far_idle"], "distant heist caches ticking or awake, see runs.json")


def self_test():
    def reject(fn, *args):
        try:
            fn(*args)
        except ValueError:
            return
        raise AssertionError(args)

    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        path = Path(tmp) / "fixture.csv"
        header = "EVENTS,FrameTime,GameThreadTime,HeistWorldMs,RenderThreadTime\n"
        raw = header + ",10,3,2,1\n" * 200 + header + "[HasHeaderRowAtEnd],1\n"
        path.write_text(raw, encoding="utf8")
        client, host = sample(path, False, 2), sample(path, True, 2, 400)
        check(client["fps"] == 100 and host["server_ms"]["p95"] == 2, client, host)
        reject(sample, path, True, 20)
        for bad in (raw.replace(",10,", ",nan,"), raw.replace(",3,2", ",0,0"), raw.split("[")[0]):
            path.write_text(bad, encoding="utf8")
            reject(sample, path, True, 2)
        path.write_text(raw.replace("HeistWorldMs", "Other"), encoding="utf8")
        check(sample(path, True, 2)["server_ms"]["mean"] == 3, "fallback")
        path.write_text(raw.replace(",3,2", ",0,0"), encoding="utf8")
        cpu = sample(path, True, 2, 400)
        check(cpu["process_cpu_ms_per_tick"] == 2 and "server_ms" not in cpu, cpu)
    log = "".join(f"BAY_STATE job=0 players=2 out=0 x={x} y={y} z=94 ms={i*250}\n"
                  for _, x, y in ROUTE for i in range(18))
    validate_log(log, CLIENT)
    reject(validate_log, log.replace("x=-9095 ", "x=0 "), CLIENT)
    reject(validate_log, log.replace("players=2", "players=1", 1), CLIENT)
    line = "HEIST_PERF phase=start players=2 sites=37 boxes=113 far=90 ticking=0 awake=0"
    counts = marker(line, "B", "start", True)
    reject(marker, line, "A", "start", True)
    reject(marker, line.replace("far=90", "far=0"), "B", "start", True)
    reject(marker, line.replace("players=2", "players=1"), "B", "start", True)
    runs = [dict(variant=k, positions=[(x, y, 100) for _, x, y in ROUTE],
                 start=counts, stop=counts, police=host, thief=dict(client, fps=90 if k == "B" else 100))
            for k in "".join(ORDER)]
    result = compare(runs)
    check(math.isclose(result["fps"]["median_pct"], -10) and result["far_idle"], result)
    check("server_ms.mean" not in compare([dict(r, police=cpu) for r in runs]), "mixed metrics")
    reject(compare, [dict(runs[0], police=cpu), *runs[1:]])
    runs[1]["stop"] = dict(counts, awake=1)
    check(not compare(runs)["far_idle"], "awake cache missed")
    runs[1]["positions"][0] = (0, 0, 0)
    reject(compare, runs)
    print("PASS synthetic CSV, markers, route, dormancy and paired statistics (no Unreal)")


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    elif "--development" in sys.argv:
        import baia_aberta as bay
        benchmark()
    else:
        print(__doc__)
        sys.exit(0 if "--help" in sys.argv else 2)
