# ============================================================================
# patch_kdmapper.ps1 - v3: keep PE headers BY DEFAULT, remove --no-cleanup
#
# WHY (C6 - the real recurring BSOD): kdmapper's manual map puts our driver
# outside PsLoadedModuleList. If the PE headers are stripped (old default),
# DriverEntry cannot find/register the .pdata unwind table -> every __try in
# drv.cpp is dead -> first exception = BSOD 0xA at nt!RtlpxVirtualUnwind
# (param1 0x7fffffff0000). Fixes:
#   1) default flipped: headers are KEPT unless --no-header is passed, so even
#      a bare "kdmapper drv.sys" run is safe and always prints
#      "[+] Copying driver header enabled" (the runbook checkpoint line).
#      "--copy-header" stays accepted (kminject passes it explicitly).
#   2) --no-cleanup is REMOVED/banned: it was an early theory (cleanup unlink
#      crashes) later disproven - cleanup-ON runs crashed the same way, and
#      the standing rule (KERNEL_LESSONS rule 11) bans the flag at runtime.
#      Any previously patched tree is reverted here.
#
# Usage (repo root):
#   powershell -ExecutionPolicy Bypass -File .\tools\patch_kdmapper.ps1
# then rebuild kdmapper.sln (Release x64) - fix.bat steps 2-4 do that.
# Safe to re-run: idempotent; exits 0 if there is nothing to do.
# ============================================================================

$ErrorActionPreference = "Stop"

$root = Join-Path $env:USERPROFILE "Downloads\KDMapper-master"
$ip = Join-Path $root "kdmapper\intel_driver.cpp"
$mp = Join-Path $root "kdmapper\main.cpp"

if (-not (Test-Path -LiteralPath $ip)) { Write-Host "NOT FOUND: $ip"; exit 1 }
if (-not (Test-Path -LiteralPath $mp)) { Write-Host "NOT FOUND: $mp"; exit 1 }

$src  = [System.IO.File]::ReadAllText($ip)
$main = [System.IO.File]::ReadAllText($mp)
$changed = $false

# ---------------------------------------------------------------------------
# A) remove any existing --no-cleanup machinery (banned) - revert old patches
# ---------------------------------------------------------------------------
$hadNoCleanup = ($src -match 'g_noCleanup') -or ($main -match 'g_noCleanup') -or ($main -match 'no-cleanup')
if ($hadNoCleanup) {
    # intel_driver.cpp: extern decl + the four cleanup gates
    $src = $src -replace '(?m)^extern bool g_noCleanup;\r?\n?', ''
    $src = $src.Replace('if (!g_noCleanup && !intel_driver::', 'if (!intel_driver::')
    $src = $src.Replace('if (!g_noCleanup && !', 'if (!')

    # main.cpp: definition before wmain, flag parse block, help text
    $main = $main -replace '(?s)bool g_noCleanup = false;\r?\n\r?\n', ''
    $main = $main -replace '(?s)\r?\n\tbool noCleanup = paramExists\(argc, argv, L"no-cleanup"\) > 0;.*?\r?\n\t\}', ''
    $main = $main.Replace('[--copy-header][--no-cleanup]', '[--copy-header]')

    if ($src -match 'g_noCleanup' -or $main -match 'g_noCleanup' -or $main -match 'no-cleanup') {
        throw "could not fully remove --no-cleanup patch - inspect $ip / $mp"
    }
    $changed = $true
    Write-Host "  [ok] --no-cleanup removed (banned - cleanup stays ON)"
}

# ---------------------------------------------------------------------------
# B) flip the default: headers KEPT (destroyHeader = !copyHeader)
#    copyHeader = true unless --no-header is passed
# ---------------------------------------------------------------------------
$anchor = 'bool copyHeader = paramExists(argc, argv, L"copy-header") > 0;'
$flip   = 'bool copyHeader = paramExists(argc, argv, L"no-header") <= 0;'
if ($main.Contains($anchor)) {
    $main = $main.Replace($anchor, $flip)
    $changed = $true
    Write-Host "  [ok] headers kept BY DEFAULT (--no-header opts out; --copy-header still accepted)"
}
elseif ($main.Contains('bool copyHeader = paramExists(argc, argv, L"no-header")')) {
    Write-Host "  [ok] headers already kept by default"
}
else {
    throw "anchor NOT FOUND: copyHeader default line (unexpected kdmapper version) in $mp"
}

# ---------------------------------------------------------------------------
if (-not $changed) {
    Write-Host "Already patched - nothing to do."
    exit 0
}

# ---- write back only now (UTF-8 no BOM, original encoding preserved) -------
[System.IO.File]::WriteAllText($ip, $src)
[System.IO.File]::WriteAllText($mp, $main)

Write-Host ""
Write-Host "PATCHED OK:"
Write-Host "  $ip"
Write-Host "  $mp"
Write-Host ""
Write-Host "Next steps:"
Write-Host " 1) rebuild: .\fix.bat   (steps 2-4 patch + build + copy kdmapper)"
Write-Host " 2) every kdmapper run must print: [+] Copying driver header enabled"
Write-Host " 3) never pass --no-cleanup (banned - KERNEL_LESSONS rule 11)"
