"""Trust of a contact: marks, offers, news and the saved line.

python Tests/trust_rules.py
"""
import subprocess
import tempfile
from loot_reveal import ROOT, compiler

with tempfile.TemporaryDirectory(prefix="trust-", dir=ROOT / "output") as folder:
    command = (compiler() + f'cl.exe /nologo /std:c++20 /utf-8 /W4 /O2 /EHsc "{ROOT / "Tests/TrustRules.cpp"}" '
               f'/Fo"{folder}\\\\" /Fe"{folder}\\trust.exe" && "{folder}\\trust.exe"')
    raise SystemExit(subprocess.run(command, shell=True).returncode)
