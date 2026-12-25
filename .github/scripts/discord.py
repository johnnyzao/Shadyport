"""Tell a Discord channel, in Portuguese, what each pushed commit did.

Reads the GitHub push event and sends one card per commit. English text is
translated by an open model served by Ollama inside the Action; if that fails,
the card goes out in English. With --dry-run it prints the messages instead.
"""

import json
import os
import re
import sys
import time
import urllib.error
import urllib.request
from collections import Counter

MAX_BODY = 1200
CARDS_PER_MESSAGE = 3  # Discord allows 6000 characters per message.
MAX_CARDS = 15
MODEL = os.environ.get("MODEL", "gemma4:12b")
OLLAMA = os.environ.get("OLLAMA_URL", "http://127.0.0.1:11434")
TRAILER = re.compile(r"^(co-authored-by|signed-off-by):", re.IGNORECASE)
COAUTHOR = re.compile(r"^co-authored-by:\s*([^<\n]+?)\s*(?:<([^>\n]*)>)?\s*$", re.IGNORECASE | re.MULTILINE)

# (label, colour, first words of the commit title)
KINDS = [
    ("🔀 Junção", 0x9B8AFB, "merge junta"),
    ("🔧 Correção", 0xF2A33A, "fix fixes repair correct prevent stop restore corrige repara resolve evita impede repõe"),
    ("🗑️ Remoção", 0xE5534B, "remove delete drop retire clean remova retira apaga elimina limpa"),
    ("✨ Novidade", 0x3BA55D, "add give allow introduce create play show bring teach announce mention build put let "
     "adiciona acrescenta integra dá permite deixa cria mostra introduz põe"),
]
CHANGE = ("🔄 Alteração", 0x4C9BE8)

# The first pattern that matches a path names its area.
AREAS = [
    ("🧪 Testes", r"(^|/)Tests/"),
    ("📚 Documentação", r"^Docs/|\.md$"),
    ("🧰 Ferramentas", r"^(Tools|\.github|\.agents|\.claude)/"),
    ("🔊 Som", r"/(Audio|Sounds?)/"),
    ("🚗 Veículos", r"/?(Vehicles?|Fleet)/"),
    ("🔫 Armas", r"/(Weapons?|Grenades|Ammo)/|^Assets/(Weapons|Grenades)/"),
    ("🎒 Equipamento", r"/Equipment/"),
    ("🧍 Personagens", r"/(Characters|People)/"),
    ("🖥️ Interface", r"/(Interface|UI|HUD|Menu)/"),
    ("🗺️ Cenários", r"/(Environments|Maps)/"),
    ("💻 Código", r"^(Source|Config)/"),
]

# (what the co-author's name contains, GitHub account with its picture)
ASSISTANTS = [("claude", "claude"), ("codex", "openai"), ("gemini", "google-gemini"), ("antigravity", "google")]

ENGLISH = set("the and of to for with is are from by its when that this on it now into their they only be not instead".split())
PORTUGUESE = set("o os um uma de do da dos das e em na nas nos para com por que não ao aos à às se mais sem pelo pela quando".split())

PROMPT = """You translate git commit messages of a video game into European Portuguese (pt-PT, Portugal), for the two friends who make the game.

Rules:
- Use the spelling, vocabulary and grammar of Portugal, never of Brazil: "ficheiro", "ecrã", "equipa", "utilizador", "está a carregar" (never "está carregando").
- Write short, natural sentences, the way a Portuguese player would say it. Start the title with a verb in the third person: "Corrige", "Adiciona", "Mostra", "Remove".
- Translate everything the text says and add nothing. Do not turn the meaning around.
- Keep numbers, product names, weapon names, file names and code exactly as they are.
- Keep the paragraphs and the list markers.
- The only English words you may leave are: commit, push, branch, HUD, hotbar, loot, sprint, skill, multiplayer. Translate every other common word.

Glossary (English = Portuguese):
hit = golpe; bone = osso; vest = colete; punch = murro; damage = dano; network test = teste de rede; take, sound take = gravação; reload = recarga; draw a weapon, weapon draw = sacar a arma; car draw, loot draw = sorteio do carro, sorteio do loot; stop X from doing = impedir X de fazer; stow = guardar; swap = trocar de arma; knocked = derrubado; revive = reanimar; crouched = agachado; aim = pontaria; footsteps = passos; spatial sound = som com direção; silenced shot = tiro com silenciador; muffling = abafamento; hood = capô; boot of a car = bagageira; tyre = pneu; hull of a car = carroçaria; armour plate = placa; landing after a jump = aterragem; drop = queda; ledge = beira; match = partida; card = cartão; gesture = gesto; request = pedido.

Answer in JSON with "title" and "body". When there is no body, "body" is an empty string."""

# Approved translations that show the model the tone.
EXAMPLES = [
    (
        "Play spatial weapon reloads for nearby players within 20 metres",
        "",
        "Dá direção ao som das recargas para os jogadores a menos de 20 metros",
        "",
    ),
    (
        "Give damage taken its own three sounds and repair the damage network test",
        "Every hit the player takes plays bone, vest or punch at random, never the same twice in a row. The victim no "
        "longer hears the body impact on top of it, while the other players still do.",
        "Dá três sons próprios ao dano sofrido e repara o teste de rede do dano",
        "Cada golpe que o jogador sofre toca osso, colete ou murro ao acaso, nunca o mesmo duas vezes seguidas. A vítima "
        "deixa de ouvir por cima o impacto no corpo, mas os outros jogadores continuam a ouvi-lo.",
    ),
    (
        "Keep the crouched camera still when the player reloads behind cover",
        "",
        "Mantém a câmara parada quando o jogador recarrega agachado atrás de cobertura",
        "",
    ),
]


def cut(text, limit):
    return text if len(text) <= limit else text[: limit - 1].rstrip() + "…"


def request_json(url, data=None, headers=None, timeout=20):
    request = urllib.request.Request(
        url,
        data=None if data is None else json.dumps(data).encode(),
        headers={"Content-Type": "application/json", "User-Agent": "commit-notifier/1.0", **(headers or {})},
    )
    with urllib.request.urlopen(request, timeout=timeout) as response:
        return json.loads(response.read() or b"null")


def split_message(message):
    lines = [l for l in message.strip().splitlines() if not TRAILER.match(l.strip())]
    title = lines[0].strip() if lines else ""
    # Commit bodies are wrapped at a fixed width; join them back into paragraphs.
    body = "\n".join(lines[1:]).strip()
    body = re.sub(r"(?<!\n)\n(?![\n\-*]|\s|\d+\.)", " ", body)
    return title or "(sem mensagem)", body


def is_english(text):
    words = re.findall(r"[a-zà-ú]+", text.lower())
    english = sum(w in ENGLISH for w in words)
    portuguese = sum(w in PORTUGUESE or bool(re.search(r"[ãõçáéíóúâêô]", w)) for w in words)
    return english >= portuguese


def conversation(title, body):
    def pack(title, body):
        return json.dumps({"title": title, "body": body}, ensure_ascii=False)

    messages = [{"role": "system", "content": PROMPT}]
    for title_en, body_en, title_pt, body_pt in EXAMPLES:
        messages.append({"role": "user", "content": pack(title_en, body_en)})
        messages.append({"role": "assistant", "content": pack(title_pt, body_pt)})
    return [*messages, {"role": "user", "content": pack(title, body)}]


class Translator:
    """Loads the model only when the push has English text."""

    def __init__(self):
        self.ready = None
        self.deadline = time.monotonic() + 40 * 60  # The rest goes out in English, before the job times out.

    def load(self):
        for _ in range(30):
            try:
                request_json(f"{OLLAMA}/api/version")
                break
            except OSError:
                time.sleep(2)
        request_json(f"{OLLAMA}/api/pull", {"model": MODEL, "stream": False}, timeout=1200)

    def translate(self, title, body):
        if self.ready is False or time.monotonic() > self.deadline or not is_english(f"{title}\n{body}"):
            return title, body
        try:
            if self.ready is None:
                self.ready = False
                self.load()
                self.ready = True
            answer = request_json(
                f"{OLLAMA}/api/chat",
                {
                    "model": MODEL,
                    "stream": False,
                    "think": False,
                    "options": {"temperature": 0, "num_ctx": 4096, "num_predict": 1500},
                    "format": {
                        "type": "object",
                        "properties": {"title": {"type": "string"}, "body": {"type": "string"}},
                        "required": ["title", "body"],
                    },
                    "messages": conversation(title, body),
                },
                timeout=600,
            )
            result = json.loads(answer["message"]["content"])
            new_title, new_body = result["title"].strip(), result["body"].strip()
            if not new_title or (body and not new_body):
                raise ValueError("empty translation")
            return new_title, new_body if body else ""
        except (OSError, ValueError, KeyError, TypeError) as error:
            print(f"::warning::Sent in English, the translation failed: {error}")
            return title, body


def commit_details(sha):
    """Files, lines and picture; the push event of an Action does not carry them."""
    api, repository = os.environ.get("GITHUB_API_URL"), os.environ.get("GITHUB_REPOSITORY")
    if not (api and repository):
        return {}
    try:
        return request_json(
            f"{api}/repos/{repository}/commits/{sha}?per_page=300",
            headers={"Authorization": f"Bearer {os.environ.get('GITHUB_TOKEN', '')}"},
        )
    except (OSError, ValueError) as error:
        print(f"::warning::No details for {sha[:8]}: {error}")
        return {}


def kind_of(title):
    word = (re.findall(r"[a-zà-ú]+", title.lower()) or [""])[0]
    for label, colour, words in KINDS:
        if word in words.split():
            return label, colour
    return CHANGE


def areas_of(paths):
    count = Counter()
    for path in paths:
        for label, pattern in AREAS:
            if re.search(pattern, path):
                count[label] += 1
                break
    return [label for label, _ in count.most_common(4)]


def coauthors_of(message):
    """Names for the card, and the picture of the first AI among them."""
    names, picture = [], None
    for name, _ in COAUTHOR.findall(message):
        account = next((a for key, a in ASSISTANTS if key in name.lower()), None)
        entry = f"{'🤖' if account else '🧑'} {name}"
        if entry not in names:
            names.append(entry)
        if account and not picture:
            picture = f"https://github.com/{account}.png?size=64"
    return names, picture


def card(commit, branch, translator):
    original, body = split_message(commit["message"])
    details = commit_details(commit["id"])
    title, body = translator.translate(original, body)
    label, colour = kind_of(original)
    login = (details.get("author") or {}).get("login") or commit["author"].get("username")
    names, picture = coauthors_of(commit["message"])

    fields = []
    files = [f["filename"] for f in details.get("files", [])]
    if files:
        stats = details["stats"]
        many = "+" if len(files) >= 300 else ""
        fields.append({
            "name": "📊 Alterações",
            "value": f"{len(files)}{many} ficheiro{'' if len(files) == 1 else 's'}\n"
                     f"`+{stats['additions']}` `−{stats['deletions']}` linhas",
            "inline": True,
        })
    areas = areas_of(files)
    if areas:
        fields.append({"name": "🧩 Áreas", "value": "\n".join(areas), "inline": True})
    if names:
        fields.append({"name": "🤝 Coautoria", "value": cut("\n".join(names), 300), "inline": True})

    author = {"name": f"{login or commit['author']['name']}  ·  {label}"}
    result = {
        "title": cut(title, 256),
        "url": commit["url"],
        "description": cut(body, MAX_BODY),
        "color": colour,
        "author": author,
        "fields": fields,
        "footer": {"text": f"{cut(branch, 80)}  ·  {commit['id'][:8]}"},
        "timestamp": commit["timestamp"],
    }
    if login:
        author["url"] = f"https://github.com/{login}"
        author["icon_url"] = f"https://github.com/{login}.png?size=64"
        result["thumbnail"] = {"url": f"https://github.com/{login}.png?size=160"}
    if picture:
        result["footer"]["icon_url"] = picture
    return result


def build(event):
    branch = event["ref"].removeprefix("refs/heads/")
    # "distinct" is false for commits already announced on another branch.
    commits = [c for c in event["commits"] if c.get("distinct", True)]
    translator = Translator()
    cards = [card(c, branch, translator) for c in commits[-MAX_CARDS:]]
    messages = [
        {"embeds": cards[i : i + CARDS_PER_MESSAGE], "allowed_mentions": {"parse": []}}
        for i in range(0, len(cards), CARDS_PER_MESSAGE)
    ]
    if messages:
        # One mention per push, so everyone who sees the channel gets a notification.
        # The spoiler bars cover the word and Discord still notifies.
        first, count = messages[0], len(commits)
        news = "1 novo commit" if count == 1 else f"{count} novos commits"
        first["content"] = f"🚀 **{news}** em `{cut(branch.replace('`', ''), 80)}` ||@everyone||"
        first["allowed_mentions"] = {"parse": ["everyone"]}
        if count > len(cards):
            first["content"] += f"\nAqui estão os últimos {len(cards)}. Todos: <{event['compare']}>"
    return messages


def send(url, message):
    request = urllib.request.Request(
        url,
        data=json.dumps(message).encode(),
        headers={"Content-Type": "application/json", "User-Agent": "commit-notifier/1.0"},
    )
    for _ in range(5):
        try:
            urllib.request.urlopen(request, timeout=20).close()
            return
        except urllib.error.HTTPError as error:
            # Never print the address: whoever has it can post in the channel.
            if error.code != 429 and error.code < 500:
                sys.exit(f"Discord refused the message: HTTP {error.code} {error.read().decode()}")
            time.sleep(min(float(error.headers.get("Retry-After") or 2), 30))
    sys.exit("Discord did not accept the message after 5 attempts.")


def main():
    dry_run = "--dry-run" in sys.argv
    url = os.environ.get("DISCORD_WEBHOOK", "").strip()
    if not url and not dry_run:
        print("::warning::The DISCORD_WEBHOOK secret is missing; nothing was sent.")
        return
    with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as file:
        messages = build(json.load(file))
    if dry_run:
        print(json.dumps(messages, indent=2, ensure_ascii=False))
        return
    for message in messages:
        send(url, message)
    print(f"{len(messages)} message(s) sent.")


if __name__ == "__main__":
    main()
