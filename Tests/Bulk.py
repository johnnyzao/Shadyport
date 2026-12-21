from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
(root / "output").mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=root / "output", prefix="bulk-") as work:
    def run(key, action, ok=True):
        result = subprocess.run([sys.executable, root / "Tools/Bulk.py", action,
                                 "--root", work, "--session", str(key)],
                                capture_output=True, text=True)
        assert result.returncode == (0 if ok else 2), result
        return result.stdout

    run("p", "preview")
    assert "NORMAL" in run(0, "edit")
    with ThreadPoolExecutor(8) as pool:
        assert all("BULK" in r for r in pool.map(lambda i: run(i, "edit"), range(1, 8)))
        results = list(pool.map(lambda i: run(i, "ready"), range(8)))
    assert sum("COORDINATOR" in r for r in results) == 1
    run("c", "live")
    run("other", "edit", False)
    run("other", "success", False)
    run("c", "failure")
    assert run("c", "status").count(" fix ") == 8
    assert "NORMAL" in run(0, "edit")
    assert "COORDINATOR" in run(0, "ready")
    run(0, "live")
    run(0, "success")
    assert run(0, "status").count(" test ") == 8
    run(0, "validated")
    run(0, "leave")
    assert "NORMAL" in run("c", "status")
    print("Bulk checks passed.")
