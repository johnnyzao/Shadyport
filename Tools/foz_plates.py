"""Relevo geométrico das placas de direção da Ilha do Meio."""

from math import atan2, degrees, hypot


GLYPHS = {
    "A": [[(0, 0), (.5, 1), (1, 0)], [(.19, .38), (.81, .38)]],
    "I": [[(.5, 0), (.5, 1)]],
    "M": [[(0, 0), (0, 1), (.5, .47), (1, 1), (1, 0)]],
    "N": [[(0, 0), (0, 1), (1, 0), (1, 1)]],
    "O": [[(.17, 0), (.83, 0), (1, .17), (1, .83), (.83, 1), (.17, 1),
           (0, .83), (0, .17), (.17, 0)]],
    "P": [[(0, 0), (0, 1), (.79, 1), (1, .85), (1, .63), (.79, .49), (0, .49)]],
    "R": [[(0, 0), (0, 1), (.79, 1), (1, .85), (1, .63), (.79, .49), (0, .49)],
          [(.42, .49), (1, 0)]],
    "T": [[(0, 1), (1, 1)], [(.5, 0), (.5, 1)]],
}


def plates(add, axis):
    """Colocar uma placa de frente para quem se aproxima em cada sentido."""
    for label, t, direction in (("MARINA", .46, 1), ("PORTO", .54, -1)):
        x, y, _ = axis(t)
        a = axis(t - .001)
        b = axis(t + .001)
        dx, dy = b[0] - a[0], b[1] - a[1]
        run = hypot(dx, dy)
        forward_x, forward_y = direction*dx/run, direction*dy/run
        right_x, right_y = -forward_y, forward_x
        yaw = degrees(atan2(right_y, right_x))
        x += 9.2 * right_x
        y += 9.2 * right_y

        # O +Y local da placa aponta para quem vem a conduzir. O +X é a sua direita.
        def place(name, right, front, z, width, depth, height, color, pitch=0):
            add(f"{label} · {name}", x + right*right_x - front*forward_x,
                y + right*right_y - front*forward_y, z,
                width, depth, height, color, yaw=yaw, pitch=pitch)

        for side in (-1, 1):
            place("sapata", side*1.03, 0, 5.94, .36, .34, .15, "sand")
            place("poste", side*1.03, 0, 6.09, .12, .12, 2.8, "garage")
        place("placa", 0, 0, 7.72, 3.78, .18, 1.3, "petrol")
        place("face", 0, .09, 7.77, 3.68, .055, 1.2, "azul")

        def stroke(name, a, b):
            width, rise = b[0] - a[0], b[1] - a[1]
            weight = .077
            place(name, (a[0]+b[0])/2, .135, (a[1]+b[1])/2-weight/2,
                  hypot(width, rise)+.052, .042, weight, "ivory",
                  degrees(atan2(rise, width)))

        advance = .365
        start = -(len(label)*advance + .66)/2
        for i, letter in enumerate(label):
            for path in GLYPHS[letter]:
                points = [(start+i*advance+.27*u, 8.08+.57*v) for u, v in path]
                for a, b in zip(points, points[1:]):
                    stroke(f"letra {letter}", a, b)

        arrow_x = start + len(label)*advance + .4
        tip = (arrow_x, 8.69)
        stroke("seta", (arrow_x, 8.06), tip)
        stroke("seta", (arrow_x-.22, 8.46), tip)
        stroke("seta", tip, (arrow_x+.22, 8.46))
