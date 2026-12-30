#!/usr/bin/env python3
"""(13.143) Makes the surfaces of the launcher's dark look: data/mold/*, from surfaces.html, lib.js, stickers.js and tape.js beside this file. Needs Edge or Chrome (without a window). About 20 seconds.

    python tools/mold/make_surfaces.py [name ...]        without names: all of them
"""
import base64, concurrent.futures, os, pathlib, re, shutil, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).resolve().parent
OUT = HERE.parent.parent / "data" / "mold"
PAGE = (HERE / "surfaces.html").read_text(encoding="utf-8")
NAMES = re.findall(r"^ (\w+):\(\)=>", PAGE, re.M)
JPG = re.findall(r"'(\w+)'", re.search(r"const JPG=\[(.*?)\]", PAGE).group(1))


def browser():
    for p in (os.environ.get("BROWSER_EXE", ""), r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", r"C:\Program Files\Google\Chrome\Application\chrome.exe"):
        if p and os.path.exists(p): return p
    for n in ("microsoft-edge", "google-chrome", "chromium"):
        if shutil.which(n): return shutil.which(n)
    raise SystemExit("No Edge or Chrome found: set BROWSER_EXE.")


def make(name):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:  # a fresh one each time: with an old one it can hang
        r = subprocess.run([browser(), "--headless=new", "--disable-gpu", "--no-first-run", "--disable-extensions", "--user-data-dir=" + profile, "--virtual-time-budget=20000", "--dump-dom",
                            (HERE / "surfaces.html").as_uri() + "?s=" + name], capture_output=True, timeout=55)
    m = re.search(rb'<pre id="out">([A-Za-z0-9+/=]+)</pre>', r.stdout)
    if not m: raise RuntimeError(name + ": the page gave no picture")
    data = base64.b64decode(m.group(1))
    (OUT / (name + (".jpg" if name in JPG else ".png"))).write_bytes(data)
    return f"{name}: {len(data) // 1024} KB"


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for line in pool.map(make, sys.argv[1:] or NAMES): print(line)
