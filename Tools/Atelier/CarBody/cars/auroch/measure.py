"""Sheets of the Auroch scan. New cars use ../../intake.py instead."""
import subprocess,sys
for n in ("prep","side_map","view_map","top_map"): subprocess.run([sys.executable,"-B",n+".py"],check=True)
