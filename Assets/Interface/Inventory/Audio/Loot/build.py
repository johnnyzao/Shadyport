"""Ronda 2: slots, roleta e jackpot. python build2.py -> preview/som, preview/sons.json, medidas.json
Sinos, toques e madeira são sintetizados; moeda, trinco, ferrolho e feltro são takes ElevenLabs próprios (raw/)."""
import os, glob, json, base64, numpy as np, soundfile as sf
import build as B
from build import T, SR, atk, modes, thump, touch, lay, take, semi, loudness, db, game_mix, HERE, CLICK, BOLT, FELT
from scipy.signal import butter, sosfilt, sosfiltfilt
OUT = HERE + '/preview/som'; os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(21)
C6 = 1046.5
COIN = take('coin1', .002, .30, 9000, 900)
def shift(x, n):   # muda o tom de um take
    r = 2 ** (n / 12); return np.interp(np.arange(0, len(x) - 1, r), np.arange(len(x)), x)

# Peças comuns
def bell(f, h, d, g=1.):      # campainha de aço de slot antiga
    P = [(1, .8, 1), (1.003, .4, 1), (2.01, .55, .7), (2.42, .4, .5), (3.02, .3, .4), (4.51, .18, .22), (5.9, .08, .12)]
    return g * lay(d, (0, 1, modes(f, d, [(r, a, h * k) for r, a, k in P], .7)), (0, .12, touch(2000, 6000, .008, .0015)))
def ring(f, dur, d, hz=17):   # a campainha a tocar sem parar: martelo a bater várias vezes
    n = int(dur * hz); return lay(d, *[(max(0, i / hz + rng.uniform(-.002, .002)), (.55 + .45 * min(1, i / 3)) * (1 - .35 * i / n), bell(f, .16 if i == n - 1 else .06, .7 if i == n - 1 else .22)) for i in range(n)])
def bling(n, h=.09, d=.6, g=1.):   # toque digital: FM com ataque brilhante que fecha logo
    f = semi(C6 / 2, n); t = T(d); m = 2.4 * np.exp(-t / .035)
    y = np.sin(2 * np.pi * f * t + m * np.sin(2 * np.pi * f * 3.0 * t)) + .45 * np.sin(2 * np.pi * 2 * f * t + .8 * m * np.sin(2 * np.pi * f * 5 * t)) * .5 ** (t / (h * .6)) + .25 * np.sin(2 * np.pi * f * 1.004 * t)
    return g * atk(y * .5 ** (t / h), 1.2)
def coin(n=0, g=1., ringing=.05):  # moeda verdadeira mais um corpo afinado
    c = shift(COIN, n + rng.uniform(-.25, .25)); d = .45
    return g * lay(d, (0, .7, c[:int(d * SR)]), (.001, .45, modes(semi(2093, n), d, [(1, 1, ringing), (1.004, .5, ringing), (1.51, .5, ringing * .7), (2.33, .25, ringing * .4)], .6)))
def stop(g=1.):                # um rolo a parar
    return g * lay(.2, (0, .8, CLICK), (.004, .9, BOLT[:int(.09 * SR)] * np.linspace(1, 0, int(.09 * SR)) ** 1.5), (.004, .55, thump(240, 130, .14, .022)))
def clack(n=0, g=1.):          # bola de roleta na madeira
    return g * lay(.09, (0, 1, modes(semi(1150, n), .09, [(1, 1, .008), (1.58, .7, .006), (2.63, .4, .004), (4.1, .2, .002)], .3)), (0, .35, thump(520, 330, .08, .009)), (0, .2, touch(1500, 6000, .006, .001)))
def chip(n=0, g=1.):           # duas fichas de barro
    k = lambda a: lay(.08, (0, a, modes(semi(2350, n), .08, [(1, 1, .007), (1.37, .8, .006), (1.92, .5, .004), (2.8, .3, .003)], .3)), (0, .3 * a, thump(700, 480, .06, .006)))
    return g * lay(.14, (0, 1, k(1)), (.022, .55, k(1)))
def chord(ns, h, d, g=1.): return g * sum(bling(n, h, d) for n in ns) / len(ns) ** .7
def run(ts, f): return [(t, .4 + .6 * i / (len(ts) - 1), f(i)) for i, t in enumerate(ts)]
def shower(n, a, b, span=(0, 12)):   # moedas a cair: cheias no início, soltas no fim
    ts = a + (b - a) * np.linspace(0, 1, n) ** 1.35; S = [0, 4, 7, 12, 5, 9, 2]
    return [(t + rng.uniform(-.008, .008), rng.uniform(.45, .8) * (1 - .45 * i / n), coin(S[i % 7] + (span[0] if i % 2 else 0), ringing=.035)) for i, t in enumerate(ts)]

def slot():      # 1 · slot antiga, mecânica: rolos, travão, campainha
    o = {}
    o['r0'] = lay(.3, (0, 1, stop()), (.015, .22, bell(1568, .035, .28)))
    o['r1'] = lay(.45, (0, .9, stop()), (.015, .55, bell(1568, .07, .42)))
    o['r2'] = lay(.7, (0, .9, stop()), (.015, .6, bell(1568, .07, .4)), (.10, .7, bell(1568, .12, .58)))
    o['r3'] = lay(1.0, (0, .9, stop()), *[(.02 + .085 * i, .6 + .1 * i, bell(1568, .06 if i < 2 else .17, .8)) for i in range(3)])
    o['r4'] = lay(1.5, (0, 1, stop()), (.03, .8, ring(1568, .55, 1.4)), *[(.18 + .09 * i, .5, coin([0, 4, 7, 12][i])) for i in range(4)])
    o['r5'] = lay(2.7, (0, 1.2, stop()), (0, .8, thump(170, 72, .35, .07)), (.03, .9, ring(1568, 1.35, 2.5)), (.03, .5, ring(1976, 1.35, 2.5)), *[(t, .75 * g, c) for t, g, c in shower(24, .25, 1.95)])
    reel = lambda i: lay(.05, (0, .8, CLICK), (.001, .5, thump(620, 420, .045, .005)))
    def reels(d, stops):         # tiques rápidos que abrandam e um travão por rolo
        ts = []; t = .06
        while t < d - .05: ts.append(t); t += .048 + .05 * (t / d) ** 2
        return lay(d, *[(t, .38, reel(0)) for t in ts], *[(s, .75 + .15 * i, stop()) for i, s in enumerate(stops)])
    o['b3'] = reels(.6, [.32]); o['b4'] = reels(.8, [.30, .58]); o['b5'] = reels(1.1, [.38, .78])
    o['land'] = lay(.12, (0, 1, FELT)); o['landhi'] = lay(.2, (0, .8, FELT), (0, .6, thump(200, 125, .18, .03)))
    return o

def digital():   # 2 · slot moderna: créditos, subida e jackpot
    o = {}
    o['r0'] = lay(.32, (0, 1, bling(7, .045, .3)))
    o['r1'] = lay(.42, (0, .75, bling(7, .04, .3)), (.06, 1, bling(12, .06, .35)))
    o['r2'] = lay(.65, *[(.06 * i, .7 + .15 * i, bling(n, .05 if i < 2 else .1, .5)) for i, n in enumerate((7, 12, 16))])
    o['r3'] = lay(1.0, *[(.055 * i, .6 + .1 * i, bling(n, .05 if i < 4 else .16, .75)) for i, n in enumerate((4, 7, 12, 16, 19))], (.22, .4, bling(12, .16, .75)))
    o['r4'] = lay(1.5, *[(.05 * i, .6 + .06 * i, bling(n, .05, .4)) for i, n in enumerate((0, 4, 7, 12, 7, 12, 16, 19))], (.40, 1.1, chord((7, 12, 16, 24), .22, 1.05)), (.0, .5, thump(220, 98, .3, .05)))
    up = (0, 4, 7, 12, 4, 7, 12, 16, 7, 12, 16, 19, 12, 16, 19, 24)
    o['r5'] = lay(2.8, (0, .9, thump(260, 82, .4, .08)), *[(.046 * i, .55 + .03 * i, bling(n, .05, .35)) for i, n in enumerate(up)],
                  (.74, 1.15, chord((0, 7, 12, 16, 24), .20, .6)), (.92, .8, chord((5, 9, 12, 17, 24), .16, .5)), (1.08, 1.25, chord((0, 7, 12, 16, 19, 24), .38, 1.7)), (1.08, .6, thump(220, 82, .4, .08)),
                  *[(1.22 + .075 * i, .42 - .03 * i, bling(n, .07, .5)) for i, n in enumerate((24, 28, 31, 36, 31, 28, 31, 36))])
    P = {3: [.06, .22, .36, .48], 4: [.06, .24, .40, .53, .63, .71], 5: [.06, .25, .42, .57, .69, .79, .87, .94, 1.0]}
    N = [0, 2, 4, 5, 7, 9, 11, 12, 14]
    for k, ts in P.items(): o[f'b{k}'] = lay({3: .6, 4: .8, 5: 1.1}[k], *run(ts, lambda i, L=len(ts): bling(N[i + 9 - L] - 5, .025, .14)))
    o['land'] = lay(.1, (0, 1, thump(300, 210, .1, .013))); o['landhi'] = lay(.2, (0, 1, thump(240, 130, .2, .03)))
    return o

def roleta():    # 3 · roleta: bola a saltar, casa, fichas
    o = {}
    o['r0'] = lay(.2, (0, 1, clack(0)), (.05, .4, clack(3)))
    o['r1'] = lay(.3, (0, 1, clack(0)), (.05, .4, clack(3)), (.10, .8, chip(0)))
    o['r2'] = lay(.6, (0, 1, clack(0)), (.07, .8, chip(0)), (.13, .8, chip(3)), (.13, .5, bell(1318.5, .09, .45)))
    o['r3'] = lay(.95, (0, 1, clack(-2)), *[(.07 + .055 * i, .7 + .1 * i, chip(2 * i)) for i in range(3)], (.18, .6, bell(1318.5, .15, .75)), (.18, .4, bell(1976, .13, .75)))
    o['r4'] = lay(1.4, (0, 1.1, clack(-3)), (0, .7, thump(200, 95, .3, .05)), *[(.08 + .042 * i, .55 + .05 * i, chip(i)) for i in range(7)], *[(.36, .5, bell(f, .2, 1.)) for f in (1046.5, 1318.5, 1568)])
    o['r5'] = lay(2.6, (0, 1.2, clack(-4)), (0, 1, thump(190, 78, .4, .08)), *[(.12 + .075 * i, .5 + .06 * i, bell(f, .1, .5)) for i, f in enumerate((784, 1046.5, 1318.5, 1568))],
                  *[(.42, .55, bell(f, .38, 2.1)) for f in (1046.5, 1318.5, 1568, 2093)], *[(.5 + 1.3 * (i / 26) ** 1.2, rng.uniform(.4, .7) * (1 - .4 * i / 26), chip(rng.integers(-2, 7))) for i in range(26)])
    def ball(d):                 # saltos rápidos nas travessas, cada vez mais espaçados
        ts = [.05]; gap = .034
        while ts[-1] + gap < d - .06: ts.append(ts[-1] + gap); gap *= 1.10 if d > 1 else 1.13 if d > .7 else 1.17
        return lay(d, *[(t, .5 + .5 * i / len(ts), clack(rng.uniform(-1, 1) + 4 - 4 * i / len(ts))) for i, t in enumerate(ts)])
    o['b3'], o['b4'], o['b5'] = ball(.6), ball(.8), ball(1.1)
    o['land'] = lay(.12, (0, 1, FELT)); o['landhi'] = lay(.2, (0, .9, FELT), (0, .5, thump(200, 125, .18, .03)))
    return o

def moedas():    # 4 · jackpot de moedas: quanto mais raro, mais moedas caem
    o = {}
    o['r0'] = lay(.35, (0, 1, coin(0)))
    o['r1'] = lay(.45, (0, .8, coin(0)), (.075, 1, coin(5)))
    o['r2'] = lay(.65, *[(.065 * i, .75 + .12 * i, coin(n, ringing=.05 + .02 * i)) for i, n in enumerate((0, 4, 7))])
    o['r3'] = lay(1.0, *[(.06 * i, .65 + .08 * i, coin(n, ringing=.05 + .015 * i)) for i, n in enumerate((0, 4, 7, 9, 12))], (.24, .35, chord((12, 16, 19), .16, .7)))
    o['r4'] = lay(1.5, (0, .6, thump(210, 95, .3, .05)), *[(.055 * i, .6 + .05 * i, coin(n)) for i, n in enumerate((0, 4, 7, 12, 4, 7, 12, 16))], (.40, .7, chord((7, 12, 16, 19), .22, 1.05)), *[(.5 + .11 * i, .35, coin((12, 7, 4, 0)[i])) for i in range(4)])
    o['r5'] = lay(2.8, (0, .9, thump(190, 75, .4, .08)), *[(.05 * i, .55 + .04 * i, coin(n)) for i, n in enumerate((0, 4, 7, 12, 4, 7, 12, 16))], (.42, 1.1, chord((0, 7, 12, 16, 19), .42, 2.2)), (.42, .45, ring(2093, .7, 1.5, 15)), *shower(30, .5, 2.15))
    for k, (d, ts) in {3: (.6, [.08, .27, .43]), 4: (.8, [.08, .28, .45, .59, .69]), 5: (1.1, [.08, .30, .49, .65, .78, .88, .96, 1.02])}.items():
        o[f'b{k}'] = lay(d, *run(ts, lambda i: lay(.12, (0, .8, CLICK), (0, .7, modes(semi(1046.5, i), .12, [(1, 1, .014), (2.76, .4, .007)], .6)))))
    o['land'] = lay(.12, (0, 1, FELT)); o['landhi'] = lay(.2, (0, .9, FELT), (0, .5, thump(200, 125, .18, .03)))
    return o

LEVEL = dict(r0=-25, r1=-24.5, r2=-23.5, r3=-22, r4=-20.5, r5=-19, b3=-31, b4=-30, b5=-29, land=-35, landhi=-32)
def main():
    res = {}
    for f in glob.glob(OUT + '/*.wav'): os.remove(f)
    for name in ('slot', 'digital', 'roleta', 'moedas'):
        for k, y in globals()[name]().items():
            y = B.finish(np.asarray(y, float), LEVEL[k])
            for _ in range(4):   # trava só os picos soltos, sem mexer no volume percebido
                lim = 10 ** ((LEVEL[k] + 14) / 20); hot = abs(y) > lim * .8
                y[hot] = np.sign(y[hot]) * lim * (.8 + .2 * np.tanh((abs(y[hot]) / lim - .8) / .2)); y *= 10 ** ((LEVEL[k] - loudness(y)) / 20)
            assert abs(y).max() < .9, (name, k)
            sf.write(f'{OUT}/{name}-{k}.wav', y, SR, subtype='PCM_16')
            s = abs(np.fft.rfft(y)) ** 2; fr = np.fft.rfftfreq(len(y), 1 / SR)
            res[f'{name}-{k}'] = dict(duracao=round(len(y) / SR, 2), volume=round(loudness(y), 1), pico=round(db(abs(y).max()), 1), centro=int((s * fr).sum() / s.sum()), agudos=round(float(s[fr > 6000].sum() / s.sum()), 3), graves=round(float(s[fr < 150].sum() / s.sum()), 3), no_jogo=round(loudness(game_mix(y, .14)), 1))
    json.dump(res, open(HERE + '/medidas.json', 'w'), indent=1)
    P = HERE + '/preview/'
    json.dump({os.path.relpath(f, P).replace(os.sep, '/')[:-4]: base64.b64encode(open(f, 'rb').read()).decode() for f in glob.glob(P + '*.wav') + glob.glob(OUT + '/*.wav')}, open(P + 'sons.json', 'w'))
    for k, v in res.items(): print(f'{k:15s}', *[f'{a} {b}' for a, b in v.items()], sep='  ')
if __name__ == '__main__': main()
