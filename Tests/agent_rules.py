"""Verifica o encaminhamento das instruções sem iniciar o jogo."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PAGES = ROOT / "Docs/Rules"


def main():
    source = ROOT / "AGENTS.md"
    body = source.read_text(encoding="utf-8")
    errors = []
    if source.stat().st_size > 24 * 1024:
        print("Aviso. Raiz acima de 24 KiB. Rever margem para instruções herdadas.")
    names = {"Animation", "Assets", "Bulk", "Previews", "Development", "Studio", "Interface", "Game", "Sound"}
    names.update(p.stem for p in PAGES.glob("*.md"))
    for name in sorted(names):
        route = f"Docs/Rules/{name}.md"
        if f"]({route})" not in body or not (ROOT / route).is_file():
            errors.append(f"Página ausente ou sem encaminhamento: {route}")
    for path in [source, *PAGES.glob("*.md")]:
        for link in re.findall(r"\]\(([^)]+)\)", path.read_text(encoding="utf-8")):
            target = link.split("#")[0]
            if not target or target.startswith(("http:", "https:", "../AGENTS.md", "../.runtime/")):
                continue
            if not (path.parent / target).exists():
                errors.append(f"{path.name} aponta para ficheiro ausente: {target}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"{source.stat().st_size} bytes, {len(names)} páginas locais encaminhadas")


if __name__ == "__main__":
    main()
