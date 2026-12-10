# =============================================================================
# ida_scan_offsets.py - run INSIDE IDA Pro (IDA 8.x, Python 3)
#
#   IDA:  File -> Script file...  ->  select this file
#
# Scans the OPEN database (e.g. F:\Zula\Game\acknex.dll) for the feature
# byte-patterns (9 forum AoBs + 10 from internal/Che2323at/Cheats.h) and
# writes ida_offsets.txt next to the .idb (fallback: %TEMP%).
#
# Per hit:  [HIT] name  VA=0x...  func=<function name>
#           5 disassembly lines starting at the hit
# Output window also gets a progress line per pattern.
# =============================================================================

import os
import idaapi
import idc
import ida_funcs

PATS = [
    # ---- our current Signature table (Cheats.h) ----
    ("NoRecoil-Cheats",        "DC 8D 60 00 00 00 DD 9D 70 00 00 00 E8 08 00 00 00"),
    ("NoSpread-Cheats",        "DD 85 98 03 00 00 DC 85 90 03 00 00 DD 9D A0 03 00 00 E8"),
    ("NoReload-Cheats",        "8B B5 0C 02 00 00 8B 06 89 85 14 02 00 00 8B C3 05 F4 AB 84 01 89 85 18 02 00 00"),
    ("FastWeaponSwitch-Cheats","8B 85 40 00 00 00 8B 8D 88 12 00 00"),
    ("Spammerqwe-Cheats",      "28 00 00 00 78 00 00 33"),
    ("AntiAFK-Cheats",         "DB 83 ?? ?? ?? ?? DC 30 DD 9D 54 00 00 00 DD 85 54 00 00 00 DC 9B"),
    ("Fov-Cheats",             "F7 EA 0F AC D0 0A 83 D0 00 89 85 14 01 00 00 8B 85 14 01 00 00 8B 95 08 00 00 00 F7 EA 0F AC D0 0A 83 D0"),
    ("Laser-Cheats",           "75 05 E9 25 02 00 00 B9"),
    ("BurstPistol-Cheats",     "89 83 10 17 E0 01 8B 88 20 BF 00 02"),
    ("FastTrigger-Cheats",     "89 95 34 00 00 00 8B 83 74 C4 06 02"),
    # ---- forum patterns (fastcall1337, 23/10/2026) ----
    ("NoRecoil-forum",         "DC 8D 60 00 00 00 DD 9D 70 00 00 00 E8 08 00 00 00 00 00 00"),
    ("NoSpread-forum",         "04 00 00 DC 08 DB 9D 24 04 00 00 8B 85 24 04 00 00 89 85 A4"),
    ("NoWeaponSwitch-forum",   "85 3C 00 00 00 8B 8D 40 12 00 00 03"),
    ("NoFlashbang-forum",      "81 EB 18 E6 D6 03 8B F4 83 C6 14 81 EC E4 08 00"),
    ("Speed-forum",            "D0 0A 83 D0 00 89 85 E0 09 00 00 8B 85 E0 09 00 00 50"),
    ("FastReload-forum",       "0A 83 D0 00 89 85 34 02 00 00 8B 85 34 02 00 00 89"),
    ("FOV-forum",              "0A 83 D0 00 89 85 14 01 00 00 8B 85 14 01 00 00 8B 95"),
    ("LaserDot-forum",         "75 05 E9 25 02 00 00 B9 8C"),
    ("Spinbot-forum",          "DC 8B 94 90 89 03 DD 9D A4 08 00 00 E8 08 00 00 00 00 00 00"),
]

MAX_PER_PATTERN = 20
CTX_LINES = 5


def main():
    # output path: next to the IDB, else %TEMP%
    try:
        idb = idc.get_idb_path()
        outp = os.path.join(os.path.dirname(idb), "ida_offsets.txt")
    except Exception:
        outp = os.path.join(os.environ.get("TEMP", "."), "ida_offsets.txt")

    try:
        start = idaapi.inf_get_min_ea()
        end = idaapi.inf_get_max_ea()
    except Exception:
        start = idc.MinEA()
        end = idc.MaxEA()

    fname = idc.get_root_filename() or "?"
    lines = []
    lines.append("=" * 70)
    lines.append("IDA AoB scan - %s - %s" % (fname, idaapi.get_kernel_version()))
    lines.append("patterns: %d   range: 0x%X - 0x%X" % (len(PATS), start, end))
    lines.append("=" * 70)

    total = 0
    matched = 0
    for name, pat in PATS:
        ea = idc.find_binary(start, idc.SEARCH_DOWN, pat, 16)
        n = 0
        while ea != idc.BADADDR and n < MAX_PER_PATTERN:
            fn = idc.get_func_name(ea) or "-"
            lines.append("")
            lines.append("[HIT] %s  VA=0x%X  func=%s" % (name, ea, fn))
            cur = ea
            for _ in range(CTX_LINES):
                d = idc.generate_disasm_line(cur, 0)
                if not d:
                    d = "%08X  db %02X" % (cur, idaapi.get_byte(cur) & 0xFF)
                lines.append("        " + d)
                nh = idc.next_head(cur, end)
                if nh == idc.BADADDR or nh <= cur:
                    break
                cur = nh
            total += 1
            n += 1
            ea = idc.find_binary(ea + 1, idc.SEARCH_DOWN, pat, 16)
        if n:
            matched += 1
            print("  %-26s x%d" % (name, n))
        else:
            print("  %-26s -" % name)

    lines.append("")
    lines.append("=" * 70)
    lines.append("SUMMARY: %d patterns matched, %d hits total" % (matched, total))
    lines.append("=" * 70)

    text = "\n".join(lines) + "\n"
    try:
        with open(outp, "w", encoding="utf-8", errors="replace") as f:
            f.write(text)
    except Exception:
        outp = os.path.join(os.environ.get("TEMP", "."), "ida_offsets.txt")
        with open(outp, "w", encoding="utf-8", errors="replace") as f:
            f.write(text)

    print("")
    print("DONE -> %s" % outp)


main()
