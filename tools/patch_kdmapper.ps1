# ============================================================================
# patch_kdmapper.ps1 - add --no-cleanup to the LOCAL TheCruZ KDMapper copy
# v2: tolerant anchors (kdmapper forks/versions differ in spelling)
#
# WHY: BlueScreenView shows every BSOD today faulting inside ntoskrnl.exe
# (IRQL_NOT_LESS_OR_EQUAL, param1=0x00007fffffff0000) while kminject was
# making ZERO kernel calls. The only code in our chain that edits kernel
# LISTS is kdmapper's trace cleanup (PiDDBCacheTable, g_KernelHashBucketList,
# MmUnloadedDrivers, WdFilter runtime list). A bad unlink leaves a broken
# pointer that ntoskrnl dereferences later - typically during game/BE launch.
# This patch adds --no-cleanup which skips all four cleanups.
#
# Usage (repo root):
#   powershell -ExecutionPolicy Bypass -File .\tools\patch_kdmapper.ps1
# then rebuild kdmapper.sln (Release x64) and overwrite
#   Downloads\KDMapper-master\kdmapper\x64\Release\kdmapper_Release.exe
# Safe to re-run: idempotent; nothing is written if any REQUIRED step fails.
# ============================================================================

$ErrorActionPreference = "Stop"

$root = Join-Path $env:USERPROFILE "Downloads\KDMapper-master"
$ip = Join-Path $root "kdmapper\intel_driver.cpp"
$mp = Join-Path $root "kdmapper\main.cpp"

if (-not (Test-Path -LiteralPath $ip)) { Write-Host "NOT FOUND: $ip"; exit 1 }
if (-not (Test-Path -LiteralPath $mp)) { Write-Host "NOT FOUND: $mp"; exit 1 }

$src  = [System.IO.File]::ReadAllText($ip)
$main = [System.IO.File]::ReadAllText($mp)

if ($src -match "g_noCleanup" -and $main -match "g_noCleanup") {
    Write-Host "Already patched - nothing to do."
    exit 0
}

$nl = "`r`n"

# first occurrence only; $where = 'before' | 'after' the anchor text
# (anchor itself is NEVER duplicated - dry-run caught that bug)
function Insert-Once([string]$text, [string]$anchor, [string]$insert, [string]$what, [bool]$required, [string]$where = "after") {
    $idx = $text.IndexOf($anchor)
    if ($idx -lt 0) {
        if ($required) { throw "anchor NOT FOUND: $what" }
        Write-Host "  [skip] $what"
        return $text
    }
    Write-Host "  [ok] $what"
    if ($where -eq "before") { return $text.Insert($idx, $insert) }
    return $text.Insert($idx + $anchor.Length, $insert)
}

# replace EVERY occurrence (for call sites - #ifdef variants may repeat)
function Replace-All([string]$text, [string]$old, [string]$new, [string]$what, [bool]$required) {
    if ($text.IndexOf($old) -lt 0) {
        if ($required) { throw "anchor NOT FOUND: $what" }
        Write-Host "  [skip] $what"
        return $text
    }
    $result = $text -replace [regex]::Escape($old), $new
    Write-Host "  [ok] $what"
    return $result
}

Write-Host "Patching $ip ..."
# extern declaration after the last stable include (file scope)
$src = Insert-Once $src '#include "portable_executable.hpp"' `
    ($nl + $nl + 'extern bool g_noCleanup;') `
    "intel_driver.cpp: extern decl (after portable_executable.hpp)" $false "after"
if ($src -notmatch 'extern bool g_noCleanup;') {
    # fallback anchor for older trees
    $src = Insert-Once $src '#include "service.hpp"' `
        ($nl + $nl + 'extern bool g_noCleanup;') `
        "intel_driver.cpp: extern decl (after service.hpp)" $true "after"
}

# gate all four cleanup call sites (qualified spelling first, then bare)
$gates = @(
    "ClearPiDDBCacheTable",
    "ClearKernelHashBucketList",
    "ClearMmUnloadedDrivers",
    "ClearWdFilterDriverList"
)
$patched = 0
foreach ($g in $gates) {
    $before = $src
    $src = Replace-All $src "if (!intel_driver::$g()) {" "if (!g_noCleanup && !intel_driver::$g()) {" "gate $g (qualified)" $false
    if ($src -eq $before) {
        $src = Replace-All $src "if (!$g()) {" "if (!g_noCleanup && !$g()) {" "gate $g (bare)" $false
    }
    if ($src -ne $before) { $patched++ }
}
if ($patched -eq 0) { throw "no cleanup call sites found - unexpected kdmapper version" }
Write-Host "  [ok] gated $patched/4 cleanup call sites"

Write-Host "Patching $mp ..."
# definition (file scope) + flag parsing + help text
$main = Insert-Once $main "int wmain(const int argc, wchar_t** argv) {" `
    ("bool g_noCleanup = false;" + $nl + $nl) `
    "main.cpp: g_noCleanup definition before wmain" $true "before"

$flagAnchor = "`tbool copyHeader = paramExists(argc, argv, L`"copy-header`") > 0;"
$flagInsert = ($nl +
    "`tbool noCleanup = paramExists(argc, argv, L`"no-cleanup`") > 0;" + $nl +
    "`tif (noCleanup) {" + $nl +
    "`t`tg_noCleanup = true;" + $nl +
    "`t`tkdmLog(L`"[+] Kernel list cleanup DISABLED (--no-cleanup)`" << std::endl);" + $nl +
    "`t}")
$main = Insert-Once $main $flagAnchor $flagInsert "main.cpp: --no-cleanup flag parse" $true "after"

$main = Replace-All $main `
    "[--free][--indPages][--PassAllocationPtr][--copy-header]" `
    "[--free][--indPages][--PassAllocationPtr][--copy-header][--no-cleanup]" `
    "main.cpp: help text" $false

# ---- write back only now (UTF-8 no BOM, CRLF preserved) --------------------
[System.IO.File]::WriteAllText($ip, $src)
[System.IO.File]::WriteAllText($mp, $main)

Write-Host ""
Write-Host "PATCHED OK:"
Write-Host "  $ip"
Write-Host "  $mp"
Write-Host ""
Write-Host "Next steps:"
Write-Host " 1) open $root\kdmapper.sln in Visual Studio"
Write-Host " 2) Build -> Release x64"
Write-Host " 3) overwrite kdmapper_Release.exe with the built kdmapper.exe"
Write-Host " 4) .\internal\build_internal.bat   (kminject now passes --no-cleanup)"
