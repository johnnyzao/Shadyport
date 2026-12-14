"""Run with python -B Tests/plate_interrupt.py --consumables --editor <UnrealEditor-Cmd.exe>."""
import time
import field_inventory as field

def exercise(probe):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    probe.run("road")
    probe.run("health 100")
    probe.run("supply 19")
    state = probe.tap("B")
    item = state["supply"]
    assert item and state["stock"] == 1
    assert probe.click("pack", state["cell"])["selected"] == item
    probe.tap("Three")
    probe.tap("Escape")
    assert probe.tap("Three")["gesture"] == 19
    active = probe.until(lambda s: s["meshes"] == 2, "plate in hands")
    hit = probe.run("health 55")
    stopped = probe.until(lambda s: not any(s[k] for k in ("applying", "gesture", "meshes")), "interruption")
    assert min(hit["hp"], stopped["hp"]) < active["hp"], stopped
    time.sleep(2.2)
    for check in (stopped, probe.run("state")):
        assert check["armor"] == active["armor"], check
        assert check["stock"] == 1 and check["hot3"] == item, check
    print("PASS HP loss, same plate after deadline", flush=True)
    assert probe.tap("Three")["gesture"] == 19
    done = probe.until(lambda s: not s["applying"] and not s["meshes"], "retry", 5)
    assert done["armor"] == 25 and not done["stock"] and not done["supply"], done
    print("PASS retry, 25 armor and empty stock", flush=True)

if __name__ == "__main__":
    field.exercise_consumables = exercise
    field.main()

