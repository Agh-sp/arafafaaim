// =============================================================================
// ida_find_chars.idc - IDC twin of ida_find_chars.py
//
//   IDA:  File -> Script file...  ->  select this file   (*.idc dialog)
//
// Finds every CHAR_* / KADIN* string in the OPEN database - the character
// roster the cheat's ZulaTeam / GladioTeam macros match against - plus
// pointer tables that reference them (the dword AFTER a name pointer may be
// a small "team id" value).
//
// Output: ida_chars.txt (save dialog pops up; just press Enter to keep the
// default name). Send the file back.
// =============================================================================

#include <idc.idc>

static is_token_char(c)
{
    return (c >= 48 && c <= 57) || (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || c == 95;
}

// number -> char string WITHOUT chr()/asc() (not present in IDA 8.3 IDC)
static chr_str(n)
{
    auto t;
    t = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
    if (n >= 48 && n <= 57) return substr(t, n - 48, n - 47);
    if (n >= 65 && n <= 90) return substr(t, 10 + n - 65, 11 + n - 65);
    if (n >= 97 && n <= 122) return substr(t, 36 + n - 97, 37 + n - 97);
    if (n == 95) return substr(t, 62, 63);
    return "";
}

static upr(s)
{
    auto lc, uc, r, i, c, k, pos;
    lc = "abcdefghijklmnopqrstuvwxyz";
    uc = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    r = "";
    for (i = 0; i < strlen(s); i++)
    {
        c = substr(s, i, i + 1);
        pos = -1;
        for (k = 0; k < 26; k++)
        {
            if (c == substr(lc, k, k + 1)) pos = k;
        }
        if (pos >= 0) r = r + substr(uc, pos, pos + 1);
        else r = r + c;
    }
    return r;
}

static contains(hay, needle)
{
    auto n, L, i;
    n = strlen(needle);
    L = strlen(hay);
    for (i = 0; i + n <= L; i++)
        if (substr(hay, i, i + n) == needle) return 1;
    return 0;
}

static base_of(t)
{
    auto u, b, i, c, alnum;
    u = upr(t);
    if (substr(u, 0, 5) == "CHAR_")
    {
        b = "CHAR_";
        alnum = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        i = 5;
        while (i < strlen(u))
        {
            c = substr(u, i, i + 1);
            if (contains(alnum, c))
            {
                b = b + c;
                i = i + 1;
            }
            else break;
        }
        return b;
    }
    if (substr(u, 0, 5) == "KADIN") return "KADIN";
    return u;
}

static read_token(ea)
{
    auto s, i, b;
    s = "";
    for (i = 0; i < 60; i++)
    {
        b = Byte(ea + i);
        if (!is_token_char(b)) break;
        s = s + chr_str(b);
    }
    return s;
}

static main()
{
    auto fp, out;
    auto seg, segend, ea, v, tok, pat;
    auto nstr, nptr, bases, b, rest, j;

    nstr = 0;
    nptr = 0;
    bases = "";

    out = AskFile(1, "Save character list", "ida_chars.txt");
    if (out == "") return 0;
    fp = fopen(out, "w");
    if (fp == 0)
    {
        Message("[!] cannot open %s for writing\n", out);
        return 0;
    }

    // ---------- phase 1: raw string scan ----------
    fprintf(fp, "=== CHAR/KADIN strings ===\n");
    for (seg = FirstSeg(); seg != BADADDR; seg = NextSeg(seg))
    {
        segend = GetSegmentAttr(seg, SEGATTR_END);
        if (segend - seg > 32 * 1024 * 1024) continue;

        pat = "43 48 41 52 5F"; // "CHAR_"
        ea = FindBinary(seg, SEARCH_DOWN, pat);
        while (ea != BADADDR && ea < segend)
        {
            tok = read_token(ea);
            if (strlen(tok) > 5)
            {
                fprintf(fp, "0x%08X  %s\n", ea, tok);
                nstr = nstr + 1;
                b = base_of(tok);
                if (!contains(bases, "|" + b + "|")) bases = bases + "|" + b + "|";
            }
            ea = FindBinary(ea + 1, SEARCH_DOWN, pat);
        }

        pat = "4B 41 44 49 4E"; // "KADIN"
        ea = FindBinary(seg, SEARCH_DOWN, pat);
        while (ea != BADADDR && ea < segend)
        {
            tok = read_token(ea);
            if (strlen(tok) >= 5)
            {
                fprintf(fp, "0x%08X  %s\n", ea, tok);
                nstr = nstr + 1;
                b = base_of(tok);
                if (!contains(bases, "|" + b + "|")) bases = bases + "|" + b + "|";
            }
            ea = FindBinary(ea + 1, SEARCH_DOWN, pat);
        }
    }

    // ---------- distinct character bases ----------
    fprintf(fp, "\n=== distinct characters (bases) ===\n");
    rest = bases;
    while (strlen(rest) > 1)
    {
        if (substr(rest, 0, 1) != "|") break;
        rest = substr(rest, 1, strlen(rest));
        j = 0;
        while (j < strlen(rest) && substr(rest, j, j + 1) != "|") j = j + 1;
        b = substr(rest, 0, j);
        fprintf(fp, "  %s\n", b);
        rest = substr(rest, j, strlen(rest));
    }

    // flush phase 1 to disk before the (heavier) pointer scan, so the roster
    // survives even if phase 2 trips on a bad address
    fclose(fp);
    fp = fopen(out, "a");
    if (fp == 0)
    {
        Message("[!] cannot reopen %s for appending\n", out);
        return 0;
    }

    // ---------- phase 2: pointer scan (candidate tables) ----------
    fprintf(fp, "\n=== pointer scan (candidate tables) ===\n");
    for (seg = FirstSeg(); seg != BADADDR; seg = NextSeg(seg))
    {
        segend = GetSegmentAttr(seg, SEGATTR_END);
        if (segend - seg > 32 * 1024 * 1024) continue;

        for (ea = seg; ea + 8 < segend; ea = ea + 4)
        {
            v = Dword(ea);
            if (Byte(v) == 67 && Byte(v + 1) == 72 && Byte(v + 2) == 65 &&
                Byte(v + 3) == 82 && Byte(v + 4) == 95) // target = "CHAR_"
            {
                tok = read_token(v);
                if (strlen(tok) > 5)
                {
                    fprintf(fp, "PTR 0x%08X -> 0x%08X  %s\n", ea, v, tok);
                    nptr = nptr + 1;
                    if (Dword(ea + 4) <= 63)
                        fprintf(fp, "    next-dword=%d  (possible team id)\n", Dword(ea + 4));
                }
            }
            else if (Byte(v) == 75 && Byte(v + 1) == 65 && Byte(v + 2) == 68 &&
                     Byte(v + 3) == 73 && Byte(v + 4) == 78) // target = "KADIN"
            {
                tok = read_token(v);
                if (strlen(tok) >= 5)
                {
                    fprintf(fp, "PTR 0x%08X -> 0x%08X  %s\n", ea, v, tok);
                    nptr = nptr + 1;
                }
            }
        }
    }

    fclose(fp);
    Message("[+] strings=%d  ptrs=%d  written: %s\n", nstr, nptr, out);
    return 0;
}
