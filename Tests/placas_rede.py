"""Exercise vest and plate purchases and consumption on a remote Baía client."""
import socket
import tempfile
from itertools import count

from economia import bay, place, state, tap


sequence = count()


def press(key):
    # The probe ignores a repeated command file. Each press needs a distinct suffix.
    tap(f"{key} {next(sequence)}")


def exercise():
    # Old format, Mareta and credits only. All other items come from the shop.
    (bay.folder / "thief.cmd.base").write_text("100000,0,0,0,16,4,0,0,0")
    opts = ["-TradeTest", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker"]
    bay.start("police", "/Game/Fuga/Maps/Baia?listen?Profile=1", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", *opts)
    state("ready=1", "police", 240)
    bay.start("thief", bay.endpoint + "?Profile=0", *opts)
    state("ready=1 (?=.*armor=0 )(?=.*used=0 ).*pack=4 vest=0 ", seconds=240)
    for vest, amounts in [(6, [25, 50, 75, 100]), (8, [33, 67, 100]), (9, [50, 100]), (10, [100])]:
        place(f"market{vest}")
        bay.wait("thief", "x=-9095")
        bay.use("thief")
        state("shop=1")
        press("right")
        for _ in range(vest - 6):
            press("down")
        press("enter")
        state(f"vest={vest} (?=.*armor=0 ).*applying=0")
        press("right")
        press("right")
        press("up")
        purchased = len(amounts) + int(vest == 10)
        for n in range(1, purchased + 1):
            press("enter")
            state(f"used={n} ")
        press("close")
        state("shop=0")
        bay.frame(f"colete-{vest}-vazio")
        for n, expected in enumerate(amounts):
            press("bag")
            state("bag=1")
            if vest == 6 and n == 0:
                bay.frame("placa-inventario")
            press("enter")
            if n == 0 and vest == 10:
                bay.frame("placa-a-crescer")
            state(f"vest={vest} (?=.*armor={expected} plates={n+1}/{len(amounts)}).*used={purchased-n-1} .*applying=0")
            press("close")
            state("bag=0")
            if n == 0:
                bay.frame(f"colete-{vest}-uma")
        if vest == 10:
            press("bag")
            state("bag=1")
            press("enter")
            bay.wait("thief", "FUGA_CITY notice=Proteção completa")
            state("vest=10 (?=.*armor=100 ).*used=1 .*applying=0")
            press("close")
            state("bag=0")
            if bay.args.capture:
                # Trigger a loss before the normal 600 ms probe delay elapses.
                hit = bay.folder / "police.cmd.tmp"
                hit.write_text("place platehit")
                hit.replace(bay.folder / "police.cmd")
                bay.time.sleep(.22)
                bay.frame("placa-fratura")
                state("armor=80 plates=0/1")
                bay.frame("placa-apos-dano")
        print(f"PASS / vest={vest}, {len(amounts)} plates, 100 protection", flush=True)
        place(f"fall{vest}")
        state("out=1")
        state("ready=1 (?=.*armor=0 ).*out=0 ")


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    with tempfile.TemporaryDirectory(prefix="placas-rede-", dir=bay.OUTPUT) as tmp:
        bay.folder = bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True, exist_ok=True)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                print(role, *[s for s in bay.tail(role) if "FUGA_CITY" in s or "Error:" in s][-8:], sep="\n")
            raise
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
