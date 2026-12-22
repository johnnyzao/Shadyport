"""An observing civil renders the equipped remote player with the bag in its five levels."""
import socket
import tempfile
import time
from economy import bay, state

if __name__ == "__main__":
    if not bay.args.capture:
        bay.parser.error("indica --capture")
    bay.args.capture.mkdir(parents=True,exist_ok=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1",bay.args.port))
    with tempfile.TemporaryDirectory(prefix="mochilas-",dir=bay.OUTPUT) as tmp:
        bay.folder=bay.Path(tmp)
        opts=["-TradeTest","-multiprocess","-NoAssetRegistryCacheWrite","-NoSaveConfig","-NoShaderWorker"]
        try:
            bay.start("thief", "/Game/Shadyport/Maps/PortoGaia?listen?Profile=2",
                      f"-port={bay.args.port}", "-MULTIHOME=127.0.0.1", *opts)
            state("ready=1", seconds=200)
            def enter(bag, vest=0, plates=0):
                if "customer" in bay.sessions:
                    bay.retire("customer")
                    bay.wait("thief", "players=1 ", 120)
                bay.profile.seed(bay.folder, "customer", bag=bag, vest=vest, plates=plates)
                bay.start("customer", bay.endpoint, *opts)
                state(f"ready=1 .*credits=10000 pack={bag} vest={vest}", "customer", 240)
                bay.mask("customer")
                bay.send("thief", "place quay")
                bay.send("thief", "place front")

            for i, name in enumerate(["Bica-Uncommon", "Vazante-Uncommon", "Giro-Rare", "Mareta-Epic", "Calafate-Legendary"], 1):
                enter(i)
                state(f"seen={i} ")
                time.sleep(.5)
                bay.frame(name)
            state("pack=5 vest=0 used=0 cap=30", "customer")
            enter(5, 7)
            state("pack=5 vest=7 used=0 cap=30", "customer")
            enter(5, 7, 1)
            state("pack=5 vest=7 .*cap=30", "customer")
            bay.journey("customer", "plates=1 ")
            print("PASS / five backpack levels replicated, Kevlar and Legendary capacity")
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
