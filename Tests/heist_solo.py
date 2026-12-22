"""Run H1 on the listen host alone. This does not validate network replication."""
import tempfile
from pathlib import Path
import open_bay as bay
import heist_network as h

h.bay = bay
who = h.A


def run():
    h.start_checked(who, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(who, "job=0 ", 240)
    first = h.until(who, lambda s: s["ready"] == "1", "ready", 60)
    pid = int(first["pid"])
    (drawers, wardrobe, safe), old = h.roll(first)
    bag = h.totals(h.items(first))
    print("Initial", first, flush=True)

    def place(point, index):
        h.command(who, point, pid)
        h.until(who, lambda s: int(s["near"]) == index, point)

    def opening(stock, timeout=10):
        h.command(who,"use",1)
        try:
            h.until(who, lambda s: s["mode"]=="2" and h.items(s,"ext")==stock, "open", timeout)
        finally:
            h.command(who,"use",0)

    def close():
        h.command(who,"close")
        h.until(who,lambda s:s["mode"]=="0","closed")

    h.command(who,"sensor")
    h.command(who,"door",pid)
    h.command(who,"enter")
    h.until(who,lambda s:77220<=int(s["y"])<=77780,"entry")
    h.command(who,"stop")
    place("left",1)
    h.command(who,"use",1)
    h.command(who,"use",0)
    # One press is enough: letting go does not close it, and the loot appears a piece at a time.
    h.until(who,lambda s:s["mode"]=="2" and s["locks"]=="010","one press")
    h.until(who,lambda s:h.items(s,"ext")==wardrobe,"whole wardrobe",8)
    for row in list(wardrobe)[:2]:
        h.click(who,row,wardrobe,bag)
    close()
    h.check(h.items(h.command(who),"box1")==wardrobe,"remainder")
    print("PASS entry, one press, two clicks and remainder", flush=True)
    place("safe",2)
    h.command(who,"use",1)
    bay.wait(who,"SHADYPORT_CITY notice=Lockpick required",8)
    h.command(who,"use",0)
    place("drawer",0)
    opening(drawers)
    h.click(who,next(row for row in drawers if row[1]==h.PICK),drawers,bag)
    close()
    place("safe",2)
    opening(safe,40)
    bag.subtract({h.PICK:1})
    for row in list(safe):
        h.click(who,row,safe,bag)
    close()
    end=h.command(who)
    h.check(end["alarm"]=="2" and end["locks"]=="111" and not h.items(end,"box2"),end)
    print("PASS safe, pick and silent alarm", flush=True)
    h.command(who,"expire")
    h.until(who,lambda s:float(s["due"]) < -2 and s["locks"]=="111","occupied")
    h.command(who,"away",pid)
    fresh=h.until(who,lambda s:s["locks"]=="000","vacant")
    h.check(old.isdisjoint(h.roll(fresh)[1]),fresh)
    print("PASS refill", flush=True)


if __name__=="__main__":
    bay.folder=Path(tempfile.mkdtemp(prefix="heist-solo-",dir=bay.OUTPUT))
    print(bay.folder,flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
