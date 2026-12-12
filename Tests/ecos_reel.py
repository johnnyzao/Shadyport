"""Capture the Ecos 07 clips from the already built Fuga DebugGame module."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

from PIL import Image, features


ROOT = Path(__file__).resolve().parents[1]
MODULES = ROOT / "Binaries" / "Win64" / "UnrealEditor-Win64-DebugGame.modules"
IDS = ("vaga", "brasa", "salina", "falesia", "duna", "norte", "basalto")
ACTIONS = ("head", "body", "air", "wall", "metal", "glass", "wood", "reload")
SIZE = (960, 540)
FRAME = re.compile(r"(\d+)-(" + "|".join(ACTIONS) + r")-(\d+)\.png")
CLIP = re.compile(r"FUGA_ECOS model=(\d+) clip=(\w+) frames=(\d+) head=(\d+) body=(\d+)")
PASS = re.compile(r"FUGA_RANGE_TEST PASS .*sampled_fps=24\.00 ")
FAIL = re.compile(r"FUGA_RANGE_TEST FAIL|Fatal error|Ensure condition failed|: Error:")
PNG_END = bytes.fromhex("0000000049454e44ae426082")


def loaded_module():
    name = json.loads(MODULES.read_text(encoding="utf-8-sig"))["Modules"]["Fuga"]
    return MODULES.with_name(name)


def checksum(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def screenshot_ready(path):
    try:
        with path.open("rb") as stream:
            if path.stat().st_size < 12:
                return False
            stream.seek(-12, os.SEEK_END)
            return stream.read() == PNG_END
    except (FileNotFoundError, PermissionError):
        return False


def convert(path, destination):
    with Image.open(path) as image:
        if image.size != SIZE:
            raise RuntimeError(f"{path.name}: {image.size}, esperado {SIZE}")
        image.convert("RGB").save(destination, "WEBP", quality=84, method=2)
    path.unlink()


def verify(log, converted, module):
    if "FUGA_LAMBDA sounds=200 styles=5 cycle=ok" not in log:
        raise RuntimeError("Não foi confirmada a rotação das cinco misturas Lambda.")
    if not PASS.search(log) or FAIL.search(log):
        raise RuntimeError("O Unreal não confirmou a captação a 24 FPS.")
    if not any("InternalLoadLibrary" in line and module.name in line for line in log.splitlines()):
        raise RuntimeError(f"O registo não identifica o módulo {module.name}.")

    counts = {}
    for model, action, frames, head, body in CLIP.findall(log):
        model, frames, head, body = map(int, (model, frames, head, body))
        key = (model, action)
        if key in counts or model not in range(len(IDS)) or action not in ACTIONS:
            raise RuntimeError(f"Sequência inesperada no registo: {key}")
        if (head, body) != (int(action == "head"), int(action == "body")):
            raise RuntimeError(f"Contacto diferente do esperado: {key}, cabeça={head}, corpo={body}")
        if (action == "reload" and not 12 <= frames <= 45) or (action != "reload" and frames != 11):
            raise RuntimeError(f"Contagem inválida: {key}, {frames} fotogramas")
        counts[key] = frames

    keys = {(i, action) for i in range(len(IDS)) for action in ACTIONS}
    if counts.keys() != keys:
        raise RuntimeError(f"Sequências em falta no registo: {sorted(keys - counts.keys())}")
    expected = {(i, action, f) for (i, action), count in counts.items() for f in range(count)}
    if expected != converted:
        raise RuntimeError(f"Fotogramas em falta: {sorted(expected - converted)[:12]}. "
                           f"Inesperados: {sorted(converted - expected)[:12]}.")
    return [{action: counts[i, action] for action in ACTIONS} for i in range(len(IDS))]


def publish(run, out):
    out.mkdir(parents=True, exist_ok=True)
    names = ("seq", "frames.js")
    saved, installed = [], []
    try:
        for name in names:
            dest = out / name
            if dest.exists():
                dest.replace(run / f"previous-{name}")
                saved.append(name)
        for name in names:
            (run / name).replace(out / name)
            installed.append(name)
    except OSError:
        for name in reversed(installed):
            (out / name).replace(run / name)
        for name in reversed(saved):
            (run / f"previous-{name}").replace(out / name)
        raise


def summarize(log):
    items = log.splitlines()
    relevant = [line for line in items if
                any(tag in line for tag in ("FUGA_ECOS", "FUGA_RANGE", "InternalLoadLibrary", "Error:", "Fatal"))]
    return "\n".join((relevant or items)[-20:])


def run_capture(engine, out, timeout):
    if not features.check("webp"):
        raise RuntimeError("Esta instalação do Pillow não suporta WebP.")
    executable = engine / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Win64-DebugGame-Cmd.exe"
    if not executable.is_file():
        raise FileNotFoundError(executable)
    module = loaded_module()
    before = checksum(module)
    scratch = ROOT / "output"
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ecos-reel-", dir=scratch) as temporary:
        run = Path(temporary)
        log_path = run / "capture.log"
        screenshots = run / "png"
        screenshots.mkdir()
        reels = run / "seq"
        for name in IDS:
            (reels / name).mkdir(parents=True)
        args = [
            executable, ROOT / "Fuga.uproject", "/Game/Fuga/Maps/Treino", "-game",
            "-FugaRangeTest", "-FugaEcosReel", "-FugaClockProbe", f"-GalleryShots={screenshots}",
            "-UseFixedTimeStep", "-FPS=24", "-RenderOffscreen", "-windowed",
            "-NoSound", "-NoLiveCoding", "-multiprocess", "-NoSaveConfig",
            f"-UserDir={run / 'player'}", "-ResX=960", "-ResY=540",
            "-ModelContextProtocolPort=18696", "-ExecCmds=DisableAllScreenMessages,t.MaxFPS 0",
            "-NoAssetRegistryCacheWrite", "-nosplash", "-nop4", "-unattended", "-NoSteam",
            "-NoAnalytics", "-NoCrashDialog", "-forcelogflush", f"-abslog={log_path}",
        ]
        process = subprocess.Popen(args, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
                                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
        converted = set()
        pending = {}
        deadline = time.monotonic() + timeout
        try:
            with ThreadPoolExecutor(max_workers=2) as pool:
                while True:
                    for key, job in list(pending.items()):
                        if job.done():
                            job.result()
                            converted.add(key)
                            del pending[key]
                    running = process.poll() is None
                    if time.monotonic() > deadline:
                        raise TimeoutError(f"Captação excedeu {timeout} s.")
                    queued = False
                    for path in screenshots.glob("*.png"):
                        match = FRAME.fullmatch(path.name)
                        if not match:
                            raise RuntimeError(f"Nome inesperado do Unreal: {path.name}")
                        i, action, f = match.groups()
                        key = (int(i), action, int(f))
                        if key in pending or key in converted:
                            continue
                        if key[0] not in range(len(IDS)):
                            raise RuntimeError(f"Modelo inesperado: {path.name}")
                        if not screenshot_ready(path):
                            continue
                        dest = reels / IDS[key[0]] / f"{action}-{key[2]:02}.webp"
                        pending[key] = pool.submit(convert, path, dest)
                        queued = True
                        if len(pending) >= 16:
                            break
                    if not running and not pending and not queued:
                        leftovers = [path.name for path in screenshots.glob("*.png")]
                        if leftovers:
                            raise RuntimeError(f"PNG incompletos: {leftovers[:12]}")
                        break
                    time.sleep(.09)
            if process.returncode:
                raise RuntimeError(f"O Unreal terminou com código {process.returncode}.")
            log = log_path.read_text(encoding="utf-8-sig", errors="replace")
            counts = verify(log, converted, module)
            times = [int(n) for n in re.findall(r"FUGA_TIME saved=(\d+)", log)]
            clock = run / "player" / "SaveGames" / "PlayTime-v1.txt"
            if len(times) != 2 or not 30000 <= times[0] <= 30050 or not times[0] < times[1] < 42000:
                raise RuntimeError(f"Gravações inesperadas do relógio: {times}")
            if int(clock.read_text(encoding="utf-8-sig")) != times[1]:
                raise RuntimeError("O total gravado não corresponde ao último registo.")
            print("Tempo gravado no perfil de prova", times)
            if module != loaded_module() or before != checksum(module):
                raise RuntimeError(f"O módulo Unreal mudou durante a captação: {module.name}.")
            (run / "frames.js").write_text(
                "const FRAMES=" + json.dumps(counts, separators=(",", ":")) + ";\n", encoding="utf-8"
            )
            publish(run, out)
            print(f"PASS · {len(converted)} WebP · {sum(map(len, counts))} sequências · {module.name} · SHA-256 {before}")
        except (OSError, RuntimeError) as error:
            if log_path.is_file():
                print(summarize(log_path.read_text(encoding="utf-8-sig", errors="replace")), file=sys.stderr)
            raise RuntimeError(str(error)) from error
        finally:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=15)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--engine", type=Path, default=Path(os.environ.get("UE_ROOT") or "E:/EpicGames/UE_5.9"))
    parser.add_argument("--timeout", type=int, default=540)
    opts = parser.parse_args()
    try:
        run_capture(opts.engine.resolve(), opts.out.resolve(), opts.timeout)
    except (OSError, RuntimeError, ValueError) as error:
        parser.exit(1, f"Ecos 07: {error}\n")
