"""Reconstruct a board-game request or verify the archived 2.5D request."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

ARCHIVE = Path(__file__).resolve().parent
BRIEFS = ARCHIVE.parent
RULES = ARCHIVE / "board-v1"
GAMES = BRIEFS.parent / "games"
RECONSTRUCTED_HASHES = {
    "floe-post": "c53af32f88f3621df284ad5384f5c7bfcfa1d23daf3e772b5798d9c4464cb17b",
    "chime-grove": "631aedd907eb75c073f1fdadf531a608d0117fbc7feac4f9e995841cd1c08846",
}


def reconstruct(slug):
    record = json.loads((GAMES / slug / "creation.json").read_text(encoding="utf-8"))
    if slug == "gust-and-gable":
        request = (ARCHIVE / slug / "request.txt").read_bytes()
        if hashlib.sha256(request).hexdigest() != record["request_sha256"]:
            raise ValueError("The archived author request changed")
        concept = (BRIEFS / f"{slug}.txt").read_bytes().rstrip(b"\n")
        if not request.endswith(concept) or hashlib.sha256(concept).hexdigest() != record["concept_sha256"]:
            raise ValueError("The orchard brief differs from the archived request")
        rules = request.split(b"\n", 1)[1].removesuffix(b"\n\nGame concept from the user:\n" + concept)
        if hashlib.sha256(rules).hexdigest() != record["skill_sha256"]:
            raise ValueError("Archived 2.5D instructions differ from the recorded skill")
        return request
    if record["contract"] != 1 or record["repair"]:
        raise ValueError(f"Unexpected contract or repair in the {slug} record")
    brief = (BRIEFS / f"{slug}.txt").read_text(encoding="utf-8").strip()
    if brief != record["concept"]:
        raise ValueError(f"The {slug} brief differs from the recorded concept")

    rules = "\n\n".join(
        (RULES / name).read_text(encoding="utf-8")
        for name in ("SKILL.md", "contract.md", "critique.md")
    )
    if hashlib.sha256(rules.encode()).hexdigest() != record["skill_sha256"]:
        raise ValueError(f"Archived rules differ from the {slug} skill hash")

    # Preserve the initial author() wrapper and whitespace from revision bb8f11f.
    prompt = (
        "Embedded generation request. You are the cartridge author. Do not use tools, inspect files, "
        "execute commands or ask questions. Return only the four file sections.\n" + rules
        + "\n\nGame concept from the user:\n" + brief
    ).encode("utf-8")
    if hashlib.sha256(prompt).hexdigest() != RECONSTRUCTED_HASHES[slug]:
        raise ValueError(f"Unexpected change to the reconstructed {slug} request")
    return prompt


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("slug", choices=[*RECONSTRUCTED_HASHES, "gust-and-gable"])
    try:
        sys.stdout.buffer.write(reconstruct(cli.parse_args().slug))
    except (KeyError, ValueError, OSError) as error:
        cli.error(str(error))
