"""Keep Python's Popen handles while sharing the Shadyport build/startup gate."""
from contextlib import contextmanager
import ctypes
from ctypes import wintypes
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
GATE = r"Local\ShadyportEditorStartup"


@contextmanager
def startup_gate():
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateMutexW.argtypes = [ctypes.c_void_p, wintypes.BOOL, wintypes.LPCWSTR]
    kernel.CreateMutexW.restype = wintypes.HANDLE
    kernel.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
    kernel.WaitForSingleObject.restype = wintypes.DWORD
    kernel.ReleaseMutex.argtypes = kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    handle = kernel.CreateMutexW(None, False, GATE)
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        # An abandoned mutex also transfers ownership. Recheck the manifest.
        if kernel.WaitForSingleObject(handle, 0xFFFFFFFF) not in (0, 0x80):
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            yield
        finally:
            kernel.ReleaseMutex(handle)
    finally:
        kernel.CloseHandle(handle)


def powershell(script):
    return subprocess.check_output(
        ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command",
         "$ErrorActionPreference='Stop'; " + script],
        cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
    )


def confirm_module(pid, dll):
    # The validated basename is supplied by Wait-ShadyportModule.ps1.
    powershell(f"""
        $target = (Get-Item -LiteralPath 'Binaries/Win64/{dll.name}').FullName
        $p = Get-Process -Id {pid}
        $timer = [Diagnostics.Stopwatch]::StartNew()
        while (!$p.HasExited) {{
            $p.Refresh()
            if ($p.Modules.FileName -contains $target) {{ exit 0 }}
            if ($timer.Elapsed.TotalSeconds -ge 120) {{ throw "Timeout loading $target" }}
            Start-Sleep -Milliseconds 250
        }}
        throw "Unreal exited before loading $target"
    """)


def launch_game(args, **options):
    binary = Path(args[0]).name.lower()
    if binary == "shadyport.exe" and not any(str(arg).lower().endswith(".uproject") for arg in args):
        return subprocess.Popen(args, **options)  # Standalone package
    if binary not in ("unrealeditor.exe", "unrealeditor-cmd.exe") or any(
        str(arg).lower() in ("-debug", "-debuggame") for arg in args
    ):
        raise ValueError("Shadyport requires the Development editor")
    if len(args) < 2 or Path(args[1]).resolve() != ROOT / "Shadyport.uproject":
        raise ValueError("Expected this checkout's Shadyport.uproject")
    # Avoid holding the shared gate while unrelated callers wait for an external build.
    powershell("& ./Tools/Wait-ShadyportModule.ps1 -WaitOnly")
    with startup_gate():
        name = powershell("(& ./Tools/Wait-ShadyportModule.ps1).Name").splitlines()[-1].decode("ascii")
        if not re.fullmatch(r"UnrealEditor-Shadyport(?:-[0-9]+)?\.dll", name, re.I):
            raise RuntimeError("Unexpected Development module name")
        dll = ROOT / "Binaries/Win64" / name
        proc = subprocess.Popen(args, **options)
        try:
            confirm_module(proc.pid, dll)
        except BaseException:
            if proc.poll() is None:
                proc.kill()
            proc.wait()
            raise
        proc.shadyport_module = dll
        return proc


def run_game(args, *, timeout, check=False, **options):
    """Synchronous equivalent of launch_game for probes with a deadline."""
    with launch_game(args, **options) as proc:
        try:
            stdout, stderr = proc.communicate(timeout=timeout)
        except BaseException:
            proc.kill()
            proc.wait()
            raise
        result = subprocess.CompletedProcess(args, proc.returncode, stdout, stderr)
        if check:
            result.check_returncode()
        return result
