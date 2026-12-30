#!/usr/bin/env python3
"""(13.140) A CREATOR'S PASS for one Steam account, made on the owner's own computer.

    py -3.12 tools/make_pass.py <private key file> <SteamID64> re8        the creator of RE8 co-op
    py -3.12 tools/make_pass.py <private key file> <SteamID64> creator    the creator of this mod
    py -3.12 tools/make_pass.py <private key file> <SteamID64> tester     a tester (13.152): every badge, the title "Tester" and a silver star

Prints the 128 letters and digits that go into re7mp_creator.txt (a tester's: re7mp_tester.txt) beside that player's launcher. The key file: PEM, Windows' own (ECS2, base64), or the key as 64 hex digits. It must be the key whose public half is in
src/creator_pass.cpp: another one is refused. NEVER put the key, a pass or a Steam ID into the repository, a report or a chat with others. Nothing is written to disk and nothing leaves the computer.
"""
import base64, hashlib, hmac, pathlib, re, sys

P = 2**256 - 2**224 + 2**192 + 2**96 - 1
N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
G = (0x6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296, 0x4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5)
WORDS = {"creator": "re7mp creator pass 1:", "re8": "re7mp re8 creator pass 1:", "tester": "re7mp tester pass 1:"}


def add(a, b):
    if a is None or b is None:
        return a or b
    if a[0] == b[0]:
        if (a[1] + b[1]) % P == 0:
            return None
        m = (3 * a[0] * a[0] - 3) * pow(2 * a[1], -1, P)
    else:
        m = (b[1] - a[1]) * pow(b[0] - a[0], -1, P)
    x = (m * m - a[0] - b[0]) % P
    return x, (m * (a[0] - x) - a[1]) % P


def mul(k, q=G):
    r = None
    while k:
        if k & 1:
            r = add(r, q)
        q, k = add(q, q), k >> 1
    return r


def public(d):
    x, y = mul(d)
    return f"{x:064x}{y:064x}"


def read_key(text):
    if "ENCRYPTED" in text:
        raise SystemExit("This key file has a password on it: save it once without one, on this computer only.")
    m = re.search(r"-----BEGIN (?:EC )?PRIVATE KEY-----(.*?)-----END", text, re.S)
    if m:  # in SEC1 and in PKCS#8 the key is the 32 bytes after 02 01 01 04 20 (version 1, then the key itself)
        der = base64.b64decode("".join(m.group(1).split()))
        at = der.find(bytes.fromhex("0201010420"))
        if at < 0:
            raise SystemExit("This is not a P-256 key.")
        return int.from_bytes(der[at + 5:at + 37], "big")
    h = re.sub(r"\s", "", text)
    if re.fullmatch(r"[0-9a-fA-F]{64}", h):
        return int(h, 16)
    try:  # (13.152) Windows' own private key blob in base64, as the owner's key was made: "ECS2", the length 32, X, Y, then the key itself
        blob = base64.b64decode(h, validate=True)
    except ValueError:
        blob = b""
    if len(blob) == 104 and blob[:8] == b"ECS2" + (32).to_bytes(4, "little"):
        return int.from_bytes(blob[72:], "big")
    raise SystemExit("I cannot read this key file: PEM, Windows' own (ECS2, base64), or 64 hex digits.")


def sign(d, text):
    h = hashlib.sha256(text.encode()).digest()
    z, k = int.from_bytes(h, "big"), int.from_bytes(hmac.new(d.to_bytes(32, "big"), h, hashlib.sha256).digest(), "big") % (N - 1) + 1  # the same words give the same pass; k is never used for other words
    r = mul(k)[0] % N
    return f"{r:064x}{pow(k, -1, N) * (z + r * d) % N:064x}"


if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[3] not in WORDS or not re.fullmatch(r"7656119\d{10}", sys.argv[2]):
        raise SystemExit(__doc__)
    key = read_key(pathlib.Path(sys.argv[1]).read_text(errors="replace"))
    ours = re.search(r'kPublic\[\] = "([0-9a-f]{128})"', (pathlib.Path(__file__).resolve().parent.parent / "src/creator_pass.cpp").read_text(encoding="utf-8")).group(1)
    if public(key) != ours:
        raise SystemExit("This is another key: the launchers would not accept a pass made with it.")
    print(sign(key, WORDS[sys.argv[3]] + sys.argv[2]))
