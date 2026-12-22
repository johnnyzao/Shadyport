"""Solo with a corrupt profile, physical drops, limited cargo and a dock sale."""
import tempfile
from economy import bay, state, tap

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="solo-economia-",dir=bay.OUTPUT) as tmp:
        bay.folder=bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True,exist_ok=True)
        try:
            options = ("-TradeTest", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker")
            url = "/Game/Shadyport/Maps/PortoGaia"
            bay.profile.path(bay.folder, "thief").write_bytes(b"corrupt\x00truncated")
            bay.start("thief", url, *options)
            state("ready=1 shop=0 .*credits=10000 pack=0 vest=0 used=0 cap=30 goods=0 boxes=0", seconds=200)
            bay.journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4")
            bay.mask()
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
            state("credits=10000 .*used=1 cap=30 goods=450 boxes=0")
            bay.send("thief", "place deck")
            bay.wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=10450 value=450 pack=0")
            bay.returned("thief")
            saved = bay.profile.read(bay.folder, "thief")
            assert saved.credits == 10450 and not saved.in_bay and not saved.pack, saved
            bay.restart("thief", url, *options)
            state("ready=1 .*credits=10450 pack=0 vest=0 used=0 cap=30 goods=0", seconds=200)
            bay.wait("thief", "job=2 .*wanted=0")
            print("PASS / corrupt profile, drop and recovery, capacity refusal, sale and persistent balance")
            bay.retire("thief")
            bay.profile.seed(bay.folder, "thief", credits=saved.credits, bag=1, plates=3, pills=2)
            bay.start("thief", url, *options)
            state("ready=1 .*credits=10450 pack=1 ", seconds=200)
            bay.journey("thief", "plates=3 kept=2")
            active = bay.profile.read(bay.folder, "thief")
            assert active.in_bay and active.pack and active.pouch, active
            # Terminate only this test process while its visit is still active.
            bay.restart("thief", url, *options)
            bay.wait("thief", "SHADYPORT_PROFILE fresh=0 quit=1 credits=10450", 200)
            state("ready=1 .*credits=10450 pack=0 vest=0 used=0", seconds=120)
            bay.journey("thief", "plates=0 kept=2")
            after = bay.profile.read(bay.folder, "thief")
            # AssignVisitIds allocates new server IDs for every visit.
            assert [i[1:] for i in after.pouch] == [i[1:] for i in active.pouch], after
            assert not after.pack and after.credits == saved.credits, after
            print("PASS / forced exit during a live visit, loss and protected items after restart")
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
