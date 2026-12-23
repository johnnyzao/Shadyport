"""The police file: what proves each charge, the totals and the saved line.

python Tests/record_rules.py
"""
import subprocess
import tempfile
from loot_reveal import ROOT, compiler

with tempfile.TemporaryDirectory(prefix="record-", dir=ROOT / "output") as folder:
    command = (compiler() + f'cl.exe /nologo /std:c++20 /utf-8 /W4 /O2 /EHsc "{ROOT / "Tests/RecordRules.cpp"}" '
               f'/Fo"{folder}\\\\" /Fe"{folder}\\record.exe" && "{folder}\\record.exe"')
    raise SystemExit(subprocess.run(command, shell=True).returncode)
