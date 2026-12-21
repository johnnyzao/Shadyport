"""Old name of Tools/RunTest.py, kept until the English rename is finished (phase 6)."""
import runpy
from pathlib import Path

runpy.run_path(str(Path(__file__).with_name('RunTest.py')), run_name='__main__')
