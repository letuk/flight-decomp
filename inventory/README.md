# Inventory

Address inventory of every module, one folder per module
(`inventory/flight.exe/`). The CSV files are the single source of truth for
what is known about each address. Everything else (summaries, Ghidra names) is
generated from them.

| File | Columns | Content |
|---|---|---|
| `functions.csv` | `va,size,name,origin,status,match,source,note` | Every function, seeded from the Ghidra export |
| `globals.csv` | `va,size,name,type,origin,source,note` | Global variables, strings, import slots |
| `types.csv` | `va,kind,name,size,origin,source,note` | Vtables, RTTI, message maps and other typed data with an address |
| `reccmp-data.csv` | `address,type,name,size` | Generated reccmp data source (loaded via `reccmp-project.yml`). Do not edit |
| `SUMMARY.md` | – | Generated overview. Do not edit |

Rows are sorted by address (`0x%08x`), one item per line, UTF-8 with LF line
endings, so Git diffs stay one line per change.

## Columns

* `origin`: `game`, `crt`, `stl`, `mfc`, `havok`, `scaleform`, `granny`, `lua`,
  `zlib`, `libpng`, `libjpeg`, `sentient`, ... Leave it empty while unknown.
* `status`: `unknown` → `identified` (role and address verified) or `library`
  (third-party/runtime code that is not reconstructed) → `reconstructed`
  (source exists) → `matching` (reccmp reports 100%).
* `match`: last reccmp similarity in percent.
* `source`: `path:line` of the reccmp marker in `src/`.

Tools own `va`, `size`, `status` (only `reconstructed`/`matching`), `match` and
`source`. People own `name`, `origin` and `note`, plus the `identified` and
`library` statuses. The tools fill `name` only when it is empty and never lower
a status.

## Workflow

```sh
# after (re)running Ghidra auto-analysis: add new functions, refresh sizes
.venv/Scripts/python -I scripts/inventory.py seed artifacts/flight.exe/functions.csv

# name statically linked library functions (exact library from the toolchain)
.venv/Scripts/python -I scripts/libmatch.py "original/Microsoft Flight/Flight.exe" \
    tools/vc100/lib/msvcrt.lib --origin crt --min-size 6 --all -o artifacts/flight.exe/libmatch/msvcrt.csv
.venv/Scripts/python -I scripts/inventory.py merge artifacts/flight.exe/libmatch/msvcrt.csv

# after a build: write build/report.json, then take markers and match results over
cd build && ../.venv/Scripts/reccmp-reccmp --target FLIGHT --json report.json --json-diet --html report.html && cd ..
.venv/Scripts/python -I scripts/inventory.py sync

# regenerate the reccmp data source (names for data and call targets) and the summary
.venv/Scripts/python -I scripts/inventory.py export-reccmp
.venv/Scripts/python -I scripts/inventory.py report -o inventory/flight.exe/SUMMARY.md

# push names and notes into the Ghidra project (Ghidra must not have it open)
G:/Apps/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat ghidra flight -process Flight.exe \
    -noanalysis -scriptPath scripts/ghidra -postScript ApplyInventory.java
```

Edit names, origins and notes directly in the CSVs (any spreadsheet or text
editor). Keep the column order and quote fields that contain commas.
