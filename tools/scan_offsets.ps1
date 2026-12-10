# =============================================================================
# scan_offsets.ps1 - standalone AoB scanner (NO game needed) - #154
#
# Scans game binaries for feature byte-patterns and writes every hit
# (VA / RVA / section / file offset / context bytes) into one text file.
#
# Patterns come from TWO sources:
#   1) forum patterns (fastcall1337, Zula Misc Aobs 23/10/2026)
#   2) our current Signature table, auto-parsed from internal\Che2323at\Cheats.h
#      (a char[] entry is treated as a pattern only if <Name>Mask exists)
#
# Usage (from repo root, no admin needed):
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\scan_offsets.ps1
#   .\tools\scan_offsets.ps1 -Files "F:\Zula\Game\zula.exe","F:\Zula\Game\acknex.dll"
#   .\tools\scan_offsets.ps1 -GameDir "D:\Games\Zula" -Out ".\my_offsets.txt"
#
# Output default: %TEMP%\zula_offsets.txt  (full path printed at the end)
# PS 5.1 compatible; ASCII-only text (BOM-free script on purpose).
# =============================================================================

param(
    [string[]]$Files = @(),
    [string]$GameDir = "F:\Zula\Game",
    [string]$Out = ""
)

$ErrorActionPreference = "Stop"
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $scriptRoot
if ($Out -eq "") { $Out = Join-Path $env:TEMP "zula_offsets.txt" }

# ---------------------------------------------------------------------------
# 1) pattern list
# ---------------------------------------------------------------------------
$patterns = New-Object System.Collections.ArrayList

# --- forum patterns (fastcall1337, update 23/10/2026), \x removed ---
$forum = @(
    @("NoRecoil-forum",      "DC8D60000000DD9D70000000E808000000000000"),
    @("NoSpread-forum",      "040000DC08DB9D240400008B85240400008985A4"),
    @("NoWeaponSwitch-forum","853C0000008B8D4012000003"),
    @("NoFlashbang-forum",   "81EB18E6D6038BF483C61481ECE40800"),
    @("Speed-forum",         "D00A83D0008985E00900008B85E009000050"),
    @("FastReload-forum",    "0A83D0008985340200008B853402000089"),
    @("FOV-forum",           "0A83D0008985140100008B85140100008B95"),
    @("LaserDot-forum",      "7505E925020000B98C"),
    @("Spinbot-forum",       "DC8B94908903DD9DA4080000E808000000000000")
)
foreach ($p in $forum) {
    [void]$patterns.Add(@{ name = $p[0]; hex = $p[1]; src = "forum" })
}

# --- our current Signature table, parsed from Cheats.h ---
$cheatsH = Join-Path $repoRoot "internal\Che2323at\Cheats.h"
$fromRepo = 0
if (Test-Path -LiteralPath $cheatsH) {
    $txt = [System.IO.File]::ReadAllText($cheatsH)
    $rxPat = [regex]'char\s+(\w+)\[\]\s*=\s*"((?:\\x[0-9A-Fa-f]{2})+)"'
    foreach ($m in $rxPat.Matches($txt)) {
        $name = $m.Groups[1].Value
        if ($name -like "*Mask") { continue }
        # only entries that own a mask are real scan patterns
        $rxMask = [regex]('char\s+' + [regex]::Escape($name) + 'Mask\[\]\s*=\s*"([x?]+)"')
        $mm = $rxMask.Match($txt)
        if (-not $mm.Success) { continue }
        $hex = ($m.Groups[2].Value -replace '\\x', '').ToUpperInvariant()
        $mask = $mm.Groups[1].Value
        $sb = New-Object System.Text.StringBuilder
        $n = $mask.Length
        if (($hex.Length / 2) -lt $n) { $n = [int]($hex.Length / 2) }
        for ($i = 0; $i -lt $n; $i++) {
            if ($mask[$i] -eq 'x') { [void]$sb.Append($hex.Substring($i * 2, 2)) }
            else { [void]$sb.Append('??') }
        }
        [void]$patterns.Add(@{ name = $name; hex = $sb.ToString(); src = "Cheats.h" })
        $fromRepo++
    }
}
Write-Host ("patterns: {0} (forum 9 + {1} from Cheats.h)" -f $patterns.Count, $fromRepo)

# ---------------------------------------------------------------------------
# 2) file list
# ---------------------------------------------------------------------------
if ($Files.Count -eq 0) {
    if (-not (Test-Path -LiteralPath $GameDir)) {
        Write-Host ("GameDir not found: " + $GameDir)
        Write-Host "Use -Files <path1,path2> or -GameDir <dir>"
        exit 1
    }
    $Files = Get-ChildItem -LiteralPath $GameDir -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Extension -eq ".exe" -or $_.Extension -eq ".dll" } |
        ForEach-Object { $_.FullName }
}
if ($Files.Count -eq 0) { Write-Host "No exe/dll files to scan."; exit 1 }
Write-Host ("files: {0}" -f $Files.Count)

# ---------------------------------------------------------------------------
# 3) PE helpers: file offset -> RVA / VA / section
# ---------------------------------------------------------------------------
function Get-PeInfo([byte[]]$b) {
    if ($b.Length -lt 64) { return $null }
    if ($b[0] -ne 0x4D -or $b[1] -ne 0x5A) { return $null }          # "MZ"
    $e = [BitConverter]::ToInt32($b, 0x3C)
    if ($e -le 0 -or ($e + 24) -ge $b.Length) { return $null }
    if ($b[$e] -ne 0x50 -or $b[$e+1] -ne 0x45) { return $null }       # "PE"
    $nsec = [BitConverter]::ToUInt16($b, $e + 6)
    $szopt = [BitConverter]::ToUInt16($b, $e + 20)
    $opt = $e + 24
    if (($opt + $szopt) -ge $b.Length) { return $null }
    $magic = [BitConverter]::ToUInt16($b, $opt)
    $pe32 = ($magic -eq 0x10B)
    if ($pe32) { $img = [BitConverter]::ToUInt32($b, $opt + 28) }
    else { $img = [BitConverter]::ToUInt64($b, $opt + 24) }
    $secs = @()
    $sh = $opt + $szopt
    for ($i = 0; $i -lt $nsec; $i++) {
        $o = $sh + $i * 40
        if (($o + 40) -gt $b.Length) { break }
        $nm = [System.Text.Encoding]::ASCII.GetString($b, $o, 8)
        $nm = ($nm -replace "`0", "").Trim()
        $secs += ,@{
            Name = $nm
            VA   = [BitConverter]::ToUInt32($b, $o + 12)
            RS   = [BitConverter]::ToUInt32($b, $o + 16)
            PR   = [BitConverter]::ToUInt32($b, $o + 20)
        }
    }
    return @{ ImageBase = $img; PE32 = $pe32; Sections = $secs }
}

function Convert-Offset([hashtable]$pe, [int64]$off) {
    foreach ($s in $pe.Sections) {
        $raw = [Math]::Max([int64]$s.RS, [int64]1)
        if ($off -ge $s.PR -and $off -lt ($s.PR + $raw)) {
            $rva = [int64]$s.VA + ($off - $s.PR)
            return @{ RVA = $rva; VA = ([int64]$pe.ImageBase + $rva); Sec = $s.Name }
        }
    }
    return @{ RVA = $null; VA = $null; Sec = "?" }
}

# ---------------------------------------------------------------------------
# 4) scanner: latin1 string + regex lookahead (1 char == 1 byte)
# ---------------------------------------------------------------------------
function Find-Hits([byte[]]$bytes, [string]$hexPat, [int]$cap) {
    # latin1: 1 char == 1 byte. Patterns are converted from HEX TEXT to the
    # actual char values (byte 0xDC -> char U+00DC) before searching, so the
    # search runs on the raw byte stream with perfect alignment.
    $s = [System.Text.Encoding]::GetEncoding(28591).GetString($bytes)
    $len = [int]($hexPat.Length / 2)
    $hits = @()
    $sbP = New-Object System.Text.StringBuilder   # char-literal pattern
    $sbR = New-Object System.Text.StringBuilder   # regex body (\xNN / ..)
    $wild = $false
    for ($i = 0; $i -lt $hexPat.Length; $i += 2) {
        $pair = $hexPat.Substring($i, 2)
        if ($pair -eq '??') {
            $wild = $true
            [void]$sbP.Append([char]0xFF)
            [void]$sbR.Append('..')
        } else {
            $b = [Convert]::ToByte($pair, 16)
            [void]$sbP.Append([char]$b)
            [void]$sbR.Append('\x')
            [void]$sbR.Append($pair)
        }
    }
    if (-not $wild) {
        # fast path: native Ordinal IndexOf on the raw-byte string
        $pat = $sbP.ToString()
        $start = 0
        while ($start -le ($s.Length - $pat.Length)) {
            $idx = $s.IndexOf($pat, $start, [System.StringComparison]::Ordinal)
            if ($idx -lt 0) { break }
            $hits += ,@{ Off = [int64]$idx; Len = $len }
            if ($hits.Count -ge $cap) { break }
            $start = $idx + 1
        }
        return ,$hits
    }
    # wildcard path: Singleline so ".." also matches 0x0A/0x0D bytes
    $opts = [System.Text.RegularExpressions.RegexOptions]::IgnoreCase -bor
            [System.Text.RegularExpressions.RegexOptions]::Singleline
    $rx = New-Object System.Text.RegularExpressions.Regex(
        ('(?=' + $sbR.ToString() + ')'), $opts)
    foreach ($m in $rx.Matches($s)) {
        $hits += ,@{ Off = [int64]$m.Index; Len = $len }
        if ($hits.Count -ge $cap) { break }
    }
    return ,$hits
}

function Get-Context([byte[]]$b, [int64]$off, [int]$len) {
    $a = [Math]::Max(0, $off - 8)
    $z = [Math]::Min($b.Length, $off + $len + 8)
    $sb = New-Object System.Text.StringBuilder
    for ($i = $a; $i -lt $z; $i++) {
        if ($i -eq $off) { [void]$sb.Append("|") }
        [void]$sb.Append(("{0:X2} " -f $b[$i]))
    }
    return $sb.ToString().Trim()
}

# ---------------------------------------------------------------------------
# 5) run
# ---------------------------------------------------------------------------
$lines = New-Object System.Collections.ArrayList
[void]$lines.Add("======================================================================")
[void]$lines.Add("AoB scan - scan_offsets.ps1 - " + (Get-Date -Format "yyyy-MM-dd HH:mm"))
[void]$lines.Add("patterns: " + $patterns.Count + "   files: " + $Files.Count)
[void]$lines.Add("======================================================================")

$summary = @()
$totalHits = 0

foreach ($f in $Files) {
    if (-not (Test-Path -LiteralPath $f)) {
        [void]$lines.Add("")
        [void]$lines.Add("FILE NOT FOUND: " + $f)
        continue
    }
    $bytes = [System.IO.File]::ReadAllBytes($f)
    $pe = Get-PeInfo $bytes
    $fname = Split-Path -Leaf $f
    [void]$lines.Add("")
    [void]$lines.Add("----------------------------------------------------------------------")
    if ($pe) {
        $kind = "PE32"
        if (-not $pe.PE32) { $kind = "PE32+" }
        [void]$lines.Add(("FILE: {0}  ({1}, imagebase 0x{2:X}, {3:N0} bytes)" -f $f, $kind, $pe.ImageBase, $bytes.Length))
    } else {
        [void]$lines.Add(("FILE: {0}  (NOT a PE - raw offsets only, {1:N0} bytes)" -f $f, $bytes.Length))
    }

    foreach ($p in $patterns) {
        if ($bytes.Length -lt ($p.hex.Length / 2)) { continue }
        try { $hits = Find-Hits $bytes $p.hex 15 }
        catch { $hits = @() }
        if ($hits.Count -eq 0) { continue }
        $summary += ,@{ Pat = $p.name; Src = $p.src; File = $fname; N = $hits.Count }
        $totalHits += $hits.Count
        [void]$lines.Add("")
        [void]$lines.Add(("[HIT] {0}  ({1})  x{2}" -f $p.name, $p.src, $hits.Count))
        foreach ($h in $hits) {
            if ($pe) {
                $loc = Convert-Offset $pe $h.Off
                if ($null -ne $loc.RVA) {
                    [void]$lines.Add(("      VA=0x{0:X}  RVA=0x{1:X}  sec={2}  off=0x{3:X}" -f $loc.VA, $loc.RVA, $loc.Sec, $h.Off))
                } else {
                    [void]$lines.Add(("      off=0x{0:X} (outside sections)" -f $h.Off))
                }
            } else {
                [void]$lines.Add(("      off=0x{0:X}" -f $h.Off))
            }
            [void]$lines.Add(("      ctx: " + (Get-Context $bytes $h.Off $h.Len)))
        }
        Write-Host ("  {0,-24} {1,-12} x{2}" -f $p.name, $fname, $hits.Count)
    }
    $bytes = $null
    [GC]::Collect()
}

[void]$lines.Add("")
[void]$lines.Add("======================================================================")
[void]$lines.Add("SUMMARY")
[void]$lines.Add("======================================================================")
if ($summary.Count -eq 0) {
    [void]$lines.Add("NO HITS - patterns do not exist in these files (game build differs?).")
} else {
    foreach ($s in $summary) {
        [void]$lines.Add(("{0,-24} {1,-10} {2,-20} x{3}" -f $s.Pat, $s.Src, $s.File, $s.N))
    }
    [void]$lines.Add("")
    [void]$lines.Add(("TOTAL: {0} hit lines" -f $totalHits))
}

[System.IO.File]::WriteAllLines($Out, [string[]]$lines, (New-Object System.Text.UTF8Encoding($false)))
Write-Host ""
Write-Host ("DONE -> " + $Out)
