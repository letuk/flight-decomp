# Microsoft Flight Matching Decompilation

This project reconstructs the native x86 code of **Microsoft Flight**
(`Flight.exe` 1.1.1.30063, Release.20120913-1113) as C++ source that, built with
the original toolchain, matches the original binary function by function.

Reference binary: `original/Microsoft Flight/Flight.exe`
SHA-256 `4c21642b28a960738eb311ef780ecafcaad4e9feca3c1dcf191e2d2315949282`.

## Layout

```text
.
├── src/flight/          Reconstructed source for Flight.exe
├── inventory/           Address inventory per module (CSV, source of truth)
├── notes/               Findings and toolchain evidence
│   ├── toolchain.md     Original build environment and required tooling
│   └── flight.exe/      Module analysis notes
├── scripts/             Reusable analysis tooling (PE info, strings, Ghidra)
├── cmake/               reccmp CMake helpers
├── original/            Original game files (local only, ignored)
├── ghidra/              Local Ghidra project (ignored)
└── artifacts/           Raw analysis exports (ignored)
```

## Setup

1. Python tooling (pefile, capstone, reccmp):
   ```sh
   uv venv .venv --python 3.12
   uv pip install --python .venv pefile capstone "git+https://github.com/isledecomp/reccmp"
   ```
2. Point reccmp at your original: `reccmp-user.yml` is created by
   `reccmp-project create` / `reccmp-project detect`.
3. Toolchain: VC++ 2010 SP1, Windows SDK 7.1 and the DirectX SDK (June 2010)
   go into `tools/` (sources, hashes and extraction steps in
   [notes/toolchain.md](notes/toolchain.md)). MFC 10 (`VC\atlmfc`) must be
   copied from VS2010 Professional media. Then run `. scripts/vc100-env.ps1`.
4. Analyze with Ghidra headless:
   `scripts/ghidra-analyze.sh "<path>/Flight.exe" artifacts/flight.exe`

## Building and comparing

From a PowerShell session prepared with `. scripts/vc100-env.ps1`:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.venv/Scripts/reccmp-reccmp --target FLIGHT --html build/report.html
```

Run `reccmp-reccmp` from the `build` directory (it reads `reccmp-build.yml`).

## Inventory

Known functions, globals and types live in `inventory/<module>/*.csv`; see
[inventory/README.md](inventory/README.md) for the columns and the
seed/sync/report workflow.

## Conventions

See [AGENTS.md](AGENTS.md). Each reconstructed function carries a reccmp marker
and an `// Original: Flight.exe 0x...` annotation with its verified entry VA.

## About

Independent educational project, unaffiliated with Microsoft. Original game
files, proprietary SDKs and toolchains are kept out of Git.
