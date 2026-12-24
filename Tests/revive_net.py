"""Two TestZone peers revive each other without syringes. Run via Tools/RunTest.py -n 2."""
import time
import chat

HOST, REMOTE = "Ines", "Vasco"


def observe(tag, host, remote, linked=0, stock=(0, 0), injecting=(0, 0)):
    deadline = time.monotonic() + 16
    for name, own, other in ((HOST, host, remote), (REMOTE, remote, host)):
        for attempt in range(80):
            key = f"{tag}-{attempt}"
            chat.write_command(name, "revivenet " + key)
            token = f"REVIVE_NET {key} "
            chat.wait_for(name, token, 8)
            log = chat.run / (name + ".log")
            if name == HOST:
                chat.wait_for(name, f"REVIVE_STOCK {key} ", 3)
            data = log.read_text(encoding="utf-8", errors="replace")
            line = data.split(token)[1].splitlines()[0]
            local, peer = injecting if name == HOST else injecting[::-1]
            if line.startswith(f"squad=1 self={own} peer={other} linked={linked} injecting={local},{peer} "):
                if name == HOST and f"REVIVE_STOCK {key} host={stock[0]} remote={stock[1]}" not in data:
                    raise RuntimeError("Unexpected syringe inventory: " + key)
                print(name, tag, line, flush=True)
                break
            if time.monotonic() > deadline:
                raise RuntimeError((name, tag, line))
        else:
            raise RuntimeError((name, tag, line))


def run(single_syringe=False):
    chat.start(HOST, host=True)
    chat.start(REMOTE)
    chat.wait_for(HOST, "humans=2")
    chat.wait_for(REMOTE, "humans=2")
    for name in (HOST, REMOTE):
        data = (chat.run / (name + ".log")).read_text(errors="replace")
        command = next(line for line in data.splitlines() if "LogInit: Command Line:" in line)
        if ("?Alpha" in command) != chat.args.alpha_room:
            raise RuntimeError("Unexpected room mode: " + command)
    chat.command(HOST, "revivenet setup")
    full, down, revived = "100,0,0", "0,1,0", "50,0,0"
    observe("ready", full, full)
    if single_syringe:
        for role, carrier, stock, standing in (
            ("remote", REMOTE, (0, 1), (down, revived)),
            ("host", HOST, (1, 0), (revived, down)),
        ):
            chat.command(HOST, "revivenet pair-" + role)
            observe(role + "-both-down", down, down, stock=stock)
            chat.command(carrier, "revivenet press")
            observe(role + "-inject", down, down, stock=stock, injecting=stock)
            observe(role + "-self-up", *standing)
            chat.command(carrier, "revivenet release")
            chat.command(carrier, "revivenet press")
            observe(role + "-help", *standing, linked=1)
            observe(role + "-both-up", revived, revived)
            chat.command(carrier, "revivenet release")
        print("PASS each carrier used the only syringe and then revived the other player")
        return
    for target, helper, states, final in (
        ("host", REMOTE, (down, full), (revived, full)),
        ("remote", HOST, (revived, down), (revived, revived)),
    ):
        chat.command(HOST, "revivenet " + target)
        observe(target + "-down", *states)
        chat.command(helper, "revivenet press")
        observe(target + "-help", *states, linked=1)
        if args.hit_helper and target == "remote":
            for hp in (40, 30):
                chat.command(HOST, "revivenet hit-helper")
                chat.wait_for(HOST, f"REVIVE_HIT steady hp={hp}", 3)
                observe(f"hit-{hp}", f"{hp},0,0", down, linked=1)
            final = ("30,0,0", revived)
        observe(target + "-up", *final)
        chat.command(helper, "revivenet release")
    print("PASS both revives completed without syringes")


if __name__ == "__main__":
    chat.parser.add_argument("--single-syringe", action="store_true")
    chat.parser.add_argument("--hit-helper", action="store_true", help="Simulate two nonlethal hits during the second revive")
    chat.parser.add_argument("--training", action="store_true", help="Use the non-Alpha TestZone")
    args = chat.parser.parse_args()
    if args.hit_helper and args.single_syringe:
        chat.parser.error("--hit-helper requires the no-syringe scenario")
    if args.training and args.orbits:
        chat.parser.error("--orbits requires Alpha")
    args.alpha_room = args.orbits or (args.single_syringe and not args.training)
    chat.configure(args, "revive-net-")
    try:
        run(args.single_syringe)
    finally:
        chat.stop()
