#!/bin/sh
# Import a binary into the local Ghidra project and run auto-analysis headless,
# then export the function inventory.
# Usage: scripts/ghidra-analyze.sh <binary> <artifact-dir>
# Env: GHIDRA_HOME (default G:/Apps/ghidra_12.1.4_PUBLIC)
set -e
GHIDRA_HOME="${GHIDRA_HOME:-G:/Apps/ghidra_12.1.4_PUBLIC}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$1"; OUT="$2"
mkdir -p "$OUT"
NAME="$(basename "$BIN")"
"$GHIDRA_HOME/support/analyzeHeadless.bat" "$ROOT/ghidra" flight \
  -import "$BIN" -overwrite \
  -scriptPath "$ROOT/scripts/ghidra" \
  -postScript ExportFunctionInventory.java "$OUT/functions.csv" \
  -max-cpu 8 \
  -log "$OUT/ghidra-analysis.log"
