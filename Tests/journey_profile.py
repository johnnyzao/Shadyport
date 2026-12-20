"""Version-one test profiles. Only write isolated ShadyportBayProbe files."""
from typing import NamedTuple
from shadyport_output import OUTPUT


class Item(NamedTuple):
    id: int
    kind: int
    cell: int
    armor: int = 0
    rarity: int = 1
    count: int = 1
    loaded: int = -1


class Profile(NamedTuple):
    credits: int
    reputation: int
    duty: int
    house: int
    arrival: int
    in_bay: int
    pack: tuple
    equipment: tuple
    pouch: tuple
    stash: tuple
    keys: tuple
    bica: int
    table_cash: int


def path(folder, who):
    file = (folder / f"{who}.cmd.profile").resolve()
    if file.parent != folder.resolve() or not file.is_relative_to(OUTPUT.resolve()) or file.parent == OUTPUT.resolve():
        raise ValueError(f"Outside the isolated test folder: {file}")
    return file


def seed(folder, who, *, credits=10000, bag=0, vest=0, plates=0, pills=0,
         rifle=False, utility=False, in_bay=False, duty=0, house=False, stash=(), bica=False,
         table_cash=0, medkits=0):
    equipment = [Item(1, 86, 3, rarity=4)]
    if bag:
        equipment.append(Item(2, bag, 4, rarity=(0, 1, 1, 2, 3, 5)[bag]))
    if vest:
        equipment.append(Item(3, vest, 2, rarity={7: 1, 8: 2, 9: 3, 10: 5}[vest]))
    if rifle:
        equipment.append(Item(4, 36, 0, rarity=3, loaded=30))  # KA-47
    pack = [Item(5, 19, 0, count=plates)] if plates else []
    if medkits:
        pack.append(Item(8, 17, len(pack), count=medkits))
    if utility:
        pack.append(Item(7, 70, len(pack), rarity=2))
    pouch = [Item(6, 21, 0, count=pills)] if pills else []
    values = [1, credits, 0, duty, int(house), 1, int(in_bay)]
    for items in (pack, equipment, pouch, stash):
        values.append(len(items))
        for item in items:
            values.extend(item)
    values.append(0)
    if bica or table_cash:
        values.append(int(bica))
    if table_cash:
        assert house and 0 < table_cash <= 2_000_000_000
        values.append(table_cash)
    path(folder, who).write_text(",".join(map(str, values)), encoding="ascii")


def read(folder, who):
    fields = iter(map(int, path(folder, who).read_text(encoding="utf-8-sig").split(",")))
    assert next(fields) == 1, "unexpected profile version"
    header = [next(fields) for _ in range(6)]
    containers = []
    for limit in (30, 5, 6, 60):
        size = next(fields)
        assert 0 <= size <= limit, size
        containers.append(tuple(Item(*(next(fields) for _ in range(7))) for _ in range(size)))
    ids = [item.id for items in containers for item in items]
    assert len(set(ids)) == len(ids), f"duplicate identities: {ids}"
    n = next(fields)
    assert 0 <= n <= 6
    keys = tuple(next(fields) for _ in range(n))
    assert all(not key or key in ids for key in keys), keys
    extra = list(fields)
    assert not extra or extra == [1] or (
        len(extra) == 2 and header[3] and extra[0] in (0, 1) and 0 < extra[1] <= 2_000_000_000
    ), extra
    return Profile(*header, *containers, keys, *(extra + [0, 0])[:2])
