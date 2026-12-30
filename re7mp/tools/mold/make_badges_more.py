#!/usr/bin/env python3
"""(13.149) Makes data/badges/more.png, the medallions from kTeamBadges on, from badges.js and badges.html beside this file. Needs only Edge or Chrome (without a window). Less than a minute.

    python tools/mold/make_badges_more.py
"""
import base64, concurrent.futures, math, pathlib, re, struct, subprocess, sys, tempfile, zlib

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from make_surfaces import browser

CELL, EACH = 192, 2


def make(first):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        r = subprocess.run([browser(), "--headless=new", "--disable-gpu", "--no-first-run", "--disable-extensions", "--user-data-dir=" + profile, "--virtual-time-budget=60000", "--dump-dom",
                            (HERE / "badges.html").as_uri() + f"?i={first}&n={EACH}"], capture_output=True, timeout=100)
    m = re.search(rb'<pre id="out">(\d+)\s+([A-Za-z0-9+/=\s]*)</pre>', r.stdout)
    if not m: raise RuntimeError(f"badge {first}: the page gave no picture")
    return int(m.group(1)), [base64.b64decode(x) for x in m.group(2).split()]


def png(rows, w):
    def part(kind, data): return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    raw, before = bytearray(), bytes(w * 4)
    for row in rows:  # each row as the difference to the one above: much smaller
        raw += b"\2" + bytes((a - b) & 255 for a, b in zip(row, before))
        before = row
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, len(rows), 8, 6, 0, 0, 0)) + part(b"IDAT", zlib.compress(bytes(raw), 9)) + part(b"IEND", b"")


if __name__ == "__main__":
    count, cells = make(0)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for _, more in pool.map(make, range(EACH, count, EACH)): cells += more
    assert len(cells) == count and all(len(c) == CELL * CELL * 4 for c in cells)
    empty, rows = bytes(CELL * 4), []
    for top in range(math.ceil(count / 4)):
        four = cells[top * 4:top * 4 + 4]
        for y in range(CELL): rows.append(b"".join(four[i][y * CELL * 4:(y + 1) * CELL * 4] if i < len(four) else empty for i in range(4)))
    file = HERE.parent.parent / "data" / "badges" / "more.png"
    file.write_bytes(png(rows, 4 * CELL))
    print(file.name, count, "badges,", file.stat().st_size // 1024, "KB")
