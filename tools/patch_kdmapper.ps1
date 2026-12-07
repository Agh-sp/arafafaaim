# ============================================================================
# patch_kdmapper.ps1 - add --no-cleanup to TheCruZ KDMapper (local copy)
#
# WHY: BlueScreenView shows every BSOD today faulting inside ntoskrnl.exe
# (IRQL_NOT_LESS_OR_EQUAL, param1=0x00007fffffff0000) while kminject was
# making ZERO kernel calls. The only code in our chain that edits kernel
# LISTS is kdmapper's trace cleanup: PiDDBCacheTable, g_KernelHashBucketList,
# MmUnloadedDrivers and WdFilter's runtime driver list. A bad unlink leaves a
# broken pointer that ntoskrnl dereferences later - typically during game/BE
# launch when driver lists get walked. This patch skips all four cleanups.
#
# Usage (from the repo root, normal PowerShell is fine):
#   powershell -ExecutionPolicy Bypass -File .\tools\patch_kdmapper.ps1
# then rebuild kdmapper.sln (Release x64) and overwrite
#   Downloads\KDMapper-master\kdmapper\x64\Release\kdmapper_Release.exe
# ============================================================================

$ErrorActionPreference = "Stop"

$root = Join-Path $env:USERPROFILE "Downloads\KDMapper-master"
$ip = Join-Path $root "kdmapper\intel_driver.cpp"
$mp = Join-Path $root "kdmapper\main.cpp"

if (-not (Test-Path -LiteralPath $ip))  { Write-Host "NOT FOUND: $ip";  exit 1 }
if (-not (Test-Path -LiteralPath $mp))  { Write-Host "NOT FOUND: $mp";  exit 1 }

$src  = [System.IO.File]::ReadAllText($ip)
$main = [System.IO.File]::ReadAllText($mp)

if ($src -match "g_noCleanup" -and $main -match "g_noCleanup") {
    Write-Host "Already patched - nothing to do."
    exit 0
}

function Replace-Once([string]$text, [string]$old, [string]$new, [string]$what) {
    $idx = $text.IndexOf($old)
    if ($idx -lt 0)     { throw "anchor NOT FOUND: $what" }
    if ($text.IndexOf($old, $idx + $1) -ge 0) { throw "anchor NOT UNIQUE: $what" }
    return $text.Remove($idx, $old.Length).Insert($idx, $new)
}

$nl = "`r`n"

# ---- intel_driver.cpp -------------------------------------------------------
# global flag (file scope, before Load)
$src = Replace-Once $src `
    "NTSTATUS intel_driver::Load() {" `
    ("bool g_noCleanup = false;" + $nl + $nl + "NTSTATUS intel_driver::Load() {") `
    "intel_driver.cpp: Load()"

# skip the four kernel-list cleanups when the flag is set
$gates = @(
    "ClearPiDDBCacheTable",
    "ClearKernelHashBucketList",
    "ClearMmUnloadedDrivers",
    "ClearWdFilterDriverList"
)
foreach ($g in $gates) {
    $old = "if (!intel_driver::$g()) {"
    $new = "if (!g_noCleanup && !intel_driver::$g()) {"
    $src = Replace-Once $src $old $new "intel_driver.cpp: $g"
}

# ---- main.cpp --------------------------------------------------------------
$main = Replace-Once $main `
    "int wmain(const int argc, wchar_t** argv) {" `
    ("extern bool g_noCleanup;" + $nl + $nl + "int wmain(const int argc, wchar_t** argv) {") `
    "main.cpp: wmain"

$flagBlock = (
    "`tbool copyHeader = paramExists(argc, argv, L`"copy-header`") > 0;" + $nl +
    "`tbool noCleanup = paramExists(argc, argv, L`"no-cleanup`") > 0;" + $nl +
    "`tif (noCleanup) {" + $nl +
    "`t`tg_noCleanup = true;" + $nl +
    "`t`tkdmLog(L`"[+] Kernel list cleanup DISABLED (--no-cleanup)`" << std::endl);" + $nl +
    "`t}"
)
$main = Replace-Once $main `
    "`tbool copyHeader = paramExists(argc, argv, L`"copy-header`") > 0;" `
    $flagBlock `
    "main.cpp: copyHeader"

$main = Replace-Once $main `
    "[--free][--indPages][--PassAllocationPtr][--copy-header]" `
    "[--free][--indPages][--PassAllocationPtr][--copy-header][--no-cleanup]" `
    "main.cpp: help"

# ---- write back (UTF-8 no BOM, CRLF preserved) -----------------------------
[System.IO.File]::WriteAllText($ip, $src)
[System.IO.File]::WriteAllText($mp, $main)

Write-Host ""
Write-Host "PATCHED:"
Write-Host "  $ip"
Write-Host "  $mp"
Write-Host ""
Write-Host "Next steps:"
Write-Host " 1) open $root\kdmapper.sln in Visual Studio"
Write-Host " 2) Build -> Release x64"
Write-Host " 3) overwrite your kdmapper_Release.exe with the built kdmapper.exe"
Write-Host " 4) rebuild this repo: .\internal\build_internal.bat  (kminject now passes --no-cleanup)"
