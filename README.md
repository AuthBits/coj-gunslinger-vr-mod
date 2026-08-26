# coj-gunslinger-vr-mod

Release-gated home of the CoJ Gunslinger VR mod. Nothing lives here until it
has been proven in the live game (see the PLAYBOOK in
`coj-gunslinger-vr-engine-research`).

## Graduated components

### `phase1-proxy/` — winmm.dll proxy foothold (v0.1) — **GRADUATED 2026-08-26**

A 32-bit `winmm.dll` proxy that the game loads in place of the system DLL.
Every one of the 192 exports of the target machine's `winmm.dll`
(Win11 26200.9168, `SysWOW64`) is forwarded to the real DLL; nothing else
happens yet. It is 100% fail-safe: forwarding is always on, no target →
return 0, logging swallows all errors, `DllMain` always returns TRUE.

**Why winmm**: the game imports it directly (11 functions: 4× `time*`,
7× `mmio*`), it is named-export-only, and it loads early — a perfect first
hook surface for instrumenting the engine's load sequence (Phase 2).

**Live proof** (3/3 clean launches, full play session on launch 1):
`coj-gunslinger-vr-dev-archive/evidence/phase1-3-launch-exit-criterion.log`

```
[info] === CoJGunslinger VR mod — winmm proxy v0.1 (Phase 1 foothold) ===
[info] pid 43132, proxy base 6FD30000, config log_level=1
[info] real winmm at 74580000 — resolved 192/192 exports
```

## Building

`src/export_list.inc` is the ground truth for the **target machine** (see
header comment; regenerate on the target with
`src/tools/gen_exports.py <path-to-32-bit-winmm.dll>`, then `src/tools/gen_def.py`).

- **Linux (current workflow)**: `./build.sh` — cross-compiles with
  `i686-w64-mingw32-gcc` (Debian/Ubuntu: `sudo apt install mingw-w64`).
  Produces `build/winmm.dll` (PE32 i386, static, imports only KERNEL32 + msvcrt).
- **Windows**: `build.bat` — needs an i686 MinGW-w64 `gcc` on PATH. If no
  native toolchain is available, the Linux cross-build is the supported path.

## Installing (test)

1. Copy `build/winmm.dll` into the game directory
   (next to `CoJGunslinger.exe`). App-dir DLLs shadow the system one.
2. Optional: `vr_mod.ini` next to the DLL (log level etc.).
3. Launch the game. Log: `coj_vr_mod.log` in the game dir (falls back to
   `%TEMP%` if the dir is not writable).

**Removal**: delete `winmm.dll` from the game dir. Instantly back to stock.

## Status / next

Phase 2 (instrumentation of the engine load sequence) is developed in
`coj-gunslinger-vr-staging` and graduates here once proven.
