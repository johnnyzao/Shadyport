"""Tell a Discord channel what each pushed commit did.

Reads the GitHub push event and sends one card per commit. With --dry-run it
prints the messages instead of sending them.
"""

import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

COLOUR = 0xE0A030
MAX_TITLE = 256
MAX_BODY = 1500
CARDS_PER_MESSAGE = 3  # Discord allows 6000 characters per message.
MAX_CARDS = 15
TRAILER = re.compile(r"^(co-authored-by|signed-off-by):", re.IGNORECASE)


def cut(text, limit):
    return text if len(text) <= limit else text[: limit - 1].rstrip() + "…"


def split_message(message):
    lines = [l for l in message.strip().splitlines() if not TRAILER.match(l.strip())]
    title = lines[0].strip() if lines else "(no message)"
    # Commit bodies are wrapped at a fixed width; join them back into paragraphs.
    body = "\n".join(lines[1:]).strip()
    body = re.sub(r"(?<!\n)\n(?![\n\-*]|\s|\d+\.)", " ", body)
    return title, body


def changed_files(sha):
    """Count the files of a commit; the push event of an Action does not list them."""
    api, repository = os.environ.get("GITHUB_API_URL"), os.environ.get("GITHUB_REPOSITORY")
    if not (api and repository):
        return ""
    request = urllib.request.Request(
        f"{api}/repos/{repository}/commits/{sha}?per_page=100",
        headers={"Authorization": f"Bearer {os.environ.get('GITHUB_TOKEN', '')}"},
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            count = len(json.load(response).get("files", []))
            more = "+" if 'rel="next"' in (response.headers.get("Link") or "") else ""
    except (OSError, ValueError) as error:
        print(f"::warning::No file count for {sha[:8]}: {error}")
        return ""
    return f"{count}{more} file{'' if count == 1 else 's'} changed"


def card(commit, branch):
    title, body = split_message(commit["message"])
    details = [branch, commit["id"][:8], changed_files(commit["id"])]
    footer = " · ".join(filter(None, details))
    return {
        "title": cut(title, MAX_TITLE),
        "url": commit["url"],
        "description": cut(body, MAX_BODY),
        "color": COLOUR,
        "author": {"name": cut(commit["author"]["name"], 100)},
        "footer": {"text": cut(footer, 300)},
        "timestamp": commit["timestamp"],
    }


def build(event):
    branch = event["ref"].removeprefix("refs/heads/")
    # "distinct" is false for commits already announced on another branch.
    commits = [c for c in event["commits"] if c.get("distinct", True)]
    cards = [card(c, branch) for c in commits[-MAX_CARDS:]]
    messages = [
        {"embeds": cards[i : i + CARDS_PER_MESSAGE], "allowed_mentions": {"parse": []}}
        for i in range(0, len(cards), CARDS_PER_MESSAGE)
    ]
    if messages:
        # One mention per push, so everyone who sees the channel gets a notification.
        first = messages[0]
        first["content"] = "@everyone"
        first["allowed_mentions"] = {"parse": ["everyone"]}
        hidden = len(commits) - len(cards)
        if hidden:
            first["content"] += f" {hidden} earlier commits not shown: <{event['compare']}>"
    return messages


def send(url, message):
    request = urllib.request.Request(
        url,
        data=json.dumps(message).encode(),
        headers={"Content-Type": "application/json", "User-Agent": "commit-notifier/1.0"},
    )
    for attempt in range(5):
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
    with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as file:
        messages = build(json.load(file))
    if "--dry-run" in sys.argv:
        print(json.dumps(messages, indent=2))
        return
    url = os.environ.get("DISCORD_WEBHOOK", "").strip()
    if not url:
        print("::warning::The DISCORD_WEBHOOK secret is missing; nothing was sent.")
        return
    for message in messages:
        send(url, message)
    print(f"{len(messages)} message(s) sent.")


if __name__ == "__main__":
    main()
