// =============================================================================
// ida_find_team.idc - hunt the death-magic constant (67109120 = 0x04000100)
//
//   IDA:  File -> Script file...  ->  select this file
//   BEST RUN ON: zula.exe  (game logic lives there, not in acknex.dll)
//
// The cheat reads entity status via  pent -> +4 -> +4 -> +34  and compares
// against 67109120 (0x04000100).  The game code that WRITES/COMPARES this
// value sits inside the player-status structure - nearby [reg+XX] reads are
// candidates for the team field.
//
// For every occurrence of bytes 00 01 00 04 (= 0x04000100, little-endian)
// this script prints: address, a hex window around it, and the instruction
// containing the constant (when IDA shows it).
//
// Output: ida_team.txt (save dialog; press Enter for the default name).
// Send the file back.
// =============================================================================

#include <idc.idc>

static contains(hay, needle)
{
    auto n, L, i;
    n = strlen(needle);
    L = strlen(hay);
    for (i = 0; i + n <= L; i++)
        if (substr(hay, i, i + n) == needle) return 1;
    return 0;
}

// print hex window [ea-8 .. ea+8] and the instruction that carries the constant
static show_hit(fp, ea)
{
    auto i, b, d, shown;

    fprintf(fp, "HIT 0x%08X\n    bytes: ", ea);
    for (i = -8; i <= 8; i++)
    {
        b = Byte(ea + i);
        if (b >= 0 && b <= 255) fprintf(fp, "%02X ", b);
        else fprintf(fp, "?? ");
    }
    fprintf(fp, "\n");

    shown = 0;
    for (i = 0; i <= 6; i++)
    {
        d = GetDisasm(ea - i);
        if (d != "" && contains(d, "4000100"))
        {
            fprintf(fp, "    instr@0x%08X: %s\n", ea - i, d);
            shown = 1;
        }
    }
    if (!shown)
        fprintf(fp, "    (constant stored as data? -> in IDA press X on 0x%08X for xrefs)\n", ea);
    fprintf(fp, "\n");
}

static main()
{
    auto fp, out, seg, segend, ea, pat, n, capped;

    out = AskFile(1, "Save team-hunt results", "ida_team.txt");
    if (out == "") return 0;
    fp = fopen(out, "w");
    if (fp == 0)
    {
        Message("[!] cannot open %s for writing\n", out);
        return 0;
    }

    fprintf(fp, "=== die-magic 00 01 00 04 (67109120 = 0x04000100) hits ===\n");
    fprintf(fp, "=== run on zula.exe; nearby [reg+XX] vs small values = team candidates ===\n\n");

    pat = "00 01 00 04";
    n = 0;
    capped = 0;

    for (seg = FirstSeg(); seg != BADADDR && !capped; seg = NextSeg(seg))
    {
        segend = GetSegmentAttr(seg, SEGATTR_END);
        if (segend - seg > 32 * 1024 * 1024) continue;

        ea = FindBinary(seg, SEARCH_DOWN, pat);
        while (ea != BADADDR && ea < segend)
        {
            show_hit(fp, ea);
            n = n + 1;
            if (n >= 300)
            {
                fprintf(fp, "... capped at 300 hits\n");
                capped = 1;
                break;
            }
            ea = FindBinary(ea + 1, SEARCH_DOWN, pat);
        }
    }

    fclose(fp);
    Message("[+] hits=%d  written: %s\n", n, out);
    return 0;
}
