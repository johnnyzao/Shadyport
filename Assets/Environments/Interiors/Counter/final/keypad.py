# Register keypad, seen flat: 300 x 176 for 42 x 24.7 cm. Blank keys, no text.
h, w = size('keypad'); t = paint(h, w, 1.1); sx, sy = w/42, h/19.6        # pixels per cm
yy, xx = grid(h, w); yy, xx = yy/sy, xx/sx
def cm(x0, y0, x1, y1, r):
    qx, qy = np.abs(xx - (x0 + x1)/2) - (x1 - x0)/2 + r, np.abs(yy - (y0 + y1)/2) - (y1 - y0)/2 + r
    return (np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r)*8
for i in range(11):
    for j in range(5):
        x0, y0 = 1.95 + i*3.48, 1.1 + j*3.52; d = cm(x0, y0, x0 + 3.05, y0 + 3.05, .35); k = ss(.7, -.8, d); top = ss(-1, -4.5, d)
        c = np.array([.33, .33, .325], 'f4')*(1 + .05*rng.standard_normal())
        if (i, j) == (10, 0): c = np.array([.055, .24, .055], 'f4')
        if (i, j) == (10, 4): c = np.array([.47, .035, .022], 'f4')
        t[0] *= (1 - .6*np.exp(-(np.maximum(d, 0)/1.6)**2))[..., None]
        t[0][:] = t[0]*(1 - k[..., None]) + k[..., None]*c*(.60 + .40*top)[..., None]
        t[1] += 4*k + 5*top; t[2][:] = t[2]*(1 - k) + k*(.33 if rng.random() < .25 else .46)
put('keypad', *t)
