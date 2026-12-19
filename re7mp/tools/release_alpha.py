"""Alpha releases: the names, the short changelog, and the alpha number bump.

(12.54, 4 Dec) The owner: "we should make an auto alpha release ... auto tag, auto pre release and add a small change log, following the naming
conventions and bumping the versions with accordance to whats released or not, allowing playtesters to get instant updates".

The names follow the releases already on GitHub (and what the launcher's updater reads):
    tag    alpha<minor>-<alpha>      alpha12-11      (release "0.12" -> 12)
    title  v<release> alpha <alpha>  v0.12 alpha 11
    flagged pre-release; files: Molded Together Launcher.exe (GitHub shows Molded.Together.Launcher.exe), re7mp.lua, defaults.json, re7mp_probe.lua
The script's RELEASE and ALPHA labels decide the name, so the launcher's check (the script inside an alpha must carry that alpha number) always holds.

    python3 tools/release_alpha.py info                     the labels, tag and title (JSON)
    python3 tools/release_alpha.py notes OUT.md             the release notes: this release's section of RELEASE_NOTES.md, plus the credits
    python3 tools/release_alpha.py next --published TAGS    which alpha to build: the script's, or (when that tag is already out) one more; prints it
    python3 tools/release_alpha.py bump N                   sets ALPHA to N in the script, the README lines and the test pins
    python3 tools/release_alpha.py bump 0                   (12.177) the STABLE release of this number: tag beta12, title v0.12, not a pre-release
    python3 tools/release_alpha.py bump 1 --release 0.13    the first alpha of the next release (RELEASE in the script and kReleaseVersion in src/version.hpp too)
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "lua" / "re7mp.lua"
CHANGELOG = ROOT / "CHANGELOG.md"
NOTES = ROOT / "RELEASE_NOTES.md"
# (12.62, 5 Dec, the owner: "when writing patch notes for alpha and stable releases dont credit molded together or mention them but mention croissant, the creator since he has helped
# probe the engine and give us info ... keep the patch notes concise and detailed but dont split into 12.61 and 12.62, bring it all together in a few bullet points")
# The notes come from RELEASE_NOTES.md alone (one short section per release, "## <title>"), never from the developer CHANGELOG; a section that names the other mod is refused.
BANNED = ("molded together", "moldedtogether", "molded-together", "coop-re7")
CREDITS = "Thanks to **Croissant** for probing the RE Engine with us and sharing what he found."
README = ROOT / "README.md"
VERSION = ROOT / "src" / "version.hpp"


def labels():
    head = SCRIPT.read_bytes()[:16384].decode("utf-8", "replace")  # the launcher reads the labels from the first 16 KB too
    out = {}
    for key in ("RELEASE", "BUILD", "ALPHA"):
        m = re.search(r'^\s*' + key + r' = "([^"]*)"', head, re.M)
        if not m:
            raise SystemExit(f"{key} label not found in the first 16 KB of {SCRIPT}")
        out[key.lower()] = m.group(1)
    return out


def build_fits(release, build):
    """(13.1, the owner: "12.xxx was v0.12 and v0.13 alpha should be 13.xxxx") The script's build number starts with the release's number: v0.13 -> 13.x."""
    return build.split(".")[0] == release.split(".")[-1]


def tag_title(release, alpha):
    minor = release.split(".")[1] if "." in release else release
    if int(alpha) == 0:  # (12.177) ALPHA = "0" is the normal release: named like the ones before it (beta11, "v0.11")
        return f"beta{int(minor)}", f"v{release}"
    return f"alpha{int(minor)}-{int(alpha)}", f"v{release} alpha {int(alpha)}"


def info():
    lab = labels()
    if not build_fits(lab["release"], lab["build"]):
        raise SystemExit(f"the build is {lab['build']} but the release is v{lab['release']}: the build must start with {lab['release'].split('.')[-1]}.")
    tag, title = tag_title(lab["release"], lab["alpha"])
    return {**lab, "tag": tag, "title": title, "stable": int(lab["alpha"]) == 0}


def notes():
    """This release's section of RELEASE_NOTES.md (heading "## <title>", e.g. "## v0.12 alpha 16"), then the credits. Refused when the section is missing or names the other mod."""
    lab = info()
    want = lab["title"]
    text = NOTES.read_text(encoding="utf-8") if NOTES.exists() else ""
    body = None
    for part in re.split(r"^## ", text, flags=re.M)[1:]:
        head, _, rest = part.partition("\n")
        if head.strip() == want:
            body = rest.strip()
            break
    if not body:
        raise SystemExit(f"RELEASE_NOTES.md has no section '## {want}': write the release notes first")
    low = body.lower()
    for word in BANNED:
        if word in low:
            raise SystemExit(f"the notes for {want} name '{word}': the release notes never mention the other mod (credit Croissant instead)")
    first = f"**{want}**. The stable release." if lab["stable"] else f"**{want}**. Alpha: for playtesters; the launcher's alpha channel updates to it by itself."
    out = [first, "", body, "", CREDITS, "",
           "Please send `debug.json` (Open data folder) with any bug report."]
    return "\n".join(out) + "\n"


def next_alpha(published):
    lab = info()
    if lab["tag"] not in published:
        return int(lab["alpha"])
    return int(lab["alpha"]) + 1


def bump(n, release=None):
    """ALPHA = n in the script (its comment line keeps its history), the README's version lines, and the tests that pin the number. n = 0 is the normal release.
    release: the new release number, when it changes (the first alpha after a normal release)."""
    n = int(n)
    lab = labels()
    old, old_rel = int(lab["alpha"]), lab["release"]
    rel = release or old_rel
    if n == old and rel == old_rel:
        print(f"already {tag_title(rel, n)[1]}")
        return
    if old == 0 and rel == old_rel:
        raise SystemExit(f"v{old_rel} is the normal release: its next alpha needs a new release number (bump 1 --release X)")
    was, now = tag_title(old_rel, old)[1], tag_title(rel, n)[1]
    s = SCRIPT.read_text(encoding="utf-8")
    s, k = re.subn(r'^(\s*ALPHA = ")' + str(old) + r'(",\s*-- )', lambda m: f'{m.group(1)}{n}{m.group(2)}({was} released, so this is {now}) ', s, count=1, flags=re.M)
    if k != 1:
        raise SystemExit("could not change the ALPHA line")
    if rel != old_rel:
        s, k = re.subn(r'^(\s*RELEASE = ")' + re.escape(old_rel) + '"', lambda m: f'{m.group(1)}{rel}"', s, count=1, flags=re.M)
        if not build_fits(rel, lab["build"]):  # (13.1) a new release starts its builds again: 13.1, 14.1 ... (data/re7mp/defaults.json by hand)
            s = re.sub(r'^(\s*BUILD = ")[^"]*"', lambda m: f'{m.group(1)}{rel.split(".")[-1]}.1"', s, count=1, flags=re.M)
        v = VERSION.read_text(encoding="utf-8")
        v, k2 = re.subn(r'(kReleaseVersion = ")' + re.escape(old_rel) + '"', lambda m: f'{m.group(1)}{rel}"', v, count=1)
        if k != 1 or k2 != 1:
            raise SystemExit("could not change the release number")
        VERSION.write_text(v, encoding="utf-8")
    SCRIPT.write_text(s, encoding="utf-8")
    r = README.read_text(encoding="utf-8")
    r, k = re.subn(r"This one is \*\*v[^*]*\*\*", f"This one is **{now}**", r)
    r, k2 = re.subn(r"this tree is \*\*v[^*]*\*\*", f"this tree is **{now}**", r)
    if k != 1 or k2 != 1:
        raise SystemExit("could not change the README's version lines")
    README.write_text(r, encoding="utf-8")
    changed = 0
    for t in (ROOT / "tools").glob("lua_smoke*.lua"):
        ts = t.read_text(encoding="utf-8")
        ts2 = ts.replace(f'ALPHA = "{old}"', f'ALPHA = "{n}"').replace(f"alpha == {old},", f"alpha == {n},").replace(f'RELEASE = "{old_rel}"', f'RELEASE = "{rel}"')
        if ts2 != ts:
            t.write_text(ts2, encoding="utf-8")
            changed += 1
    print(f"{was} -> {now} (script, README, {changed} test files)")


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
        bump(argv[2], argv[argv.index("--release") + 1] if "--release" in argv else None)
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
