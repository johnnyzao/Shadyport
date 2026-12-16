"""Solo, no starting money or inventory. All actions except positioning use game input."""
import tempfile
from economia import bay, state, tap

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="solo-economia-",dir=bay.OUTPUT) as tmp:
        bay.folder=bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True,exist_ok=True)
        try:
            bay.start("thief","/Game/Shadyport/Maps/Baia?Profile=0","-TradeTest","-multiprocess",
                      "-NoAssetRegistryCacheWrite","-NoSaveConfig","-NoShaderWorker")
            state("ready=1 .*credits=0 pack=0 vest=0 used=0 cap=2 goods=0 boxes=0",seconds=200)
            bay.send("thief","place market")
            bay.use("thief")
            state("shop=1")
            tap("enter")
            bay.wait("thief","SHADYPORT_CITY notice=Insufficient balance")
            tap("close")
            bay.send("thief","place silk")
            bay.use("thief")
            state("goods=450 boxes=0")
            tap("drop")
            state("goods=0 boxes=1")
            bay.use("thief")
            state("goods=450 boxes=0")
            bay.send("thief","place watch")
            bay.use("thief")
            bay.wait("thief","SHADYPORT_CITY notice=You need two free slots")
            state("credits=0 .*used=1 cap=2 goods=450 boxes=0")
            assert not (bay.folder/"thief.cmd.base").exists()
            bay.send("thief","place deck")
            bay.wait("thief","SHADYPORT_CITY payout=0 saved=1 credits=450 value=450 pack=0")
            if bay.args.capture:
                bay.wait("thief","SHADYPORT_BASE credits=450 hauls=0",120)
            else:
                # The gallery intentionally skips UI and profile display under NullRHI.
                for _ in range(240):
                    if any("Load map complete /Game/Shadyport/Maps/Menu" in s for s in bay.tail("thief")):
                        break
                    bay.time.sleep(.25)
                else:
                    raise TimeoutError("regresso à base")
            assert (bay.folder/"thief.cmd.base").read_text()=="450,0,0,0"
            if bay.args.capture:
                source=bay.folder/"thief.cmd.home.png"
                for _ in range(120):
                    if source.exists():
                        bay.time.sleep(.35)
                        bay.shutil.copyfile(source,bay.args.capture/"Recibo.png")
                        break
                    bay.time.sleep(.25)
                else:
                    raise TimeoutError("Recibo")
            print("PASS / solo, empty account, player-only drop, capacity refusal, sale and return home")
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
