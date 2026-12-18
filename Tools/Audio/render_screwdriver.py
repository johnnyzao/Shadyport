"""Original dry screwdriver foley. Render the six Estiva cues at server durations."""
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile

BANK = Path(__file__).resolve().parents[2] / "Assets/Partilhados/Audio/Screwdriver"
SR = 48000
TURNS = ((.96, 1.28), (1.45, 1.78), (3., 3.33), (3.92, 4.25), (4.88, 5.17))


def render(duration, seed):
    rng = np.random.default_rng(seed)
    out = np.zeros(round(duration * SR))
    scale = duration / 6

    def add(start, samples):
        i = round(start * SR)
        out[i:i+len(samples)] += samples

    def grain(t, lo, hi):
        band = signal.butter(2, (lo, hi), 'bandpass', fs=SR, output='sos')
        x = signal.sosfilt(band, rng.normal(size=len(t)))
        return x / x.std()

    def seat(start, gain):
        # Short damped resonances of the shaft and the threaded fastener.
        t = np.arange(4800) / SR
        x = grain(t, 900, 9200) * np.exp(-t * 540)
        for f, decay, level in [(493, 82, .6), (1760, 130, .76), (4130, 185, .4)]:
            x += level * np.sin(2*np.pi*f*rng.uniform(.96, 1.04)*t) * np.exp(-t*decay)
        add(start, gain*x*(1-np.exp(-t*3600)))

    for i, (a, b) in enumerate(TURNS):
        a, b = a*scale, b*scale
        t = np.arange(round((b-a)*SR)) / SR
        u = t/(b-a)
        if i != 1:
            seat(a-.074, .36)
            seat(a-.048, .17)
        # Irregular stick-slip under increasing torque, with no percussion loop.
        speed = np.sin(np.pi*u)**.66
        rough = np.interp(u, np.linspace(0, 1, 38), rng.uniform(.25, 1, 38))
        teeth = np.cumsum((32+61*speed)*rough*2*np.pi/SR)
        drag = (.56*grain(t, 320, 1120)+.21*grain(t, 1900, 6800))
        drag *= rough*(.66+.34*np.sin(teeth))
        excitation = rng.normal(size=len(t))
        for hz, level in [(740, .13), (2350, .068)]:
            ring = signal.lfilter(*signal.iirpeak(hz*rng.uniform(.87, 1.15), 19, fs=SR), excitation)
            drag += level*ring/ring.std()
        add(a, drag*speed*(.65+.65*u)*rng.uniform(.83, 1.07))
        seat(b-.018, .17)
        # Fingers sliding back across the handle.
        t = np.arange(5904)/SR
        add(b+.012, .075*grain(t, 130, 1700)*np.sin(np.pi*t/.123)**1.5)
    out *= .044/np.sqrt(np.mean(out**2))
    return np.rint(32767*.86*np.tanh(out/.86)).astype('<i2')


if __name__ == '__main__':
    BANK.mkdir(exist_ok=True, parents=True)
    for tenths in (60, 65):
        for take in 'ABC':
            wavfile.write(BANK/f'Estiva_{tenths}_{take}.wav', SR, render(tenths/10, ord(take)))
