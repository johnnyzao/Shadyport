"""Pictures of the pickup with the shared view.py: longer cameras, and the tailgate that drops like in the game.
blender -b --factory-startup -P look.py -- carfleet ironhorn r <0 closed | 1 front, rear, above, below | 2 open | 3 bed>"""
import re
import sys

st = sys.argv[-1]
s = open("view.py", encoding="utf-8").read()
s = s.replace('R={"Front-1"', 'OPEN=("Boot",)\nR={"Front-1"').replace('"Boot":(1,-70)', '"Boot":(1,89.4)').replace("(2,-62)", "(2,-60)").replace("(2,62)", "(2,60)")
s = s.replace('if st=="2" and n in R:', 'if (st=="2" or st=="3" and n in OPEN) and n in R:')
shots = {
    "0": "[((7.6,-7.2,1.9),(.0,0,.85)),((-7.8,-6.6,2.3),(-.1,0,.85)),((0,-11.6,.9),(0,0,.95))]",
    "1": "[((11.5,0,.95),(0,0,.95)),((-11.5,0,1.1),(0,0,.95)),((6.2,-3.4,6.4),(0,0,.8)),((-5.5,-6.5,-3.6),(0,0,.5))]",
    "2": "[((7.4,-7.4,3.2),(0,0,.9)),((-7.4,-6.8,3.4),(-.3,0,.9)),((4.6,-4.0,2.6),(2.1,0,1.1))]",
    "3": "[((-6.4,-2.6,3.6),(-2.0,0,1.1)),((-6.0,0,1.9),(-1.6,0,1.2)),((-3.4,-4.2,2.6),(-1.8,0,1.2)),((-1.9,-.3,6.5),(-1.85,0,.9))]"}
s = re.sub(r'W=\{"0".*?\}\[st\]', "W=" + shots[st].replace("\\", ""), s, flags=re.S)
s = s.replace("(-30,-30,0),(30,-30,0),(30,30,0),(-30,30,0)", "(-30,-30,-9),(30,-30,-9),(30,30,-9),(-30,30,-9)") if st == "1" else s
s = s.replace('"Bay27384C"', '"Bay20262D"')
exec(compile(s, "view.py", "exec"))
