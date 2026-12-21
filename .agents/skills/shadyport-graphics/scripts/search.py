"""Pesquisa local por qualquer termo no caminho, sem abrir nem alterar assets."""
from argparse import ArgumentParser
from pathlib import Path
from unicodedata import normalize


def key(value):
    return "".join(c for c in normalize("NFD", str(value).casefold()) if c.isalnum())


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("termos", nargs="+")
    terms = [key(t) for t in parser.parse_args().termos]
    if not all(terms):
        parser.error("Indica palavras ou números.")
    root = Path(__file__).resolve().parents[4]
    for folder in ("Assets", "Content"):
        base = root / folder
        if not base.is_dir():
            parser.error(f"Pasta indisponível: {base}")
        matches = sorted(p.relative_to(root) for p in base.rglob("*")
                         if p.is_file() and any(t in key(p.relative_to(base)) for t in terms))
        print(f"{folder}: {len(matches)}")
        for path in matches:
            print(path.as_posix())


if __name__ == "__main__":
    main()
