"""An observing civil renders the equipped remote player with the bag in its five levels."""
import socket
import tempfile
import time
from economia import bay, state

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
            # The existing screenshot helper renders the process named thief.
            # Here it is the civil observer. Only the customer has a balance.
            (bay.folder/"customer.cmd.base").write_text("80000,0,0,0")
            bay.start("thief","/Game/Shadyport/Maps/Baia?listen?Profile=2",
                      f"-port={bay.args.port}","-MULTIHOME=127.0.0.1",*opts)
            state("ready=1",seconds=200)
            bay.start("customer",bay.endpoint+"?Profile=0",*opts)
            state("ready=1 .*credits=80000","customer",200)
            bay.send("thief","place market")
            bay.send("thief","place observer")
            bay.use("customer")
            state("shop=1","customer")
            for i, name in enumerate(["Common","Uncommon","Rare","Epic","Legendary"],1):
                if i>1:
                    bay.send("customer",f"tap right{i}")
                bay.send("customer",f"tap enter{i}")
                state(f"pack={i} ","customer")
                state(f"seen={i} ")
                time.sleep(.5)
                bay.frame(name)
            state("credits=9800 pack=5 vest=0 used=0 cap=5","customer")
            bay.send("customer","tap tab1")
            bay.send("customer","tap enter6")
            state("applying=6","customer")
            state("credits=5800 pack=5 vest=6 used=0 cap=6","customer")
            bay.send("customer","tap tab2")
            bay.send("customer","tap left")
            bay.send("customer","tap enter7")
            state("credits=5050 pack=5 vest=6 used=1 cap=6","customer")
            print("PASS / five purchased levels visible to an observer, Lota and Legendary capacity")
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
