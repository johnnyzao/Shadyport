"""Restore the approved Facetas 03 Direto WAVs without changing their samples."""
import argparse
from hashlib import sha256
from pathlib import Path
import io
import wave
import zipfile

ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / 'Assets/Facas/Facetas/Audio'
SOURCE = AUDIO / 'Exports'
CREDITS = ROOT / 'Content' / 'Credits' / 'Facetas'
BANK = AUDIO / 'Direto' / 'Facetas03.zip'
SHA256 = '24f780b420d1954d9ecf14a75f995a45ef91e8cbde30e5581db3d57db1e97884'
RATE = 48000
MODELS = ('Vortice', 'Dueto', 'Vazante')
CONTACTS = ('Body', 'Stone', 'Metal', 'Wood', 'Glass')
NAMES = {m+a for m in MODELS for a in ('Draw','Inspect')}
NAMES.update(k+n for k in ('SwingL','SwingR',*CONTACTS) for n in ('1','2'))


def read_bank():
    data = BANK.read_bytes()
    if sha256(data).hexdigest() != SHA256:
        raise ValueError('O arquivo não corresponde à mistura Direto aprovada.')
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        files = {k:archive.read('WAV/'+k+'.wav') for k in sorted(NAMES)}
        credits = {k:archive.read(k) for k in ('CREDITOS.txt','fontes.json')}
    for name, blob in files.items():
        with wave.open(io.BytesIO(blob)) as wav:
            if wav.getparams()[:3] != (1, 2, RATE):
                raise ValueError(name)
    return files, credits


def restore(dest, files, credits):
    dest.mkdir(parents=True, exist_ok=True)
    attribution = CREDITS if dest.resolve() == SOURCE else dest
    attribution.mkdir(parents=True, exist_ok=True)
    for k,data in files.items():
        (dest / (k+'.wav')).write_bytes(data)
    for k,data in credits.items():
        (attribution / k).write_bytes(data)


def audition(path, files):
    order = [m+a for m in MODELS for a in ('Draw','Inspect')]
    order += [k+'1' for k in ('SwingL','SwingR',*CONTACTS)]
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path),'wb') as out:
        out.setparams((1,2,RATE,0,'NONE','not compressed'))
        for key in order:
            with wave.open(io.BytesIO(files[key])) as wav:
                out.writeframes(wav.readframes(wav.getnframes()))
            out.writeframes(b'\0\0'*int(RATE*.35))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,default=SOURCE)
    parser.add_argument('--audition',type=Path)
    args = parser.parse_args()
    files, credits = read_bank()
    restore(args.out,files,credits)
    if args.audition:
        audition(args.audition,files)
    print(f'Direto · {len(files)} WAV · {args.out}')

