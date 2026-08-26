# Phase 1 — `winmm.dll` proxy foothold (v0.1)

Goal (PLAYBOOK.md Phase 1): **our code running inside the process every
launch, safely, with logging and config** — and the game still
100% stock-functional. No hooks yet; the hooks are Phase 3+.

## What this is

A 32-bit DLL built **as `winmm.dll`** and dropped next to
`CoJGunslinger.exe`. The Windows loader finds the game dir before
System32, binds the game's (and its DLLs') winmm imports to our export
table, and we **tail-forward every call** to the real
`C:\Windows\System32\winmm.dll` (loaded by full path, so we can never
resolve to ourselves). The hot path is one `jmpl` per call — no
measurable overhead.

Fail-safe doctrine (standing doctrine, PLAYBOOK.md):

- every failure path degrades to `return 0` / no log / stock behaviour —
  the mod can never crash the game from a bug of its own in init;
- forwarding is **always** active, even with `enabled=0` (disabled = quiet
  passthrough, never a brick);
- the logger swallows its own I/O errors;
- if an export name we forward is missing on the OS build, that one call
  returns 0 (loud in the log) instead of crashing — and the game's import
  binding itself would have failed at launch if we hadn't exported a name
  the game needs (loud, obvious, easy to fix: regenerate the list).

## Files

| Path | What |
| --- | --- |
| `src/main.c` | proxy core: DllMain, real-winmm load, forwarder stubs `cojvr_fwd_N` (X-macro) |
| `src/export_list.inc` | the export name table (X-macro; single source of truth) |
| `winmm.def` | module-definition file: binds the public export names to `cojvr_fwd_N` at link time (committed; regenerated from the .inc by the build or gen_def.py) |
| `src/tools/gen_exports.py` | regenerates `export_list.inc` from a real 32-bit winmm.dll (run on the Windows box) |
| `src/tools/gen_def.py` | regenerates `winmm.def` from `export_list.inc` (build scripts run it automatically when python is present) |
| `src/logger.[ch]` | fail-safe logger → `coj_vr_mod.log` |
| `src/config.[ch]` | `vr_mod.ini` + env overrides |
| `vr_mod.ini` | sample config (copy into the game dir) |
| `build.bat` / `build.sh` | Windows (MinGW-w64 i686 or MSVC x86) / Linux cross build |

## Build (Windows — where the game runs)

```bat
build.bat
```

- prefers `i686-w64-mingw32-gcc` on PATH, else `cl` (**x86 Native Tools
  Command Prompt** — a 64-bit prompt builds the wrong bitness).
- output: `build\winmm.dll`. Verify 32-bit:
  `dumpbin /headers build\winmm.dll | findstr machine` → expect
  `machine 0x014c i386`.

Cross-build (Linux, for CI/quick checks only — still test on Windows):

```sh
./build.sh        # needs mingw-w64: apt install mingw-w64
```

The build keeps `winmm.def` in sync with `export_list.inc` automatically
when python is on PATH. If you edit `export_list.inc` by hand without
python, run `python src\tools\gen_def.py` before building.

**Optional but recommended, once:** regenerate the export list from the
actual OS build before first install:

```bat
python src\tools\gen_exports.py
```

(uses `%WINDIR%\System32\winmm.dll` — the 32-bit one, since the script is
meant to run from a 32-bit or default context; if you get the
"machine 0x8664" error, pass the 32-bit file explicitly:
`python src\tools\gen_exports.py %WINDIR%\SysWOW64\winmm.dll`.)

## Install & verify (Phase 1.3 liveness check)

1. Copy `build\winmm.dll` into the game directory (the folder containing
   `CoJGunslinger.exe`). Keep a copy of the original if Windows ever had a
   `winmm.dll` there (it shouldn't).
2. Launch the game normally (Steam or exe).
3. Open `coj_vr_mod.log` in the game dir (or `%TEMP%` if the game dir is
   read-only). Success looks like:
   ```
   [HH:MM:SS.mmm] [info] === CoJGunslinger VR mod — winmm proxy v0.1 (Phase 1 foothold) ===
   [HH:MM:SS.mmm] [info] pid 12345, proxy base 0x..., config log_level=1
   [HH:MM:SS.mmm] [info] real winmm at 0x... — resolved 98/98 exports
   ```
   - **`resolved 98/98`** (or however many after regenerating) → all good.
   - `resolved 9x/98` + a WARN → run `gen_exports.py`, rebuild, retry.
   - No log file at all → the DLL isn't being loaded: confirm the file is
     named exactly `winmm.dll` in the exe's directory.
4. Sit in the main menu ~30s, play one level start. The game must behave
   exactly stock (audio works → winmm forwarding is live, since XACT uses
   winmm). Any hang/crash → see Troubleshooting.
5. **Phase 1 exit criterion met when:** banner + full resolve in the log,
   game fully functional, repeatable across 3+ launches.

## Uninstall

Delete `winmm.dll` from the game dir. The game is stock again. (This is the
guaranteed rollback at every stage of the project.)

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Game fails to launch, "winmm.dll missing export X" | our table is missing an export the game/its DLLs import → add it to `export_list.inc` (or run `gen_exports.py`), rebuild |
| Game launches but audio/menu timing is off | the real-winmm load failed (log says `err=`) — check the log's fatal line; check the DLL isn't quarantined |
| No log anywhere | wrong dir, or `enabled=0` was left in ini — the log is still written once with a WARN if `enabled=0`; check `%TEMP%` |
| `machine 0x8664` on our DLL | built 64-bit — use the i686 toolchain / x86 prompt |

## Known limits of v0.1

- No per-call tracing yet (the tail-jmp hot path is deliberately inert).
  Phase 2 adds the instrumented variant behind `log_level=2`.
- One process assumption: single game process (true for this game; the
  Steam overlay lives in its own process and is unaffected).
