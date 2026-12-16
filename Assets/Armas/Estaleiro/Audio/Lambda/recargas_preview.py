"""Build the separate Polpa reload auditions. Never writes to Content/."""
import argparse
import base64
from functools import lru_cache
from io import BytesIO
import json
from pathlib import Path
import sys
import zipfile

import av
import numpy as np
import pyloudnorm as pyln
from scipy import signal
from scipy.io import wavfile
from scipy.ndimage import uniform_filter1d

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
sys.path.insert(0, str(ROOT))
from Assets.Armas.Estaleiro.Audio.Lambda import foley, polpa_reload
from Tools.ecos_audio import reload_profiles

HZ = 48000
METER = pyln.Meter(HZ)
TITLES = ["Direto", "Cinema", "Polpa", "Trinco", "Camurça", "Anterior"]
IDS = ["vaga", "brasa", "salina", "falesia", "duna", "norte", "basalto"]
PROFILES = reload_profiles()
# Source windows in milliseconds. Use intact motion and tails between the accents.
TAKES = {
    "clip": ("Buckling_on_seatbelt_clattering", 485, 948),
    "loose": ("Buckling_on_seatbelt_clattering", 967, 1413),
    "pin": ("Buckling_on_seatbelt_clattering", 1620, 2047),
    "seat": ("Buckling_on_seatbelt_clattering", 3690, 4280),
    "shift": ("Buckling_on_seatbelt_clattering", 18, 464),
    "click": ("Tools_Ratchet", 9440, 9720),
    "teeth": ("Tools_Ratchet", 4286, 4680),
    "spring": ("Tools_Ratchet", 3280, 3570),
    "roll": ("Tools_Ratchet", 1270, 1480),
    "link": ("Tools_Ratchet", 7960, 8140),
}
# Distinct gestures for each of the seven models, in the order of the animation.
METAL = (
    ("clip", "seat"), ("pin", "clip"), ("loose", "pin"),
    ("seat", "clip", "spring", "pin"), ("click", "seat"),
    ("clip", "pin"), ("seat", "loose"),
)
BODY = (
    ("spine", "pano5"), ("book", "pano24"), ("pano6", "pancada"),
    ("book", "pano4", "spine", "pano2"), ("pano7", "book"),
    ("tick", "pano26"), ("pano34", "pano40"),
)
WET = (
    ("lascas", "polpa"), ("esguicho", "salpico"), ("compressao", "esmagado"),
    ("pasta", "rasgo", "salpico", "lascas"), ("borbulha", "sucoso"),
    ("rasgo", "esguicho"), ("sucoso", "pasta"),
)
EXTRA = (
    ("tick", "snap"), ("flick", "drop"), ("pocket", "tick"),
    ("snap", "rattle", "flick", "drop"), ("drop", "flick"),
    ("snap", "pocket"), ("rattle", "snap"),
)
SOURCE_DIRS = ["Foley", "Polpa", "Impactos", "Tecido"]
USED = set()
CUDA = ROOT / "FoleyCUDA"
CUDA_EDITS = {
    # Preserve the different contact, motion and decay within each generated take.
    "latch_a": ("latch", 176, 525), "latch_b": ("latch", 519, 866),
    "latch_c": ("latch", 2010, 2480),
    "slide_a": ("slide", 520, 1085), "slide_b": ("slide", 1650, 2160),
    "glove_a": ("glove", 364, 789), "glove_b": ("glove", 1097, 1410),
    "glove_c": ("glove", 2210, 2720),
    "buckle_a": ("buckle", 74, 586), "buckle_b": ("buckle", 1330, 1810),
    "buckle_c": ("buckle", 2178, 2630),
    "case_a": ("case", 0, 386), "case_b": ("case", 953, 1260),
    "case_c": ("case", 2300, 2750),
}
FASTEN = (
    ("latch_a", "case_a"), ("case_b", "latch_b"), ("buckle_c", "case_c"),
    ("latch_c", "case_a", "latch_b", "case_b"), ("buckle_b", "latch_a"),
    ("case_c", "buckle_a"), ("case_a", "latch_c"),
)


def decode(path):
    USED.add(path)
    with av.open(str(path)) as file:
        converter = av.AudioResampler(format="fltp", layout="mono", rate=HZ)
        seq = [block for frame in file.decode(audio=0) for block in converter.resample(frame)]
        seq.extend(converter.resample(None))
        return np.concatenate([f.to_ndarray()[0] for f in seq]).astype(float)


@lru_cache(None)
def source(name):
    if name in CUDA_EDITS:
        stem, first, last = CUDA_EDITS[name]
        return decode(CUDA / (stem + ".wav"))[first * 48:last * 48]
    if name in TAKES:
        stem, first, last = TAKES[name]
        return source(stem)[first * 48:last * 48]
    if name in {"Tools_Ratchet", "Buckling_on_seatbelt_clattering"}:
        return decode(HERE.parent / "EstudosFPS" / "Sources" / (name + ".ogg"))
    return decode(next(HERE / d / (name + ".wav") for d in SOURCE_DIRS
                       if (HERE / d / (name + ".wav")).is_file()))


@lru_cache(1024)
def cut(name, before, after, hp, lp, speed, offset):
    x = source(name)
    if speed != 100:
        x = signal.resample_poly(x, 100, speed)
    x = signal.sosfilt(signal.butter(2, (hp, lp), btype="bandpass", fs=HZ, output="sos"), x)
    energy = uniform_filter1d(x*x, 240)
    peak = np.argmax(energy) if offset is None else round(offset * 48)
    first, last = max(0, peak-before*48), peak+after*48
    x = x[first:last].copy()
    foley._fade(x, min(.007, (peak-first)/HZ*.5), min(.041, len(x)/HZ*.3))
    # A short RMS window keeps close recordings equally present without removing peaks.
    level = np.sqrt(np.max(uniform_filter1d(x*x, min(len(x), 576))))
    x /= max(level * 4.2, np.max(abs(x))*.78, 1e-8)
    return x, (peak-first) / HZ


# Direto is edited to the contact frames in Doca 07, at 24 fps. Each row
# keeps the native file's short decay without a continuous layer of movement.
# frame, close contact, supporting contact, damped texture, relative intensity
DIRECT = (
    ((6, "latch_a", "clip", "lascas", .78), (20, "case_a", "seat", "polpa", 1.0)),
    ((5, "case_b", "pin", "esguicho", .76), (16, "latch_b", "clip", "salpico", 1.0)),
    ((4, "loose", None, "compressao", .68), (9, "case_c", "pin", None, 1.0)),
    ((8, "latch_c", "seat", "pasta", .79), (25, "case_a", "clip", None, 1.0),
     (29, "latch_b", None, None, .39), (33, "case_b", "pin", None, .72)),
    ((7, "drop", "click", "borbulha", .75), (23, "latch_a", "seat", "sucoso", 1.0)),
    ((4, "case_c", "clip", "rasgo", .78), (14, "buckle_a", "pin", "esguicho", 1.0)),
    ((6, "case_a", "seat", "sucoso", .82), (11, "latch_c", "loose", "pasta", 1.0)),
)


def direct(track, model, empty, lay, revised=False, duna_open=False):
    if empty:
        lay("latch_b" if model == 2 else "case_b", 1/24, .45, 16, 70)
    for frame, main, support, damp, level in DIRECT[model]:
        at = frame / 24
        if duna_open and model == 4 and main == "drop":
            # Use the same materials as the approved close with a lighter
            # second touch after the release instead of a leading click.
            lay("case_a", at, .88, 44, 182, lp=6400, rate=91)
            lay("seat", at + 0.016, 0.42, 42, 149, lp=13700, rate=101)
            lay("sucoso", at + .004, .37, 9, 73, lp=3400)
            continue
        if revised and main == "latch_a":
            rate, limit = (90, 6400) if model == 4 else (100, 6700)
            lay("case_a", at, .90 * level, 44, 182, lp=limit, rate=rate)
        else:
            lay(main, at, .76 * level, 44, 148 if model in (2, 3) else 182)
        if support:
            lay(support, at - (.008 if model in (2, 3) else .017), .49 * level, 42, 149)
        if damp:
            lay(damp, at + .004, .37 * level, 9, 73, lp=3400)

    # A quiet, damped early reflection follows the actual sound. Its decay
    # never crosses the next gesture, even on the two short cycles.
    wall = foley._filter(track, "lowpass", 4200)
    for delay, gain in ((.009, .108), (.017, -.058), (.029, .034)):
        foley._add(track, wall, delay, gain)


# First restore the two Direto 04 contacts formerly led by latch_a.
# Keep the rest of each track at its approved level, sample for sample.
CONTACT_EDITS = {0: 0, 4: 1}


def replace_contact(original, track, model, empty, lay):
    if model not in CONTACT_EDITS:
        return original
    # Build the approved Direto 04 contacts first. The Duna release is
    # a second, isolated pass so the approved close keeps its exact samples.
    cues = [CONTACT_EDITS[model]]
    if model == 4:
        cues.append(0)
    for cue in cues:
        frame = DIRECT[model][cue][0]
        t = round(frame * HZ / 24)
        region = slice(t-round(.065*HZ), t+round(.226*HZ))
        track.fill(0)
        direct(track, model, empty, lay, revised=True, duna_open=(model == 4 and cue == 0))
        revised = finish(track, 0)
        # Match only this gesture, never the level of its neighbour.
        def level(x):
            return METER.integrated_loudness(np.pad(x[region].astype(float)/32768, 4800))

        gain = 10**((level(original) - level(revised)) / 20)
        gain = min(gain, .855 * 32767 / np.max(abs(revised[region].astype(float))))
        original[region] = np.rint(revised[region].astype(float) * gain)
    return original


def render(model, empty, style):
    duration = PROFILES[model][1]
    track = np.zeros(round(HZ * (duration + .14)))
    accents = foley.MODELS[model].accents
    speed = (94, 109, 91, 87, 101, 105, 78)[model]

    def lay(name, time, gain, before=35, after=150, hp=80, lp=14800, rate=speed, offset=None):
        x, lead = cut(name, before, after, hp, lp, rate, offset)
        foley._add(track, x, time-lead, gain)

    if style == 0:
        direct(track, model, empty, lay)
        return replace_contact(finish(track, style), track, model, empty, lay)

    def motion(name, time, gain, length, offset, lp):
        n = round(length * HZ)
        x = source(name)[round(offset*HZ):round(offset*HZ)+n]
        x = signal.sosfilt(signal.butter(2, (125, lp), btype="bandpass", fs=HZ, output="sos"), x)
        x *= np.sin(np.linspace(0, np.pi, len(x)))**1.25
        foley._add(track, x / np.max(abs(x)), time-len(x)/(2*HZ), gain)

    # Breathing room on either side of the close-ups. The middle move crosses
    # the gap between the two accents, leaving their natural tails audible.
    soft = (1, 1.06, 1.15, .66, 2.15)[style]
    span = min(.23, duration * .29)
    motion("cloth", .112*duration, .092*soft, span, .028*model, 6500)
    motion("cloth", .495*duration, .084*soft, span*1.35, .423-.042*model, 5500)
    motion("cloth", .874*duration, .074*soft, span, .46-.05*model, 4800)
    # The moving hand is kept distinct from the recording that carries the weight.
    center = (.36, .55, .50, .60, .46)[style] * duration
    movement = ("glove_a", "slide_a", "glove_c", "buckle_b", "glove_b")[style]
    if style == 1:
        move = ("glove_b", "buckle_b", "glove_a", "slide_a", "buckle_c", "glove_c", "buckle_b")[model]
        if move == "slide_a":
            motion(move, center, .095, .19, .092, 4600)
        else:
            lay(move, center, .23, 86, 156, hp=115, lp=5800)
    else:
        lay(movement, center, (.18, .18, .31, .23, .36)[style],
            min(127, int(duration*140)), 141, hp=155, lp=7800, rate=101-model*2)
    if empty:
        lay("latch_b" if model==2 else "case_b", .062*duration, .54, 25, 75)
        lay("link" if model==2 else "roll", .092*duration, .53, 26, 89)
        lay("pocket" if model==2 else "drop", .108*duration, .34, 24, 107, lp=7900)
        lay("salpico" if model==2 else "pancada", .123*duration, .32, 11, 85, lp=5000)
    if model not in (2, 6):
        lay(("loose", "tick", "pocket", "shift", "drop")[style], .46*duration,
            (.19, .21, .14, .26, .12)[style], 67, 141, lp=7400)
    for n, mark in enumerate(accents):
        t = mark * duration
        mass = (.78, 1, .53, .74)[n]
        interval = int(1000*duration*((accents[n+1] if n+1<len(accents) else 1.1)-mark))
        end = min(interval+18, 245)
        metal, body, wet, extra = (table[model][n] for table in (METAL, BODY, WET, EXTRA))
        audible = FASTEN[model][n]
        if style == 1:
            lay("slide_b" if n else "slide_a", t+.011, .59*mass, 117, end, hp=59, lp=4300)
            lay(audible, t-.007, .50*mass, 37, 132, rate=speed-5)
            lay(("spring", "teeth", "link", "click")[(model+n)%4], t-.054, .39*mass, 96, 123, lp=9700)
            lay(("seat", "clip", "pin")[(model+2*n)%3], t, .77*mass, 68, end, rate=speed-13)
            lay(body, t+.005, .65*mass, 12, end, hp=53, lp=1900, rate=speed-12)
            lay(wet, t+.030, .48*mass, 36, end, lp=4000)
        elif style == 2:
            lay(("buckle_a", "glove_b", "buckle_c")[(model+n)%3], t-.019, .40*mass, 84, end)
            lay(extra, t-.041, .38*mass, 22, 107, lp=10200)
            lay(metal, t, .72*mass, 66, min(end, 167), lp=12000)
            lay(wet, t+.008, .80*mass, 74, end, hp=92, lp=8400)
            lay(body, t+.015, .30*mass, 14, 122, lp=1900)
        elif style == 3:
            lay(audible, t+.012, .79*mass, 95, end, rate=speed+7)
            lay(("teeth", "roll", "spring", "link")[(model+n)%4], t-.043, .46*mass, 66, 108)
            lay(metal, t, .71*mass, 41, min(end, 165), hp=126)
            lay(extra, t+.027, .45*mass, 12, 118)
            lay(wet, t+.004, .38*mass, 33, 99, lp=4900)
        else:
            lay(("glove_b", "glove_c", "glove_a")[(model+n)%3], t-.014, .51*mass, 109, end, lp=6500)
            lay(("pocket", "rattle")[(model+n)%2], t-.038, .45*mass, 61, 138, hp=102, lp=6500)
            lay(("pin", "loose", "clip")[(model+n)%3], t, .54*mass, 76, end, lp=8800)
            lay(body, t+.004, .56*mass, 11, end, lp=3300)
            lay(wet, t+.024, .48*mass, 41, end, lp=5100)
    if style == 1:
        distant = foley._filter(track, "lowpass", 4150)
        for delay, gain in ((.015, .13), (.043, -.083), (.069, .055), (.098, .036)):
            foley._add(track, distant, delay, gain)
    return finish(track, style)


def finish(track, style):
    track = foley._fade(foley._filter(track, "highpass", 52), .008, .034)
    # Round off the briefest peaks, preserving natural dynamics within the take.
    track = np.tanh(.94 * track)
    target = (-22.8, -20.9, -21.9, -22.1, -23.9)[style]
    gain = min(.855 / np.max(abs(track)), 10**((target-METER.integrated_loudness(track))/20))
    return np.int16(np.round(track * gain * 32767))


def auditions():
    for model, (per_step, seconds) in enumerate(PROFILES):
        for empty in range(1+int(per_step)):
            key = IDS[model] + ("-vazio" if empty else "")
            tracks = [render(model, empty, style) for style in range(5)]
            tracks.append(polpa_reload.render(model, seconds, bool(empty)))
            yield key, model, tracks


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    global CUDA
    parser.add_argument("--foley", type=Path, default=CUDA, help="Local CUDA takes and generation.json")
    args = parser.parse_args()
    CUDA = args.foley.resolve()
    manifest = json.loads((CUDA / "generation.json").read_text(encoding="utf-8"))
    assert {c["id"] for c in manifest["clips"]} == {v[0] for v in CUDA_EDITS.values()}
    out = args.out.resolve()
    if (ROOT / "Content").resolve() in (out, *out.parents):
        parser.error("Choose an audition folder outside Content/")
    out.mkdir(parents=True, exist_ok=True)
    text = [
        "Cliques próximos, com uma cauda curta e espaço entre os gestos.",
        "Som mais grave, com um segundo toque e uma breve reflexão de sala.",
        "A compressão húmida prolonga o encaixe e o tecido abafa a cauda.",
        "O roquete corre antes do fecho. Dois cliques curtos marcam o fim.",
        "Tecido em primeiro plano, com menos brilho e um fecho amortecido.",
        "Recarga da versão anterior, incluída apenas para comparação.",
    ]
    origin = ("Gravações de fivela, roquete, tecido e fruta com cinco fontes de foley geradas localmente com Stable Audio 3 Small-SFX Base na RTX 3060 Ti. Os estudos acompanham cada "
              "animação. Os WAV são mono a 48 kHz, com 16 bits por amostra.")
    names = ["Direto", "Cinema", "Polpa", "Trinco", "Camurca"]
    zips = [f"FUGA-Recargas-{name}.zip" for name in names]
    data = dict(titles=TITLES, description=text, zips=zips, origin=origin, slots=[],
                frames=[32, 27, 18, 40, 36, 24, 22])
    credits = """FUGA · ESTALEIRO 07 · POLPA
Estudo para audição. Não altera os sons da partida.
Imagens do Estaleiro 07 e da Doca 07, FUGA. Capturas do Unreal Engine 5.9.
Cada ficheiro contém só uma recarga. As imagens dos dois ciclos a vazio são as mesmas dos ciclos normais.
O botão Igualar volume compensa a sonoridade integrada de cada proposta segundo BS.1770.

Fivela · natalie, PDSounds.org, domínio público.
https://commons.wikimedia.org/wiki/File:Buckling_on_seatbelt_clattering.ogg
Roquete · CapsLok, via Freesound, CC0 1.0.
https://commons.wikimedia.org/wiki/File:Tools_Ratchet.ogg

Os excertos foram recortados, filtrados, reamostrados e misturados com as fontes listadas abaixo.
A última versão da recarga anterior foi renderizada à parte com polpa_reload.py.
"""
    credits += "\n" + origin + """
Fontes geradas por Stable Audio 3 Small-SFX Base, Stability AI. Modelo sob licença Stability AI Community.
https://huggingface.co/stabilityai/stable-audio-3-small-sfx-base
https://github.com/Stability-AI/stable-audio-3
Os cinco originais em Fontes.zip e os parâmetros em generation.json permitem repetir a montagem.
Direto · revisão 06. Contactos curtos de caixa e fivela, com textura pontual de Polpa. Sem fundo de luva ou tecido.
A Duna conserva o encaixe do Direto 04. A saída usa as mesmas gravações (case_a, seat e sucoso), com o toque secundário 16 ms depois do corpo. A Vaga continua intacta.
Cinema · gaveta e fechos. Polpa · fivela e luva.
Trinco · fechos de caixa e fivela. Camurça · gestos de luva. Entradas a vazio · fechos adicionais.
Cortes, filtros, alterações de velocidade e mistura a 48 kHz. A versão anterior não utiliza o gerador.
"""
    metadata = json.dumps(manifest, ensure_ascii=False, indent=2) + "\n"
    (out / "generation.json").write_text(metadata, encoding="utf-8")
    for folder in SOURCE_DIRS:
        info = (HERE / folder / "README.md").read_text(encoding="utf-8")
        if folder == "Polpa":
            info = "## Gravações de Polpa" + info.split("## Gravações de Polpa")[-1]
        credits += "\n" + info + "\n"
    (out / "creditos.txt").write_text(credits, encoding="utf-8")
    packs = [dict() for _ in names]
    for num, (key, model, tracks) in enumerate(auditions(), 1):
        obj = dict(id=key, model=model, wav=[], levels=[])
        for version, audio in enumerate(tracks):
            assert np.max(np.abs(audio.astype(float))) < 32767 and np.std(audio) > 10
            handle = BytesIO()
            wavfile.write(handle, HZ, audio)
            raw = handle.getvalue()
            obj["wav"].append(base64.b64encode(raw).decode("ascii"))
            obj["levels"].append(round(float(METER.integrated_loudness(audio/32768)), 3))
            if version < 5:
                packs[version][f"{num:02d}-{key}.wav"] = raw
        data["slots"].append(obj)
    for name, pack in zip(zips, packs):
        with zipfile.ZipFile(out / name, "w", zipfile.ZIP_DEFLATED) as z:
            for filename, raw in pack.items():
                z.writestr(filename, raw)
            z.writestr("creditos.txt", credits)
            z.writestr("generation.json", metadata)
    bank = "const AUDITION=" + json.dumps(data, ensure_ascii=False, separators=(",", ":")) + ";\n"
    (out / "banco.js").write_text(bank, encoding="utf-8")
    with zipfile.ZipFile(out / "Fontes.zip", "w", zipfile.ZIP_DEFLATED) as z:
        paths = {ROOT / "Tools/ecos_audio.py", ROOT / "Source/Shadyport/Gameplay/Modes/ShootingRange/FugaRange.h"}
        paths.update(HERE / (stem + ".py") for stem in (
            "recargas_preview", "foley", "polpa_reload", "rutura", "impactos", "studio",
            "audicao", "galeria_impactos"))
        paths.update(p for p in USED if p.parent != CUDA)
        for filename in ["generate_foley.py", "Install-StableAudio.ps1", "README.md"]:
            paths.add(ROOT / "Tools/Audio" / filename)
        for generated in sorted({p for p in USED if p.parent == CUDA}):
            z.write(generated, "FoleyCUDA/" + generated.name)
        z.writestr("FoleyCUDA/generation.json", metadata)
        prompts = {c["id"]: c["prompt"] for c in manifest["clips"]}
        z.writestr("FoleyCUDA/prompts.json", json.dumps(prompts, indent=2))
        for folder in SOURCE_DIRS:
            paths.update((HERE / folder).glob("*.wav"))
            paths.add(HERE / folder / "README.md")
        for path in sorted(paths):
            z.write(path, path.relative_to(ROOT))
        z.writestr("creditos.txt", credits)
        z.writestr("LEIA-ME.txt", """FUGA · POLPA · RECARGAS
Extrai as fontes numa pasta separada. Instala Python 3.11 ou superior e as dependências numa venv.
python -m pip install numpy scipy av pyloudnorm
python -B Assets/Armas/Estaleiro/Audio/Lambda/recargas_preview.py --out output/recargas
Substitui banco.js e os ZIP de áudio numa cópia da galeria para ouvir a nova montagem.
Para criar novas fontes CUDA, consulta Tools/Audio/README.md. Para repetir a geração original, usa o catálogo
FoleyCUDA/prompts.json com --seconds 3 --steps 30 --seed 2713. Há uma cópia dos originais no ZIP.
Para reproduzir o Direto 02, define CONTACT_EDITS = {} no script de montagem antes de o executar.
A referência anterior fica apenas em banco.js. Os cinco ZIP incluem nove WAV cada.
""")
    print(f"{len(data['slots'])} x {len(packs)} WAV + 9 references in {out}")


if __name__ == "__main__":
    main()
