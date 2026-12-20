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
                                 "--root", work, "--sessao", str(key)],
                                capture_output=True, text=True)
        assert result.returncode == (0 if ok else 2), result
        return result.stdout

    run("p", "preview")
    assert "NORMAL" in run(0, "editar")
    with ThreadPoolExecutor(8) as pool:
        assert all("BULK" in r for r in pool.map(lambda i: run(i, "editar"), range(1, 8)))
        results = list(pool.map(lambda i: run(i, "pronto"), range(8)))
    assert sum("COORDENADOR" in r for r in results) == 1
    run("c", "live")
    run("other", "editar", False)
    run("other", "sucesso", False)
    run("c", "falha")
    assert run("c", "estado").count(" corrigir ") == 8
    assert "NORMAL" in run(0, "editar")
    assert "COORDENADOR" in run(0, "pronto")
    run(0, "live")
    run(0, "sucesso")
    assert run(0, "estado").count(" testar ") == 8
    run(0, "validado")
    run(0, "sair")
    assert "NORMAL" in run("c", "estado")
    print("Bulk checks passed.")
