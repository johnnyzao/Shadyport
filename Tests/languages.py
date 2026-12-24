"""Checks that the interface source is in English and that every text has European Portuguese.

Run: python Tests/languages.py
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source/Shadyport"
TABLE = SOURCE / "Core/ShadyportPortuguese.inl"
LITERAL = re.compile(r'TEXT\("((?:[^"\\]|\\.)*)"\)')
ENTRY = re.compile(r'^\{TEXT\("((?:[^"\\]|\\.)*)"\),TEXT\("((?:[^"\\]|\\.)*)"\)\},$')
VALUE = re.compile(r"%[-+0-9.]*(?:lld|[a-zA-Z])")
ACCENT = re.compile(r"[áàâãçéêíóôõúÁÀÂÃÇÉÊÍÓÔÕÚ]|1\.ª")
# Everyday words that only Portuguese uses, for captions without accents.
WORDS = re.compile(r"\b(?:com|para|uma|sem|mais|entrar|voltar|sair|sala|carro|arma|armas|jogo|jogar|"
                   r"jogador|partida|mala|escolhe|guardar|abrir|fechar|ligar|novo|nova|lugar)\b", re.I)
# Language names are always shown in their own language.
ALLOWED = {"Português"}

errors, english = [], {}
for number, line in enumerate(TABLE.read_text(encoding="utf-8").splitlines(), 1):
    if not line.strip() or line.startswith("//"):
        continue
    entry = ENTRY.match(line)
    if not entry:
        errors.append(f"{TABLE.name}:{number} invalid entry")
        continue
    source, local = entry.groups()
    if source in english:
        errors.append(f"{TABLE.name}:{number} duplicate {source!r}")
    if VALUE.findall(source) != VALUE.findall(local):
        errors.append(f"{TABLE.name}:{number} different values in {source!r}")
    english[source] = number

literals = set()
for path in sorted([*SOURCE.rglob("*.cpp"), *SOURCE.rglob("*.h")]):
    if "Tests" in path.parts:
        continue
    for number, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        for text in LITERAL.findall(line):
            literals.update((text, text.strip()))
            literals.update(part.strip() for part in re.split(r"  +[·/]?|·|:$", text))
            if text in ALLOWED or "/" in text and " " not in text or "UE_LOG" in line or "BICA | Desde F" in text:
                continue
            if ACCENT.search(text) or (" " in text.strip() and WORDS.search(text)):
                errors.append(f"{path.relative_to(ROOT).as_posix()}:{number} Portuguese in the source: {text!r}")

# The signs over the doors of the TestZone town live in its plan, not in a TEXT literal.
PLAN = SOURCE / "Visuals/ShadyportTestTownPlan.inl"
for number, line in enumerate(PLAN.read_text(encoding="utf-8").splitlines(), 1):
    sign = re.match(r'TOWN_ROOM\("([^"]+)"', line)
    if sign:
        literals.add(sign[1])
        if sign[1] not in english:
            errors.append(f"{PLAN.name}:{number} sign without Portuguese: {sign[1]!r}")

for text, number in english.items():
    # "%s + click", "%d items" and "Code copied to share: %s" are joined in code.
    if text not in literals and re.sub(r"^%[sd] | %s$", "", text) not in literals:
        errors.append(f"{TABLE.name}:{number} no longer used: {text!r}")

print("\n".join(errors))
print(f"{'FAIL' if errors else 'PASS'} {len(english)} texts, {len(errors)} problems")
sys.exit(bool(errors))
