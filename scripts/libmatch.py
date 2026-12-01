"""Find functions from static COFF libraries (.lib/.obj) inside a PE image.

For every function in every x86 COFF object of the given libraries, the code bytes
are taken with all relocated fields masked out and searched in the executable
sections of the target image. A function is reported when its masked pattern
occurs exactly once (or, with --all, at every place). Short functions are skipped
unless they are long enough to be unambiguous (--min-size).

Usage:
  python scripts/libmatch.py <image.exe> <lib-or-obj>... [--origin crt] [-o matches.csv]
         [--min-size 16] [--all]

Output CSV columns: va,size,name,origin,note  (name is undecorated, the
decorated name and library member go into note). The CSV can be merged into
the inventory with `scripts/inventory.py merge`.
"""
import argparse
import csv
import ctypes
import os
import struct
import sys

import pefile

IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SCN_LNK_COMDAT = 0x1000
# i386 relocation types and the number of bytes they patch
RELOC_SIZES = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4, 0x0C: 4, 0x0D: 4, 0x09: 4}


def undecorate(name):
    """Undecorate an MSVC symbol to its qualified name (dbghelp UNDNAME_NAME_ONLY)."""
    if not name.startswith("?"):
        n = name[1:] if name.startswith("_") else name
        return n.split("@")[0] if "@" in n and not n.startswith("@") else n
    try:
        buf = ctypes.create_string_buffer(1024)
        r = ctypes.windll.dbghelp.UnDecorateSymbolName(name.encode(), buf, 1024, 0x1000)
        if r:
            return buf.value.decode(errors="replace")
    except (AttributeError, OSError):
        pass
    return name


def ar_members(data):
    """Yield (member_name, bytes) of a COFF archive (.lib)."""
    if not data.startswith(b"!<arch>\n"):
        yield ("", data)
        return
    pos = 8
    longnames = b""
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        name = hdr[:16].decode(errors="replace").rstrip()
        size = int(hdr[48:58].decode().strip())
        body = data[pos + 60:pos + 60 + size]
        if name == "//":
            longnames = body
        elif name != "/":
            if name.startswith("/") and name[1:].isdigit():
                off = int(name[1:])
                end = longnames.find(b"\0", off)
                name = longnames[off:end if end >= 0 else None].decode(errors="replace")
            yield (name.rstrip("/"), body)
        pos += 60 + size + (size & 1)


def coff_functions(obj):
    """Yield (symbol, code_bytes, mask) for functions in an i386 COFF object."""
    if len(obj) < 20:
        return
    machine, nsec, _, symptr, nsym, opt, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    if machine != 0x14C or symptr == 0:  # also skips short import objects (machine 0)
        return
    strtab = symptr + nsym * 18
    sections = []
    for i in range(nsec):
        s = struct.unpack_from("<8sIIIIIIHHI", obj, 20 + opt + i * 40)
        sections.append(s)
    syms = []
    i = 0
    while i < nsym:
        raw = obj[symptr + i * 18:symptr + i * 18 + 18]
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            end = obj.find(b"\0", strtab + off)
            name = obj[strtab + off:end].decode(errors="replace")
        else:
            name = raw[:8].rstrip(b"\0").decode(errors="replace")
        value, secnum, typ, sclass, naux = struct.unpack_from("<IhHBB", raw, 8)
        syms.append((name, value, secnum, typ, sclass))
        i += 1 + naux
        syms.extend([None] * naux)
    by_section = {}
    for s in syms:
        if s and s[2] > 0 and (s[3] & 0x20) and s[4] in (2, 3):  # function, external/static
            by_section.setdefault(s[2], []).append(s)
    for secnum, fsyms in by_section.items():
        sec = sections[secnum - 1]
        name, _, _, rawsize, rawptr, relptr, _, nrel, _, chars = sec
        if not (chars & IMAGE_SCN_CNT_CODE) or rawptr == 0:
            continue
        code = obj[rawptr:rawptr + rawsize]
        mask = bytearray(b"\x01") * len(code)
        for r in range(nrel):
            va, _, rtype = struct.unpack_from("<IIH", obj, relptr + r * 10)
            for k in range(RELOC_SIZES.get(rtype, 4)):
                if va + k < len(mask):
                    mask[va + k] = 0
        fsyms.sort(key=lambda s: s[1])
        for j, s in enumerate(fsyms):
            start = s[1]
            end = fsyms[j + 1][1] if j + 1 < len(fsyms) else len(code)
            yield s[0], code[start:end], bytes(mask[start:end])


def trim_padding(code, mask):
    """Drop trailing int3/nop padding that the linker may lay out differently."""
    n = len(code)
    while n and code[n - 1] in (0xCC, 0x90) and mask[n - 1]:
        n -= 1
    return code[:n], mask[:n]


def anchor(code, mask):
    """Longest run of unmasked bytes (offset, bytes)."""
    best = (0, b"")
    start = None
    for i in range(len(code) + 1):
        if i < len(code) and mask[i]:
            if start is None:
                start = i
        elif start is not None:
            if i - start > len(best[1]):
                best = (start, code[start:i])
            start = None
    return best


def find_all(text, code, mask, limit):
    off, key = anchor(code, mask)
    if len(key) < 4:
        return []
    hits = []
    pos = text.find(key)
    while pos >= 0:
        base = pos - off
        if 0 <= base and base + len(code) <= len(text):
            seg = text[base:base + len(code)]
            if all(m == 0 or a == b for a, b, m in zip(seg, code, mask)):
                hits.append(base)
                if len(hits) > limit:
                    break
        pos = text.find(key, pos + 1)
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("libs", nargs="+")
    ap.add_argument("--origin", default="")
    ap.add_argument("--min-size", type=int, default=16)
    ap.add_argument("--all", action="store_true", help="report non-unique matches too")
    ap.add_argument("-o")
    args = ap.parse_args()

    pe = pefile.PE(args.image, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    texts = [(base + s.VirtualAddress, s.get_data()[:s.Misc_VirtualSize])
             for s in pe.sections if s.Characteristics & IMAGE_SCN_CNT_CODE]

    results = {}
    stats = {"functions": 0, "unique": 0, "ambiguous": 0, "short": 0}
    seen_patterns = set()
    for lib in args.libs:
        libname = os.path.basename(lib)
        for member, obj in ar_members(open(lib, "rb").read()):
            for sym, code, mask in coff_functions(obj):
                code, mask = trim_padding(code, mask)
                stats["functions"] += 1
                if len(code) < args.min_size:
                    stats["short"] += 1
                    continue
                key = (code, mask)
                if key in seen_patterns:  # same body in several members/libs
                    continue
                seen_patterns.add(key)
                hits = []
                for tva, text in texts:
                    hits += [tva + h for h in find_all(text, code, mask, 8)]
                if not hits:
                    continue
                if len(hits) > 1 and not args.all:
                    stats["ambiguous"] += 1
                    continue
                stats["unique"] += len(hits) == 1
                for va in hits:
                    results.setdefault(va, {
                        "va": f"0x{va:08x}", "size": str(len(code)), "name": undecorate(sym),
                        "origin": args.origin,
                        "note": f"{libname}({os.path.basename(member)}) {sym}"
                                + ("" if len(hits) == 1 else f" [one of {len(hits)} identical]"),
                    })
    out = open(args.o, "w", newline="", encoding="utf-8") if args.o else sys.stdout
    w = csv.DictWriter(out, fieldnames=["va", "size", "name", "origin", "note"], lineterminator="\n")
    w.writeheader()
    for va in sorted(results):
        w.writerow(results[va])
    print(f"{stats['functions']} library functions, {stats['short']} too short, "
          f"{stats['unique']} unique matches, {stats['ambiguous']} ambiguous, "
          f"{len(results)} rows written", file=sys.stderr)


if __name__ == "__main__":
    main()
