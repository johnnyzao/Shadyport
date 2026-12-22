"""Original Auroch, UE centimetres from the ground, forward +X, driver -Y."""
from pathlib import Path
ROOT=Path('Assets/Vehicles/Auroch')
CACHE=Path('output/auroch-fase2')
LENGTH, WIDTH, HEIGHT=511.2,201.6,163.8
AXLES=(146.1,-154.2)
TRACK=(169.5,171.)
RADIUS=40.
STEERING=(29.,-37.,106.)
PIVOTS={'Body':(0,0,0)}
for axle,x in enumerate(AXLES):
    for side in (-1,1):
        PIVOTS['Roda_'+('D','T')[axle]+('E' if side<0 else 'D')]=(x,side*TRACK[axle]/2,RADIUS)
PIVOTS.update({'Hood':(110,0,112),'Front-1':(88,-90,84),'Front1':(88,90,84),
               'Rear-1':(-23,-93,86),'Rear1':(-23,93,86),'Boot':(-155,0,152)})
BAY={'Body':(0,0,0)}
for side in (-1,1):
    for key,x,z in [('base',140,78),('rod',140,116.5)]:
        BAY[key+str(side)]=(x,side*45,z)

