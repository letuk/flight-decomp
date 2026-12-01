"""Maintain the per-module address inventory (CSV files under inventory/<module>/).

Files (one row per item, sorted by address, UTF-8, LF):
  functions.csv  va,size,name,origin,status,match,source,note
  globals.csv    va,size,name,type,origin,source,note
  types.csv      va,kind,name,size,origin,source,note

Column ownership:
  va, size        tools (Ghidra export); size is refreshed on every seed
  name, origin,   people; tools only fill them when empty
  note
  status, match,  tools (source markers + reccmp JSON); status values
  source          unknown < identified < library < reconstructed < matching.
                  `identified` and `library` are set by people; the tool only
                  raises a status to reconstructed/matching and never lowers a
                  manual one.

Commands:
  seed   <ghidra-functions.csv>   add every function from a Ghidra export
  sync   [--reccmp report.json]   apply source markers and reccmp results
  merge  <tool.csv> [--status S]   merge va,size,name,origin,note rows (e.g. libmatch)
  export-reccmp [-o file.csv]     write the reccmp data source (reccmp-data.csv)
  report [-o summary.md]          print/write a Markdown summary

Common options: --module flight.exe --target FLIGHT --src src
"""
import argparse
import csv
import json
import os
import re
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SCHEMAS = {
    "functions": ["va", "size", "name", "origin", "status", "match", "source", "note"],
    "globals": ["va", "size", "name", "type", "origin", "source", "note"],
    "types": ["va", "kind", "name", "size", "origin", "source", "note"],
}
STATUS_ORDER = ["unknown", "identified", "library", "reconstructed", "matching"]
MARKER_RE = re.compile(
    r"^\s*//\s*(FUNCTION|LIBRARY|STUB|TEMPLATE|SYNTHETIC|GLOBAL|VTABLE|STRING):\s*(\w+)\s+(0x[0-9a-fA-F]+)")
MARKER_TABLE = {"FUNCTION": "functions", "LIBRARY": "functions", "STUB": "functions",
                "TEMPLATE": "functions", "SYNTHETIC": "functions",
                "GLOBAL": "globals", "VTABLE": "types", "STRING": "globals"}


def norm_va(value):
    """Normalize an address given as int or hex string to 0x%08x."""
    if not isinstance(value, int):
        value = int(str(value).strip(), 16)
    return f"0x{value:08x}"


def table_path(module, table):
    return os.path.join(ROOT, "inventory", module, f"{table}.csv")


def load(module, table):
    path = table_path(module, table)
    rows = {}
    if os.path.exists(path):
        with open(path, newline="", encoding="utf-8") as f:
            for r in csv.DictReader(f):
                rows[norm_va(r["va"])] = {k: r.get(k, "") or "" for k in SCHEMAS[table]}
    return rows


def save(module, table, rows):
    path = table_path(module, table)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=SCHEMAS[table], lineterminator="\n")
        w.writeheader()
        for va in sorted(rows, key=lambda v: int(v, 16)):
            w.writerow(rows[va])


def new_row(table, va):
    row = {k: "" for k in SCHEMAS[table]}
    row["va"] = va
    if table == "functions":
        row["status"] = "unknown"
    return row


def raise_status(row, status):
    cur = row.get("status") or "unknown"
    if STATUS_ORDER.index(status) > STATUS_ORDER.index(cur):
        row["status"] = status


def cmd_seed(args):
    rows = load(args.module, "functions")
    added = updated = 0
    with open(args.ghidra_csv, newline="", encoding="utf-8", errors="replace") as f:
        for g in csv.DictReader(f):
            va = norm_va(g["entry"])
            row = rows.get(va)
            if row is None:
                row = rows[va] = new_row("functions", va)
                if g.get("is_thunk") == "true" and not row["note"]:
                    row["note"] = "thunk"
                added += 1
            if row["size"] != g["size"]:
                row["size"] = g["size"]
                updated += 1
    save(args.module, "functions", rows)
    print(f"functions: {len(rows)} rows ({added} added, {updated} sizes updated)")


def scan_markers(src_dir, target):
    """Yield (marker, va, relpath, line, name_hint) for reccmp markers of `target`."""
    for base, _, files in os.walk(src_dir):
        for fn in sorted(files):
            if not fn.lower().endswith((".c", ".cpp", ".cc", ".cxx", ".h", ".hpp", ".inl")):
                continue
            path = os.path.join(base, fn)
            with open(path, encoding="utf-8", errors="replace") as f:
                lines = f.readlines()
            rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
            for i, line in enumerate(lines):
                m = MARKER_RE.match(line)
                if not m or m.group(2) != target:
                    continue
                hint = ""
                # Name lookup markers carry the symbol name on the next comment line.
                for nxt in lines[i + 1:i + 4]:
                    if MARKER_RE.match(nxt):
                        continue
                    s = nxt.strip()
                    if s.startswith("//") and not s.startswith("// Original"):
                        hint = s[2:].strip()
                    break
                yield m.group(1), norm_va(m.group(3)), rel, i + 1, hint


def cmd_sync(args):
    tables = {t: load(args.module, t) for t in SCHEMAS}
    seen = 0
    for marker, va, rel, line, hint in scan_markers(os.path.join(ROOT, args.src), args.target):
        table = MARKER_TABLE[marker]
        rows = tables[table]
        row = rows.setdefault(va, new_row(table, va))
        row["source"] = f"{rel}:{line}"
        if hint and not row["name"] and not hint.startswith(("SIZE", "Original")):
            row["name"] = hint
        if table == "functions":
            raise_status(row, "library" if marker == "LIBRARY" else "reconstructed")
        if table == "types" and not row["kind"]:
            row["kind"] = "vtable"
        seen += 1

    report = args.reccmp or os.path.join(ROOT, "build", "report.json")
    if os.path.exists(report):
        data = json.load(open(report, encoding="utf-8"))
        for e in data.get("data", []):
            va = norm_va(e["address"])
            table = "types" if "`vftable'" in e.get("name", "") else "functions"
            rows = tables[table]
            if va not in rows:
                continue
            row = rows[va]
            if not row["name"]:
                row["name"] = e["name"]
            if table == "functions":
                pct = float(e.get("matching", 0.0)) * 100
                row["match"] = f"{pct:.2f}"
                if pct >= 100.0 and not e.get("effective"):
                    raise_status(row, "matching")
        print(f"applied reccmp results from {os.path.relpath(report, ROOT)}")
    for t, rows in tables.items():
        save(args.module, t, rows)
    print(f"applied {seen} source markers")


def cmd_merge(args):
    """Merge a CSV (va,size,name,origin,note) from an analysis tool into functions.csv.

    Only empty fields are filled; the status is raised to --status (default
    library). Rows whose note marks them as one of several identical bodies are
    skipped unless --keep-ambiguous is given.
    """
    rows = load(args.module, "functions")
    merged = skipped = 0
    with open(args.csv, newline="", encoding="utf-8") as f:
        for m in csv.DictReader(f):
            if "identical]" in m.get("note", "") and not args.keep_ambiguous:
                skipped += 1
                continue
            va = norm_va(m["va"])
            row = rows.setdefault(va, new_row("functions", va))
            for k in ("size", "name", "origin", "note"):
                if not row[k] and m.get(k):
                    row[k] = m[k]
            raise_status(row, args.status)
            merged += 1
    save(args.module, "functions", rows)
    print(f"merged {merged} rows, skipped {skipped} ambiguous")


RECCMP_LIBRARY_ORIGINS = {"crt", "stl", "mfc", "sdk", "havok", "scaleform", "granny",
                          "lua", "zlib", "libpng", "libjpeg"}


def cmd_export_reccmp(args):
    """Write a reccmp data source (address,type,name,size) from the inventory.

    Names let reccmp pair original addresses with recompiled symbols, so data
    references and calls into not yet reconstructed code compare by name.
    Functions that have a source marker are left to the markers.
    """
    rows = []
    for r in load(args.module, "globals").values():
        if r["name"]:
            rows.append((r["va"], "global", r["name"], r["size"]))
    for r in load(args.module, "types").values():
        if r["name"] and r["kind"] == "vtable":
            rows.append((r["va"], "vtable", r["name"], ""))
    for r in load(args.module, "functions").values():
        if not r["name"] or r["source"]:
            continue
        kind = "library" if r["origin"] in RECCMP_LIBRARY_ORIGINS else "stub"
        rows.append((r["va"], kind, r["name"], r["size"]))
    path = args.o or table_path(args.module, "reccmp").replace("reccmp.csv", "reccmp-data.csv")
    with open(path, "w", newline="", encoding="utf-8") as f:
        f.write("# Generated by scripts/inventory.py export-reccmp. Do not edit.\n")
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["address", "type", "name", "size"])
        for row in sorted(rows, key=lambda x: int(x[0], 16)):
            w.writerow(row)
    print(f"wrote {len(rows)} entries to {os.path.relpath(path, ROOT)}")


def cmd_report(args):
    fns = load(args.module, "functions")
    gls = load(args.module, "globals")
    tys = load(args.module, "types")
    status = Counter(r["status"] or "unknown" for r in fns.values())
    origin = Counter(r["origin"] or "(unassigned)" for r in fns.values())
    bytes_by_status = Counter()
    for r in fns.values():
        bytes_by_status[r["status"] or "unknown"] += int(r["size"] or 0)
    total = sum(bytes_by_status.values()) or 1
    out = [f"# {args.module} inventory summary", "",
           "Generated by `scripts/inventory.py report` from `inventory/"
           f"{args.module}/*.csv`. Do not edit by hand.", "",
           "## Functions by status", "", "| Status | Functions | Bytes | Share of code |",
           "|---|---|---|---|"]
    for s in STATUS_ORDER:
        out.append(f"| {s} | {status[s]} | {bytes_by_status[s]} | {100 * bytes_by_status[s] / total:.2f}% |")
    out += ["", "## Functions by origin", "", "| Origin | Functions |", "|---|---|"]
    for k, v in origin.most_common():
        out.append(f"| {k} | {v} |")
    named = [r for r in fns.values() if r["name"]]
    out += ["", f"## Named functions ({len(named)})", "",
            "| VA | Name | Origin | Status | Match | Source |", "|---|---|---|---|---|---|"]
    for r in sorted(named, key=lambda r: int(r["va"], 16)):
        out.append(f"| {r['va']} | `{r['name']}` | {r['origin']} | {r['status']} | {r['match']} | {r['source']} |")
    out += ["", f"Globals: {len(gls)}, types/vtables: {len(tys)}."]
    text = "\n".join(out) + "\n"
    if args.o:
        with open(args.o, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    sys.stdout.write(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--module", default="flight.exe")
    ap.add_argument("--target", default="FLIGHT")
    ap.add_argument("--src", default="src")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("seed")
    p.add_argument("ghidra_csv")
    p = sub.add_parser("sync")
    p.add_argument("--reccmp")
    p = sub.add_parser("merge")
    p.add_argument("csv")
    p.add_argument("--status", default="library", choices=STATUS_ORDER)
    p.add_argument("--keep-ambiguous", action="store_true")
    p = sub.add_parser("export-reccmp")
    p.add_argument("-o")
    p = sub.add_parser("report")
    p.add_argument("-o")
    args = ap.parse_args()
    {"seed": cmd_seed, "sync": cmd_sync, "merge": cmd_merge, "export-reccmp": cmd_export_reccmp, "report": cmd_report}[args.cmd](args)


if __name__ == "__main__":
    main()
