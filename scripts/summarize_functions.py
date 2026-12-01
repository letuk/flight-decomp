"""Summarize a Ghidra function inventory CSV (from ExportFunctionInventory.java).

Usage: python scripts/summarize_functions.py <functions.csv> [-o summary.md]
Prints totals, thunk/import counts, size distribution and the largest functions.
"""
import argparse
import csv
import sys
from collections import Counter


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("csv")
    ap.add_argument("-o")
    args = ap.parse_args()
    rows = list(csv.DictReader(open(args.csv, newline="", encoding="utf-8", errors="replace")))
    for r in rows:
        r["size"] = int(r["size"])
        r["va"] = int(r["entry"].replace("0x", ""), 16)
    real = [r for r in rows if r["is_thunk"] != "true"]
    named = [r for r in real if not r["name"].startswith(("FUN_", "thunk_FUN_"))]
    total = sum(r["size"] for r in real)
    buckets = Counter()
    for r in real:
        s = r["size"]
        b = "<16" if s < 16 else "16-63" if s < 64 else "64-255" if s < 256 else \
            "256-1023" if s < 1024 else "1K-4K" if s < 4096 else ">=4K"
        buckets[b] += 1
    conv = Counter(r["calling_convention"] for r in real)
    sources = Counter(r["symbol_source"] for r in real)
    namespaces = Counter(r["name"].split("::")[0] for r in named if "::" in r["name"])

    out = []
    w = out.append
    w("# Function inventory summary\n")
    w(f"Source: `{args.csv}`\n")
    w("| Metric | Value |\n|---|---|")
    w(f"| Functions (all) | {len(rows)} |")
    w(f"| Thunks | {len(rows) - len(real)} |")
    w(f"| Non-thunk functions | {len(real)} |")
    w(f"| Named by analysis (not FUN_) | {len(named)} |")
    w(f"| Bytes in non-thunk function bodies | {total} (0x{total:x}) |")
    w("\n## Size distribution\n\n| Size (bytes) | Count |\n|---|---|")
    for b in ("<16", "16-63", "64-255", "256-1023", "1K-4K", ">=4K"):
        w(f"| {b} | {buckets[b]} |")
    w("\n## Calling conventions\n\n| Convention | Count |\n|---|---|")
    for k, v in conv.most_common():
        w(f"| {k or '(none)'} | {v} |")
    w("\n## Symbol sources\n\n| Source | Count |\n|---|---|")
    for k, v in sources.most_common():
        w(f"| {k} | {v} |")
    w("\n## Top namespaces among named functions\n\n| Namespace | Count |\n|---|---|")
    for k, v in namespaces.most_common(25):
        w(f"| `{k}` | {v} |")
    w("\n## Largest functions\n\n| Entry | Name | Size |\n|---|---|---|")
    for r in sorted(real, key=lambda r: -r["size"])[:20]:
        w(f"| {r['entry']} | `{r['name']}` | {r['size']} |")
    text = "\n".join(out) + "\n"
    if args.o:
        open(args.o, "w", encoding="utf-8").write(text)
    sys.stdout.write(text)


if __name__ == "__main__":
    main()
