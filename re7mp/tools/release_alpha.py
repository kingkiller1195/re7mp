"""Alpha releases: the names, the short changelog, and the alpha number bump.

(12.54, 4 Dec) The owner: "we should make an auto alpha release ... auto tag, auto pre release and add a small change log, following the naming
conventions and bumping the versions with accordance to whats released or not, allowing playtesters to get instant updates".

The names follow the releases already on GitHub (and what the launcher's updater reads):
    tag    alpha<minor>-<alpha>      alpha12-11      (release "0.12" -> 12)
    title  v<release> alpha <alpha>  v0.12 alpha 11
    flagged pre-release; files: Molded Together Launcher.exe (GitHub shows Molded.Together.Launcher.exe), re7mp.lua, defaults.json, re7mp_probe.lua
The script's RELEASE and ALPHA labels decide the name, so the launcher's check (the script inside an alpha must carry that alpha number) always holds.

    python3 tools/release_alpha.py info                     the labels, tag and title (JSON)
    python3 tools/release_alpha.py notes OUT.md             the short changelog of the newest CHANGELOG entry
    python3 tools/release_alpha.py next --published TAGS    which alpha to build: the script's, or (when that tag is already out) one more; prints it
    python3 tools/release_alpha.py bump N                   sets ALPHA to N in the script, the README lines and the test pins
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "lua" / "re7mp.lua"
CHANGELOG = ROOT / "CHANGELOG.md"
README = ROOT / "README.md"


def labels():
    head = SCRIPT.read_bytes()[:16384].decode("utf-8", "replace")  # the launcher reads the labels from the first 16 KB too
    out = {}
    for key in ("RELEASE", "BUILD", "ALPHA"):
        m = re.search(r'^\s*' + key + r' = "([^"]*)"', head, re.M)
        if not m:
            raise SystemExit(f"{key} label not found in the first 16 KB of {SCRIPT}")
        out[key.lower()] = m.group(1)
    return out


def tag_title(release, alpha):
    minor = release.split(".")[1] if "." in release else release
    return f"alpha{int(minor)}-{int(alpha)}", f"v{release} alpha {int(alpha)}"


def info():
    lab = labels()
    tag, title = tag_title(lab["release"], lab["alpha"])
    return {**lab, "tag": tag, "title": title}


def notes():
    """Every CHANGELOG entry of this alpha (its heading says "**alpha N**"), newest first, short: the build and its numbered headlines (the bold part of each "- **N. ...**" line)."""
    text = CHANGELOG.read_text(encoding="utf-8")
    lab = info()
    want = f"**alpha {int(lab['alpha'])}**"
    out = [f"**{lab['title']}**. Alpha: for playtesters; the launcher's alpha channel updates to it by itself.", ""]
    found = 0
    for part in re.split(r"^## ", text, flags=re.M)[1:]:
        lines = part.splitlines()
        if not lines or not lines[0].startswith("What changed in v") or want not in lines[0]:
            continue
        m = re.match(r"What changed in v([0-9.]+)", lines[0])
        out.append(f"Build {m.group(1) if m else '?'}:")
        for ln in lines[1:]:
            hm = re.match(r"^- \*\*(\d+\.\s*[^*]+?)\*\*", ln)
            if hm:
                out.append(f"- {hm.group(1).strip()}")
        out.append("")
        found += 1
    if found == 0:
        raise SystemExit(f"no CHANGELOG entry says {want}")
    out.append("Full notes: CHANGELOG.md in the repository. Please send `debug.json` (Open data folder) with any bug report.")
    return "\n".join(out) + "\n"


def next_alpha(published):
    lab = info()
    if lab["tag"] not in published:
        return int(lab["alpha"])
    return int(lab["alpha"]) + 1


def bump(n):
    """ALPHA = n in the script (its comment line keeps its history), the README's "alpha N" lines, and the tests that pin the number."""
    n = int(n)
    lab = labels()
    old = int(lab["alpha"])
    if n == old:
        print(f"ALPHA is already {n}")
        return
    s = SCRIPT.read_text(encoding="utf-8")
    s, k = re.subn(r'^(\s*ALPHA = ")' + str(old) + r'(",\s*-- )', lambda m: f'{m.group(1)}{n}{m.group(2)}(alpha {old} released, so this is alpha {n}) ', s, count=1, flags=re.M)
    if k != 1:
        raise SystemExit("could not change the ALPHA line")
    SCRIPT.write_text(s, encoding="utf-8")
    r = README.read_text(encoding="utf-8")
    r = r.replace(f"release 0.{lab['release'].split('.')[1]}, alpha {old}**", f"release 0.{lab['release'].split('.')[1]}, alpha {n}**")
    r = r.replace(f"alpha {old}** (\"v{lab['release']} alpha {old}\"; alpha {old - 1} is already published, and the one after this will be alpha {old + 1})",
                  f"alpha {n}** (\"v{lab['release']} alpha {n}\"; alpha {n - 1} is already published, and the one after this will be alpha {n + 1})")
    README.write_text(r, encoding="utf-8")
    changed = 0
    for t in (ROOT / "tools").glob("lua_smoke*.lua"):
        ts = t.read_text(encoding="utf-8")
        ts2 = ts.replace(f'ALPHA = "{old}"', f'ALPHA = "{n}"').replace(f"alpha == {old},", f"alpha == {n},")
        if ts2 != ts:
            t.write_text(ts2, encoding="utf-8")
            changed += 1
    print(f"ALPHA {old} -> {n} (script, README, {changed} test files)")


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    cmd = argv[1]
    if cmd == "info":
        print(json.dumps(info()))
    elif cmd == "notes":
        text = notes()
        if len(argv) > 2:
            pathlib.Path(argv[2]).write_text(text, encoding="utf-8")
        else:
            sys.stdout.write(text)
    elif cmd == "next":
        published = argv[argv.index("--published") + 1:] if "--published" in argv else []
        print(next_alpha(set(published)))
    elif cmd == "bump":
        bump(argv[2])
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
