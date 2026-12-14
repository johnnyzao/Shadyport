"""Pátio da Foz integration test using the real menu and viewport."""
import tempfile
import baia_aberta as b
from loja_doca09 import key, state, send

def run():
    b.start("thief", "/Game/Fuga/Maps/Menu", "-multiprocess", "-FugaBlockTest", "-DockShopTest", render=True)
    b.wait("thief", "FUGA_PATIO bots=3 cars=0", 120)
    state("view=0 .*slots=0 .*pos=-5120,0", 30)
    b.frame("entrada")
    key("F3")
    state("view=1 ")
    b.frame("equipamento")
    send("shop click 2")
    state(r"view=1 .*slots=1 order=\[2\] selected=2")
    send("shop click 1")
    state(r"view=1 .*slots=2 order=\[21\] selected=1")
    key("Escape")
    send("tap bag")
    state("view=0 .*cursor=1")
    b.frame("mochila")
    key("Escape")
    state("view=0 .*cursor=0")
    for model, bay in enumerate([3, 2, 4, 1, 5]):
        key("F2")
        state("view=3 ")
        if not model:
            b.frame("carros")
        for _ in range(model):
            key("Right")
            send("shop key LeftShift")
        key("Enter")
        b.wait("thief", f"FUGA_PATIO car={model} bay={bay}", 10)
        state("view=0 ")
    b.frame("entrega")
    key("F2")
    key("Enter")
    b.wait("thief", "FUGA_BLOCK Lugares ocupados")
    key("F6")
    key("F2")
    key("Enter")
    state("view=0 ")
    send("walk on")
    state(r"pos=-2[56]\d\d,", 18)
    send("walk off")
    send("car on")
    send("car off")
    from simulacao import check
    check("ride=1", 6)
    b.frame("volante")
    key("F5")
    state("view=0 .*slots=0")
    send("block flight")
    b.wait("thief", "FUGA_BLOCK Voo .*Orienta")
    send("walk on")
    state(r"pos=-?[0-9]{1,3},0|pos=[1-9][0-9]{3},0", 4)
    send("walk off")
    send("block flight")
    key("F7")
    state("pos=6550,0")
    b.frame("bots")
    send("patio reset-bot")
    check(r"falls=1 .*7900,0,94:1", 5)
    check(r"falls=1 .*7900,0,94:0", 12)
    send("tap home")
    b.wait("thief","FUGA_BLOCK menu_return=1")
    print("PASS Patio da Foz")

if __name__=="__main__":
    with tempfile.TemporaryDirectory(prefix="patio-",dir=b.OUTPUT) as tmp:
        b.folder=b.Path(tmp)
        if b.args.capture:
            b.args.capture.mkdir(parents=True,exist_ok=True)
        try:
            run()
        except BaseException:
            print([s for s in b.tail("thief") if "FUGA_" in s or "Error:" in s][-7:])
            raise
        finally:
            for proc in b.sessions.values():
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(40)

