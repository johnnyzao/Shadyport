"""Marina study surfaces. Local metres, no images or imported data."""
from collections import defaultdict
from functools import lru_cache


@lru_cache(maxsize=1)
def relief():
    surfaces = defaultdict(list)

    def strip(profiles, colors):
        # Profiles from west to east, each read from north to south.
        # In the Unreal convention the triangles are clockwise seen from above.
        for left, right in zip(profiles, profiles[1:]):
            for i, color in enumerate(colors):
                a, b = left[i:i+2]
                c, d = right[i:i+2]
                surfaces[color].extend(((a, b, d), (a, d, c)))
        for edge in (profiles[0], list(reversed(profiles[-1]))):
            for a, b in zip(edge, edge[1:]):
                c, d = (*a[:2], -7), (*b[:2], -7)
                surfaces["sand"].extend(((a,c,d), (a,d,b)))

    # X, foot on the channel side, crest, elevation, cliff line and elevation of the edge.
    # The coast recedes at the beach and advances again to the lighthouse.
    coast = [
        (-300,337,401,13,474,10), (-280,334,399,18,503,15),
        (-242,334,398,21,524,17), (-211,333,409,26,513,16),
        (-183,331,420,30,531,20), (-149,330,426,35,521,22),
        (-120,330,438,37,506,17), (-92,330,445,38,507,18),
        (-62,330,451,39,524,23), (-23,330,459,37,544,21),
        (18,330,456,35,536,17), (56,330,449,34,545,16),
        (83,330,445,33,521,20), (123,330,436,30,524,22),
        (154,330,426,31,499,20), (177,330,417,30,487,15),
        (198,327,414,26,498,17), (232,319,407,23,514,16),
        (246,291,404,21,489,15), (279,296,399,17,460,12),
        (301,309,401,16,452,11), (322,318,410,12,435,8),
        (340,323,405,7,419,5)]
    bank = []
    for i, (x,foot,crest,h,edge,e) in enumerate(coast):
        bank.append([(x,foot,3.8 if x<246 else 3.92),
                     (x,foot+(crest-foot)*.33,4+(h-4)*(.53 if i%3 else .42)),
                     (x,crest-13,h-.9),(x,crest+8,h),
                     (x,edge-3,e),(x,edge+1,e-3.1),(x,edge+10+i%4,-5)])
    strip(bank, ("leaf","leaf","leaf","leaf","sand","terracotta"))

    # Winding streets between the fishing harbour and the top of the slope. The channel
    # seawall is an independent line, to leave the exit open as far as the breakwaters.
    hillside = []
    for x,end,heights in [
        (210,194,(3.8,3.8,3.8,3.8,3.8,3.8)), (246,200,(6,6,5,4,4,4)),
        (259,258,(10,10,8,7,4,4)), (273,259,(18,17,15,12,7,4)),
        (290,263,(26,27,24,22,18,9)), (318,275,(36,42,37,30,24,13)),
        (339,283,(39,45,43,33,26,14)), (362,283,(41,48,46,38,30,15)),
        (383,278,(45,55,54,46,34,18)), (410,274,(42,55,53,45,32,19)),
        (434,270,(38,48,44,39,29,18)), (466,265,(34,38,36,32,25,17)),
        (497,252,(29,34,31,28,25,15)), (520,237,(23,25,24,21,17,12)),
        (544,208,(13,17,15,14,9,7)), (552,169,(5,6,4,4,4,4))]:
        rows=[(x,-7,-5),(x,0,heights[0]),(x,53,heights[1]),(x,94,heights[2]),
              (x,129,heights[3]),(x,(129+end)*.5,heights[4]),
              (x,end-5,heights[5]),(x,end,heights[5]-.8),(x,end+6,-5)]
        hillside.append(rows)
    strip(hillside, ("sand","leaf","leaf","leaf","leaf","leaf","leaf","sand"))
    return surfaces


def elevation(x, y, default=3.96):
    """Elevation in the slope triangulation to place streets and buildings."""
    for a,b,c in relief()["leaf"]:
        if x<a[0] or x>c[0]:
            continue
        ux,uy = b[0]-a[0], b[1]-a[1]
        vx,vy = c[0]-a[0], c[1]-a[1]
        det = ux*vy-uy*vx
        s = ((x-a[0])*vy-(y-a[1])*vx)/det
        t = ((y-a[1])*ux-(x-a[0])*uy)/det
        if min(s,t,1-s-t)>=-1e-6:
            return a[2]+s*(b[2]-a[2])+t*(c[2]-a[2])
    return default

