# =============================================================================
# ida_find_chars.py - run INSIDE IDA Pro (IDA 8.x, Python 3)
#
#   IDA:  File -> Script file...  ->  select this file
#
# Finds every CHAR_* / KADIN* string in the OPEN database.  These are the
# character-model names that the cheat's ZulaTeam / GladioTeam macros match
# against (entity handles like "CHAR_HALIL_HED_...") - i.e. the full roster.
#
# For each hit it reports data-xrefs (pointer tables) and code-xrefs, groups
# nearby xrefs into candidate pointer tables, and dumps a dword window around
# each table so struct fields next to the name pointer (possible team id!)
# become visible.
#
# Writes ida_chars.txt next to the .idb (fallback: %TEMP%).
# Send the file back - especially:
#   * "distinct characters" section  (complete roster, deduped)
#   * "candidate pointer tables"     (name table + neighbouring int fields)
# =============================================================================

import os
import re
import tempfile

import idautils
import idc
import idaapi

OUT_NAME = "ida_chars.txt"
MAX_SEG = 32 * 1024 * 1024          # skip absurdly large segments
PAT = re.compile(rb"(?:CHAR_[A-Za-z0-9_]{1,60}|KADIN[A-Za-z0-9_]{0,60})")


def out_path():
    try:
        idb = idaapi.get_path(idaapi.PATH_IDB)
        d = os.path.dirname(idb) if idb else ""
        if d and os.path.isdir(d):
            return os.path.join(d, OUT_NAME)
    except Exception:
        pass
    return os.path.join(tempfile.gettempdir(), OUT_NAME)


def str_at(ea):
    try:
        b = idc.get_strlit_contents(ea, -1, idc.STRTYPE_C)
        if b:
            return b.decode("ascii", "replace")
    except Exception:
        pass
    return ""


def base_name(t):
    u = t.upper()
    m = re.match(r"CHAR_([A-Z0-9]+)", u)
    if m:
        return "CHAR_" + m.group(1)
    if u.startswith("KADIN"):
        return "KADIN"
    return u


def main():
    hits = {}  # ea -> text

    # 1) strings already known to IDA
    try:
        for s in idautils.Strings():
            try:
                ea = int(s.ea)
                t = None
                try:
                    t = s.value
                except Exception:
                    t = None
                if not t:
                    t = str_at(ea)
                if t and ("CHAR_" in t.upper() or "KADIN" in t.upper()):
                    hits[ea] = t
            except Exception:
                continue
    except Exception as e:
        print("[!] Strings() failed:", e)

    # 2) raw scan (catches strings IDA never registered)
    for seg_ea in idautils.Segments():
        try:
            seg = idaapi.getseg(seg_ea)
            if seg is None:
                continue
            size = seg.end_ea - seg.start_ea
            if size <= 0 or size > MAX_SEG:
                continue
            raw = idc.get_bytes(seg.start_ea, size)
            if not raw:
                continue
            for m in PAT.finditer(raw):
                ea = seg.start_ea + m.start()
                if ea not in hits:
                    hits[ea] = m.group().decode("ascii", "replace")
        except Exception as e:
            print("[!] segment scan error:", e)

    if not hits:
        print("[!] no CHAR_/KADIN strings found - is the right file open (zula.exe)?")
        return

    lines = []
    lines.append("=== CHAR/KADIN strings: %d ===" % len(hits))

    bases = {}
    data_refs = set()

    for ea in sorted(hits):
        t = hits[ea]
        bases.setdefault(base_name(t), []).append(t)
        lines.append("0x%08X  %s" % (ea, t))
        try:
            dre = sorted(set(int(x) for x in idautils.DataRefsTo(ea)))
            cre = sorted(set(int(x) for x in idautils.CodeRefsTo(ea, 0)))
        except Exception:
            dre, cre = [], []
        for d in dre:
            data_refs.add(d)
            lines.append("    D-xref 0x%08X" % d)
        if cre:
            lines.append("    C-xref " + ", ".join("0x%08X" % c for c in cre[:6]) +
                         (" ..." if len(cre) > 6 else ""))

    lines.append("")
    lines.append("=== distinct characters (bases): %d ===" % len(bases))
    for b in sorted(bases):
        lines.append("  %-26s x%d" % (b, len(bases[b])))

    # candidate pointer tables: xref targets close together (stride <= 16
    # covers struct arrays {char* name; int team; ...} of 4/8/12/16 bytes)
    refs = sorted(data_refs)
    groups = []
    for a in refs:
        if groups and a - groups[-1][-1] <= 16:
            groups[-1].append(a)
        else:
            groups.append([a])

    lines.append("")
    lines.append("=== candidate pointer tables (>=3 entries) ===")
    ntab = 0
    for g in groups:
        if len(g) < 3:
            continue
        ntab += 1
        lines.append("table 0x%08X .. 0x%08X  (%d xrefs)" % (g[0], g[-1] + 4, len(g)))
        win_s = max(0, g[0] - 16)
        win_e = g[-1] + 48
        for ea in range(win_s, win_e, 4):
            try:
                v = idc.get_wide_dword(ea)
            except Exception:
                continue
            ann = hits.get(v) or str_at(v) or ""
            if not ann and v < 0x10000:
                ann = "(small value - maybe team id?)"
            mark = "  <== xref" if ea in g else ""
            lines.append("    0x%08X: 0x%08X%s%s" %
                         (ea, v, ("  | " + ann) if ann else "", mark))
        lines.append("")

    path = out_path()
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    print("[+] strings=%d  distinct=%d  tables=%d" % (len(hits), len(bases), ntab))
    print("[+] written:", path)


main()
