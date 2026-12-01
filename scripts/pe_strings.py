"""Extract ASCII and UTF-16LE strings from a binary with file offsets and VAs.

Usage: python scripts/pe_strings.py <binary> [-n MIN] [-o out.tsv]
Output columns: kind(a|w) <TAB> va <TAB> string
"""
import argparse
import re
import sys

import pefile


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary")
    ap.add_argument("-n", type=int, default=5)
    ap.add_argument("-o")
    args = ap.parse_args()
    data = open(args.binary, "rb").read()
    pe = pefile.PE(data=data, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase

    def va(off):
        try:
            return hex(base + pe.get_rva_from_offset(off))
        except Exception:
            return "-"

    out = open(args.o, "w", encoding="utf-8") if args.o else sys.stdout
    for m in re.finditer(rb"[\x20-\x7e\t]{%d,}" % args.n, data):
        out.write(f"a\t{va(m.start())}\t{m.group().decode('ascii')}\n")
    for m in re.finditer(rb"(?:[\x20-\x7e\t]\x00){%d,}" % args.n, data):
        out.write(f"w\t{va(m.start())}\t{m.group().decode('utf-16le')}\n")


if __name__ == "__main__":
    main()
