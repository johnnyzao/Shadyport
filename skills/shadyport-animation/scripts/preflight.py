"""Verifica os ficheiros necessários à preparação, sem executar o jogo."""

import argparse
from pathlib import Path


ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Shadyport.uproject").is_file())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unreal", action="store_true", help="Verificar o projeto e a fila de testes")
    parser.add_argument("--require", action="append", default=[], metavar="FICHEIRO",
                        help="Ficheiro necessário, absoluto ou relativo à raiz. Pode repetir.")
    args = parser.parse_args()
    files = ["AGENTS.md", "Docs/Regras/Estudio.md", "Docs/Regras/Animacao.md",
             "Docs/Regras/Assets.md"]
    if args.unreal:
        files.extend(["Shadyport.uproject", "Docs/Regras/Desenvolvimento.md",
                      "Docs/Regras/Bulk.md", "Docs/Regras/Jogo.md", "Tools/Testar.py"])
    files = list(dict.fromkeys(files + args.require))
    missing = [name for name in files if not (ROOT / name).is_file()]
    for name in missing:
        print(f"Ficheiro em falta: {name}")
    print(f"Ficheiros presentes: {len(files) - len(missing)}/{len(files)}")
    return int(bool(missing))


if __name__ == "__main__":
    raise SystemExit(main())
