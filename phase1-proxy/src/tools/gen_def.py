#!/usr/bin/env python3
"""gen_def.py — regenerate winmm.def from export_list.inc.

Usage:
    python gen_def.py                     # reads ../export_list.inc, writes ../winmm.def
    python gen_def.py <list.inc> <out.def>

Run this whenever export_list.inc changes (e.g. after gen_exports.py),
then rebuild. The committed winmm.def is the build input; keep it in sync.
"""
import os
import re
import sys

MACRO = re.compile(r"WINMM_EXPORT\(\s*(\d+)\s*,\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")


def main() -> None:
    here = os.path.dirname(os.path.abspath(__file__))
    if len(sys.argv) >= 3:
        src, dst = sys.argv[1], sys.argv[2]
    else:
        src = os.path.normpath(os.path.join(here, "..", "export_list.inc"))
        dst = os.path.normpath(os.path.join(here, "..", "..", "winmm.def"))

    lines = []
    # errors='replace': the header comment may carry cp1252 bytes when the inc
    # was generated on Windows (gen_exports.py now writes utf-8 explicitly).
    # Only the WINMM_EXPORT macro lines matter and those are pure ASCII.
    with open(src, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = MACRO.search(line)
            if m:
                idx, name = m.groups()
                lines.append(f"    {name} = cojvr_fwd_{idx}")

    out = "LIBRARY winmm\nEXPORTS\n" + "\n".join(lines) + "\n"
    with open(dst, "w", encoding="ascii", newline="\r\n") as f:
        f.write(out)
    print(f"{len(lines)} exports -> {dst}")


if __name__ == "__main__":
    main()
