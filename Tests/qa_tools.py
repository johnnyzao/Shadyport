"""Regression tests for the agent tools. No game required."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import QA
import Context


class AgentChecks(unittest.TestCase):
    def setUp(self):
        (ROOT / "output").mkdir(exist_ok=True)
        tmp = tempfile.TemporaryDirectory(dir=ROOT / "output", prefix="qa-check-")
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)

    def test_selection(self):
        chosen, unknown = QA.affected(["Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp",
                                       "Source/Shadyport/UI/ShadyportInventory.cpp"])
        self.assertFalse(unknown)
        self.assertTrue({"drift", "fleet", "network", "languages", "settings"} <= set(chosen))
        self.assertNotIn("vehicles", Context.areas("Assets/FilingCabinet/model.fbx"))
        for _, names in Context.AREAS.values():
            self.assertTrue(set(names.split()) <= QA.CHECKS.keys())
        chosen, unknown = QA.affected(["Source/new.cpp"])
        self.assertTrue(unknown)
        self.assertIn("network", chosen)

    def test_outcomes(self):
        solo, pair = QA.CHECKS["testzone"], QA.CHECKS["duel"]
        ok = "host SHADYPORT_TEST PASS"
        self.assertEqual(QA.classify(0, ok, pair), "INCOMPLETE")
        self.assertEqual(QA.classify(0, ok + "\nclient SHADYPORT_TEST PASS", pair), "PASS")
        self.assertEqual(QA.classify(0, ok + "\nSHADYPORT_TEST FAIL", solo), "FAIL")
        self.assertEqual(QA.classify(0, "SHADYPORT_TEST SKIP", solo), "SKIP")
        self.assertEqual(QA.classify(1, "Traceback (most recent call last)", solo), "ERROR")
        self.assertEqual(QA.execute("skin", self.folder)["status"], "INCOMPLETE")
        self.assertEqual(QA.execute("duel", self.folder, offline=True)["status"], "SKIP")

    def test_queue_and_report(self):
        def fake(cmd, **kwargs):
            self.assertEqual(cmd[2:7], ["Tools/RunTest.py", "-n", "2", "--", "Tests/Walkthrough.ps1"])
            kwargs["stdout"].write(b"SHADYPORT_TEST FAIL\n")
            return 1
        with patch.object(subprocess, "call", fake), patch.object(QA, "module_status", return_value="available"):
            row = QA.execute("duel", self.folder)
        QA.save(self.folder, row)
        self.assertEqual(json.loads((self.folder / "result.json").read_text())["status"], "FAIL")
        self.assertIn("FAIL", (self.folder / row["log"]).read_text())

    def test_grip(self):
        # One point on the right hand, a tetrahedron at the origin and identity bone matrices.
        names = ["pelvis", *[f"spine_0{i}" for i in range(1, 6)], "neck_01", "head"]
        names += [bone + "_" + side for side in "lr" for bone in
                  ("thigh", "calf", "foot", "ball", "upperarm", "lowerarm", "hand", "middle_02")]
        topo = "".join(f"{n} 0 0 0 {i}\n" for i, n in enumerate(names))
        topo += f"v {names.index('hand_r')} 0 0 {names.index('hand_r')}\n"
        (self.folder / "skin_topology.txt").write_text(topo)
        prop = self.folder / "prop_SM_Test.txt"
        prop.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nf 0 1 2\nf 0 2 3\nf 0 3 1\nf 1 3 2\n")
        def verify(x, expected, *args):
            data = struct.pack("<16s4f32s10f", b"idle", 1, .5, -10, 1, b"SM_Test",
                               0, 0, 0, 0, 0, 0, 1, 1, 1, 1)
            data += struct.pack("<5f", 1, x, 0, 0, len(names))
            data += struct.pack("<12f", 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0) * len(names)
            (self.folder / "skin.bin").write_bytes(data)
            run = subprocess.run([sys.executable, "-B", ROOT / "Tests/skin.py", self.folder, *args],
                                 capture_output=True)
            self.assertEqual(run.returncode, expected, run.stderr + run.stdout)
            self.assertIn(b"SHADYPORT_TEST", run.stdout)
        verify(1.5, 0)
        verify(2.5, 1)
        verify(20, 1)
        verify(20, 0, "--release", "idle:0:1")
        prop.unlink()
        verify(1.5, 3)


if __name__ == "__main__":
    unittest.main()
