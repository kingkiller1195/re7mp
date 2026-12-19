#!/usr/bin/env python3
"""Builds HANDOFF.md: one file to paste at the top of every prompt to the stand-in assistant.

It puts together, in this order:
  1. docs/JUNIOR_BRIEF.md     - the rules and the map of the code (rarely changes)
  2. the current build         - BUILD / ALPHA read from lua/re7mp.lua
  3. docs/HANDOFF_NOTES.md     - the senior's notes: what was just found, what to do next, what not to touch
  4. the newest release notes  - the last N blocks of RELEASE_NOTES.md
  5. recent commits            - git log (subjects only)
  6. open tracker items        - the unticked "- [ ]" lines of docs/RE7_CHAPTERS.md (the owner's chapter list)

Usage:  python tools/handoff.py [--notes 3] [--commits 8] [--out HANDOFF.md]
Only the standard library is used. Nothing is sent anywhere; the file is written next to the repo.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    p = os.path.join(ROOT, rel)
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def build_label():
    head = (read("lua/re7mp.lua") or "")[:20000]
    b = re.search(r'BUILD = "([^"]+)"', head)
    a = re.search(r'ALPHA = "?(\d+)"?', head)
    return (b.group(1) if b else "?"), (a.group(1) if a else "?")


def release_blocks(n):
    text = read("RELEASE_NOTES.md") or ""
    parts = re.split(r"(?m)^(?=## )", text)
    blocks = [p.strip() for p in parts if p.startswith("## ")]
    return "\n\n".join(blocks[:n])


def commits(n):
    try:
        out = subprocess.run(["git", "-C", ROOT, "log", "--format=%h %s", "-n", str(n)],
                             capture_output=True, text=True, timeout=20)
        return out.stdout.strip()
    except Exception as e:  # git missing: the rest still works
        return "(git log unavailable: %s)" % e


def open_items():
    text = read("docs/RE7_CHAPTERS.md")
    if not text:
        return "(docs/RE7_CHAPTERS.md not found)"
    out, section = [], None
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("**") and s.endswith("**"):
            section = s.strip("*").strip()
            continue
        if s.startswith("- [ ]"):
            if section:
                out.append("### " + section)
                section = None
            out.append(s.replace("\\*", "*"))
    return "\n".join(out) if out else "(no open items)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--notes", type=int, default=3, help="how many release-note blocks")
    ap.add_argument("--commits", type=int, default=8, help="how many commits")
    ap.add_argument("--out", default="HANDOFF.md")
    a = ap.parse_args()

    build, alpha = build_label()
    brief = read("docs/JUNIOR_BRIEF.md") or "(docs/JUNIOR_BRIEF.md missing)"
    notes = read("docs/HANDOFF_NOTES.md") or "(no senior notes yet)"
    doc = "\n\n".join([
        brief.strip(),
        "---\n\n# Current state\n\nBuild **%s**, alpha **%s**, branch `alpha`." % (build, alpha),
        "# Senior's notes (read these first)\n\n" + notes.strip(),
        "# Latest release notes\n\n" + release_blocks(a.notes),
        "# Recent commits\n\n```\n" + commits(a.commits) + "\n```",
        "# Open items from the owner's tracker\n\n" + open_items(),
    ]) + "\n"
    out = os.path.join(ROOT, a.out) if not os.path.isabs(a.out) else a.out
    with open(out, "w", encoding="utf-8") as f:
        f.write(doc)
    print("wrote %s (%d characters, about %d tokens)" % (out, len(doc), len(doc) // 4))
    return 0


if __name__ == "__main__":
    sys.exit(main())
