"""Generate the original Shadyport Ecos 07 preview bank from local audio and synthesis."""

import argparse
import base64
from dataclasses import dataclass
import io
import json
from pathlib import Path
import re
import wave

import numpy as np
from scipy import signal


ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / "Assets/Partilhados/Audio"
ESTALEIRO = ROOT / "Assets/Armas/Estaleiro/Audio"
RATE = 48_000
MODELS = ("Vaga", "Brasa", "Salina", "Falesia", "Duna", "Norte", "Basalto")
LEGACY_CONTACTS = dict(wall="Stone", metal="Metal", wood="Wood", glass="Glass")
MECHANISMS = (590, 790, 470, 555, 680, 865, 425)


@dataclass(frozen=True)
class Mix:
    low: float
    high: float
    action: float
    gate: float
    room: tuple


MIXES = {
    # Early reflections. The samples stay mono and the preview controls placement.
    "direto": Mix(.97, 1.06, .33, .92, ((.025, .06),)),
    "cinema": Mix(1.70, .83, .40, 1.45, ((.031, .22), (.063, .13), (.103, .08), (.166, .04))),
    "mecanico": Mix(.72, 1.38, .82, .72, ((.018, .10), (.028, -.06))),
    "contido": Mix(.74, .62, .18, .46, ()),
    "doca": Mix(1.15, 1.12, .43, .86, ((.088, .24), (.163, -.20), (.221, .09))),
}


@dataclass(frozen=True)
class Surface:
    length: float
    pitch: float
    cutoff: int
    texture: float
    decay: float
    rebounds: tuple = ()


SURFACES = {
    "person": Surface(.19, 186, 1680, .66, .032, ((.023, .34), (.048, .17))),
    "head": Surface(.16, 615, 5150, .94, .012, ((.010, .28),)),
    "body": Surface(.22, 107, 1110, .78, .046, ((.034, .13),)),
    "wall": Surface(.27, 247, 5350, 1.3, .021, ((.035, .36), (.093, .14))),
    "metal": Surface(.38, 1010, 6400, .44, .073, ((.041, .17),)),
    "wood": Surface(.24, 321, 2910, .85, .041, ((.014, .31), (.031, .20))),
    "glass": Surface(.39, 1960, 11700, .85, .032, ((.019, .56), (.043, .43), (.086, .26), (.142, .16))),
}


def reload_profiles():
    header = (ROOT / "Source/Shadyport/Gameplay/Modes/ShootingRange/ShadyportRange.h").read_text(encoding="utf-8-sig")
    rows = re.findall(r'EReload::(Full|Step),\s*\d+,\s*([0-9.]+)f,', header)
    if len(rows) != len(MODELS):
        raise ValueError(f"Expected {len(MODELS)} reload profiles, found {len(rows)}")
    return [(kind == "Step", float(duration)) for kind, duration in rows]


def clock(seconds):
    return round(seconds * RATE)


def timeline(seconds):
    return np.arange(clock(seconds)) / RATE


def lowpass(x, cutoff):
    return signal.sosfilt(signal.butter(2, cutoff, fs=RATE, output="sos"), x)


def layered(target, layer, delay, gain=1):
    start = clock(delay)
    available = min(len(layer), len(target) - start)
    if available > 0:
        target[start:start + available] += layer[:available] * gain


def edge(x, release=.008):
    x[:clock(.0004)] *= np.linspace(0, 1, clock(.0004))
    x[-clock(release):] *= np.linspace(1, 0, clock(release))
    return x


def colour(x, mix):
    bass = lowpass(x, 310)
    bright = x - lowpass(x, 2300)
    return x + (mix.low - 1) * bass + (mix.high - 1) * bright


def spatial(dry, mix, amount=1, fixed_length=False):
    extension = 0 if fixed_length or not mix.room else clock(mix.room[-1][0])
    result = np.pad(colour(dry, mix), (0, extension))
    for delay, gain in mix.room:
        layered(result, dry, delay, amount * gain)
    return edge(result)


def read_wav(path):
    with wave.open(str(path), "rb") as wav:
        if wav.getnchannels() != 1 or wav.getsampwidth() != 2:
            raise ValueError(f"Expected 16-bit mono input: {path}")
        samples = np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2").astype(float) / 32768
        return samples if wav.getframerate() == RATE else signal.resample_poly(samples, RATE, wav.getframerate())


def resonant(t, pitch, decay, multipliers=(1, 1.83, 2.67)):
    return sum(
        (.61 ** i) * np.sin(2 * np.pi * t * pitch * ratio + i * .57) * np.exp(-t * (1 + i * .47) / decay)
        for i, ratio in enumerate(multipliers)
    )


def tick(rng, pitch, decay=.008, strength=.60):
    t = timeline(.063)
    grit = lowpass(rng.normal(0, .75, t.size), min(10_000, pitch * 7))
    return edge(resonant(t, pitch, decay) + strength * grit * np.exp(-t / .003), .012)


def scrape(rng, pitch, duration):
    t = timeline(duration)
    noise = rng.normal(0, .6, t.size)
    grit = lowpass(noise, 4700) - lowpass(noise, 540)
    pulses = np.sin(2 * np.pi * t * pitch * .067) ** 2
    drag = .17 * np.sin(2 * np.pi * t * pitch * .73)
    return (grit * (.35 + .65 * pulses) + drag) * np.sin(np.pi * t / duration) ** .8


def authored_shot(index, variant, source, mix):
    rng = np.random.default_rng(103 + index * 6 + variant)
    t = np.arange(len(source)) / RATE
    rate = (1.0, 1.035 - .006 * index)[variant]
    dry = np.interp(t * rate, t, source, right=0)
    dry *= np.exp(-t * max(0, 1 / mix.gate - 1) * 29)
    layered(dry, tick(rng, MECHANISMS[index] * (1.05 - .08 * variant)), .042 + .0035 * index, mix.action * .42)
    if mix.action > .6:
        layered(dry, tick(rng, MECHANISMS[index] * 1.55, .004), .069, .26)
    return spatial(dry, mix)


def authored_reload(index, variant, step, duration, mix):
    rng = np.random.default_rng(244 + index * 2 + variant)
    pitch = MECHANISMS[index] * (1 + .055 * variant)
    dry = np.zeros(clock(duration))
    first, second = (.33, .66) if step else (.23, .71)
    first, second = first * duration, second * duration
    mechanical = .5 + mix.action * .85
    if step:
        # The two scrapes have opposite accents and bracket the ejected piece.
        layered(dry, scrape(rng, pitch * .83, .089), first, mechanical)
        layered(dry, tick(rng, pitch * .65), first, .40)
        layered(dry, tick(rng, pitch * 2.75, .012), first + .037, .28)
        layered(dry, scrape(rng, pitch * 1.23, .074), second, mechanical)
        layered(dry, tick(rng, pitch * 1.28, .012), second + .040, .61)
    else:
        layered(dry, tick(rng, pitch * .86), first, .67)
        layered(dry, scrape(rng, pitch, min(.104, duration * .10)), first + .012, mechanical * .72)
        layered(dry, tick(rng, pitch * .65, .021), first + duration * .125, .34)
        layered(dry, tick(rng, pitch * .92, .012), first + duration * .17, .18)
        layered(dry, scrape(rng, pitch * 1.18, min(.054, duration * .065)), second, mechanical)
        layered(dry, tick(rng, pitch * 1.15, .016), second, .64)
        layered(dry, tick(rng, pitch * 1.8, .006), duration * .89, mechanical * .42)
    return spatial(dry, mix, amount=.45, fixed_length=True)


def authored_contact(name, variant, surface, mix):
    rng = np.random.default_rng(358 + surface.cutoff * 2 + variant)
    t = timeline(surface.length)
    pitch = surface.pitch * (1 - variant * .083)
    decay = surface.decay * np.sqrt(mix.gate)
    mode = resonant(t, pitch, decay)
    noise = rng.normal(0, .8, len(t))
    texture = lowpass(noise, surface.cutoff) * np.exp(-t / max(.004, decay * .58))
    dry = edge(mode + surface.texture * texture)
    for i, (delay, gain) in enumerate(surface.rebounds):
        bounce = tick(rng, pitch * (1.15 + .18 * i), decay * .48, surface.texture)
        layered(dry, bounce, delay * (1 + variant * .095), gain * (.72 + mix.action))
    if name == "person":
        layered(dry, scrape(rng, pitch * .68, .091), .008, .29)
    return spatial(dry, mix, amount=.70)


def previous_reload(duration, snap):
    dry = np.zeros(max(clock(duration), clock(.24 * duration) + len(snap)))
    layered(dry, snap, .24 * duration, .46)
    return dry


def entry(x, peak=None):
    if peak is not None:
        x = x * (peak / np.max(np.abs(x)))
    pcm = np.rint(x * 32768).astype("<i2")
    rms = np.sqrt(np.mean((pcm.astype(float) / 32768) ** 2))
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as wav:
        wav.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        wav.writeframes(pcm.tobytes())
    return [base64.b64encode(buffer.getvalue()).decode("ascii"), round(float(rms), 8)]


def render():
    shots = [read_wav(ESTALEIRO / f"{name}.wav") for name in MODELS]
    profiles = reload_profiles()
    bank = {}
    for key, mix in MIXES.items():
        clips = bank[key] = {}
        for variant in (0, 1):
            for i, (shot, (step, duration)) in enumerate(zip(shots, profiles)):
                peak = np.max(np.abs(shot))
                clips[f"shot{i}_{variant}"] = entry(authored_shot(i, variant, shot, mix), .43 + peak * .24)
                clips[f"reload{i}_{variant}"] = entry(authored_reload(i, variant, step, duration, mix), .40 + mix.action * .17)
            for name, surface in SURFACES.items():
                clips[f"{name}_{variant}"] = entry(authored_contact(name, variant, surface, mix), .36)
    older = bank["anterior"] = {}
    snap = read_wav(AUDIO / "Snap.wav")
    for i, shot in enumerate(shots):
        previous_shot = entry(shot)
        previous_handling = entry(previous_reload(profiles[i][1], snap))
        for variant in (0, 1):
            older[f"shot{i}_{variant}"] = previous_shot
            older[f"reload{i}_{variant}"] = previous_handling
    for name, asset in LEGACY_CONTACTS.items():
        previous_contact = entry(read_wav(AUDIO / f"{asset}.wav") * .34)
        for variant in (0, 1):
            older[f"{name}_{variant}"] = previous_contact
    return bank


CREDITS = """Shadyport · ECOS 07
Estudo de áudio para o arsenal original do Shadyport. WAV PCM mono de 16 bits a 48 kHz.

Direto · Ataque imediato e cauda curta.
Cinema · Corpo grave, cauda ampla e reflexões próximas.
Mecânico · Ações mais presentes, estalidos secos e timbre mais aberto.
Contido · Resposta curta com menos graves, agudos e reverberação.
Doca · Ataque definido com ecos mais espaçados.
Anterior · Disparos originais de Estaleiro 07 e sons originais da Doca 07. Os impactos de personagem, cabeça e corpo não tinham equivalente. O mesmo som original ocupa as duas tomadas.

Fontes e autoria
Projeto Shadyport e Codex · Assets/Armas/Estaleiro/Audio e Assets/Partilhados/Audio/Snap.wav, Stone.wav, Metal.wav, Wood.wav e Glass.wav.
Tratamento, recargas e novos impactos · síntese e mistura desenvolvidas para o Shadyport.
Os WAV das misturas foram gerados localmente. Não contêm gravações externas nem recursos de terceiros.
A referência Anterior preserva as amostras dos disparos. A recarga antiga usa Snap a partir de 24% da animação. Os impactos usam o ganho antigo de 0,34 da Doca 07. Os sons de referência a 44,1 kHz passaram para 48 kHz.
As cinco misturas usam dois eventos de recarga por ciclo a 23% e 71%, ou 33% e 66% para Salina e Basalto.
Gerador · Tools/ecos_audio.py. Originais · Tools/estaleiro_audio.py e Tools/sounds.py.
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path)
    folder = parser.parse_args().out
    folder.mkdir(parents=True, exist_ok=True)
    bank = render()
    (folder / "banco.js").write_text(
        "const BANK=" + json.dumps(bank, separators=(",", ":")) + ";\n", encoding="utf-8"
    )
    (folder / "creditos.txt").write_text(CREDITS, encoding="utf-8")
    print(f"Ecos 07: {sum(map(len, bank.values()))} WAVs em {folder}")


if __name__ == "__main__":
    main()
