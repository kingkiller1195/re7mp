"""Find names that lua/re7mp.lua reads as GLOBALS but never assigns as globals.

Why (12.52, 4 Dec): the script is split into `do ... end` blocks (Lua's 200-locals limit). A helper that is
`local` in one block is a nil global in every later block; a call to it throws, and the pcall around most
features hides the error. The 12.31k bathtub fix never ran for exactly this reason (comp_of_type).
This scanner tracks scopes (do / function / then / repeat / for / while blocks, `local`, parameters, loop
variables) and lists every global READ of a name that is never ASSIGNED as a global anywhere in the file,
skipping Lua's own and REFramework's globals. Each hit is a line where the script calls or reads nothing.

    python3 tools/find_lost_locals.py lua/re7mp.lua
"""
import re
import sys

KEYWORDS = set("and break do else elseif end false for function goto if in local nil not or repeat return then true until while".split())
BUILTINS = set("""
_G _ENV _VERSION assert collectgarbage dofile error getmetatable ipairs load loadfile next pairs pcall print rawequal rawget rawlen rawset
require select setmetatable tonumber tostring type xpcall coroutine debug io math os package string table utf8 arg
sdk re imgui json log fs draw d2d reframework vrmod Vector2f Vector3f Vector4f Quaternion Matrix4x4f ValueType
unpack
""".split())

TOKEN = re.compile(r"""
    (?P<long_comment>--\[(?P<lc_eq>=*)\[.*?\](?P=lc_eq)\])
  | (?P<comment>--[^\n]*)
  | (?P<long_string>\[(?P<ls_eq>=*)\[.*?\](?P=ls_eq)\])
  | (?P<string>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
  | (?P<number>0[xX][0-9a-fA-F.]+(?:[pP][+-]?\d+)?|\d+\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)
  | (?P<name>[A-Za-z_][A-Za-z0-9_]*)
  | (?P<op>\.\.\.|\.\.|==|~=|<=|>=|::|//|<<|>>|[-+*/%^#&~|<>=(){}\[\];:,.])
  | (?P<nl>\n)
  | (?P<ws>[ \t\r]+)
""", re.S | re.X)


def tokens(text):
    line = 1
    pos = 0
    out = []
    while pos < len(text):
        m = TOKEN.match(text, pos)
        if not m:
            raise SystemExit(f"cannot read the script at line {line}: {text[pos:pos + 30]!r}")
        kind = m.lastgroup
        val = m.group(0)
        if kind in ("name", "op", "number", "string", "long_string"):
            if kind == "name" and val in KEYWORDS:
                kind = "kw"
            out.append((kind, val, line))
        line += val.count("\n")
        pos = m.end()
    return out


def scan(text):
    toks = tokens(text)
    scopes = [set()]          # stack of sets of local names
    blocks = []               # stack of block kinds, parallel to scopes[1:]
    brackets = []             # stack of '(' '{' '['
    assigned = set()          # names assigned as globals anywhere
    reads = []                # (name, line) global reads
    pending_params = None     # names to put in the next function scope
    pending_loop = None       # names for the next 'do' of a for loop
    i = 0
    n = len(toks)

    def is_local(name):
        return any(name in s for s in scopes)

    def open_block(kind, names=()):
        blocks.append(kind)
        scopes.append(set(names))

    def close_block():
        if blocks:
            blocks.pop()
            scopes.pop()

    while i < n:
        kind, val, line = toks[i]
        prev = toks[i - 1] if i > 0 else (None, None, 0)
        nxt = toks[i + 1] if i + 1 < n else (None, None, 0)
        if kind == "op":
            if val in "({[":
                brackets.append(val)
            elif val in ")}]":
                if brackets:
                    brackets.pop()
            i += 1
            continue
        if kind == "kw":
            if val == "local":
                if nxt[1] == "function":
                    # local function NAME(params): NAME is local in the enclosing scope (visible inside too); the params are read by the function branch
                    scopes[-1].add(toks[i + 2][1])
                    i += 1
                    continue
                # local a, b <attr>, c = ...: names become local (after the statement in real Lua; close enough)
                j = i + 1
                names = []
                while j < n:
                    k2, v2, _ = toks[j]
                    if k2 == "name":
                        names.append(v2)
                        j += 1
                        if j < n and toks[j][1] == "<":  # <const> / <close>
                            j += 3
                        if j < n and toks[j][1] == ",":
                            j += 1
                            continue
                    break
                # the right-hand side is read in the OLD scope: add the names after skipping to after '=' expression start
                for nm in names:
                    scopes[-1].add(nm)
                i = j
                continue
            if val == "function":
                # function a.b:c(params) / function NAME(params) / anonymous function(params)
                j = i + 1
                fname_first = None
                method = False
                if j < n and toks[j][0] == "name":
                    fname_first = toks[j][1]
                    first_line = toks[j][2]
                    j += 1
                    while j < n and toks[j][1] in (".", ":"):
                        if toks[j][1] == ":":
                            method = True
                        j += 2
                    if fname_first is not None and not is_local(fname_first):
                        if toks[i + 2][1] in (".", ":"):
                            reads.append((fname_first, first_line))  # function T.x(): T is read
                        else:
                            assigned.add(fname_first)  # function NAME(): a global is assigned
                # params
                params = ["self"] if method else []
                if j < n and toks[j][1] == "(":
                    j += 1
                    while j < n and toks[j][1] != ")":
                        if toks[j][0] == "name":
                            params.append(toks[j][1])
                        j += 1
                    j += 1
                open_block("function", params)
                i = j
                continue
            if val == "for":
                j = i + 1
                names = []
                while j < n and toks[j][1] not in ("=", "in"):
                    if toks[j][0] == "name":
                        names.append(toks[j][1])
                    j += 1
                pending_loop = names
                i = j
                continue
            if val == "do":
                open_block("do", pending_loop or ())
                pending_loop = None
                i += 1
                continue
            if val == "then":
                open_block("then")
                i += 1
                continue
            if val in ("elseif", "else"):
                close_block()
                if val == "else":
                    open_block("then")
                i += 1
                continue
            if val == "repeat":
                open_block("repeat")
                i += 1
                continue
            if val in ("end", "until"):
                close_block()
                i += 1
                continue
            i += 1
            continue
        if kind == "name":
            if prev[1] in (".", ":") or prev[1] == "goto" or prev[1] == "::":
                i += 1
                continue
            # a table-constructor key: { name = ... } / , name =
            if brackets and brackets[-1] == "{" and nxt[1] == "=" and prev[1] in ("{", ",", ";"):
                i += 1
                continue
            if is_local(val) or val in BUILTINS:
                i += 1
                continue
            # an assignment target: NAME = ... or NAME, x = ... at the start of a statement
            j = i + 1
            if nxt[1] == "=" or (nxt[1] == "," and _is_assign_list(toks, i)):
                assigned.add(val)
                if nxt[1] == "=":
                    i += 1
                    continue
            # NAME.x = ... / NAME[x] = ... reads NAME
            reads.append((val, line))
        i += 1
    return assigned, reads


def _is_assign_list(toks, i):
    # a, b = ... : look ahead over names and commas for a single '='
    j = i
    while j < len(toks) and (toks[j][0] == "name" or toks[j][1] in (",", ".", "[", "]")):
        j += 1
    return j < len(toks) and toks[j][1] == "="


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "lua/re7mp.lua"
    text = open(path, encoding="utf-8").read()
    assigned, reads = scan(text)
    lost = {}
    for name, line in reads:
        if name not in assigned:
            lost.setdefault(name, []).append(line)
    if not lost:
        print("no lost locals: every global read has a global assignment")
        return 0
    for name in sorted(lost, key=lambda k: lost[k][0]):
        lines = lost[name]
        print(f"{name}: read as a global {len(lines)}x, never assigned as one (lines {', '.join(map(str, lines[:8]))}{' ...' if len(lines) > 8 else ''})")
    return 1


if __name__ == "__main__":
    sys.exit(main())
