"""Geometry near the second bridge in metres. Adapted from Google Maps views."""
from foz_arribas import elevation
from math import atan2, cos, degrees, hypot, radians, sin


def marina(add):
    """Build the coastal terrain, harbour basins and districts."""
    def slab(label, x, y, w, d, top, color, bottom=-5, yaw=0):
        add(label, x, y, bottom, w, d, top - bottom, color, yaw=yaw)

    def spans(label, nodes, width, thickness, color, overlap=1):
        for (x1, y1, z1), (x2, y2, z2) in zip(nodes, nodes[1:]):
            dx, dy = x2 - x1, y2 - y1
            run = hypot(dx, dy)
            slope = atan2(z2 - z1, run)
            add(label, (x1 + x2) / 2, (y1 + y2) / 2,
                (z1 + z2) / 2 - thickness * (.5 + .5 * cos(slope)),
                hypot(run, z2 - z1) + overlap, width, thickness, color,
                yaw=degrees(atan2(dy, dx)), pitch=degrees(slope))

    def disc(label, x, y, base, w, d, height, color, yaw=0):
        add(label, x, y, base, w, d, height, color, yaw=yaw, shape="Cylinder")

    def blocks(label, pieces, colors, top=3.96):
        for i, (x, y, w, d, h, yaw) in enumerate(pieces):
            add(label, x, y, top, w, d, h, colors[i % len(colors)], yaw=yaw)
            add("Cobertura", x, y, top + h, w + .45, d + .45, .55,
                "ivory" if label == "Fachada da Marina" else "tile", yaw=yaw)

    # Main basin, a land shelf and a second basin shifted towards the outlet.
    slab("Terreno norte", -53, 62.5, 494, 125, 3.96, "biscuit")
    slab("Margem poente", -242.5, 205, 115, 160, 3.96, "leaf")
    slab("Plataforma em degrau", 128, 172, 76, 96, 3.96, "biscuit")
    slab("Terreno do porto nascente", 207, 100, 82, 200, 3.96, "leaf")
    slab("Marginal da bacia", -47.5, 121, 275, 8, 4.01, "pearl", bottom=3.8)
    slab("Cais poente", -190, 202.5, 10, 155, 4.01, "pearl", bottom=3.8)
    slab("Cais em degrau", 95, 173, 10, 86, 4.01, "pearl", bottom=3.8)
    slab("Cais em degrau", 129, 216, 76, 8, 4.01, "pearl", bottom=3.8)
    slab("Cais nascente", 204, 196, 74, 8, 4.01, "pearl", bottom=3.8)
    slab("Rampa de serviço", 263, 232, 34, 52, 4.01, "biscuit")
    slab("Lota", 128, 170, 53, 43, 4.02, "pearl", bottom=3.8)
    add("Armazém da Lota", 123, 168, 4.02, 33, 24, 6, "ivory")

    # Bridge arrival, boulevard and landscaped residential court read as distinct spaces.
    slab("Chegada da ponte", 0, 25, 14, 50, 4, "shale", bottom=3.85)
    spans("Rua da rotunda", [(0, 49, 4), (0, 86, 4)], 14, .3, "shale")
    disc("Rotunda norte", 0, 87, 3.8, 30, 30, .23, "shale")
    disc("Ilhéu central", 0, 87, 4.02, 12, 12, .45, "leaf")
    spans("Alameda", [(-225, 85, 4), (-78, 89, 4), (-14, 87, 4)], 11, .26, "shale")
    spans("Alameda", [(14, 87, 4), (155, 86, 4), (211, 110, 4), (248, 145, 4)],
          11, .26, "shale", 4)
    spans("Rua poente", [(-230, 86, 4), (-232, 205, 4), (-242, 302, 4)],
          10, .26, "shale", 4)
    slab("Jardins", -90, 43, 143, 74, 4.03, "leaf", bottom=3.8)
    disc("Piscina", -92, 48, 4.03, 20, 32, .19, "wave", yaw=-5)
    disc("Piscina pequena", -90, 70, 4.03, 8, 9, .18, "wave")
    for angle in range(195, 354, 18):
        theta = radians(angle)
        x, y = -92 + 55 * cos(theta), 47 + 35 * sin(theta)
        add("Apartamentos em semicírculo", x, y, 4.03, 15, 11,
            11 + (angle % 4) * .8, "ivory", yaw=angle + 90)
    blocks("Residências do jardim",
           [(-129, 63, 24, 13, 9, -5), (-51, 61, 22, 16, 11, 0),
            (30, 34, 18, 30, 12, 0), (57, 34, 18, 30, 9, 0),
            (101, 48, 31, 14, 11, 4), (135, 47, 21, 17, 8, 4)], ("ivory", "pink"))
    blocks("Fachada da Marina",
           [(-171, 106, 23, 18, 12, 1), (-143, 105, 23, 21, 15, -3),
            (-115, 105, 24, 20, 12, 0), (-86, 105, 25, 21, 16, 1),
            (-56, 106, 24, 19, 13, -2), (-25, 108, 25, 17, 11, 3),
            (7, 107, 24, 18, 14, 0), (39, 105, 24, 20, 16, -2),
            (68, 105, 23, 19, 12, 2)],
           ("sky", "salmon", "mint", "hill", "oat", "pink", "blue"))

    # Six long pontoons and lines of boats leave a continuous eastbound channel.
    for index, x in enumerate((-163, -119, -75, -31, 13, 57)):
        tip = (253, 256, 251, 254, 250, 246)[index]
        spans("Passadiço", [(x, 124, 4.01), (x, 141, -.45)], 3.1, .34, "shale")
        spans("Pontão", [(x, 140, -.45), (x, tip, -.45)], 3.4, .57, "sand")
        for y in range(150, tip - 1, 10):
            spans("Dedo do pontão", [(x, y, -.45), (x + 11, y, -.45)], 1.15, .55, "biscuit")
            if (index + y // 10) % 8 != 0:
                disc("Casco", x + 7, y + 3, -1.95, 9.5 + (y // 10) % 2, 2.85, 1.12, "cloud")
                add("Cabina", x + 6, y + 3, -.83, 3.5, 1.75, .85, "sky")
            if (index + y // 10) % 6 != 0:
                disc("Casco", x - 7, y - 2, -1.95, 9.2, 2.65, 1.12, "ivory")
                if y % 20 == 0:
                    disc("Mastro", x - 8, y - 2, -.82, .15, .15, 6.3, "ivory")
    spans("Pontão da Lota", [(169, 220, -.45), (243, 220, -.45)], 3.5, .55, "sand")
    spans("Passadiço da Lota", [(235, 199, 4), (235, 220, -.45)], 3, .36, "shale")
    for x in range(177, 235, 11):
        disc("Casco", x, 227, -1.95, 2.8, 10, 1.12, "cloud")
        add("Cabina", x, 228, -.83, 1.7, 3.1, .95, "mint")

    # Lower quay and the peninsula form the southern bank of the lateral canal.
    slab("Fundação da península", -27.5, 331.5, 545, 93, 3.96, "leaf")
    slab("Cais sul", -24, 289.5, 497, 9, 4.02, "pearl", bottom=3.8)
    spans("Muralha sul do canal", [(222, 287, 3.96), (277, 297, 3.96), (340, 324, 3.96)],
          12, 8.96, "biscuit", 4)
    spans("Rua do cais", [(-242, 302, 4.02), (190, 302, 4.02), (250, 303, 4.02)],
          9, .25, "shale", 4)
    blocks("Armazéns da península",
           [(x, 317, 19, 15, 6 + i % 3, (i % 3 - 1) * 3)
            for i, x in enumerate(range(-142, 128, 28))], ("ivory", "sand", "sky"))
    disc("Praia da Baía", 346, 360, -3, 70, 65, 2.4, "oat", yaw=-24)
    disc("Praia das Arribas", -104, 524, -3, 111, 58, 2.8, "oat", yaw=14)
    def road(label, path, width):
        # Sample the ground on the centre and the edges. Small supports meet
        # the uphill side where the road has been cut across a steep slope.
        points = []
        for (x,y),(u,v) in zip(path,path[1:]):
            length = hypot(u-x,v-y)
            n = max(1,round(length/6))
            for j in range(n):
                xx,yy = x+(u-x)*j/n, y+(v-y)*j/n
                h = max(elevation(xx+(v-y)*i/length,yy-(u-x)*i/length)
                        for i in (-width/2,0,width/2))
                points.append((xx,yy,h+.22))
        x,y = path[-1]
        points.append((x,y,elevation(x,y)+.22))
        spans(label,points,width,.64,"shale",1.3)
        spans("Talude da via",[(x,y,h-.58) for x,y,h in points],width-.24,3,"sand",1)

    def houses(x,y,angle,n=2):
        for i in range(n):
            xx, yy=x+15*i*cos(radians(angle)), y+15*i*sin(radians(angle))
            h=max(elevation(xx+u,yy+v) for u in (-6,6) for v in (-5,5))
            slab("Embasamento",xx,yy,12.4,10.4,h,"biscuit",bottom=h-9,yaw=angle)
            variante=(round(x+2*y)+i*3)%7
            blocks("Casas da encosta",[(xx,yy,8.5+variante*.52,8.1+(i%3)*.84,
                   (4.1,6.6,4.4,7.15,5.6,4.25,6.3)[variante],angle)],
                   (("ivory","pearl","sky","ivory","pink","oat","mint")[variante],),top=h)

    road("Caminho da península",
          [(-241,302),(-256,346),(-231,397),(-161,423),(-88,444),(-41,453),
           (31,455),(93,442),(172,421),(236,401),(302,400)],7)
    for x,y,angle in [(-217,451,9),(-149,472,-7),(-38,492,10),(76,469,-8),
                      (159,392,-12),(210,440,-12),(266,423,-5)]:
        houses(x,y,angle)

    road("Via da encosta",[(246,145),(255,190),(274,229),(324,259),(374,272),
                           (427,258),(475,230),(495,201)],9)
    road("Rua curva da colina",[(274,229),(283,188),(303,149),(337,117),
          (373,115),(412,128),(447,159),(466,191),(475,230)],8)
    road("Rua alta",[(337,117),(333,85),(354,58),(384,49),(416,59),
                     (442,83),(445,117),(447,159)],8)
    for x,y,angle,n in [(310,170,-22,4),(351,146,6,4),(382,174,20,4),
                        (464,87,36,3),(471,130,35,3),(366,81,0,4),
                        (386,98,11,3),(412,223,-26,3),(345,218,-26,3),
                        (302,194,14,2),(296,45,11,3),(384,23,0,4),
                        (456,50,-15,4),(317,219,8,2),(479,165,24,2)]:
        houses(x,y,angle,n)

    # A hook to the south in the outer bay's north arm and a beacon on the lower arm.
    spans("Muralha norte do canal", [(253, 257, 3.96), (284, 263, 3.96),
                                    (351, 290, 3.96), (404, 278, 3.96)],
          13, 8.96, "biscuit", 5)
    for name, nodes, width in (
        ("Molhe do Gancho", [(398, 280, 3.3), (462, 273, 3.3), (470, 323, 3.3),
                             (468, 371, 3.3), (457, 388, 3.3), (444, 392, 3.3)], 15),
        ("Molhe do Farol", [(309, 426, 3.3), (347, 457, 3.3), (397, 470, 3.3),
                            (450, 474, 3.3), (478, 469, 3.3), (484, 456, 3.3)], 17),
    ):
        spans(name, nodes, width, 8.3, "shale", 8)
        spans("Passeio do molhe", [(x, y, z + .34) for x, y, z in nodes],
              width * .73, .4, "biscuit", 6)
        for x, y, z in nodes[1:]:
            disc("Curva do molhe", x, y, -5, width, width, z + 8.3 - 3.3, "shale")
            disc("Curva do passeio", x, y, z - .05, width * .74, width * .74, .39, "biscuit")
    disc("Farol sul", 481, 462, 3.64, 5.2, 5.2, 12.6, "ivory")
    disc("Coroamento do farol", 481, 462, 16.24, 6.3, 6.3, 2.4, "salmon")
    disc("Farolim do gancho", 445, 392, 3.64, 3.4, 3.4, 5.1, "mint")
    for x, y, w, d, h in [(-215, 544, 22, 14, 8), (-119, 559, 17, 16, 9),
                           (-105, 553, 13, 10, 6), (28, 559, 16, 12, 14),
                           (142, 543, 16, 24, 11), (251, 529, 14, 15, 9)]:
        disc("Leixão", x, y, -5, w, d, h, "terracotta", yaw=22)

