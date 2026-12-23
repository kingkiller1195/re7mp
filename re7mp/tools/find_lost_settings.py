"""Find settings of lua/re7mp.lua that are read but never set, because they stand behind a comment.

Why (13.50, 23 Dec): 13.37 put a comment in the middle of a line of the prop sync's settings, so everything after
it on that line (FOLLOW_MAX = 8, AFTER_S = 1.0 ...) became part of the comment. The first prop compared a number with
nil, the pcall around it hid the error, and the prop sync was dead for twelve builds. The garage car had the same.

Lists every  NAME = value,  inside a comment whose NAME (capitals) is read somewhere in the code (x.NAME) and set nowhere.

    python3 tools/find_lost_settings.py lua/re7mp.lua
"""
import re
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "lua/re7mp.lua"
code, comments = [], []
for number, line in enumerate(open(path, encoding="utf-8"), 1):
    cut, quote, i = None, None, 0
    while i < len(line):  # the first -- that is not inside a string
        c = line[i]
        if quote:
            if c == "\\":
                i += 1
            elif c == quote:
                quote = None
        elif c in "\"'":
            quote = c
        elif line.startswith("--", i):
            cut = i
            break
        i += 1
    code.append(line[:cut] if cut is not None else line)
    if cut:
        comments.append((number, line[cut:]))
text = "\n".join(code)
read = set(re.findall(r"\.([A-Z][A-Z0-9_]{2,})\b", text))
written = set(re.findall(r"\b([A-Z][A-Z0-9_]{2,})\s*=(?!=)", text))
for names in re.findall(r"^((?:\s*[\w.]+\s*,)*\s*[\w.]+)\s*=(?!=)", text, re.M):  # X.A, X.B = 1, 2
    written |= set(re.findall(r"\b([A-Z][A-Z0-9_]{2,})\b", names))
for names in re.findall(r"\bend\s+((?:[\w.]+\s*,\s*)+[\w.]+)\s*=(?!=)", text):
    written |= set(re.findall(r"\b([A-Z][A-Z0-9_]{2,})\b", names))
bad = 0
for number, comment in comments:
    for name in re.findall(r"\b([A-Z][A-Z0-9_]{2,}) = [^,]+,", comment):
        if name in read and name not in written:
            bad += 1
            print(f"line {number}: {name} is only set inside a comment")
print("settings hidden in comments:", bad)
sys.exit(1 if bad else 0)
